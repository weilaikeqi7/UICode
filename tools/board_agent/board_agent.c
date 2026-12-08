/*
 * Lightweight Linux SysV IPC <-> 24B UIBG TCP Bridge Agent (9341 Protocol)
 *
 * Cross-compile for ARM/AArch64 embedded boards to connect the PC UnifiedBSHost
 * workbench directly to real hardware over Ethernet / USB RNDIS without changing
 * board UI application code.
 */
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <unistd.h>

#define UIBG_MAGIC       "UIBG"
#define UIBG_HEADER_SIZE 24U
#define UIBG_KIND_CTRL   1U
#define UIBG_KIND_TX     2U
#define UIBG_KIND_RX     3U
#define UIBG_FLAG_REPLY  0x01U
#define UIBG_OP_REPLY    0x8000U

#define OP_HELLO         1U
#define OP_PING          4U
#define OP_QUIT          5U
#define OP_RX_IPC        6U

#define MAX_IPC_DATA_LEN 636U
#define MAX_IPC_MSG_LEN  (MAX_IPC_DATA_LEN + 4U)
#define MAX_UIBG_PAYLOAD 4096U

typedef struct {
    long mtype;
    uint8_t mtext[MAX_IPC_MSG_LEN];
} SysvMsgBuf;

static uint32_t read_u32_le(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t read_u16_le(const uint8_t *p) {
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

static void write_u16_le(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFU);
    p[1] = (uint8_t)((v >> 8) & 0xFFU);
}

static void write_u32_le(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFU);
    p[1] = (uint8_t)((v >> 8) & 0xFFU);
    p[2] = (uint8_t)((v >> 16) & 0xFFU);
    p[3] = (uint8_t)((v >> 24) & 0xFFU);
}

static int send_all(int fd, const void *buf, size_t len) {
    const uint8_t *p = (const uint8_t *)buf;
    size_t sent = 0;
    while (sent < len) {
        ssize_t n = send(fd, p + sent, len - sent, 0);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) continue;
            return -1;
        }
        sent += (size_t)n;
    }
    return 0;
}

static int recv_all(int fd, void *buf, size_t len) {
    uint8_t *p = (uint8_t *)buf;
    size_t got = 0;
    while (got < len) {
        ssize_t n = recv(fd, p + got, len - got, 0);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) continue;
            return -1;
        }
        got += (size_t)n;
    }
    return 0;
}

static int send_envelope(int fd, uint8_t kind, uint8_t flags, uint16_t op,
                         uint32_t seq, const void *payload, uint32_t len) {
    uint8_t hdr[UIBG_HEADER_SIZE];
    memcpy(hdr, UIBG_MAGIC, 4);
    hdr[4] = kind;
    hdr[5] = flags;
    write_u16_le(hdr + 6, op);
    write_u32_le(hdr + 8, seq);
    write_u32_le(hdr + 12, len);
    write_u32_le(hdr + 16, 1U);
    write_u32_le(hdr + 20, 0U);
    if (send_all(fd, hdr, sizeof(hdr)) != 0) return -1;
    if (len > 0 && payload != NULL) {
        if (send_all(fd, payload, len) != 0) return -1;
    }
    return 0;
}

static int open_queues(key_t send_key, key_t recv_key, int *out_send_q, int *out_recv_q) {
    *out_send_q = msgget(send_key, IPC_CREAT | 0666);
    if (*out_send_q < 0) return -1;
    *out_recv_q = msgget(recv_key, IPC_CREAT | 0666);
    if (*out_recv_q < 0) return -1;
    return 0;
}

static void handle_client(int client_fd, int q_to_ui, int q_from_ui, int send_key, int recv_key) {
    uint8_t hdr[UIBG_HEADER_SIZE];
    uint8_t payload[MAX_UIBG_PAYLOAD];
    SysvMsgBuf msgbuf;
    int running = 1;

    while (running) {
        /* 1. Drain outbound SysV frames from board UI -> forward as KIND_TX_IPC */
        for (;;) {
            ssize_t rbytes = msgrcv(q_from_ui, &msgbuf, sizeof(msgbuf.mtext), 0, IPC_NOWAIT);
            if (rbytes < 0) break;
            if ((size_t)rbytes >= 4U && (size_t)rbytes <= MAX_IPC_MSG_LEN) {
                uint8_t tx_payload[4U + MAX_IPC_MSG_LEN];
                write_u32_le(tx_payload, (uint32_t)msgbuf.mtype);
                memcpy(tx_payload + 4U, msgbuf.mtext, (size_t)rbytes);
                if (send_envelope(client_fd, UIBG_KIND_TX, 0, 0, 0,
                                  tx_payload, (uint32_t)(4U + (size_t)rbytes)) != 0) {
                    return;
                }
            }
        }

        /* 2. Poll TCP socket briefly for incoming UIBG requests */
        fd_set rfds;
        struct timeval tv = {0, 20000};
        FD_ZERO(&rfds);
        FD_SET(client_fd, &rfds);
        int ready = select(client_fd + 1, &rfds, NULL, NULL, &tv);
        if (ready <= 0) continue;

        if (recv_all(client_fd, hdr, sizeof(hdr)) != 0) break;
        if (memcmp(hdr, UIBG_MAGIC, 4) != 0) break;

        uint8_t kind = hdr[4];
        uint16_t op = read_u16_le(hdr + 6);
        uint32_t seq = read_u32_le(hdr + 8);
        uint32_t plen = read_u32_le(hdr + 12);
        if (plen > MAX_UIBG_PAYLOAD) break;
        if (plen > 0 && recv_all(client_fd, payload, plen) != 0) break;

        if (kind == UIBG_KIND_CTRL) {
            if (op == OP_HELLO) {
                char hello_json[256];
                int n = snprintf(hello_json, sizeof(hello_json),
                                 "{\"mode\":\"board_agent\",\"protocol\":\"ipc_9341\","
                                 "\"send_key\":%d,\"recv_key\":%d,"
                                 "\"supports_geo\":false,\"supports_video\":false}",
                                 send_key, recv_key);
                send_envelope(client_fd, UIBG_KIND_CTRL, UIBG_FLAG_REPLY,
                              (uint16_t)(op | UIBG_OP_REPLY), seq, hello_json, (uint32_t)n);
            } else if (op == OP_PING) {
                send_envelope(client_fd, UIBG_KIND_CTRL, UIBG_FLAG_REPLY,
                              (uint16_t)(op | UIBG_OP_REPLY), seq, "pong", 4U);
            } else if (op == OP_QUIT) {
                send_envelope(client_fd, UIBG_KIND_CTRL, UIBG_FLAG_REPLY,
                              (uint16_t)(op | UIBG_OP_REPLY), seq, "\x01", 1U);
                running = 0;
            }
        } else if (kind == UIBG_KIND_RX) {
            if (plen < 8U || plen - 4U > MAX_IPC_MSG_LEN) {
                const char *err = "{\"ok\":false,\"reason\":\"invalid rx ipc length\"}";
                send_envelope(client_fd, UIBG_KIND_CTRL, UIBG_FLAG_REPLY,
                              (uint16_t)(OP_RX_IPC | UIBG_OP_REPLY), seq, err, (uint32_t)strlen(err));
                continue;
            }
            memset(&msgbuf, 0, sizeof(msgbuf));
            msgbuf.mtype = (long)read_u32_le(payload);
            size_t mtext_bytes = plen - 4U;
            memcpy(msgbuf.mtext, payload + 4U, mtext_bytes);
            if (msgsnd(q_to_ui, &msgbuf, mtext_bytes, IPC_NOWAIT) != 0) {
                char err[160];
                int n = snprintf(err, sizeof(err), "{\"ok\":false,\"reason\":\"msgsnd errno=%d\"}", errno);
                send_envelope(client_fd, UIBG_KIND_CTRL, UIBG_FLAG_REPLY,
                              (uint16_t)(OP_RX_IPC | UIBG_OP_REPLY), seq, err, (uint32_t)n);
            } else {
                send_envelope(client_fd, UIBG_KIND_CTRL, UIBG_FLAG_REPLY,
                              (uint16_t)(OP_RX_IPC | UIBG_OP_REPLY), seq, "\x01", 1U);
            }
        }
    }
}

int main(int argc, char **argv) {
    int port = 29390;
    int send_key = 0x9341;
    int recv_key = 0x9342;

    for (int i = 1; i + 1 < argc; i++) {
        if (strcmp(argv[i], "--port") == 0) port = atoi(argv[++i]);
        else if (strcmp(argv[i], "--to-ui-key") == 0) send_key = (int)strtol(argv[++i], NULL, 0);
        else if (strcmp(argv[i], "--from-ui-key") == 0) recv_key = (int)strtol(argv[++i], NULL, 0);
    }

    int q_to_ui = -1, q_from_ui = -1;
    if (open_queues((key_t)send_key, (key_t)recv_key, &q_to_ui, &q_from_ui) != 0) {
        perror("msgget");
        return 1;
    }

    int srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) {
        perror("socket");
        return 1;
    }
    int yes = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons((uint16_t)port);
    if (bind(srv, (struct sockaddr *)&addr, sizeof(addr)) != 0 || listen(srv, 2) != 0) {
        perror("bind/listen");
        close(srv);
        return 1;
    }

    printf("[board_agent] listening 0.0.0.0:%d to_ui=0x%x from_ui=0x%x\n",
           port, send_key, recv_key);
    fflush(stdout);

    for (;;) {
        int cfd = accept(srv, NULL, NULL);
        if (cfd < 0) continue;
        handle_client(cfd, q_to_ui, q_from_ui, send_key, recv_key);
        close(cfd);
    }
}

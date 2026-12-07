# 9341 Board Agent (`board_agent`)

轻量级 Linux SysV IPC ↔ UIBG TCP 桥接守护进程，用于让 PC 端 `UnifiedBSHost` 直接联调嵌入式 Linux 板卡上的真实 UI 进程，零侵入固件主控协议栈。

## 编译示例

```bash
# 本机 Linux
make

# AArch64 交叉编译
aarch64-linux-gnu-gcc -O2 -Wall -Wextra -std=c11 -o board_agent board_agent.c
```

## 板端运行

```bash
./board_agent --port 29390 --to-ui-key 0x9341 --from-ui-key 0x9342
```

在 `UnifiedBSHost` 顶部将连接模式切换为 **实机板端 TCP**，输入板卡 IP 与端口 `29390` 即可直接发送 9341 通知、模拟按键、捕获请求响应与运行故障注入。

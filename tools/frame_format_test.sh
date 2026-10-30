#!/usr/bin/env bash
# 发送侧组帧回归测试。把 ui_ipc_send 组出的帧抓下来逐字节比对，
# 不连真实消息队列，也不依赖 LVGL 运行时。
set -u
cd "$(dirname "$0")/.."

OUT=/tmp/frame_format_test
STUB=/tmp/frame_test_stubs
mkdir -p "$STUB"

# request_sender.c 只为日志包含 lvgl，测试里换成最小 stub。
cat > "$STUB/lvgl.h" <<'EOF'
#ifndef FRAME_TEST_LVGL_STUB_H
#define FRAME_TEST_LVGL_STUB_H
#define LV_LOG_ERROR(...) ((void)0)
#define LV_LOG_WARN(...)  ((void)0)
#define LV_LOG_USER(...)  ((void)0)
#endif
EOF
mkdir -p "$STUB/lvgl"
cp "$STUB/lvgl.h" "$STUB/lvgl/lvgl.h"

REQ_SRC="ui/ipc/requests/request_definitions.c \
         ui/ipc/requests/request_table.c \
         ui/ipc/requests/request_media.c \
         ui/ipc/requests/request_queries_operations.c"

gcc -std=c11 -Wall -Wextra \
    -I"$STUB" -I. -Iui -Iui/ipc/requests -Iui/ipc/protocol -Iui/core \
    tools/frame_format_test.c $REQ_SRC \
    -o "$OUT" || exit 1

"$OUT" || exit 1

# 描述表完整性 + 表驱动与具名函数发出的字节一致性
OUT3=/tmp/request_table_test
gcc -std=c11 -Wall -Wextra \
    -I"$STUB" -I. -Iui -Iui/ipc/requests -Iui/ipc/protocol -Iui/core \
    tools/request_table_test.c $REQ_SRC ui/ipc/requests/request_sender.c \
    -o "$OUT3" || exit 1
"$OUT3" || exit 1

# concreteMsgType 算法一致性 + 校验器行为
OUT2=/tmp/concrete_type_test
gcc -std=c11 -Wall -Wextra \
    -I"$STUB" -I. -Iui -Iui/ipc/requests -Iui/ipc/protocol -Iui/core \
    tools/concrete_type_test.c ui/ipc/validation/message_validator.c \
    -o "$OUT2" || exit 1
"$OUT2"

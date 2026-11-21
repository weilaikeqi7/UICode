#!/usr/bin/env bash
# 媒体删除/播放响应的 result 校验回归测试：主控报失败时不得把事件下发给产品。
set -u
cd "$(dirname "$0")/../../.."

TMP_ROOT="${TMPDIR:-/tmp}/media_delete_result_$$"
trap 'rm -rf "$TMP_ROOT"' EXIT
mkdir -p "$TMP_ROOT"
# 用仓库自带 lvgl 头，只把日志出口 lv_log_add 在测试里留成空实现。
gcc -std=c11 -Wall -Wextra -Werror \
    -I. -Ilvgl/include -Iui -Iui/core -Iui/ipc/protocol -Iui/ipc/responses \
    "tools/tests/media_delete_result/delete_result_test.c" \
    ui/ipc/responses/response_media_handler.c \
    ui/ipc/media_response_port.c \
    -o "$TMP_ROOT/delete_result_test" || exit 1

"$TMP_ROOT/delete_result_test" || exit 1

#!/usr/bin/env bash
# 播放列表删除后的分页算术回归测试。纯算术，不连 LVGL、不连消息队列。
set -u
cd "$(dirname "$0")/../../.."

TMP_ROOT="${TMPDIR:-/tmp}/playlist_delete_index_$$"
trap 'rm -rf "$TMP_ROOT"' EXIT
mkdir -p "$TMP_ROOT"

gcc -std=c11 -Wall -Wextra -Werror \
    -I. -Iui -Iui/core -Iui/product/rg26c/business/app \
    "tools/tests/playlist_delete_index/delete_index_test.c" \
    ui/product/rg26c/business/app/playlist_paging.c \
    -o "$TMP_ROOT/delete_index_test" || exit 1

"$TMP_ROOT/delete_index_test" || exit 1

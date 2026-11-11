#!/usr/bin/env bash
# 自测 tools/decode_probe.py：用模拟器探针打出的真实载荷 + 三种边界长度各跑一次。
set -u
cd /mnt/d/gt/BS7535/07_工程代码/UiCode || exit 1

echo "########## 1) GNSS_DATA：共享层顺序（模拟器实际发出的字节） ##########"
python3 tools/decode_probe.py GNSS_DATA \
  "01 0C 03 00 00 00 00 0C 24 FE 40 00 00 00 80 E2 F7 23 41 85 CB E8 42 82 A2 1F 42 00 00 36 42"

echo
echo "########## 2) SELF_TEST：8 字节（RG26C 形态） ##########"
python3 tools/decode_probe.py SELF_TEST "01 02 02 00 00 00 00 00"

echo
echo "########## 3) SELF_TEST：9 字节（共享层形态） ##########"
python3 tools/decode_probe.py SELF_TEST "01 02 02 00 00 00 00 00 00"

echo
echo "########## 4) PERIPHERAL_REAL_TIME：3 字节（RG26C 形态） ##########"
python3 tools/decode_probe.py PERIPHERAL_REAL_TIME "37 01 03"

echo
echo "########## 5) PERIPHERAL_REAL_TIME：7 字节（共享层形态） ##########"
python3 tools/decode_probe.py PERIPHERAL_REAL_TIME "37 01 03 00 00 C8 41"

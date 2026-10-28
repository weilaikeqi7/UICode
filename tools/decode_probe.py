"""把真机抓到的 [RG26C-PROBE] 载荷解码成两种解释，并给合理性判断。

用法：
    python3 tools/decode_probe.py GNSS_DATA "01 0C 03 00 00 00 00 0C 24 FE 40 ..."
    python3 tools/decode_probe.py PERIPHERAL_REAL_TIME "00 01 03"
    python3 tools/decode_probe.py SELF_TEST "01 02 02 00 00 00 00 00"

三条报文存在两种互相矛盾的协议解释，本工具把同一条原始字节按两边分别解码，
再用「数值是否落在合理范围」来提示哪一边更可能正确。
"""

import struct
import sys


def f32(b, o):
    return struct.unpack_from("<f", b, o)[0]


def f64(b, o):
    return struct.unpack_from("<d", b, o)[0]


def plausible_lon(v):
    return -180.0 <= v <= 180.0


def plausible_lat(v):
    return -90.0 <= v <= 90.0


def show(label, fields, checks):
    print(f"  {label}")
    ok = 0
    for name, val in fields:
        print(f"      {name:16} = {val}")
    for name, good in checks:
        print(f"      {name:16}   {'合理' if good else '不合理'}")
        ok += 1 if good else 0
    print(f"      -> {ok}/{len(checks)} 项合理")
    return ok


def decode_gnss(b):
    print(f"GNSS_DATA  载荷 {len(b)} 字节，两种解释：\n")
    shared_ok = 0
    if len(b) >= 31:
        print("  [共享层顺序] valid, satNum, gaussZone, gaussX, gaussY, lon, lat, alt")
        f = [("valid", b[0]), ("satNum", b[1]), ("gaussZone", b[2]),
             ("gaussX", f64(b, 3)), ("gaussY", f64(b, 11)),
             ("lon", f32(b, 19)), ("lat", f32(b, 23)), ("alt", f32(b, 27))]
        for n, v in f:
            print(f"      {n:12} = {v}")
        shared_ok = sum([plausible_lon(f[5][1]), plausible_lat(f[6][1]),
                         -500 < f[7][1] < 9000, f[2][1] < 60])
        print(f"      -> {shared_ok}/4 项合理\n")

        print("  [RG26C 副本顺序] valid, satNum, lon, lat, alt, gaussZone, gaussX, gaussY")
        g = [("valid", b[0]), ("satNum", b[1]),
             ("lon", f32(b, 2)), ("lat", f32(b, 6)), ("alt", f32(b, 10)),
             ("gaussZone", b[14]), ("gaussX", f64(b, 15)), ("gaussY", f64(b, 23))]
        for n, v in g:
            print(f"      {n:12} = {v}")
        rg_ok = sum([plausible_lon(g[2][1]), plausible_lat(g[3][1]),
                     -500 < g[4][1] < 9000, g[5][1] < 60])
        print(f"      -> {rg_ok}/4 项合理\n")

        if shared_ok > rg_ok:
            print("  结论倾向：共享层顺序正确")
        elif rg_ok > shared_ok:
            print("  结论倾向：RG26C 副本顺序正确（需修正共享层）")
        else:
            print("  结论：两边都说得通或都不通，需要结合设备上下文判断")
    else:
        print(f"  载荷只有 {len(b)} 字节，不足 31，需要更多数据")


def decode_realtime(b):
    print(f"PERIPHERAL_REAL_TIME  载荷 {len(b)} 字节\n")
    print("  [RG26C 副本] {sdCardLeftVol:U8, isAc:U8, vccLevel:U8} = 3 字节")
    if len(b) == 3:
        print(f"      sdCardLeftVol={b[0]}  isAc={b[1]}  vccLevel={b[2]}")
        print("      -> 长度吻合，RG26C 副本正确")
    print("\n  [共享层] {sdPercent:U8, externalPower:U8, batteryPercent:U8, sdAvailableGB:F32} = 7 字节")
    if len(b) >= 7:
        print(f"      sdPercent={b[0]}  externalPower={b[1]}  batteryPercent={b[2]}"
              f"  sdAvailableGB={f32(b, 3):.2f}")
        print("      -> 长度吻合，共享层正确")
    if len(b) not in (3, 7):
        print(f"\n      !!! 实际 {len(b)} 字节，两边都不吻合，需要看协议文档")


def decode_selftest(b):
    print(f"SELF_TEST  载荷 {len(b)} 字节\n")
    print("  [RG26C 副本] {isShow:U8, testStatus[7]} = 8 字节")
    if len(b) >= 8:
        print(f"      isShow={b[0]}  status={list(b[1:8])}")
    print("\n  [共享层] {selfCheckState:U8, selfItem[7], reserved:U8} = 9 字节")
    if len(b) >= 9:
        print(f"      selfCheckState={b[0]}  items={list(b[1:8])}  reserved={b[8]}")
    if len(b) == 8:
        print("\n      -> 8 字节：RG26C 副本正确，共享层多了 reserved")
    elif len(b) == 9:
        print("\n      -> 9 字节：共享层正确，RG26C 副本少了 reserved")
        print(f"         且第 9 字节为 {b[8]}（若恒为 0，说明就是保留位）")
    else:
        print(f"\n      !!! 实际 {len(b)} 字节，两边都不吻合")


def main():
    if len(sys.argv) < 3:
        print(__doc__)
        return 1
    name = sys.argv[1].upper()
    hexs = " ".join(sys.argv[2:]).replace(",", " ").split()
    try:
        data = bytes(int(x, 16) for x in hexs)
    except ValueError:
        print("十六进制解析失败")
        return 1

    print(f"=== {name} ===")
    if "GNSS" in name:
        decode_gnss(data)
    elif "REAL_TIME" in name or "VCC" in name:
        decode_realtime(data)
    elif "SELF" in name:
        decode_selftest(data)
    else:
        print(f"未知类型 {name}")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

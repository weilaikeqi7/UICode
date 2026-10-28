"""打印外设区间相关枚举的数值，用于和协议文档的通知类型编号核对。"""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).parent))
from check_dispatch_coverage import eval_enums

NAMES = [
    "MSG_4_NOTIFY_PERIPHERAL_GENERAL_OFFSET",
    "MSG_4_NOTIFY_DEVICE_ABILITY",
    "MSG_4_NOTIFY_DEVICE_STATUS",
    "MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO",
    "MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO",
    "MSG_4_NOTIFY_PERIPHERAL_BAT_VOL_INFO",
    "MSG_4_NOTIFY_PERIPHERAL_GENERAL_BUTT",
    "MSG_4_NOTIFY_PERIPHERAL_GNSS_OFFSET",
    "MSG_4_NOTIFY_GNSS_DATA",
]

vals = eval_enums()
base = vals.get("MSG_4_NOTIFY_PERIPHERAL_GENERAL_OFFSET", 0)
for n in NAMES:
    v = vals.get(n)
    if v is None:
        print(f"  {n:52} 未找到")
        continue
    idx = v - base
    print(f"  {n:52} = 0x{v:08X}   区间内下标 {idx}")

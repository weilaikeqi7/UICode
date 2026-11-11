"""ui_MenuContent.c 里两处同名 request_type 变量的迁移。

两处用的是同一个私有类型 RequestType_st，但对应不同报文，必须按行号范围区分：
  区域 A（约 743..755）  SendMsg4UiRequestTypeReq      -> UiRequestInfraredBadPixelOperate / .opType
  区域 B（约 1216..1345）SendMsg4UiRequestLanguageReq  -> UiRequestSaveLanguageConfig   / .langType
"""

import re
import sys
from pathlib import Path

MENU = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/product/rg26c/business/app/ui_MenuContent.c")
Q = "global_parameters.send_msg_queue_id"

# (起始行, 结束行, 新类型, 新字段, 旧调用, 新调用)
REGIONS = [
    (735, 760, "UiRequestInfraredBadPixelOperate", ".opType",
     "SendMsg4UiRequestTypeReq", "UiIpcSendInfraredBadPixelOperateRequest"),
    (1210, 1350, "UiRequestSaveLanguageConfig", ".langType",
     "SendMsg4UiRequestLanguageReq", "UiIpcSendSaveLanguageConfigRequest"),
]


def main():
    lines = MENU.read_text(encoding="utf-8", errors="replace").split("\n")
    total = 0

    for lo, hi, new_t, new_f, old_call, new_call in REGIONS:
        n_t = n_f = n_c = 0
        for i in range(lo - 1, min(hi, len(lines))):
            s = lines[i]
            if "RequestType_st request_type;" in s:
                lines[i] = s.replace("RequestType_st request_type;", f"{new_t} request_type;")
                n_t += 1
            if "request_type.type" in s:
                s2 = re.sub(r"request_type\.type\b", f"request_type{new_f}", s)
                if s2 != s:
                    lines[i] = s2
                    n_f += 1
            if old_call in lines[i]:
                s3 = re.sub(re.escape(old_call) + r"\(sendMsgQueId,\s*&request_type\)",
                            f"{new_call}({Q}, &request_type)", lines[i])
                if s3 != lines[i]:
                    lines[i] = s3
                    n_c += 1
        total += n_t + n_f + n_c
        print(f"  区域 {lo}-{hi}: {new_t}  类型 {n_t}, 字段 {n_f}, 调用 {n_c}")

    MENU.write_text("\n".join(lines), encoding="utf-8")
    print(f"\n共 {total} 处")

    # 残留检查
    left = [i + 1 for i, l in enumerate(lines) if "RequestType_st" in l]
    print(f"残留 RequestType_st 行: {left if left else '无'}")
    return 0


if __name__ == "__main__":
    sys.exit(main())

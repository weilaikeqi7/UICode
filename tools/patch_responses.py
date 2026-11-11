"""把 4 个「只校验 result」的命令响应 handler 改成「先发产品事件、再校验」。

原来是：
    UI_IPC_RETURN_RESPONSE(msgData, UiResponseXxx);
它只做 result != 0 的判断然后返回，产品拿不到结果。

改后：
    if(msgData == NULL) return ui_ipc_response_result(NULL, 0U, __func__);
    const UiResponseXxx * response = (const UiResponseXxx *)msgData;
    ui_ipc_product_port_emit(EVENT, response);
    return ui_ipc_response_result(response, response->result, __func__);
"""

import re
import sys
from pathlib import Path

RESPONSES = Path("/mnt/d/gt/BS7535/07_工程代码/UiCode/ui/ipc/responses")

TARGETS = [
    ("UiIpcHandleResponseRestoreFactory", "UiResponseRestoreFactory", "UI_IPC_PRODUCT_EVENT_RESET_RESULT"),
    ("UiIpcHandleResponseFormatDisk", "UiResponseFormatDisk", "UI_IPC_PRODUCT_EVENT_FORMAT_RESULT"),
    ("UiIpcHandleResponseAdjustWifiSwitch", "UiResponseAdjustWifiSwitch", "UI_IPC_PRODUCT_EVENT_WIFI_SWITCH_RESULT"),
    ("UiIpcHandleResponseRangeFinderOperate", "UiResponseRangeFinderOperate",
     "UI_IPC_PRODUCT_EVENT_RANGE_FINDER_OPERATE"),
]


def main():
    total = 0
    for path in sorted(RESPONSES.glob("*.c")):
        text = path.read_text(encoding="utf-8", errors="replace")
        orig = text
        for func, rtype, event in TARGETS:
            old = (f"ROE_S32 {func}(ROE_U8 * msgData)\n"
                   f"{{\n"
                   f"    UI_IPC_RETURN_RESPONSE(msgData, {rtype});\n"
                   f"}}")
            if old not in text:
                continue
            new = (f"ROE_S32 {func}(ROE_U8 * msgData)\n"
                   f"{{\n"
                   f"    if(msgData == NULL) return ui_ipc_response_result(NULL, 0U, __func__);\n"
                   f"    const {rtype} * response = (const {rtype} *)msgData;\n"
                   f"    ui_ipc_product_port_emit({event}, response);\n"
                   f"    return ui_ipc_response_result(response, response->result, __func__);\n"
                   f"}}")
            text = text.replace(old, new, 1)
            total += 1
            print(f"  {path.name}: {func} 已补 emit -> {event}")
        if text != orig:
            if "ui/ipc/product_port.h" not in text:
                # 确保有 product_port.h
                m = re.search(r'#include "response_helpers.h"', text)
                if m:
                    text = text[:m.end()] + '\n#include "ui/ipc/product_port.h"' + text[m.end():]
                    print(f"  {path.name}: 补充 include product_port.h")
            path.write_text(text, encoding="utf-8")
    print(f"\n共修改 {total} 个 handler")
    return 0


if __name__ == "__main__":
    sys.exit(main())

/*
 * RG26C 模拟器入口（Windows + SDL2）。
 *
 * 与真机入口的差别只有显示/输入后端：
 *   - 显示：lv_sdl_window_create
 *   - 输入：屏幕底部三个按钮模拟硬件按键（0=ENTER 1=UP 2=DOWN，与老工程键序一致）
 *   - IPC：共享层的 Windows stub 会把所有发送变成空操作，收包线程不启动，
 *          因此 ui_init() 里注册的产品分发不会被触发，界面上手动翻菜单即可。
 */

#include "lvgl/lvgl.h"
#include "lvgl/drivers/sdl/lv_sdl_mouse.h"
#include "lvgl/drivers/sdl/lv_sdl_window.h"

#include "ui.h"
#include "ui/core/types.h"
#include "ui/platform/image_path.h"
#include "ui/platform/lv_port_indev.h"
#include "business/app/msgNotify.h"
#include "business/app/ui_MenuContent.h"
#include "business/app/ui_playlist.h"
#include "view/screens/ui_Initial_interface.h"
/* 共享 IPC 链路自检：把合成报文塞进共享事件队列，走
 * 校验 -> 共享 handler -> 产品端口 -> 界面 的真实路径。
 * 真机上这条链路由 ui/runtime 的收包线程驱动，模拟器没有，故在此复刻。 */
#include "ui/ipc/transport/event_queue.h"
#include "ui/ipc/protocol/message.h"
#include "ui/ipc/protocol/notification_types.h"
#include "ui/ipc/protocol/response_types.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 主菜单图标数量不是宏，定义在 view/screens/ui_Initial_interface.c:18，
 * 运行期会按外设能力被 msgNotify.c 改成 10/11/12。 */
extern int IMAGE_COUNT;

GlobalParameters global_parameters = {
    .send_msg_queue_id = -1,
    .recv_msg_queue_id = -1,
    .ipc_ready = 1,
    .g_quit = 0,
};

AppArgs app_args = {
    .language_index = 0,
    .self_pass_index = 0,
    .send_key = 2027,
    .recv_key = 2026,
    .set_w_res = 1024, /* 默认画布 1024x768，与底层 fb 一致：不画边条 */
    .set_h_res = 768,
    .fonts_path = UI_SIMULATOR_FONT_PATH,
    .images_path = UI_SIMULATOR_IMAGE_PATH,
    /* 播放列表默认缩略图（4x3 网格），与 ZK1756/BS7535 一致。 */
    .playback_view = PLAYBACK_VIEW_THUMBNAIL,
};

/* 模拟「底层实际分辨率」。
 *
 * 真机上 fb 由 /dev/fb0 决定，可能比传入的画布宽（例如传入 960x720、底层 1280x720），
 * 多出来的 320px 用来画左右两条硬件按键竖边；底部 48px 的按键横条叠在画布上。
 * 是否启用这套边条只看传入的画布是不是 960x720（见 ui_app.c 的 args.res_is_same），
 * 其它分辨率一律按默认全屏处理。模拟器默认底层等于画布，
 * 用 -W 960 -H 720 --fb 1280x720 可以复现第二种接法，用来核对边条版面。 */
static uint32_t sim_fb_w = 0;
static uint32_t sim_fb_h = 0;

/* --mock：进播放页前塞一页假媒体列表（缩略图取 mock_thumbs/）。 */
static int sim_mock_media = 0;

/* --ipc-selftest：初始化共享事件队列并注入合成报文，验证
 * 校验 -> 共享分发 -> 产品端口 这条链路是否通。 */
static int sim_ipc_selftest = 0;
/* --ipc-menu：在自检注入的基础上再发一条「打开菜单」通知。 */
static int sim_ipc_menu = 0;
/* --no-gnss / --no-compass：模拟主控没上报对应外设的机型。
 * 无 GNSS 时 ui_MP1I[] 的下标会整体前移（msgNotify.c 的两套映射），
 * 用来复现「子菜单返回后焦点落到相邻图标」的问题，见 docs/rg26c-migration-notes.md §9.26。 */
static int sim_no_gnss = 0;
static int sim_no_compass = 0;

typedef struct {
    const char * label;
    uint8_t key_index;
} SimulatorKey;

/* --keys 的解析在参数解析里用到，实现在 simulator_keys[] 之后。 */
static void simulator_parse_keys(const char * value);

/*
 * 模拟器参数。只实现真机里会影响界面表现的那几个：
 *   -l/--lang 0..3   语言（0=zh 1=en 2=ru 3=ar）
 *   -p/--selfpass 0|1 直接进自检页
 *   -W/--width / -H/--height   窗口尺寸
 */
static int simulator_parse_int(const char * text, int * out_val)
{
    if(text == NULL || out_val == NULL) return -1;
    char * endptr = NULL;
    long val = strtol(text, &endptr, 10);
    if(endptr == text || *endptr != '\0' || val < 0 || val > 4096) return -1;
    *out_val = (int)val;
    return 0;
}

static void simulator_parse_args(int argc, char ** argv)
{
    for(int i = 1; i < argc; i++) {
        const char * arg = argv[i];
        const char * value = (i + 1 < argc) ? argv[i + 1] : NULL;
        int parsed = 0;

        if(strcmp(arg, "-l") == 0 || strcmp(arg, "--lang") == 0) {
            if(simulator_parse_int(value, &parsed) == 0) {
                app_args.language_index = parsed;
                i++;
            } else {
                LV_LOG_ERROR("[SIM][ARGS] --lang expects 0..3");
            }
        } else if(strcmp(arg, "-p") == 0 || strcmp(arg, "--selfpass") == 0) {
            if(simulator_parse_int(value, &parsed) == 0) {
                app_args.self_pass_index = parsed;
                i++;
            } else {
                LV_LOG_ERROR("[SIM][ARGS] --selfpass expects 0 or 1");
            }
        } else if(strcmp(arg, "-W") == 0 || strcmp(arg, "--width") == 0) {
            if(simulator_parse_int(value, &parsed) == 0 && parsed > 0) {
                app_args.set_w_res = parsed;
                i++;
            }
        } else if(strcmp(arg, "-H") == 0 || strcmp(arg, "--height") == 0) {
            if(simulator_parse_int(value, &parsed) == 0 && parsed > 0) {
                app_args.set_h_res = parsed;
                i++;
            }
        } else if(strcmp(arg, "-i") == 0 || strcmp(arg, "--imagepath") == 0) {
            app_args.images_path = value;
            i++;
            LV_LOG_USER("[SIM][ARGS] image path:%s", app_args.images_path);
        } else if(strcmp(arg, "-v") == 0 || strcmp(arg, "--playview") == 0) {
            if(simulator_parse_int(value, &parsed) == 0 && (parsed == 0 || parsed == 1)) {
                app_args.playback_view = (parsed == 1) ? PLAYBACK_VIEW_THUMBNAIL : PLAYBACK_VIEW_TABLE;
                i++;
            } else {
                LV_LOG_ERROR("[SIM][ARGS] --playview expects 0 (table) or 1 (thumbnail)");
            }
        } else if(strcmp(arg, "--ipc-selftest") == 0) {
            sim_ipc_selftest = 1;
        } else if(strcmp(arg, "--ipc-menu") == 0) {
            /* 注入菜单打开通知，验证菜单页及菜单内的请求构造路径。 */
            sim_ipc_selftest = 1;
            sim_ipc_menu = 1;
        } else if(strcmp(arg, "--no-gnss") == 0) {
            sim_no_gnss = 1;
        } else if(strcmp(arg, "--no-compass") == 0) {
            sim_no_compass = 1;
        } else if(strcmp(arg, "--mock") == 0) {
            sim_mock_media = 1;
        } else if(strcmp(arg, "--keys") == 0) {
            simulator_parse_keys(value);
            i++;
        } else if(strcmp(arg, "-fb") == 0 || strcmp(arg, "--fb") == 0) {
            int fw = 0;
            int fh = 0;
            if(value != NULL && sscanf(value, "%dx%d", &fw, &fh) == 2 && fw > 0 && fh > 0) {
                sim_fb_w = (uint32_t)fw;
                sim_fb_h = (uint32_t)fh;
                i++;
            } else {
                LV_LOG_ERROR("[SIM][ARGS] --fb expects WxH, e.g. 1280x720");
            }
        } else {
            LV_LOG_WARN("[SIM][ARGS] ignore unknown option:%s", arg);
        }
    }
    LV_LOG_USER("[SIM][ARGS] lang:%d selfpass:%d canvas:%dx%d fb:%s view:%s",
                (int)app_args.language_index,
                (int)app_args.self_pass_index,
                (int)app_args.set_w_res,
                (int)app_args.set_h_res,
                (sim_fb_w != 0U) ? "custom(--fb)" : "same-as-canvas",
                (app_args.playback_view == PLAYBACK_VIEW_THUMBNAIL) ? "thumbnail" : "table");
}

static const SimulatorKey simulator_keys[] = {
    {"UP", 1U},
    {"ENTER", 0U},
    {"DOWN", 2U},
};

/*
 * --keys：脚本化按键序列，用来复现焦点问题（自动化截图里点不了浮层按钮）。
 * 下标与 simulator_keys 一致：0=ENTER、1=UP、2=DOWN；逗号分隔，例如 `--keys 2,0`
 * 表示「下移到年 → 回车」。
 */
#define SIM_KEYS_MAX 16
static uint8_t sim_keys_seq[SIM_KEYS_MAX];
static uint32_t sim_keys_seq_len = 0;
static uint32_t sim_keys_pos = 0;
static uint32_t sim_keys_wait = 0;

static void simulator_parse_keys(const char * value)
{
    sim_keys_seq_len = 0;
    if(value == NULL) return;

    const char * p = value;
    while(*p != '\0' && sim_keys_seq_len < SIM_KEYS_MAX) {
        while(*p == ' ' || *p == ',') p++;
        if(*p < '0' || *p > '9') break;
        sim_keys_seq[sim_keys_seq_len++] = (uint8_t)(*p - '0');
        while(*p >= '0' && *p <= '9') p++;
    }

    LV_LOG_USER("[SIM][KEYS] sequence length:%u", (unsigned)sim_keys_seq_len);
}

static void simulator_tick_keys(void)
{
    static uint32_t dumped = 0;
    static uint32_t after_last = 0;

    if(sim_keys_seq_len == 0U || dumped != 0U) return;

    /* 前 40 帧（约 0.8s）留给页面加载，之后每 30 帧注入一个键。 */
    if(sim_keys_wait < 40U) {
        sim_keys_wait++;
        return;
    }

    if(sim_keys_pos < sim_keys_seq_len) {
        if((sim_keys_wait++ - 40U) % 30U != 0U) return;

        uint8_t key_index = sim_keys_seq[sim_keys_pos++];
        lv_port_indev_simulate_key(key_index);
        LV_LOG_USER("[SIM][KEYS] inject #%u key:%u", (unsigned)sim_keys_pos, (unsigned)key_index);
        after_last = 0;
        return;
    }

    /* 全部注入完再等 25 帧，让按键被 indev 读完，然后打印一次终态。 */
    if(++after_last < 25U) return;
    dumped = 1U;
    LV_LOG_USER("[SIM][KEYS] final index:%u state:%u items:%u",
                (unsigned)playlist_state.current_index,
                (unsigned)playlist_state.current_item_state,
                (unsigned)playlist_state.current_items);

    /* 菜单焦点不变量：任何时刻最多只有一个图标停在「选中」图（*-2.png）。
     * 子菜单返回后若焦点落到相邻图标，就会出现两个，靠这条日志能直接抓到。
     * 见 docs/rg26c-migration-notes.md §9.26。 */
    {
        int hot = 0;
        int hot_index = -1;
        for(int i = 0; i < IMAGE_COUNT; i++) {
            lv_obj_t * icon = ui_MP1I[i];
            if(icon == NULL) continue;
            const char * src = lv_image_get_src(icon);
            if(src != NULL && strstr(src, "-2.png") != NULL) {
                hot++;
                hot_index = i;
            }
        }
        LV_LOG_USER("[SIM][FOCUS] menu_state:%u focused:%d hot_icons:%d last_hot:%d",
                    (unsigned)menu_state.current_menu_state,
                    (int)(lv_group_get_focused(keypad_group) ==
                          (hot_index >= 0 ? ui_MP1I[hot_index] : NULL)),
                    hot, hot_index);
    }
}

static void simulator_key_clicked(lv_event_t * event)
{
    const SimulatorKey * key = lv_event_get_user_data(event);
    if(key == NULL) return;

    /* 真机上菜单的开关由主控下发 MSG_4_NOTIFY_MAIN_MENU_OPERATE 驱动
     * （见 business/app/msgNotify.c:set_menu_display）。模拟器没有 IPC，
     * 这里用 ENTER 本地复现同一个动作，否则按键只能在当前页面里移动焦点。
     *
     * 只在该「主界面」是当前屏幕时才这么做：ui_display_menu() 会
     * lv_group_remove_all_objs(keypad_group) 再换成菜单图标，如果此时正停在
     * 播放列表这类有自己的 ENTER 语义的页面上，焦点会被整组摘掉、ENTER 也
     * 送不到页面（表现为「按 ENTER 焦点没了、上下箭头也不出来」）。 */
    if(key->key_index == 0U && ui_Menu != NULL && lv_obj_is_hidden(ui_Menu) &&
        lv_obj_get_screen(ui_Menu) == lv_screen_active()) {
        ui_display_menu();
    }

    lv_port_indev_simulate_key(key->key_index);
}

static void create_simulator_key_buttons(void)
{
    /* 带边条模式下，真机底部那条 48px 是硬件按键区，模拟器的 ENTER/UP/DOWN
     * 按钮放在左侧边条里，免得盖住 ui_Bottom_Button。 */
    /* 模拟器的按键浮层一律贴左下角：
     *   - 带边条模式下左侧边条是空的，正好放得下；
     *   - 不带边条时也不能放中间，否则会压住播放页右下角的分页栏
     *     （返回 / 上一页 / 页码 / 下一页）。 */
    lv_obj_t * panel = lv_obj_create(lv_layer_top());
    lv_obj_set_size(panel, LV_SIZE_CONTENT, 58);
    lv_obj_align(panel, LV_ALIGN_BOTTOM_LEFT, 4, -8);
    lv_obj_set_flex_flow(panel, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(panel, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_all(panel, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_column(panel, 6, LV_PART_MAIN);
    lv_obj_set_style_radius(panel, 6, LV_PART_MAIN);
    lv_obj_set_style_bg_color(panel, lv_color_hex(0x24272B), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(panel, LV_OPA_90, LV_PART_MAIN);
    lv_obj_set_scrollable(panel, false);

    for(uint32_t i = 0; i < sizeof(simulator_keys) / sizeof(simulator_keys[0]); ++i) {
        lv_obj_t * button = lv_button_create(panel);
        lv_obj_set_size(button, i == 1U ? 92 : 72, 42);
        lv_obj_set_style_radius(button, 4, LV_PART_MAIN);
        lv_obj_add_event_cb(button, simulator_key_clicked, LV_EVENT_PRESSED, (void *)&simulator_keys[i]);

        lv_obj_t * label = lv_label_create(button);
        lv_label_set_text(label, simulator_keys[i].label);
        lv_obj_center(label);
    }
}

/*
 * 模拟器外设注入。
 *
 * 真机上菜单图标不是在 SquareLine 生成代码里创建的，而是在
 * business/app/msgNotify.c:set_perpheral_data() 里按主控上报的外设清单
 * 动态创建（ui_MP1I[]）。模拟器没有 IPC，若不注入，菜单打开后是空的。
 * 这里塞一份「外设齐全」的报文，等价于真机收到 MSG_4_NOTIFY_PERIPHERALS。
 */
static void rg26c_simulator_seed_peripherals(void)
{
    UiNotificationDeviceAbility periph = {0};

    periph.header.version = UI_IPC_MESSAGE_VERSION;
    periph.cameraVideoInputCount = 1U;
    periph.lowLightVideoInputCount = 1U;
    periph.infraredVideoInputCount = 1U;
    periph.mcfVideoInputCount = 1U; /* 融合 */
    periph.mainDisplayCount = 1U;
    periph.audioInputCount = 1U;
    periph.audioOutputCount = 1U;
    periph.usbCount = 1U;
    periph.wifiCount = 1U;
    periph.compassCount = 1U;
    periph.gnssCount = 1U;
    periph.rangeFinderCount = 1U;
    periph.panTiltCount = 1U;

    /* --no-gnss：模拟「主控没报 GNSS」的机型，用来复现 ui_MP1I[] 下标整体前移
     * 时的菜单焦点问题（见 docs/rg26c-migration-notes.md §9.26）。 */
    if(sim_no_gnss) periph.gnssCount = 0U;
    /* --no-compass：连罗盘也没有，此时电子罗盘图标根本不创建。 */
    if(sim_no_compass) {
        periph.compassCount = 0U;
        periph.gnssCount = 0U;
    }

    set_perpheral_data(&periph);
}

/*
 * 播放列表假数据（仅模拟器）。
 *
 * 真机上文件列表由主控经 IPC 下发，模拟器没有对端，播放页永远是空的。
 * 这里直接构造一份「满页」响应喂给 play_list_display()，缩略图取 mock_thumbs/
 * 下预置的 JPEG（160x120，与 RG26C 的缩略图源规格一致），
 * 这样走的是与真机完全相同的 TJPGD 整图解码 + COVER 缩放路径。
 */
#ifdef UI_SIMULATOR_MOCK_DIR
static void rg26c_simulator_seed_media(void)
{
    /*
     * 用共享层结构体拼一页媒体列表。条目是变长的（UiMediaFileInfo 末尾是
     * name[] 柔性数组），所以所有条目放在同一块缓冲里首尾相接。
     */
    static uint8_t item_storage[UI_MAX_MEDIA_FILE_NUM_THUMB_PAGE * (sizeof(UiMediaFileInfo) + 32)];
    const UiMediaFileInfo * items[UI_MAX_MEDIA_FILE_NUM_THUMB_PAGE];
    UiResponseGetMediaFileList result;
    char name[32];

    memset(&result, 0, sizeof(result));
    memset(item_storage, 0, sizeof(item_storage));

    /* 缩略图目录：mock 目录下 mock_NN.jpg 与 mock_NN.mp4 主文件名相同。 */
    set_thumb_path_data((ROE_CHAR *)UI_SIMULATOR_MOCK_DIR);

    const uint32_t rows = media_page_rows();
    uint8_t * cursor = item_storage;

    for(uint32_t i = 0; i < rows; i++) {
        UiMediaFileInfo * item = (UiMediaFileInfo *)cursor;

        snprintf(name, sizeof(name), "mock_%02u.mp4", (unsigned)(i + 1U));

        item->type = 1U; /* 视频 */
        item->size = (ROE_S64)(1 + i) * 1024 * 1024;
        item->duration = (ROE_S32)(68U + i * 137U);
        item->createTime = 1761600000U + i * 3600U;
        item->nameLength = (ROE_U8)strlen(name);
        memcpy(item->name, name, item->nameLength);

        items[i] = item;
        cursor += sizeof(UiMediaFileInfo) + item->nameLength;
    }

    result.result = 0U;
    result.totalCount = rows;
    result.fileCount = (ROE_U8)rows;

    /* 直接建播放页：真机上是收到菜单通知后由 msgNotify 调用同一套函数。 */
    ui_Playback_list_screen_init();
    lv_screen_load(ui_Playback_list_root);

    /* 真机在进页/点「全部」时会用系统时钟初始化筛选日期，这里补上同一步，
     * 否则 --mock 下按 UP/DOWN 调年份会从 0 开始涨。 */
    playlist_sync_datetime_from_clock();

    playlist_state.req_type = 1;
    playlist_state.current_page_index = 1;
    play_list_display(&result, items);
}
#endif /* UI_SIMULATOR_MOCK_DIR */

/* ------------------------------------------------------------------ */
/* 共享 IPC 链路自检                                                    */
/* ------------------------------------------------------------------ */

/*
 * 把一条「共享层结构体」形式的报文推进事件队列。
 * 帧格式与真机一致：4 字节 dataLength + data（18 字节报文头 + 载荷）。
 * 入队后由 ui_ipc_process_pending_events() 走
 * 校验 -> 共享 handler -> 产品端口 -> 界面 的真实路径。
 */
static void sim_ipc_push(ROE_SL msg_type, const void * msg, ROE_SIZE msg_size)
{
    UiIpcEvent event;
    UiIpcMessageHeader * header;

    if(msg == NULL || msg_size == 0U || msg_size + sizeof(ROE_S32) > sizeof(UiIpcRawData)) {
        LV_LOG_ERROR("[SIM][IPC] bad message size:%u", (unsigned)msg_size);
        return;
    }

    memset(&event, 0, sizeof(event));
    event.msgType = msg_type;
    memcpy(event.raw_data.data, msg, msg_size);
    event.raw_data.dataLength = (ROE_S32)msg_size;
    event.received_bytes = sizeof(ROE_S32) + msg_size;

    /* 校验器要求 header.concreteMsgType == msgType - 基址，真机由发送端填。
     * 通知类基址是 MSG_4_NOTIFY_INIT，响应类基址是 MSG_4_REQ_RES_INIT。 */
    header = (UiIpcMessageHeader *)event.raw_data.data;
    header->version = UI_IPC_MESSAGE_VERSION;
    header->concreteMsgType = (ROE_U8)(msg_type - (msg_type >= MSG_4_REQ_RES_INIT ? MSG_4_REQ_RES_INIT
                                                                                   : MSG_4_NOTIFY_INIT));

    if(ui_ipc_event_queue_push(&event) != ROE_SUCCESS) {
        LV_LOG_WARN("[SIM][IPC] queue push failed type:%ld", (long)msg_type);
    }
}

/* 注入一条姿态数据：主界面三行角度标签应当立刻更新。 */
static void sim_ipc_seed_compass(void)
{
    UiNotificationCompassData msg;

    memset(&msg, 0, sizeof(msg));
    msg.header.version = UI_IPC_MESSAGE_VERSION;
    msg.yaw = 45.0f;
    msg.pitch = 3.25f;
    msg.roll = 12.5f;

    sim_ipc_push(MSG_4_NOTIFY_COMPASS_DATA, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed compass yaw=45.00 pitch=3.25 roll=12.50");
}

/* 拍照状态：右上角出现拍照图标。 */
static void sim_ipc_seed_capture(void)
{
    UiNotificationCaptureStatus msg;

    memset(&msg, 0, sizeof(msg));
    msg.header.version = UI_IPC_MESSAGE_VERSION;
    msg.action = 1U;

    sim_ipc_push(MSG_4_NOTIFY_CAPTURE_STATUS, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed capture action=1");
}

/* 录制状态：出现录制计时（65 秒 -> 00:01:05）。 */
static void sim_ipc_seed_record(void)
{
    UiNotificationRecordStatus msg;

    memset(&msg, 0, sizeof(msg));
    msg.header.version = UI_IPC_MESSAGE_VERSION;
    msg.countUpTime = 65;

    sim_ipc_push(MSG_4_NOTIFY_RECORD_STATUS, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed record countUpTime=65");
}

/* 变倍信息：状态栏的 X 值应当变成 7.5。 */
static void sim_ipc_seed_zoom(void)
{
    UiNotificationVideoZoomInfo msg;

    memset(&msg, 0, sizeof(msg));
    msg.header.version = UI_IPC_MESSAGE_VERSION;
    msg.zoomValue = 7.5f;
    msg.precision = 1U;

    sim_ipc_push(MSG_4_NOTIFY_VIDEO_ZOOM_INFO, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed zoom value=7.5 precision=1");
}

/* 按键事件：带边条模式下底部 ENTER 键图标应切换成按下态。 */
static void sim_ipc_seed_key(void)
{
    UiNotificationKeyEventInfo msg;

    memset(&msg, 0, sizeof(msg));
    msg.inMenu = 0U;
    msg.keyCode = 4U; /* 与 set_button_data 的映射一致：4 = ENTER */
    msg.keyEvent = 1U;

    sim_ipc_push(MSG_4_NOTIFY_KEY_EVENT_INFO, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed key code=4 (ENTER) event=1");
}

/* 测距数据：主界面测距牌显示 123.4m（hasLocation=0 时不显示坐标）。 */
static void sim_ipc_seed_range(void)
{
    UiNotificationRangeData msg;

    memset(&msg, 0, sizeof(msg));
    msg.targetCount = 1U;
    msg.hasLocation = 0U;
    msg.firstDistance = 123.4f;

    sim_ipc_push(MSG_4_NOTIFY_RANGE_DATA, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed range targets=1 distance=123.4");
}

/* 观察模式：主屏切到红外，状态栏的模式图标应换成 mode2。 */
static void sim_ipc_seed_observe_mode(void)
{
    UiNotificationObserveMode msg;

    memset(&msg, 0, sizeof(msg));
    msg.mainScreenMode = 1U;
    msg.pipMode = 0U;

    sim_ipc_push(MSG_4_NOTIFY_OBSERVE_MODE, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed observe mode=1");
}

/* 测距倒计时：出现倒计时牌 00:01:05。 */
static void sim_ipc_seed_range_countdown(void)
{
    UiNotificationRangeCountdown msg;

    memset(&msg, 0, sizeof(msg));
    msg.countDown = 65U;

    sim_ipc_push(MSG_4_NOTIFY_RANGE_COUNT_DOWN, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed range countdown=65");
}

/* 外设电量：type=1 表示外接电池，bty=55 -> 显示 bty-6 图标并解除隐藏。 */
static void sim_ipc_seed_battery(void)
{
    UiNotificationPeripheralBatteryInfo msg;

    memset(&msg, 0, sizeof(msg));
    msg.deviceType = 1U;
    msg.deviceId = 0U;
    msg.batteryPercent = 55U;

    sim_ipc_push(MSG_4_NOTIFY_PERIPHERAL_BAT_VOL_INFO, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed battery type=1 percent=55");
}

/* 主显示（OLED）状态：带边条模式下状态图标应换成 status2。 */
static void sim_ipc_seed_main_display(void)
{
    UiNotificationMainDisplayStatus msg;

    memset(&msg, 0, sizeof(msg));
    msg.state = 1U;

    sim_ipc_push(MSG_4_NOTIFY_MAIN_DISPLAY_STATUS, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed main display state=1");
}

/* 菜单打开：action=1 表示展开菜单。 */
static void sim_ipc_seed_menu_open(void)
{
    UiNotificationMainMenuOperate msg;

    memset(&msg, 0, sizeof(msg));
    msg.action = 1U;
    msg.option = 0U;

    sim_ipc_push(MSG_4_NOTIFY_MAIN_MENU_OPERATE, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed menu open");
}

/* 伪彩模式切换的响应：产品应按 result 更新菜单项文字（结果见日志）。 */
static void sim_ipc_seed_pseudocolor(void)
{
    UiResponseAdjustInfraredPseudoColor msg;

    memset(&msg, 0, sizeof(msg));
    msg.result = 0U;

    sim_ipc_push(MSG_4_REQ_RES_INFRARED_PSEUDOCOLOR_MODE_SWITCHING, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed pseudocolor result=0");
}

/* GNSS 数据：顺带验证 [RG26C-PROBE] 诊断日志能打出原始字节。 */
static void sim_ipc_seed_gnss(void)
{
    UiNotificationGnssData msg;

    memset(&msg, 0, sizeof(msg));
    msg.valid = 1U;
    msg.satelliteCount = 12U;
    msg.gaussZone = 3U;
    msg.gaussX = 123456.75;
    msg.gaussY = 654321.25;
    msg.longitude = 116.3975f;
    msg.latitude = 39.9087f;
    msg.altitude = 45.5f;

    sim_ipc_push(MSG_4_NOTIFY_GNSS_DATA, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed gnss satellites=12");
}

/* 外设实时信息：状态栏 SD 容量显示 42，外接电源时电池图标换成 bty-0。 */
static void sim_ipc_seed_peripheral_realtime(void)
{
    UiNotificationPeripheralRealTimeInfo msg;

    memset(&msg, 0, sizeof(msg));
    msg.sdPercent = 42U;
    msg.externalPower = 1U;
    msg.batteryPercent = 88U;
    msg.sdAvailableGB = 25.5f;

    sim_ipc_push(MSG_4_NOTIFY_PERIPHERAL_REAL_TIME_INFO, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed peripheral realtime sd=42 ac=1 bty=88");
}

/* 设备自检信息：自检未结束（state=0）时不弹面板，只验证解析不崩。 */
static void sim_ipc_seed_self_test(void)
{
    UiNotificationPeripheralSelfTestInfo msg;

    memset(&msg, 0, sizeof(msg));
    msg.selfCheckState = 0U;
    for(uint8_t i = 0; i < SELF_ITEM_NUM; i++) {
        msg.selfItem[i] = 1U; /* 全部正常 */
    }

    sim_ipc_push(MSG_4_NOTIFY_PERIPHERAL_SELF_TEST_INFO, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed self test state=0 all ok");
}

/* 设备初始配置：RG26C 有 4 种语言（中文/英文/俄文/阿拉伯文），
 * 这里用 language=3 复现真机上「共享层按 3 种语言判越界、整条通知被丢弃」的路径。 */
static void sim_ipc_seed_device_init(void)
{
    UiNotificationDeviceInitConfig msg;

    memset(&msg, 0, sizeof(msg));
    msg.satelliteSystem = 1U;
    msg.language = 3U; /* Arabic */
    msg.hotTrackSwitch = 0U;
    msg.targetRecognitionSwitch = 1U;

    sim_ipc_push(MSG_4_NOTIFY_DEVICE_INIT_CONFIG_INFO, &msg, sizeof(msg));
    LV_LOG_USER("[SIM][IPC] pushed device init config lang=3 satsys=1");
}

/*
 * 资源目录通知：album 是绝对路径，thumbnail / reticle / translate 是它下面的
 * 相对子路径（字符串不带 NUL，前面 1 字节是长度）。
 *
 * 真机上缩略图全靠这一条通知拼目录，拼错就是「一张缩略图都不显示」，
 * 所以自检里也注入一条，日志里能看到最终拼出来的目录。
 */
static void sim_ipc_seed_resource_path(void)
{
    static const char * const paths[] = {"/mnt/sdcard/DCIM", ".thumbs", "reticle", "translate"};
    uint8_t buffer[sizeof(UiIpcMessageHeader) + 4U * 64U];
    UiIpcMessageHeader * header = (UiIpcMessageHeader *)buffer;
    uint8_t * cursor = buffer + sizeof(*header);

    memset(buffer, 0, sizeof(buffer));
    header->version = UI_IPC_MESSAGE_VERSION;

    for(size_t i = 0; i < 4U; i++) {
        const size_t len = strlen(paths[i]);
        *cursor++ = (uint8_t)len;
        memcpy(cursor, paths[i], len);
        cursor += len;
    }

    sim_ipc_push(MSG_4_NOTIFY_RESOURCE_PATH_INFO, buffer, (ROE_SIZE)(cursor - buffer));
    LV_LOG_USER("[SIM][IPC] pushed resource paths album:%s thumbnail:%s", paths[0], paths[1]);
}

static void sim_ipc_selftest_seed(void)
{
    sim_ipc_seed_device_init();
    sim_ipc_seed_resource_path();
    sim_ipc_seed_compass();
    sim_ipc_seed_capture();
    sim_ipc_seed_record();
    sim_ipc_seed_zoom();
    sim_ipc_seed_key();
    sim_ipc_seed_range();
    sim_ipc_seed_observe_mode();
    sim_ipc_seed_range_countdown();
    sim_ipc_seed_battery();
    sim_ipc_seed_main_display();
    sim_ipc_seed_pseudocolor();
    sim_ipc_seed_gnss();
    sim_ipc_seed_peripheral_realtime();
    sim_ipc_seed_self_test();
    if(sim_ipc_menu) {
        sim_ipc_seed_menu_open();
    }
}

int main(int argc, char ** argv)
{
    simulator_parse_args(argc, argv);

    lv_init();
    ui_image_path_init(app_args.images_path);

    /* 窗口尺寸 = 底层实际分辨率。ui_init() 里会比较 canvas 与底层：
     * 相等则整屏铺满，不画边条；不等则画硬件按键边条（真机第二种接法）。 */
    uint32_t win_w = (sim_fb_w != 0U) ? sim_fb_w : (uint32_t)app_args.set_w_res;
    uint32_t win_h = (sim_fb_h != 0U) ? sim_fb_h : (uint32_t)app_args.set_h_res;
    lv_display_t * display = lv_sdl_window_create((int)win_w, (int)win_h);
    if(display == NULL) return 1;

    lv_sdl_window_set_title(display, "RG26C UI Simulator");
    lv_sdl_mouse_create();

    ui_init();
    rg26c_simulator_seed_peripherals();
    create_simulator_key_buttons();

    if(sim_ipc_selftest) {
        /* 真机由 ui/runtime 初始化队列并驱动处理，模拟器手动复刻。 */
        if(ui_ipc_event_queue_init() != ROE_SUCCESS) {
            LV_LOG_ERROR("[SIM][IPC] event queue init failed");
        }
        sim_ipc_selftest_seed();
    }

    /* 放在 IPC 自检之后：自检会下发设备的资源目录，--mock 还要覆盖回 mock
     * 目录，否则 `--mock --ipc-selftest` 一起用时会去找 /mnt/... 里的缩略图。 */
#ifdef UI_SIMULATOR_MOCK_DIR
    if(sim_mock_media) {
        rg26c_simulator_seed_media();
    }
#endif

    for(;;) {
        if(sim_ipc_selftest) {
            ui_ipc_process_pending_events();
        }

        simulator_tick_keys();

        uint32_t delay_ms = lv_timer_handler();
        if(delay_ms < 1U) delay_ms = 1U;
        if(delay_ms > 20U) delay_ms = 20U;
        lv_delay_ms(delay_ms);
    }
}

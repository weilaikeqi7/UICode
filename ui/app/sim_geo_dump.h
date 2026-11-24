/*
 * Layer 3b 模拟器专用：LVGL 控件树导出的 JSON 序列化。
 * 只依赖 LVGL 与 ui/base，不认识任何具体产品（arch_guard Layer 3b 约束），
 * 产品私有业务状态请走 ui_sim_hooks_t::state_json。
 *
 * 输出结构（紧凑 JSON，UTF-8）：
 *   {"roots":[{"name":"screen","w":1024,"h":768,"nodes":[<node>...]}, ...]}
 * node = {"p":"0/2/1","cls":"label","x":10,"y":10,"w":241,"h":40,
 *         "rx":10,"ry":10,"hidden":false,"text":"12:34","kids":[<node>...]}
 *   x/y/w/h  绝对坐标（坐标系 = 该 root 的左上角为原点）
 *   rx/ry    相对父节点
 *   text     仅 label 类节点携带
 */
#ifndef UI_APP_SIM_GEO_DUMP_H
#define UI_APP_SIM_GEO_DUMP_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 上限由调用方给（建议 512KB）。返回写入字节数；超限时写
 * {"error":"geo dump overflow","bytes":N} 并返回该串长度。 */
size_t ui_sim_geo_dump_json(char * buf, size_t cap);

/* 把同一份 JSON 写到文件（--geo-dump PATH）。返回写入字节数；<0 表示失败
 * （分配失败/打开失败/写入短）。内部用 512KB 临时缓冲，成功即 fsync 关闭。 */
int ui_sim_geo_dump_to_file(const char * path);

#ifdef __cplusplus
}
#endif

#endif /* UI_APP_SIM_GEO_DUMP_H */

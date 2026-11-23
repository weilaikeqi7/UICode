#!/usr/bin/env python3
"""从 request_list.h 生成 IPC 请求速查表：docs/ipc-api-cheatsheet.html

单一真源是 ui/ipc/client/request_list.h；本脚本只做"把清单变成可搜索的页面"，
不维护第二份清单。清单变了重跑本脚本即可。

用法： python3 tools/gen_ipc_cheatsheet.py
"""
import json
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
LIST = REPO / "ui/ipc/client" / "request_list.h"
OUT = REPO / "docs" / "ipc-api-cheatsheet.html"

SECTION_RE = re.compile(r"^/\* ---- (.+?) ---- \*/$")
ENTRY_RE = re.compile(r"^UI_REQ(_EMPTY|_VAR)?\((.*)\)$")
KIND_OF = {None: "FIXED", "_EMPTY": "EMPTY", "_VAR": "VAR"}


def parse():
    rows = []
    section = ""
    text = LIST.read_text(encoding="utf-8")
    for no, line in enumerate(text.splitlines(), 1):
        s = line.strip()
        m = SECTION_RE.match(s)
        if m:
            section = m.group(1)
            continue
        m = ENTRY_RE.match(s)
        if not m:
            continue
        kind = KIND_OF[m.group(1)]
        args = [a.strip() for a in m.group(2).split(",")]
        if kind == "FIXED":
            snake, pascal, msg, flags, payload = args[:5]
        else:
            snake, pascal, msg = args[:3]
            flags = "0"
            payload = "void" if kind == "EMPTY" else "const char *"
        rows.append({
            "sec": section,
            "kind": kind,
            "snake": snake,
            "pascal": pascal,
            "msg": msg,
            "flags": flags,
            "payload": payload,
            "line": no,
            "fn": "ui_ipc_send_" + snake,
        })
    return rows


def main() -> int:
    rows = parse()
    if not rows:
        print("no entries parsed from %s" % LIST, file=sys.stderr)
        return 1
    counts = {}
    for r in rows:
        counts[r["kind"]] = counts.get(r["kind"], 0) + 1
    counts["VALIDATE"] = sum(1 for r in rows if r["flags"] != "0")
    counts["ALL"] = len(rows)
    secs = []
    for r in rows:
        if r["sec"] not in secs:
            secs.append(r["sec"])

    data = json.dumps(rows, ensure_ascii=False, indent=0).replace("\n", "")
    stats = "".join(
        '<div class="stat"><span class="num">%d</span><span class="lbl">%s</span></div>'
        % (counts.get(k, 0), lbl)
        for k, lbl in (("ALL", "全部请求"), ("FIXED", "定长载荷"), ("EMPTY", "无载荷"),
                       ("VAR", "变长文件名"), ("VALIDATE", "需业务校验"))
    )
    sec_html = "、".join(
        "%s <b>%d</b>" % (s, sum(1 for r in rows if r["sec"] == s)) for s in secs
    )

    page = (TEMPLATE.replace("/*__DATA__*/", data)
                    .replace("<!--__STATS__-->", stats)
                    .replace("<!--__SECS__-->", sec_html))
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(page, encoding="utf-8")
    print("%s  %d rows  %d bytes" % (OUT.relative_to(REPO), len(rows), len(page.encode("utf-8"))))
    return 0


TEMPLATE = r"""<!DOCTYPE html>
<html lang="zh-CN" data-theme="dark">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>IPC 请求速查表 · 93 条</title>
<style>
:root[data-theme="dark"]{
  --bg:#0b0e14; --bg2:#11161f; --panel:#151b26; --line:#232c3a; --line2:#2e3a4c;
  --fg:#dbe3ef; --fg2:#93a1b8; --fg3:#63748e;
  --acc:#5ec8f7; --acc2:#7de3b0; --warn:#f0b866; --vio:#c3a6f5;
  --mono:ui-monospace,"Cascadia Mono","JetBrains Mono",Consolas,"Courier New",monospace;
  --sans:-apple-system,"Segoe UI","Microsoft YaHei",system-ui,sans-serif;
}
:root[data-theme="light"]{
  --bg:#f7f9fc; --bg2:#ffffff; --panel:#ffffff; --line:#e2e8f0; --line2:#cbd5e1;
  --fg:#1c2536; --fg2:#516076; --fg3:#8595ab;
  --acc:#0b7fc4; --acc2:#0f9d63; --warn:#a5701a; --bad:#c0392b; --vio:#7048c8;
  --mono:ui-monospace,"Cascadia Mono","JetBrains Mono",Consolas,"Courier New",monospace;
  --sans:-apple-system,"Segoe UI","Microsoft YaHei",system-ui,sans-serif;
}
*{box-sizing:border-box}
html,body{margin:0;padding:0}
body{background:var(--bg);color:var(--fg);font-family:var(--sans);font-size:14px;
  line-height:1.55;-webkit-font-smoothing:antialiased}
body::before{content:"";position:fixed;inset:0;pointer-events:none;z-index:0;
  background-image:linear-gradient(var(--line) 1px,transparent 1px),
                   linear-gradient(90deg,var(--line) 1px,transparent 1px);
  background-size:44px 44px;opacity:.16}
.wrap{max-width:1180px;margin:0 auto;padding:0 24px;position:relative;z-index:1}
header{background:linear-gradient(180deg,var(--bg2),transparent);border-bottom:1px solid var(--line);
  padding:34px 0 22px}
h1{margin:0;font-size:26px;letter-spacing:.4px;font-weight:650}
h1 small{font-family:var(--mono);font-size:13px;color:var(--acc);font-weight:400;margin-left:10px}
.sub{margin:8px 0 0;color:var(--fg2);font-size:13.5px}
.sub code{font-family:var(--mono);color:var(--acc);font-size:12.5px}
.stats{display:flex;gap:10px;flex-wrap:wrap;margin-top:18px}
.stat{background:var(--panel);border:1px solid var(--line);border-radius:9px;
  padding:9px 15px;display:flex;align-items:baseline;gap:8px;min-width:96px}
.stat .num{font-family:var(--mono);font-size:19px;color:var(--acc);font-weight:600}
.stat .lbl{font-size:12px;color:var(--fg3)}
main{padding:26px 0 70px}
.card{background:var(--panel);border:1px solid var(--line);border-radius:12px;
  padding:18px 20px;margin-bottom:18px}
.card h2{margin:0 0 12px;font-size:14px;letter-spacing:.5px;color:var(--fg2);font-weight:600}
.shapes{display:grid;grid-template-columns:repeat(auto-fit,minmax(250px,1fr));gap:12px}
.shape{background:var(--bg2);border:1px solid var(--line);border-radius:9px;padding:12px 14px;
  border-left:3px solid var(--acc)}
.shape.empty{border-left-color:var(--acc2)}
.shape.var{border-left-color:var(--vio)}
.shape .tag{font-family:var(--mono);font-size:11px;letter-spacing:.6px;color:var(--acc)}
.shape.empty .tag{color:var(--acc2)}
.shape.var .tag{color:var(--vio)}
.shape pre{margin:8px 0 0;font-family:var(--mono);font-size:12px;color:var(--fg);
  white-space:pre-wrap;word-break:break-all;line-height:1.7}
.shape p{margin:8px 0 0;font-size:12px;color:var(--fg3);line-height:1.6}
.toolbar{position:sticky;top:0;z-index:5;background:color-mix(in srgb,var(--bg) 88%,transparent);
  backdrop-filter:blur(9px);border:1px solid var(--line);border-radius:12px;
  padding:12px 14px;margin-bottom:14px;display:flex;gap:10px;align-items:center;flex-wrap:wrap}
#q{flex:1;min-width:210px;background:var(--bg2);border:1px solid var(--line2);border-radius:8px;
  color:var(--fg);font-family:var(--mono);font-size:13px;padding:9px 12px;outline:none}
#q:focus{border-color:var(--acc);box-shadow:0 0 0 3px color-mix(in srgb,var(--acc) 18%,transparent)}
#q::placeholder{color:var(--fg3);font-family:var(--sans)}
.chips{display:flex;gap:6px;flex-wrap:wrap}
.chip{font-family:var(--mono);font-size:11.5px;letter-spacing:.4px;padding:6px 11px;border-radius:7px;
  border:1px solid var(--line2);background:var(--bg2);color:var(--fg2);cursor:pointer;
  user-select:none;transition:.12s}
.chip:hover{color:var(--fg);border-color:var(--acc)}
.chip.on{background:color-mix(in srgb,var(--acc) 16%,transparent);border-color:var(--acc);color:var(--acc)}
#meta{display:flex;justify-content:space-between;align-items:center;gap:12px;
  font-size:12px;color:var(--fg3);margin-bottom:10px;font-family:var(--mono)}
#meta .sects{font-size:11.5px}
#meta b{color:var(--fg2);font-weight:600}
table{width:100%;border-collapse:collapse;font-size:13px}
thead th{position:sticky;top:64px;z-index:3;background:var(--bg2);text-align:left;
  font-size:11px;letter-spacing:.7px;color:var(--fg3);font-weight:600;text-transform:uppercase;
  padding:9px 12px;border-bottom:1px solid var(--line2)}
tbody tr.sec td{background:var(--bg2);border-top:1px solid var(--line2);border-bottom:1px solid var(--line);
  padding:9px 12px;font-size:12px;color:var(--acc);letter-spacing:.6px;font-weight:600}
tbody tr.sec td span{color:var(--fg3);font-weight:400;font-family:var(--mono);margin-left:8px}
tbody tr.row{cursor:pointer;transition:.08s}
tbody tr.row:hover{background:color-mix(in srgb,var(--acc) 7%,transparent)}
tbody tr.row td{padding:7px 12px;border-bottom:1px solid color-mix(in srgb,var(--line) 55%,transparent);
  vertical-align:top}
td.fn{font-family:var(--mono);color:var(--fg);white-space:nowrap}
td.fn .pre{color:var(--fg3)}
td.fn b{color:var(--acc);font-weight:600}
td.msg{font-family:var(--mono);font-size:11.5px;color:var(--fg2);word-break:break-all}
td.pl{font-family:var(--mono);font-size:11.5px;color:var(--fg3)}
td.flag{white-space:nowrap}
.b{display:inline-block;font-family:var(--mono);font-size:10.5px;letter-spacing:.5px;
  padding:1px 7px;border-radius:5px;border:1px solid var(--line2);color:var(--fg3)}
.b.FIXED{color:var(--acc);border-color:color-mix(in srgb,var(--acc) 45%,transparent)}
.b.EMPTY{color:var(--acc2);border-color:color-mix(in srgb,var(--acc2) 45%,transparent)}
.b.VAR{color:var(--vio);border-color:color-mix(in srgb,var(--vio) 45%,transparent)}
.b.VAL{color:var(--warn);border-color:color-mix(in srgb,var(--warn) 50%,transparent);margin-left:4px}
td.ln{font-family:var(--mono);font-size:11px;color:var(--fg3);text-align:right;white-space:nowrap}
.empty-state{padding:40px;text-align:center;color:var(--fg3);font-family:var(--mono);font-size:13px}
#toast{position:fixed;left:50%;bottom:28px;transform:translate(-50%,20px);opacity:0;
  background:var(--acc);color:var(--bg);font-family:var(--mono);font-size:12.5px;
  padding:9px 16px;border-radius:8px;pointer-events:none;transition:.18s;z-index:99;font-weight:600}
#toast.on{opacity:1;transform:translate(-50%,0)}
#theme{position:fixed;right:20px;top:18px;z-index:10;background:var(--panel);
  border:1px solid var(--line2);color:var(--fg2);border-radius:8px;width:34px;height:34px;
  cursor:pointer;font-size:15px;line-height:1}
footer{border-top:1px solid var(--line);padding:20px 0;color:var(--fg3);font-size:12px}
footer code{font-family:var(--mono);color:var(--fg2)}
@media(max-width:720px){th.h-msg,td.msg,th.h-pl,td.pl{display:none}}
</style>
</head>
<body>
<button id="theme" title="切换主题">◐</button>
<header><div class="wrap">
  <h1>IPC 请求速查表<small>ui/ipc/client/request_list.h</small></h1>
  <p class="sub">93 条出站请求的单一真源清单。函数名 = <code>ui_ipc_send_</code> + snake 列，
     想不起中文对应的英文动作词就搜：<code>brightness</code>、<code>reticle</code>、<code>media</code>。</p>
  <div class="stats"><!--__STATS__--></div>
</div></header>
<main><div class="wrap">

  <section class="card">
    <h2>三种调用形态（其余都是数据差异）</h2>
    <div class="shapes">
      <div class="shape">
        <div class="tag">FIXED · 定长载荷</div>
        <pre>UiRequestAdjustCameraBrightness req = {0};
req.value = 50;
(void)ui_ipc_send_camera_brightness(&amp;req);</pre>
        <p>先填结构体，再传地址。结构体定义见 protocol/wire_requests.h。</p>
      </div>
      <div class="shape empty">
        <div class="tag">EMPTY · 无载荷</div>
        <pre>(void)ui_ipc_send_get_app_version();
(void)ui_ipc_send_shutdown();</pre>
        <p>查询类几乎都是这个形态，结果走异步响应回调。</p>
      </div>
      <div class="shape var">
        <div class="tag">VAR · 变长文件名（仅 2 条）</div>
        <pre>(void)ui_ipc_send_play_media_file(
    "/mnt/DCIM/VID_0001.mp4");</pre>
        <p>不能走通用入口 ui_ipc_request，必须用具名函数。</p>
      </div>
    </div>
  </section>

  <div class="toolbar">
    <input id="q" placeholder="搜索函数名 / 消息号 / 载荷类型 / 分组…  按 / 聚焦">
    <div class="chips" id="chips">
      <div class="chip on" data-k="ALL">全部</div>
      <div class="chip" data-k="FIXED">FIXED</div>
      <div class="chip" data-k="EMPTY">EMPTY</div>
      <div class="chip" data-k="VAR">VAR</div>
      <div class="chip" data-k="VALIDATE">需校验</div>
    </div>
  </div>

  <div id="meta">
    <div>命中 <b id="hit">0</b> / <!--__SECS__--></div>
    <div>点击任意行复制函数名</div>
  </div>

  <table>
    <thead><tr>
      <th style="width:34%">函数</th>
      <th class="h-msg" style="width:34%">消息号</th>
      <th class="h-pl" style="width:20%">载荷类型</th>
      <th style="width:12%">形态</th>
      <th style="width:6%">行</th>
    </tr></thead>
    <tbody id="tb"></tbody>
  </table>
  <div class="empty-state" id="none" style="display:none">没有匹配项 —— 换个词试试</div>

  <footer>
    生成自 <code>tools/gen_ipc_cheatsheet.py</code>，数据源 <code>ui/ipc/client/request_list.h</code>；
    清单变了重跑脚本即可，本页不维护第二份清单。行号指向 request_list.h。
  </footer>
</div></main>
<div id="toast"></div>
<script>
const DATA = /*__DATA__*/;
const tb = document.getElementById('tb');
const none = document.getElementById('none');
const hitEl = document.getElementById('hit');
const q = document.getElementById('q');
const chips = [...document.querySelectorAll('.chip')];
let filter = 'ALL';

function esc(s){ return String(s).replace(/[&<>"]/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;'}[c])); }

function sig(r){
  if (r.kind === 'EMPTY') return 'ROE_S32 ' + r.fn + '(void);';
  if (r.kind === 'VAR')   return 'ROE_S32 ' + r.fn + '(const char * path);';
  return 'ROE_S32 ' + r.fn + '(const ' + r.payload + ' * req);';
}

function matches(r){
  if (filter === 'VALIDATE') { if (r.flags === '0') return false; }
  else if (filter !== 'ALL' && r.kind !== filter) return false;
  const needle = q.value.trim().toLowerCase();
  if (!needle) return true;
  return (r.fn + ' ' + r.snake + ' ' + r.pascal + ' ' + r.msg + ' ' + r.payload + ' ' + r.sec)
    .toLowerCase().includes(needle);
}

function render(){
  const rows = DATA.filter(matches);
  hitEl.textContent = rows.length;
  none.style.display = rows.length ? 'none' : 'block';
  let html = '', last = null;
  for (const r of rows){
    if (r.sec !== last){
      last = r.sec;
      const n = rows.filter(x => x.sec === r.sec).length;
      html += '<tr class="sec"><td colspan="5">' + esc(r.sec) + '<span>' + n + ' 条</span></td></tr>';
    }
    const flag = r.flags === '0' ? '' : '<span class="b VAL">VALIDATE</span>';
    html += '<tr class="row" data-fn="' + esc(r.fn) + '" title="' + esc(sig(r)) + '">'
      + '<td class="fn"><span class="pre">ui_ipc_send_</span><b>' + esc(r.snake) + '</b></td>'
      + '<td class="msg">' + esc(r.msg) + '</td>'
      + '<td class="pl">' + esc(r.payload) + '</td>'
      + '<td class="flag"><span class="b ' + r.kind + '">' + r.kind + '</span>' + flag + '</td>'
      + '<td class="ln">' + r.line + '</td></tr>';
  }
  tb.innerHTML = html;
}

function toast(msg){
  const t = document.getElementById('toast');
  t.textContent = msg; t.classList.add('on');
  clearTimeout(t._h); t._h = setTimeout(() => t.classList.remove('on'), 1100);
}

tb.addEventListener('click', e => {
  const tr = e.target.closest('tr.row');
  if (!tr) return;
  const fn = tr.dataset.fn;
  const text = e.shiftKey ? sig(DATA.find(r => r.fn === fn)) : fn;
  navigator.clipboard?.writeText(text).then(
    () => toast('已复制 ' + text),
    () => toast(text)
  );
});

chips.forEach(c => c.addEventListener('click', () => {
  chips.forEach(x => x.classList.remove('on'));
  c.classList.add('on');
  filter = c.dataset.k;
  render();
}));

q.addEventListener('input', render);
document.addEventListener('keydown', e => {
  if (e.key === '/' && document.activeElement !== q){ e.preventDefault(); q.focus(); q.select(); }
  if (e.key === 'Escape' && document.activeElement === q){ q.value = ''; render(); q.blur(); }
});

const root = document.documentElement;
const saved = localStorage.getItem('ipc-cheat-theme');
if (saved) root.dataset.theme = saved;
document.getElementById('theme').addEventListener('click', () => {
  root.dataset.theme = root.dataset.theme === 'dark' ? 'light' : 'dark';
  localStorage.setItem('ipc-cheat-theme', root.dataset.theme);
});

render();
</script>
</body>
</html>
"""

if __name__ == "__main__":
    sys.exit(main())

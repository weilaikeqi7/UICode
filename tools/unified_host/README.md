# BS7535 / RG26C / ZK1756 统一主机工具

一个 PySide6 + Python 的 Windows 便携主机工具。主窗口只运行 Qt；每个产品由独立 Worker 子进程加载，避免三套产品同名 `host_model`、`geo`、`_kit`、`link` 模块互相污染。

## 直接运行

构建产物位于：

```text
D:\gt\BS7535\UICode\dist\UnifiedBSHost\UnifiedBSHost.exe
```

双击 EXE 即可，不需要安装 Python、Qt 或 MSYS2。整个 `UnifiedBSHost` 目录可以一起移动。

## 功能

- 顶部选择 BS7535、RG26C、ZK1756，切换时自动关闭旧 Worker/模拟器并启动新产品。
- 左侧完整产品控件：启动参数、策略、通知、请求、响应、四键遥控、日志和产品专属操作。
- 右侧三页：模拟器帧/几何线框、几何审计、LVGL 控件树与业务状态。
- 底部：协议日志、报告导出、自动走查、离线自检、完整回归。
- 键盘：`↑` / `↓` 遥控移动，`Enter` 确认，`Esc` 产品语义返回/关闭菜单。
- 帧预览支持屏幕/线框/隐藏节点/越界裁剪选项和控件命中选择。

### 产品基线

| 产品 | 端口 | 画布 | 左页签 | 协议计数 | ESC 语义 |
|---|---:|---:|---:|---|---|
| BS7535 | 29342 | 1280×1024 | 5 | 28 / 72 / 23 | 逐级返回 |
| RG26C | 29341 | 1024×768；960×720 framing | 5 | 26 / 45 / 9 | 关闭菜单 |
| ZK1756 | 29351 | 1024×768 | 4 | 23 / 48 / 19 | 逐级返回；另有关闭全部 |

协议计数顺序为通知 / 出站请求 / 响应。

## 源码运行

需要 Python 3.12（已验证 3.12.10）：

```powershell
cd D:\gt\BS7535\UICode\tools
python -m venv unified_host\.venv
unified_host\.venv\Scripts\python.exe -m pip install -r unified_host\requirements.txt
unified_host\.venv\Scripts\python.exe -m unified_host
```

也可以指定初始产品：

```powershell
unified_host\.venv\Scripts\python.exe -m unified_host --product rg26c
```

## 重新构建便携版

在项目根目录执行：

```powershell
cd D:\gt\BS7535\UICode\tools
unified_host\.venv\Scripts\python.exe -m unified_host.packaging.build
```

默认输出到 `D:\gt\BS7535\UICode\dist\UnifiedBSHost`。若输出已存在，需要显式加 `--clean` 才会替换。

构建脚本会：

1. 用 PyInstaller 生成 windowed onedir 主程序。
2. 将三套产品 Python 主机模块复制到 `_internal\vendor\<product>_host`。
3. 收集三个 Release 模拟器及匹配的 `SDL2.dll`、`SDL3.dll`、`libiconv-2.dll`、`libwinpthread-1.dll`。
4. 收集字体、图片、语言包、缩略图和几何基线。
5. 生成 `config\products.json` 和便携版 `README.txt`。

## 命令行自检

便携版和源码版都支持：

```powershell
UnifiedBSHost.exe --selftest --all
UnifiedBSHost.exe --suite --all
```

- `--selftest`：不打开 Qt，验证协议打包、媒体库、分划板、业务状态和合成几何。
- `--suite`：启动三个产品的模拟器，执行现有完整回归。
- 不带 `--all` 时默认 BS7535，也可用 `--product rg26c` 或 `--product zk1756`。

## 目录布局

```text
UnifiedBSHost\
  UnifiedBSHost.exe
  _internal\
    unified_host\schemas\
    vendor\bs7535_host\
    vendor\rg26c_host\
    vendor\zk1756_host\
  simulators\<product>\bin\
  assets\ui\products\<product>\{fonts,images,lang,mock_thumbs}\
  baselines\<product>\
  config\products.json
  README.txt
```

模拟器工作目录固定为 `assets`，因此默认相对路径 `ui/products/<product>/lang` 在移动目录后仍有效。GUI 启动和 `--suite` 完整回归都使用同一套 `-f` / `-i` 相对资源参数，避免便携版回归误用源码树路径。不要给模拟器传 `-L`：该参数会锁定语言目录，导致 RG26C 的 IPC 语言包热加载测试失效。

## 日志、报告和可写目录

默认可写目录：

```text
%LOCALAPPDATA%\UnifiedBSHost
```

如果该目录不可写，可设置：

```powershell
$env:UNIFIED_BS_HOST_DATA = 'D:\writable\unified-host-data'
```

报告导出默认写入 `<data>\reports`，也可以在界面中选择任意路径。

## 常见问题

- **模拟器无法启动 / 0xC0000142**：确认 `simulators\<product>\bin` 中同时存在 EXE、`SDL2.dll`、`SDL3.dll`、`libiconv-2.dll` 和 `libwinpthread-1.dll`。当前 SDL2 会动态加载 SDL3，缺少任一运行库都可能导致启动挂起或初始化失败。
- **端口被占用**：关闭旧模拟器或换端口；切换产品时工具会先执行优雅关闭，再升级为进程树终止。
- **Worker 崩溃**：底部日志会显示 stderr 和结构化错误；关闭产品后可重新选择以重启 Worker。
- **语言/图片不显示**：不要只移动 EXE，必须保留整个目录；确认 `assets\ui\products\<product>` 与 `simulators` 处于同一便携根目录。
- **完整回归失败**：先用 `--selftest --all` 区分资源/模块问题和模拟器行为问题。

## 测试

```powershell
cd D:\gt\BS7535\UICode\tools
$env:PYTHONPATH = 'D:\gt\BS7535\UICode\tools'
unified_host\.venv\Scripts\python.exe -m unittest discover -s unified_host\tests -v
```

测试覆盖协议分帧、Worker 请求/响应、关闭握手、三产品 schema 数量与协议计数、模块隔离、产品差异、便携目录布局、GBK 重定向下的 UTF-8 CLI 输出，以及几何节点的裁剪/原始框序列化。

构建后可用真实 EXE 做黑盒冒烟测试（启动模拟器、读取几何审计和帧、发送遥控键、关闭进程）：

```powershell
cd D:\gt\BS7535\UICode\tools
unified_host\.venv\Scripts\python.exe -m unified_host.packaging.smoke --bundle D:\gt\BS7535\UICode\dist\UnifiedBSHost --all
```

## 交付验证

2026-11-27 的最终验证结果见便携目录中的 `VALIDATION.md`：

- 21 项单元/集成测试通过，`compileall` 通过。
- 源码与最终便携版完整回归均为 BS7535 6/6（701 检查）、RG26C 18/18（584 检查）、ZK1756 11/11（504 检查）。
- 最终原版和含空格移动版在 `PATH=C:\Windows\System32;C:\Windows` 下，三产品黑盒冒烟全部通过。
- 无残留 Worker/模拟器进程，29341/29342/29351 均未占用。
- 尚未在全新 Windows 虚拟机/镜像中做第二次干净环境验证。

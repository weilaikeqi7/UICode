# UnifiedBSHost 使用、构建与交付

UnifiedBSHost 是 BS7535、RG26C、ZK1756 的统一 Windows 测试软件，使用 Python 3.12、PySide6 和 SDL2 模拟器。Qt 主程序通过独立 Worker 子进程加载产品运行时，支持模拟器连接、板端 TCP 联调、协议注入、画面/几何检查及自动回归。

## 1. 使用便携版

运行 `dist/UnifiedBSHost/UnifiedBSHost.exe`。使用者只需 Windows 和完整的 `UnifiedBSHost` 文件夹，无需另装 Python、Qt 或 MSYS2。

- 顶部选择产品和连接通道，可切换到 [实机板端 TCP](../../tools/board_agent/README.md)。
- 左侧为连接参数、启动/停止和遥控操作，中间为实景帧、几何审计与控件树，右侧为产品功能、协议发包与延迟页面。
- 底部提供协议时序线、报告导出、自动走查、离线自检、完整回归与故障矩阵。
- 键盘 `↑`、`↓`、`Enter`、`Esc` 对应产品遥控操作。

| 产品 | 默认端口 | 逻辑画布 | 通知 / 请求 / 响应 | ESC 语义 |
|---|---:|---|---|---|
| BS7535 | 29342 | 1280×1024 | 28 / 74 / 24 | 逐级返回，另有关全部菜单 |
| RG26C | 29341 | 1024×768 或 960×720（带边条） | 26 / 45 / 9 | 关闭菜单 |
| ZK1756 | 29351 | 1024×768 | 23 / 48 / 19 | 逐级返回，另有关全部菜单 |

上表采用内置 [产品 Manifest](../../tools/unified_host/products/) 中的配置。

## 2. 开发与打包环境

构建机需要：

- Windows 64 位及 MSYS2 UCRT64 工具链（GCC、CMake、Ninja、SDL2）。[模拟器构建脚本](../../tools/cmake_win_sim.ps1) 会探测工具链，必要时可使用 `-ToolchainRoot` 指定。
- Python 3.12（验证版本 3.12.10）。
- [requirements.txt](../../tools/unified_host/requirements.txt) 指定的 PySide6 6.12.0 与 PyInstaller 6.22.3。

在仓库根目录执行以下命令创建 Python 环境（首次安装时执行）：

```powershell
python -m venv tools\unified_host\.venv
.\tools\unified_host\.venv\Scripts\python.exe -m pip install -r tools\unified_host\requirements.txt
```

也可直接使用已安装上述依赖的 Python 3.12。

MSYS2 的 `ucrt64/bin` 应位于打包进程的 PATH，或者将匹配版本的 `SDL3.dll`、`libiconv-2.dll` 放到三个模拟器各自的 `Release/bin` 目录。打包工具通过 `libwinpthread-1.dll` 的 SHA256 匹配运行库。

## 3. 重新构建完整便携版

从仓库根目录开始，关闭正在运行的 UnifiedBSHost 和模拟器。

```powershell
.\tools\cmake_win_sim.ps1 -Product all -BuildType Release

cd tools
.\unified_host\.venv\Scripts\python.exe -m unified_host.packaging.build --clean
cd ..
```

若使用已配置依赖的系统 Python，第二条命令可使用 `python -m unified_host.packaging.build --clean`。

第一步将三个 C / LVGL 模拟器构建到 `cmake-build/sim/<product>/Release/bin/`。第二步通过 [build.py](../../tools/unified_host/packaging/build.py) 和 [unified_host.spec](../../tools/unified_host/packaging/unified_host.spec) 完成：

1. 检查 Python 依赖、三个 Release 模拟器及资源目录。
2. 用 PyInstaller 的 windowed onedir 模式生成 `UnifiedBSHost.exe`、Python 运行时和 Qt 依赖。
3. 复制产品 TOML、三产品 Python 运行时和回归用例。
4. 复制三个模拟器、SDL2/SDL3 运行库、字体、图片、语言包、缩略图和几何基线。
5. 生成配置文件与便携版说明并检查输出目录完整性。

默认输出 `dist/UnifiedBSHost`。已有输出时 `--clean` 会先在临时目录完整构建、收集资源并检查布局，再替换旧包并清理旧目录（支持 Windows 只读资源）。如果构建失败，原有包仍可保留。如果旧目录被正在运行的程序占用，请关闭软件和模拟器后再执行。也可用 `--output ../dist/UnifiedBSHost.rebuild` 生成独立的新目录。

打包脚本直接收集现有 Release 模拟器，因此 C 源码修改后必须先编译对应产品，公共 C 代码修改后应编译三款产品。修改 Qt 主程序、Worker、能力插件或其他核心 Python 代码后，必须完整重新打包。仅同步产品运行时、资源与模拟器时，`--skip-build` 可在已有 EXE 上覆盖资源，该模式可能保留被删除的旧文件，正式交付使用完整重建。

## 4. 打包后的验证

在 `tools` 目录通过源码测试工具执行三产品黑盒冒烟：

```powershell
cd tools
.\unified_host\.venv\Scripts\python.exe -m unified_host.packaging.smoke --bundle ..\dist\UnifiedBSHost --all
cd ..
```

冒烟测试检查打包 Worker、模拟器启动、结构化几何节点、画面抓取、遥控和停止。然后从仓库根目录执行离线自检及完整回归：

```powershell
$exe = ".\dist\UnifiedBSHost\UnifiedBSHost.exe"
$p = Start-Process -FilePath $exe -ArgumentList "--selftest", "--all" -Wait -PassThru -RedirectStandardOutput ".\dist\selftest.json" -RedirectStandardError ".\dist\selftest.stderr.log"
$p.ExitCode
$p = Start-Process -FilePath $exe -ArgumentList "--suite", "--all" -Wait -PassThru -RedirectStandardOutput ".\dist\suite.json" -RedirectStandardError ".\dist\suite.stderr.log"
$p.ExitCode
```

EXE 是 Windows GUI 子系统程序，使用 `Start-Process -Wait -PassThru` 可以等待 CLI 完成并取得退出码。0 表示通过，非零表示失败。单产品可用 `--product bs7535`、`--product rg26c`、`--product zk1756` 替换 `--all`。测试覆盖与源码单测见 [测试清单](../test-list.md)。

## 5. 输出目录

```text
dist/
  UnifiedBSHost/
    UnifiedBSHost.exe
    _internal/
      unified_host/products/<product>/product.toml
      vendor/<product>_host/    # Python 主机、回归用例
      ...                      # Python、Qt 等运行库
    simulators/<product>/bin/  # 模拟器 EXE 及 DLL
    assets/ui/products/<product>/
      fonts/
      images/
      lang/
      mock_thumbs/
    baselines/                 # 有基线的产品
    config/products.json
    README.txt
  smoke-data/                  # 默认冒烟测试本地数据
```

模拟器工作目录固定为 `assets`，使相对资源路径在移动便携目录后保持有效。GUI 与完整回归使用同一套 `-f` / `-i` 资源参数。避免通过 `-L` 锁定语言目录，以保留 IPC 语言包热加载能力。

## 6. Git 管理与软件交付

`dist/` 已在仓库根目录 `.gitignore` 中忽略。便携版包含数百个 EXE、DLL、Python 模块和资源，通常约 200 MiB，属于可由源码和构建脚本重新生成的产物。Git 保存：

- C 与 Python 源码、产品配置、资源、回归用例及测试基线。
- 构建脚本、PyInstaller spec、依赖版本和打包说明。

需要分发正式测试版本时，先按对应源码提交完整构建和验证，再将整个 `UnifiedBSHost` 目录压缩为 ZIP。可将 ZIP 上传到对应的 GitHub Release，发布说明中记录 Git 提交、验证结果以及 SHA256 校验值。

从仓库根目录创建带源码提交号的 ZIP：

```powershell
$revision = git rev-parse --short HEAD
$zip = ".\dist\UnifiedBSHost-$revision-win64.zip"
Compress-Archive -LiteralPath ".\dist\UnifiedBSHost" -DestinationPath $zip -Force
Get-FileHash -LiteralPath $zip -Algorithm SHA256
```

使用者解压 ZIP 后进入 `UnifiedBSHost` 文件夹，双击 EXE 即可。完整便携目录需要一起交付。

## 7. 源码运行

从仓库根目录构建需要的 Release 模拟器，并安装第 2 节的 Python 依赖。再执行：

```powershell
cd tools
.\unified_host\.venv\Scripts\python.exe -m unified_host
# 指定初始产品
.\unified_host\.venv\Scripts\python.exe -m unified_host --product rg26c
```

产品运行时位于 `tools/unified_host/product_hosts/`，能力插件位于 `tools/unified_host/capabilities/`，产品 TOML 及动态控件定义见 [Manifest 与 Schema 契约](product-schemas.md)。

## 8. 日志、报告与常见问题

默认可写目录为 `%LOCALAPPDATA%\UnifiedBSHost`，报告默认保存在该目录的 `reports` 下。也可以指定自定义目录：

```powershell
$env:UNIFIED_BS_HOST_DATA = 'D:\writable\unified-host-data'
```

- 模拟器启动失败（如 `0xC0000142`）：确认模拟器 EXE 旁的 `SDL2.dll`、`SDL3.dll`、`libiconv-2.dll`、`libwinpthread-1.dll` 完整且版本匹配。
- 端口被占用：关闭旧模拟器或修改端口。
- 语言、字体、图片异常：检查便携包的 `assets/ui/products/<product>/` 目录是否完整。
- Worker 崩溃：查看底部日志中的 stderr 与结构化错误，重新选择产品可重启 Worker。
- 完整回归失败：先查看离线自检与冒烟测试结果，再定位失败用例。

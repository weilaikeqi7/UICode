# UICode

BS7535、RG26C、ZK1756 三款嵌入式 UI 工程，基于 C11、LVGL 和 FreeType。支持 Linux / AArch64 真机运行、Windows SDL2 模拟器和 UnifiedBSHost 统一测试软件。

## 快速入口

- [项目架构与构建环境](docs/architecture.md)
- [UnifiedBSHost 使用、打包与交付](docs/hosts/unified-bs-host.md)
- [测试清单与验证入口](docs/test-list.md)
- [完整文档索引](docs/README.md)

## Windows 测试软件

在 Windows 上配置 MSYS2 UCRT64（GCC、CMake、Ninja、SDL2）以及 Python 3.12 后，从仓库根目录构建：

```powershell
.\tools\cmake_win_sim.ps1 -Product all -BuildType Release
python -m pip install -r tools/unified_host/requirements.txt
cd tools
python -m unified_host.packaging.build --clean
cd ..
```

双击 `dist/UnifiedBSHost/UnifiedBSHost.exe` 启动，也可以将整个 `UnifiedBSHost` 文件夹复制到其他 Windows 电脑运行。开发环境、虚拟环境安装及打包验证详见 [UnifiedBSHost 手册](docs/hosts/unified-bs-host.md)。

## 仓库目录

| 路径 | 用途 |
|---|---|
| `ui/` | 三产品 C 源码、公共组件、9341 IPC、字体和界面资源 |
| `tools/` | 构建脚本、UnifiedBSHost 源码及回归用例 |
| `docs/` | 技术文档、设计工作表、历史验证报告 |
| `lvgl/`、`freetype/` | 第三方依赖 |
| `cmake-build/`、`make-build/` | 本地编译产物（Git 忽略） |
| `dist/` | 本地便携版打包及测试产物（Git 忽略） |

版本库保存源码、资源、构建脚本、测试与文档。对外交付测试软件时，将完整便携目录压缩为 ZIP，并关联对应的 Git 提交或发布标签。

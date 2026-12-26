# 产品 Manifest 与 Schema 契约

UnifiedBSHost v2 从 TOML 产品配置及能力插件动态生成控件 Schema。Qt 界面渲染 Schema，Worker 执行动作；产品参数、协议和界面控件定义分别在对应模块维护。

## 源码入口

| 文件或目录 | 职责 |
|---|---|
| [产品 TOML 目录](../../tools/unified_host/products/) | 产品名称、端口、画幅、语言、按键、能力及默认状态 |
| [products.py](../../tools/unified_host/products.py) | Manifest 读取、发现及运行路径 |
| [capabilities/](../../tools/unified_host/capabilities/) | 能力注册、控件分组、主控状态及自动应答 |
| [core/twin.py](../../tools/unified_host/core/twin.py) | DeviceTwin 设备状态与能力组合 |
| [schema.py](../../tools/unified_host/schema.py) | 生成/校验控件 Schema、解析引用及值类型转换 |
| [product_adapter.py](../../tools/unified_host/product_adapter.py) | Worker 侧动作执行、IPC 和产品运行时接入 |

## Manifest

内置产品配置位于 `tools/unified_host/products/<product>/product.toml`。便携版内置配置位于 `_internal/unified_host/products/<product>/product.toml`。

- `[product]` 定义产品 ID、标题、模拟器文件名、资源相对路径与默认端口。
- `[[resolutions]]` 定义逻辑画布及 framebuffer 尺寸，`[[languages]]` 定义支持语言。
- `[launch]`、`[input]` 定义启动参数和产品遥控语义。
- `[capabilities].enabled` 选择已注册能力插件。
- `[defaults]`、`[defaults.state]`、`[defaults.device_ability]` 提供设备参数及默认状态。

便携版还可以从 `config/products/<product>/product.toml` 以及可写数据目录的 `products/<product>/product.toml` 发现自定义产品。当前便携构建默认收集三款内置产品的模拟器和资源。

## 生成的 Schema

`schema.build_schema(product)` 生成版本为 2 的 Python 字典，主要字段包括：

- `product`、`title`、`capabilities`、`resolutions`、`languages`、`defaults`。
- `launch_options`、`policies`、`result_options`、`remote_controls`、`status_controls`、`view_controls`、`log_controls`。
- `left_tabs`，由能力插件的控件分组生成；每个页签包含 `groups`，分组包含 `controls`。

控件使用 `capabilities.base.ctrl()` 创建，需具备唯一 `id`、和 ID 一致的 `parity_id`、`type` 与 `label`。

| 类型 | 常用字段 |
|---|---|
| `button` | `action` 动作数组 |
| `spin`、`slider` | `min`、`max`、`step`、`default` |
| `entry` | `default`，可设置 `readonly` |
| `check` | `default`，可关联 `policy` |
| `select` | `options`（含 `value` 和 `label`）、`default` |
| `text` | 只读文本内容来源等属性 |

动作值可以通过 `{"control":"control_id"}` 引用其他控件的当前值，支持嵌套字典和数组。

## 动作定义

`validate_schema()` 校验动作类型、控件引用、唯一 ID 与选择项格式，`product_adapter.py` 执行相应动作。常用动作如下：

```json
[
  {"op":"key","code":0,"in_menu":{"control":"in_menu"},"event":1},
  {"op":"delay","seconds":0.05},
  {"op":"menu","action":1,"option":0}
]
```

其他支持的类型包括 `notify`（通知）、`response`（响应）、`model`（受限的模型方法）、`resource_paths`、`reticle_overall`、`reticle_update`、`bad_frame`、`fault_scenario` 和 `custom`。字段定义以对应能力插件及 Worker 动作执行代码为准。

## 修改与验证

保持既有控件 ID、业务语义、动作顺序及数据类型。新增能力或控件时，通过能力注册和产品 Manifest 启用，并使用 [源码单测与产品回归](../test-list.md) 验证。修改 Schema 生成器、能力插件或核心 Python 模块后，需完整重建便携版。

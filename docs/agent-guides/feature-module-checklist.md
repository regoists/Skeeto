# 新功能模块检查单

新增或迁出功能时按本表执行。结构红线见 `AGENTS.md`；目录真源见 `src/skeeto/core/DOMAIN_LAYOUT.md`；迁出力学见 `proxy-decomposition.md`。

## 落点

1. 选定**一级域**（`hud` / `clientux` / `view` / `menu` / `settings` / `platform` / …）。
2. 选定**二级子域**（例如 `clientux/combat`、`hud/ammo`、`menu/pages`）。不确定时先写进 DOMAIN_LAYOUT「待归类」，不要丢回 `bus/`。
3. Include 使用域相对路径：`#include "clientux/combat/skeeto_foo.h"`。禁止依赖「多个 AdditionalIncludeDirectories 撞名」。

## 必交付

| 项 | 要求 |
| --- | --- |
| 设置 | `settings/` 下 `*_settings` + `SkeetoSettingsRegister`；总线不双写同一键 |
| 运行体 | 真 `.cpp`；可变状态单写者；启停/换图/断线/退出清理在模块内 |
| 菜单 | 需要 UI 时在 `menu/pages/` 提供 `*MenuPaint`/`*MenuKey`；总线只转发 |
| 开关 | 新主动功能默认关；`Wanted()` 为假时无专用热路径工作 |
| 对外头 | 窄 API 或 `*_externs.h`；`*_bus_externs.h` 仅总线调度所需 |
| 宿主 | `bus` 只加 Hook/Paint/Event 调用点，不扩大 `host.h` scar |
| 编译登记 | `core/**/*.cpp` 由 `python tools/generate_core_sources.py` 写入 `Skeeto.Core.vcxproj` 的 `ClCompile`（`build.bat` 编译前会跑同一脚本）。`packages/Skeeto/source` 是精选 copy，新模块默认不加入 |

## 禁止

- 为省事把状态放回 `skeeto_client_runtime.cpp` 或 `skeeto_host.h`
- 跨域互相 include `*_bus_externs.h` 当普通 API
- 按文件名字母切 TU；一次变更里夹带无关功能

## 验收

`cmd /c src\skeeto\build.bat` 绿；相关定向检查；`measure_proxy_tu.py` 看总线是否回肥。

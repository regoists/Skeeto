# proxy / bus 迁出指南

本文件说明**如何**把总线里的功能迁成高内聚模块。  
结构红线以 `AGENTS.md` 为准；**文件职责与符号入口**只维护在 `module-performance-and-structure.md` 的模块图。这里不复刻长文件清单。

目标：降低维护与增量编译成本，**不改变用户可见行为**。保留 MSVC x86、C++17、现有 `build.bat`、Hook ABI 与线程归属。

度量：`python tools/measure_proxy_tu.py`（主看 `bus_expanded_tu`；`proxy` 入口薄度作回归）。

## 角色分工

| 层级 | 文档 | 用途 |
| --- | --- | --- |
| 红线 | `AGENTS.md` | 行为等价、高内聚低耦合、热路径与退出等跨任务约束 |
| 所有权真源 | `module-performance-and-structure.md` 模块图 | 谁持有设置/状态/资源/清理；查符号与文件 |
| 迁出力学 | 本文件 | 怎么搬、禁止什么、暂缓什么、已证伪路径 |

终局结构：功能模块自持设置、运行状态与资源，并负责启停、换图、断线、退出失效与清理；可变状态单写者；跨模块用窄入口或只读快照；宿主只做 DLL 启动、引擎接线、事件/绘制分发与共享退出顺序。共享头仅保留真实消费者需要的接口。

## 原则

1. **整坨迁出**：同一功能的数据、入口、缓存、调用方与清理边一起走；菜单辅助函数碰巧夹在中间时不要顺手搬走。
2. **窄边界**：跨 TU 只暴露窄 API 或只读快照。业务 `g_opt*` 进模块 `*_externs.h` 或域头；桥与 `skeeto_host.h` 不堆业务。若迁出需要扩大业务 extern、双向包含或把功能状态交还宿主，先改边界。
3. **宿主保持可核对**：`skeeto_proxy.cpp` 仅薄 DllMain；`skeeto_client_runtime.cpp` 保留 Hook、Paint 分发、事件总路由，以及尚未整生命周期带走的菜单/设置调度。不为了砍行数把菜单、设置、事件切碎到难以对照。
4. **一次一块**：同一调用链一批；每阶段 `build.bat` 通过再下一块。禁止「先大剪再修依赖」。
5. **先契约、后迁出**：缺类型 / FCVAR / Trace / 武器枚举时，先出共享头或窄 API，再切功能。
6. **真 TU 优先**：终点是真 `.cpp` + 窄 `.h`；`.inc` 仅生成物。过渡期可按功能横幅切，禁止「下一横幅」盲切超大空洞。
7. **行数只做趋势**：不为行数或文件名前缀零切。域目录（`bus/` `hud/` …）等真 TU 稳定且有需要再 `git mv`；现阶段维持现有 `core/` 布局。

## 禁止

- `proxy_a.cpp`…按字母或任意机械切分
- 为拆分引入框架 / 反射 / 插件菜单内核；不为结构换 CMake
- 同一变更既加功能又做大搬迁（结构轮次只做结构）
- 扩大 `skeeto_host.h` 的 Extract scar 区
- 共享符号/类型未解耦时，强行升降菜单巨石或跨切面整段三切（已验证会炸）
- 用 `selectany` 大共享头或未分类 `extern` 抬升冒充解耦

## 暂缓（有条件再动）

| 项 | 原因 | 再动条件 |
| --- | --- | --- |
| `SaveSettings` 整体迁出 | 序列化顺序与多模块写入交织 | 各发布键已有单一解析/校验/保存归属，宿主只做编排 |
| 按域目录大规模 `git mv` | 真 TU 与归属仍在收束 | 模块图稳定，且搬迁本身不夹行为改动 |

总线内剩余菜单与设置继续**按实际所有权**迁：读取保留固定长度与重复键规则；保存事务管临时流、备注与原子替换；宿主按原顺序序列化。

## 已证伪（不要重来）

- **Menu+late 整段三切**（约 26k/22k/23k）：锚点可切，但跨切面共享态过密（菜单表/枚举、`XhairT`、函数指针 typedef、大量 `g_*`）。`extern` 手术抬升与激进 `selectany` 共享头均未绿编，已回退。应先做共享态单 TU，或按功能卫星把状态与实现同迁，再压 bus。
- 主工作区里历史 `tools/_phase2_*.py` 等一次性失败留档，不是日常维护脚本。

## 当前进度（短账本）

以模块图为准核对文件；下表只记阶段结论。

| 阶段 | 状态 | 要点 |
| --- | --- | --- |
| P0 度量与薄入口 | 完成 | `skeeto_proxy.cpp` 极薄；度量脚本可用 |
| 功能真 TU 迁出 | 大部完成 | 多数 HUD / ClientUx / 编辑器 / 设置读存等已独立链接；细节见模块图 |
| Mature-4 域目录 | 完成 | Phase G 功能域 + 2026-12-04 `chapstats/`/`platform/`/`shared/` 根收窄；见 `core/DOMAIN_LAYOUT.md` |
| Mature-5 设置登记表 | 进行中 | 阶段 A wave 1–2：`voice_hud`、`native_ui`、`stock_hud`、`laser_round`、`viewmodel`、`fast_load`、`tab_board`、`chap_stats`、`safe_music`、`last_music`、`cap_hud`、`overlay_hud`、`xhair` 已登记；总线删除对应 fprintf 与特例 load。阶段 B mega 簇与菜单描述表仍待接入 |
| Mature-6 结构契约 | 完成 | P0–P5：二级目录 + 单 include 根 + 总线再削 + `*_bus_externs` 卫生；`feature-module-checklist.md`；终值见下 |
| 行为等价 | 待实机 | 离线构建与夹具通过不代替用户同条件对照 |

量级参考（会变，以脚本实测为准）：基线 `1afbe27` 的 proxy 约 7 万物理行；成熟化 Phase G/H `bus_expanded_tu=11983`（≤12k）；Mature-6 P3f（`8b8695cf`）实测 `bus_expanded_tu=7837`；F1 迁出 MenuPaintEngine 后实测 **`bus_expanded_tu=7388`**。离线夹具路径以 `tools/skeeto_core_paths.py` 为准。

过渡态说明：`*_bus_externs.h` 仅总线/自有 TU。`MenuPaintEngine` 已在 `menu/shell/skeeto_menu_paint_engine.cpp`；`SaveSettings` 等仍可按所有权再迁（见上表「暂缓」）。终态仍是模块自持 + 宿主薄分发。

## 每阶段验收

1. `cmd /c src\skeeto\build.bat` 通过；涉及项跑定向检查，跨域再跑 `python tools/verify_refactor.py`。
2. `python tools/measure_proxy_tu.py` 记录指标；更新模块图入口符号与归属，**不要**把长文件表抄回本文件。
3. 相关开关默认关时无额外热路径；启停、换图、断线、退出边仍由模块处理。
4. 行为对照与部署门槛跟当前任务计划 / `AGENTS.md`；匹配哈希只证明产物身份，不证明实机等价。

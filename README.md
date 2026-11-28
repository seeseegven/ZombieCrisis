# ZombieCrisis

使用 **Unreal Engine 5.8 / C++ / Blueprint** 制作的单人俯视角僵尸生存练习项目，玩法参考《僵尸危机3》（Boxhead: 2Play Rooms）。

项目用于学习 UE 和积累玩法开发作品。目前已接入主菜单选图、战斗生存、波次成长、死亡结算与重新开始的主要流程，持续完善玩法与体验。美术以基础几何体和免费素材为主。

## 当前玩法

- **菜单与地图**：独立主菜单，工业仓区和雾桥站两张正式玩法地图，选图预览与操作提示。
- **玩家与战斗**：移动转向、朝角色当前方向射击、武器切换、弹药管理、生命与受击反馈；射击方向不由鼠标位置决定。
- **武器与放置物**：手枪、冲锋枪、霰弹枪，以及地雷、油桶、假墙和定时炸弹；格子放置、占格检查、放置让位和连锁爆炸。
- **敌人**：普通僵尸近战追击、Boss 远程火球攻击，包含受击、击退、倒地，以及追踪受阻时的徘徊表现。
- **无限波次**：GameMode 分配配额，生产点逐只放行，普通僵尸与 Boss 混刷，生成失败时重试。
- **成长与补给**：开局发放手枪，清波奖励和分数奖励独立推进；武器解锁与强化、回血与弹药补给。
- **界面与表现**：分数、连杀及衰减、血条、武器弹药、波次与奖励提示、暂停、死亡结算和重新开始；音效、爆炸特效、血迹与地面贴花，简体中文和英文界面。

## 实现要点

核心玩法规则主要由 C++ 实现，蓝图负责资源引用、组件组装、动画和 UI 表现。

| 模块 | 实现内容 |
|---|---|
| 玩家与武器 | 玩家保存已解锁武器和各武器剩余弹药；成功开火后扣弹，通过委托通知 UI，切枪保留弹药 |
| 数据驱动成长 | 定义表提供基础配置，成长组件维护运行时 Computed 属性；清波和分数两张奖励表各自推进 |
| 波次与生成 | GameMode 统一分配配额、推进波次，生产点执行逐只生成与失败重试 |
| 敌人追踪 | 复用 UE 导航网格；直追失败时按来向采样备用落脚点，区分导航投影与完整路径请求 |
| 爆炸查询 | 使用 UE 的 TQuadTree 索引角色和放置物，先查 XY 矩形候选，再按目标中心二维距离筛圆 |
| 状态与表现 | C++ 管理攻击、受击、击退和死亡等入口，蓝图接收通知并处理动画和界面 |

四叉树已接入位置同步与生命周期管理，但**尚未进行与全量遍历的性能对照测试**。目前不宣称帧率提升或具体性能收益；后续测量需同时计入索引维护和查询成本。

## 打开与运行

环境要求：Windows、Unreal Engine 5.8、Git 和 Git LFS。C++ 编译需要 Visual Studio 的 C++ 工具链和 Windows SDK。

```powershell
git lfs install
git clone https://github.com/seeseegven/ZombieCrisis.git
cd ZombieCrisis
git lfs pull
```

1. 确认 LFS 资产已完整下载，不能仅保留资产指针文件。
2. 使用 UE 5.8 打开 ZombieCrisis.uproject。首次打开如提示编译项目模块，按提示编译；也可生成 Visual Studio 项目文件后构建 ZombieCrisisEditor / Development / Win64。
3. 默认启动地图为 Content/ZombieCrisis/Maps/L_ZC_MainMenu；若打开了其他地图，先手动打开主菜单地图。
4. 从主菜单进入选图页，选择工业仓区或雾桥站并开始游戏。
5. 测试游戏内 Esc 暂停时，建议使用独立游戏窗口，避免编辑器停止播放快捷键干扰。

项目描述文件启用了 MCP / Toolsets 等编辑器工具插件。换机前请检查 ZombieCrisis.uproject 中的插件列表及本机可用性，缺少插件时需先处理依赖。游戏运行不需要连接 AI 助手，本机助手连接配置不随仓库分发。

### 基本操作

| 操作 | 按键 |
|---|---|
| 移动并朝移动方向转身 | W / A / S / D |
| 开火或使用当前武器 | 空格 |
| 切换已解锁武器 | 逗号 / 句号，即提示中 < / > 所在键 |
| 游戏内暂停 | Esc |

### 地图

| 资产 | 用途 |
|---|---|
| L_ZC_MainMenu | 默认启动入口与主菜单 |
| L_ZC_PVETest | 工业仓区正式玩法地图，沿用早期资产名 |
| L_ZC_Station | 雾桥站正式玩法地图 |
| L_ZC_ModuleTest | 模块测试地图，不属于正式选图项 |

## 验证范围与后续工作

本说明依据已提交源码、资产清单及既有验证记录整理。历史上进行过编辑器构建、局部 PIE、资产重载与首版 Windows 打包；这些记录不代表最新提交已经完成全量回归或重新打包。

- 继续检查两张正式地图的完整波次、导航通行、Boss 攻击及放置物交互。
- 复验设置页音量应用、磁盘保存，以及不同窗口尺寸下的 UI 表现。
- 建立可重复的性能测试场景，测量游戏线程耗时、爆炸查询和四叉树维护成本。
- 继续调整武器成长与战斗平衡，进行打包回归。

## 目录与版本管理

| 路径 | 用途 |
|---|---|
| Source/ZombieCrisis | C++ 玩法代码 |
| Content/ZombieCrisis/Maps | 菜单、正式玩法与模块测试地图 |
| Content/ZombieCrisis/Core | GameMode、Controller 等玩法入口资产 |
| Content/ZombieCrisis/Characters | 玩家、普通僵尸和 Boss 蓝图 |
| Content/ZombieCrisis/Input | Enhanced Input 动作与映射 |
| Content/ZombieCrisis/UI | HUD、菜单、提示和结算界面 |
| Content/ZombieCrisis/Data | 武器及奖励数据表 |
| Content/ZombieCrisis/Art、Audio、FX | 美术、音频与特效资源，均位于 Content/ZombieCrisis 下 |
| Content/ZombieCrisis/Imported | 外部素材 |
| Config | 共享项目配置 |

- .uasset 和 .umap 由 Git LFS 管理。
- Saved、Intermediate、DerivedDataCache、编译输出及 IDE 临时文件不提交。
- 本地协作约束、设计记录、提交日志、演示截图和编辑器辅助脚本不随仓库提交。
- 新玩法资产统一放在 Content/ZombieCrisis；资源移动和改名通过 UE 内容浏览器执行，以维护引用。
- 旧模板与归档资源仍有保留；不要未经引用检查删除地图外部资源目录。
- 提交信息使用简洁中文标题。

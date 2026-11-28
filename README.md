# ZombieCrisis

基于 **Unreal Engine 5.8、C++ 和 Blueprint** 开发的单人俯视角僵尸生存游戏，玩法参考《僵尸危机3》（Boxhead: 2Play Rooms）。

在不断增长的尸潮中生存，通过击杀和清波解锁武器、强化属性，利用爆炸物与假墙应对普通僵尸和远程 Boss。提供工业仓区与雾桥站两张地图，采用几何体角色与场景风格。

## 游戏特色

- **俯视角战斗**：移动决定角色朝向，沿当前朝向开火，支持武器切换与独立弹药管理。
- **七种武器与放置物**：手枪、冲锋枪、霰弹枪、地雷、油桶、假墙和定时炸弹，支持格子放置与连锁爆炸。
- **普通僵尸与 Boss**：近战尸群和远程火球攻击，搭配受击、击退与倒地反馈。
- **无限波次与成长**：普通僵尸和 Boss 混刷，清波与分数奖励分别推进武器解锁和属性强化。
- **连杀与补给**：连续击杀增加得分，连杀随时间衰减；战斗中可获得生命和弹药补给。
- **菜单与界面**：地图选择、暂停、死亡结算与重新开始，提供简体中文和英文界面。
- **战斗表现**：武器音效、爆炸特效、镜头抖动、血迹与地面贴花。

## 技术实现

C++ 实现战斗规则、角色状态、波次调度与成长逻辑；蓝图负责组件组装、资源配置、动画和 UI 表现。

| 模块 | 实现方式 |
|---|---|
| 武器系统 | 统一武器接口，按武器保存弹药状态，通过委托更新武器与弹药 UI |
| 数据驱动成长 | 数据表配置武器与奖励，运行时维护强化后的属性，清波和分数奖励独立推进 |
| 波次生成 | GameMode 分配生成配额，生产点逐只放行，并处理生成失败重试 |
| 敌人导航 | 基于 UE 导航网格追踪目标，结合按来向采样的备用落脚点与受阻徘徊状态 |
| 爆炸范围查询 | 使用 UE TQuadTree 管理角色和放置物空间索引，通过矩形查询与二维距离筛选确定伤害目标 |
| 放置系统 | 格子占用检查、实体碰撞检测与玩家让位，支持放置物参与爆炸伤害 |
| 角色状态与表现 | 协调攻击、受击、击退和死亡流程，由蓝图实现对应动画反馈 |

## 获取与运行

开发环境：**Windows / Unreal Engine 5.8 / Git LFS**。编译 C++ 模块需要 Visual Studio C++ 工具链和 Windows SDK。

```powershell
git lfs install
git clone https://github.com/seeseegven/ZombieCrisis.git
cd ZombieCrisis
git lfs pull
```

1. 使用 UE 5.8 打开 `ZombieCrisis.uproject`，按提示编译项目模块。也可生成 Visual Studio 项目文件，构建 `ZombieCrisisEditor / Development / Win64`。
2. 打开主菜单地图 `Content/ZombieCrisis/Maps/L_ZC_MainMenu`（项目默认启动地图）。
3. 运行游戏，从主菜单选择工业仓区或雾桥站开始战斗。建议使用独立游戏窗口体验完整菜单与暂停操作。

工程启用了 MCP / Toolsets 编辑器插件，打开前需确认本机安装了 `ZombieCrisis.uproject` 中声明的插件。资产由 Git LFS 管理，克隆后需完成 `git lfs pull`。

### 操作

| 操作 | 按键 |
|---|---|
| 移动与转向 | W / A / S / D |
| 开火或使用当前武器 | 空格 |
| 上一把 / 下一把武器 | 逗号 / 句号（< / > 所在键） |
| 暂停 | Esc |

### 地图

| 地图资产 | 内容 |
|---|---|
| `L_ZC_MainMenu` | 主菜单与地图选择 |
| `L_ZC_PVETest` | 工业仓区 |
| `L_ZC_Station` | 雾桥站 |
| `L_ZC_ModuleTest` | 开发测试场景 |

## 项目结构

| 路径 | 内容 |
|---|---|
| `Source/ZombieCrisis` | C++ 玩法代码 |
| `Content/ZombieCrisis/Maps` | 菜单与游戏地图 |
| `Content/ZombieCrisis/Core` | GameMode、Controller 等核心蓝图 |
| `Content/ZombieCrisis/Characters` | 玩家、僵尸与 Boss 蓝图 |
| `Content/ZombieCrisis/Input` | Enhanced Input 动作与映射 |
| `Content/ZombieCrisis/UI` | 菜单、HUD、提示与结算界面 |
| `Content/ZombieCrisis/Data` | 武器与奖励数据表 |
| `Content/ZombieCrisis/Art` | 模型、材质与纹理 |
| `Content/ZombieCrisis/Audio` | 音乐与音效 |
| `Content/ZombieCrisis/FX` | 特效资源 |
| `Content/ZombieCrisis/Imported` | 外部素材 |
| `Config` | 项目配置 |

# 烽起关山 · Songfeng

一款用 **Unreal Engine 5.8 和 C++** 制作的单机塔防游戏。在松风关，借山道的急弯聚敌，等霜塔拖慢前排再落炮。到了寒川渡，两座桥同时告急。你可以分兵守桥，也可以在汇流口架起引雷塔，让一道雷打穿两路敌军。

**Windows x64** · 简体中文 · [v0.6.0](https://github.com/Rainllll/Songfeng/tree/v0.6.0) · [快速开始](#快速开始) · [第一波布阵](#第一波布阵) · [开发指南](Docs/开发指南.md) · [版本记录](Docs/版本记录.md)

<picture>
  <source media="(prefers-reduced-motion: reduce)" srcset="Docs/Images/Lightning.png">
  <img src="Docs/Images/Gameplay.webp" width="864" alt="寒川渡的连雷跨过两路敌兵，松风关的飞轮沿原路折返，最后两塔合击巨像">
</picture>

*6 秒实机剪辑，使用预设阵型演示连城、阔刃和双塔合击。* [查看选关画面](Docs/Images/Chapters.png) · [查看建造菜单](Docs/Images/Arsenal.png) · [查看三星战报](Docs/Images/Debrief.webp)

## 快速开始

**已有 Windows 试玩包**　完整解压，在 `Songfeng` 文件夹内双击 `Songfeng.exe`。保留旁边的 `Engine` 和 `Songfeng` 两个目录。主菜单点「选择关卡」，按 `1` 或 `2` 选择，回车进入。两关都能直接玩，进度分别保存。

**从 GitHub 下载**　仓库提供 UE 工程和游戏资源。`Code → Download ZIP` 下载的是源码，里面没有可直接运行的 exe。目前没有在 GitHub 发布 Windows 试玩包。

在 Windows 上准备好 Git、PowerShell 7、UE 5.8、Visual Studio 2022 的「使用 C++ 的游戏开发」工作负载和 Windows SDK。打开 PowerShell 7，按实际安装位置修改 `$ue`，用 `$cache` 指定构建缓存目录。

```powershell
git clone https://github.com/Rainllll/Songfeng.git
Set-Location -LiteralPath '.\Songfeng'
$ue = 'E:\UnrealEngine\UE_5.8'
$cache = Join-Path $PWD 'Saved\BuildCache'
.\Tools\BuildWindows.ps1 -Mode Play -EngineRoot $ue -CacheRoot $cache
```

脚本会校验关卡、编译 C++，然后打开游戏窗口。已解压源码 ZIP 的话，在 `Songfeng.uproject` 所在目录从 `$ue` 那行开始。示例会将构建缓存放在工程下的 `Saved` 目录。[打开编辑器、打包与常见问题](Docs/开发指南.md)

## 第一波布阵

每关有 **10 个塔位、5 波敌军、12 点城防**。先点路边的「＋」，把鼠标移到塔卡上比较射程，点击卡片建造。下面两套开局都花 **202 金**，实测无需陨火就能守住第一波。

| 松风关 · 秋林山道 | 寒川渡 · 雪谷双桥 |
| :--- | :--- |
| ![松风关首波结束，3 号引雷和 5 号回刃守住左侧弯道](Docs/Images/PinePassWave.webp) | ![寒川渡首波结束，8 号引雷和 7 号回刃守在两路交汇处](Docs/Images/FrostfordWave.webp) |
| **250 金起步，全关 96 人** | **290 金起步，全关 114 人** |
| 左侧大弯内放 **3 号引雷**，右上方放 **5 号回刃**。敌人转弯时，试着让飞轮去回各打一次。 | 汇流口右下放 **8 号引雷**，左上放 **7 号回刃**。第二波留意南桥疾行兵，第三波提防北桥甲兵。 |

按 **空格** 开战。等敌人靠近时再按空格暂停，点引雷塔看紫色数字标出的传导顺序，点回刃塔看青色去程和金色回程。按 `T` 切换目标，观察下一次攻击会打到谁。

## 防御塔与专精

点塔身或等级牌打开**塔旁轮盘**。悬停查看费用和属性，点击双箭头升到二级，再选一个专精升到三级。表中三笔费用分别是建造、升二级和升三级所需的金币。

| 塔楼与费用 | 三级专精二选一 |
| --- | --- |
| `1` **连弩**<br>70&nbsp;/&nbsp;58&nbsp;/&nbsp;96 | **连珠** 额外射两箭，每箭造成 65% 伤害。**破甲** 无视护甲，伤害提高 30%。 |
| `2` **火炮**<br>112&nbsp;/&nbsp;88&nbsp;/&nbsp;136 | **灼地** 留下持续 2 秒的燃烧区。**震山** 造成范围眩晕，强化碎冰。 |
| `3` **霜塔**<br>84&nbsp;/&nbsp;64&nbsp;/&nbsp;108 | **朔风** 扩大冰域，增强减速。**霜印** 使敌人多承受 30% 伤害。 |
| `4` **引雷塔**<br>106&nbsp;/&nbsp;82&nbsp;/&nbsp;132 | **连城** 增加传导距离，最多击中 6 人。**聚霆** 每少命中 1 人，首击伤害提高 35%。 |
| `5` **回刃塔**<br>96&nbsp;/&nbsp;76&nbsp;/&nbsp;118 | **阔刃** 加宽刃面，无视护甲。**反锋** 使飞轮回程伤害提高 90%。 |

**碎冰连招**　松风关也可以在 3 号位建火炮、5 号位建霜塔。等敌人被霜塔减速，再让火炮或陨火击中，额外造成 55% 碎冰伤害。

**快速试专精**　可以在松风关只造一座连弩，连升两级后还剩 **26 金**。开战前按 `Z` 撤销，换个专精再试。

## 常用操作

| 场景 | 操作 |
| --- | --- |
| 备战 | `Q` 查看敌情，`Tab` 对比塔位，`1–5` 选塔，`Z` / `Y` 撤销或重做 |
| 轮盘 | `U` 升级或选第一项专精，`I` 选第二项，`T` 切换目标，`X` 出售 |
| 交战 | 空格暂停或继续，`E` 瞄准陨火，左键施放，右键取消。`G` 切换 1 倍和 2 倍速，按住 `Shift` 临时加速到 4 倍 |
| 观察 | 滚轮缩放，放大后用 `WASD` 或中键拖动，`F` 恢复全景，`H` 查看图鉴 |
| 复盘 | 战报中按 `F` 回看阵地，选中塔查看战绩。失守后按回车重试本波 |

战斗中退出，继续游戏时会回到这波开战前的布阵。重开一关会保留另一关的进度和两关的历史战绩。[完整玩法、音画设置与存档说明](Docs/玩法说明.txt)

## 项目文档

| 想做什么 | 从这里开始 |
| --- | --- |
| 修改关卡、兵种和塔楼 | [松风关与共用数值](Content/Design/Pass.json) · [寒川渡双路配置](Content/Design/Frostford.json) |
| 阅读游戏代码 | [会话入口](Source/Songfeng/Core/Stage.cpp) · [战斗模拟](Source/Songfeng/Battle/Simulation.cpp) · [连雷与飞轮](Source/Songfeng/Battle/Ordnance.cpp) · [界面](Source/Songfeng/UI) |
| 编译、打包或录制实机演示 | [开发指南](Docs/开发指南.md) · [测试与录制](Docs/测试与录制.md) |
| 查看版本差异与实测数据 | [版本记录](Docs/版本记录.md) · [验证与平衡](Docs/验证与平衡.md) · [阵容对照](Docs/Arsenal.csv) |

遇到问题可以[提交 Issue](https://github.com/Rainllll/Songfeng/issues/new)，请写明游戏版本、关卡、波次、操作步骤和实际结果。遇到显示问题时，附上分辨率、Windows 缩放比例和截图会更容易复现。

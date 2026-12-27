# 烽起关山 v0.6.0

UE 5.8 C++ 单机塔防。两关均可直接进入，每关有 10 个塔位、5 波敌军和 12 点城防。连弩、火炮、霜塔、引雷塔和回刃塔都能升至三级，满级时可从两个专精中选一个。

| 关卡 | 地形 | 初始金币 | 敌军 | 布防重点 |
| --- | --- | ---: | ---: | --- |
| 1 · 松风关 | 秋林山道，49.2 米 | 250 | 96 | 在弯道延长射击时间，霜塔配合火炮碎冰 |
| 2 · 寒川渡 | 北桥 42.1 米，南桥 38.1 米 | 290 | 114 | 兼顾南桥疾行与北桥甲兵，控制汇流口 |

![烽起关山选关页，松风关与寒川渡](Docs/Images/Chapters.png)

## 直接试玩

本机双击 `E:\GameBuilds\Songfeng\烽起关山.lnk` 或运行同目录的 `Songfeng.exe`。游戏总名为《烽起关山》，第一关仍叫松风关，第二关为寒川渡。工程、可执行文件和存档路径沿用 Songfeng。

- **选择关卡** 打开两座关隘的实景图。点击卡片、左右方向键或数字 1 / 2 选关，点底部金色按钮或按回车开始。按 H 查看所选关的图鉴，Esc 或右键返回。
- **继续游戏** 上次游玩的关卡有存档时，主按钮显示关卡名和波次，按回车即可续玩。选关页可分别续玩或重开。重开需确认，战绩和另一关的进度均保留。
- 暂停菜单或战报也可以选关。战斗中离开会先确认。第一关胜利时，回车进入寒川渡，R 重玩本关，Esc 回主菜单。
- `直达选关.lnk` 使用 `-SFSelect`。加 `-SFChapter=2` 会预选寒川渡。使用 `-SFFastStart -SFChapter=2` 可以直接开始或接续第二关。

在寒川渡试试 **8 号位火炮、7 号位霜塔、6 号位连弩**，共用 266 金币。备战时按 Q 看敌情，Tab 比较塔位，空格开战或战术暂停，E 瞄准陨火。H 打开图鉴，结算按 F 回看阵地。详见[操作与开局](Docs/玩法说明.txt)。

### 快速试用新塔

两种新塔在两关开局即可建造。点路边的 ＋ 可预览覆盖路长，点第 4 或第 5 张卡片确认。也可先按数字键选塔再点空位。按 H 打开图鉴，上下键或 1 到 5 选塔。

| 按键 | 塔楼 | 建造 → 二级 → 三级 | 默认攻击 | 三级专精 |
| --- | --- | --- | --- | --- |
| 4 | 引雷塔 | 106 → 82 → 132 金 | 一级最多连击 3 人，二级 4 人。每次跳跃保留 73% 伤害 | 连城将传导距离延至 3.56 米，最多击中 6 人。聚霆每少打 1 人，首击加 35% |
| 5 | 回刃塔 | 96 → 76 → 118 金 | 飞轮沿直线往返，单程穿透，每名敌兵每程最多受击一次。护甲只发挥一半作用 | 阔刃增大刃面并无视护甲。反锋的回程伤害增加 90% |

- 在松风关的 3 号位放引雷，5 号位放回刃。寒川渡试试 8 号位引雷、7 号位回刃。两套开局各花 202 金，点击塔身或等级牌即可打开轮盘。
- 两种塔默认选「密集」。按空格暂停后点塔，紫色数字显示引雷的传导顺序，青线和金线分别标出飞轮的去程和回程。切换优先级可以重新预览，实际开火时敌兵有可能移动。
- [五种塔的建造菜单](Docs/Images/Arsenal.png) · [寒川渡跨路传导](Docs/Images/Lightning.png) · [玩法说明](Docs/玩法说明.txt)

## 从 GitHub 开始

源码在私有仓库 [Rainllll/Songfeng](https://github.com/Rainllll/Songfeng)。`main` 保存已验证的改动，`v0.3.6` 是单关基线。Git 跟踪源码、设计数据、UE 素材和构建工具。引擎、缓存、IDE 配置、玩家存档与分享包均留在本地。

在有仓库权限且已配置 SSH 的 Windows 开发机上，使用空目录克隆。安装 UE 5.8、Visual Studio 2022 的 C++ 游戏开发工具和 Windows SDK 后运行以下命令。引擎和缓存不在默认位置时，按下方的本机开发说明传参。

```powershell
git clone git@github.com:Rainllll/Songfeng.git
Set-Location -LiteralPath '.\Songfeng'
.\Tools\BuildWindows.ps1 -Mode Play -Chapter 2
```

## 从哪里看游戏代码

工程根目录为 `E:\UnrealProjects\Songfeng`。用 Visual Studio 2022 打开 `Songfeng.sln`，或用 UE 5.8 打开 [Songfeng.uproject](Songfeng.uproject)。游戏逻辑在 [Source/Songfeng](Source/Songfeng) 的 C++ 模块里。界面用 UE Canvas 直接绘制，地图资源在 `Content/Maps/PinePass.umap`。

1. [Stage.cpp](Source/Songfeng/Core/Stage.cpp) 的 `APassTable::BeginPlay` 创建游戏会话。`Tick` 每帧调用 [Flow.cpp](Source/Songfeng/Core/Flow.cpp) 的 `FPassSession::Frame`。
2. `ReadControls` 读取键鼠。左键按下与松开落在同一控件才触发操作。[Navigation.cpp](Source/Songfeng/Core/Navigation.cpp) 管理菜单焦点。`Command` 处理菜单，再把战场操作送到 [Commands.cpp](Source/Songfeng/Battle/Commands.cpp) 的 `Pass::Actions`。
3. [Simulation.cpp](Source/Songfeng/Battle/Simulation.cpp) 的 `TickBattle` 处理出兵、移动、选敌、攻击与波次。通用塔价、射程、敌兵与技能参数在 [Pass.json](Content/Design/Pass.json)，第二关独有的路线、兵力和出场顺序在 [Frostford.json](Content/Design/Frostford.json)。
4. [Menus.cpp](Source/Songfeng/UI/Menus.cpp) 的 `FPassSession::Paint` 按页面绘制标题、选关、暂停、设置和战场。[Field.cpp](Source/Songfeng/UI/Field.cpp) 画战场信息，[Placement.cpp](Source/Songfeng/UI/Placement.cpp) 画选址和悬停预览，[Levels.cpp](Source/Songfeng/UI/Levels.cpp) 画塔旁菜单和等级牌，[Toolbar.cpp](Source/Songfeng/UI/Toolbar.cpp) 画底栏，[Guide.cpp](Source/Songfeng/UI/Guide.cpp) 画图鉴，[Report.cpp](Source/Songfeng/UI/Report.cpp) 画战报。
5. 修改色彩和边框先看 [Panels.h](Source/Songfeng/UI/Panels.h) 与 [Canvas.h](Source/Songfeng/Core/Canvas.h)。塔楼图标在 [Symbols.h](Source/Songfeng/UI/Symbols.h)，题字与山景在 [Wordmark.h](Source/Songfeng/UI/Wordmark.h)。

### v0.6.0 行军动作与两种新塔

- [Stride.h](Source/Songfeng/Battle/Stride.h) 用行进距离计算兵种步幅和每名士兵的触地节奏。[Gait.cpp](Source/Songfeng/Scene/Gait.cpp) 把脚固定到道路和桥面，再计算屈膝、摆臂、转体和视线。脚步声共用同一组触地点。减速和眩晕直接影响动作，阵亡时保持最后一帧姿势进入原倒地流程。
- [Ordnance.cpp](Source/Songfeng/Battle/Ordnance.cpp) 处理连锁传导、预瞄、飞轮扫过的线段及每程已命中的敌兵。[Arsenal.cpp](Source/Songfeng/Scene/Arsenal.cpp) 绘制两种塔顶、飞轮、电弧和暂停预览。密集优先比较可串联的人数或刃面扫过的人数。
- 新塔共用 [Pass.json](Content/Design/Pass.json) 的费用、基础伤害、射程和间隔。三种武器音效各有两个变体，可单独运行 [ForgeSounds.py](Tools/ForgeSounds.py) 重建。六类伤害分开统计，旧塔被卖掉后，飞出去的武器仍然归原塔。
- 本机打开 `E:\GameBuilds\Songfeng\Preview\v0.6.0\index.html`，可点选两个视频中的 8 个镜头，查看两关带编号的开局布阵、暂停预览与专精图鉴。复现方法见下文，测试不使用玩家存档。

### v0.5.0 烽起关山与选关页

- 在本机 `E:\GameBuilds\Songfeng\Preview\v0.5.0` 下查看 `Title.png` 和 `Chapters.png`。双关进度样例为 `Progress.png`，通关记录样例为 `Records.png`。同目录的 `烽起关山-松风关-1440p.mp4` 和 `烽起关山-松风关-1080p.mp4` 为 36 秒实机剪辑，包含从开场选关到三星战报的关键画面。
- [Wordmark.h](Source/Songfeng/UI/Wordmark.h) 绘制标题和山顶烽火。[Menus.cpp](Source/Songfeng/UI/Menus.cpp) 管理主菜单、暂停、重开与退出确认。[Chapters.cpp](Source/Songfeng/UI/Chapters.cpp) 使用当前关卡配置和存档显示地形、波数、敌人总数、星级与资源。
- [Stage.cpp](Source/Songfeng/Core/Stage.cpp) 读取两关的存档快照。[Flow.cpp](Source/Songfeng/Core/Flow.cpp) 处理选中、返回和实际开局。浏览时不会改变上次游玩的关卡。两张实景图展示演示阵型，具体续玩布阵以本机存档为准。
- 关卡地形改动后，先编译 Editor，再运行 [MakePreviews.ps1](Tools/MakePreviews.ps1)。脚本从两关各渲染一张 2048×1024 的无界面画面，通过 UE 导入 `Content/Art/T_PinePass.uasset` 和 `T_Frostford.uasset`。日常构建可直接使用仓库里的素材。

### v0.4.0 寒川渡

- [Rules.cpp](Source/Songfeng/Battle/Rules.cpp) 读取两关的设计文件。每个敌人的 `Entry` 记录来路，`Dist` 记录沿该路走过的距离。「最前」按到城门的剩余距离排序。汇合后共享同一条路，覆盖统计只计一次。
- [Winter.cpp](Source/Songfeng/Scene/Winter.cpp) 生成冬季地貌、梅树、烽灯、路口和飘雪。两关共用 `PinePass.umap` 中的战场组件，进入关卡后重新生成地形与建筑。[查看寒川渡实战画面](Docs/Images/Frostford.png)。
- [Campaign.cpp](Source/Songfeng/Tests/Campaign.cpp) 覆盖实际选关、续玩、胜负战报、第一关通关后转场。[CrossingChecks.cpp](Source/Songfeng/Tests/CrossingChecks.cpp) 校验路线、两桥高度、逐兵出场、寻敌和射程。

### v0.3.6 战报、敌情和战斗反馈

- 战报的伤害占比覆盖整局，本波的失守记录、碎冰、主力塔和巨像战绩另列。按 F 打开[阵地回看](Source/Songfeng/UI/FieldReview.cpp)，失守后能切换结算和重试两种布阵。切换仅改变画面。选塔后定位重试会恢复开战前的布阵并打开对应菜单。金色标记只指路，操作由玩家完成。
- [Debrief.cpp](Source/Songfeng/Battle/Debrief.cpp) 从开战快照克隆独立战局，用相同的固定步长比较维持原阵、改一次目标、升一级和建一座塔。只考虑当时买得起的操作，先试免费调整。推演不施放陨火，不在战中临时调整，结果可能与玩家实际操作不同。重试和退出时丢弃未完成的推演。[Review.cpp](Source/Songfeng/Core/Review.cpp) 管理异步任务和回看快照。
- [Intel.cpp](Source/Songfeng/UI/Intel.cpp) 提供兵种悬停、点击固定与 Q 轮看。预告和实际出兵都调用 `March::Advance`，时间为战斗秒数。巨像登场、快兵间隔、小队停顿和陨火冷却可以直接对照。
- [Feedback.cpp](Source/Songfeng/Battle/Feedback.cpp) 计算当前范围内的命中、预计击败、碎冰和可实际扣除的生命，[Impact.cpp](Source/Songfeng/UI/Impact.cpp) 显示预览和施放结果。霜塔助攻按最后施加减速的塔与建造序号归属。有效增伤排除超出剩余生命的部分，已计入火炮或陨火伤害。
- 新增数据只在当前对局里使用。存档结构、关卡、金币和伤害参数不变。只查本次新增交互，可运行 `.\Tools\TestWindows.ps1 -Cases 16,17,18`。本机实机说明页保存在 `E:\GameBuilds\Songfeng\Preview\v0.3.6\index.html`。

### v0.3.5 声音与音乐

从主菜单或暂停菜单进入“游戏设置”。背景音乐、游戏音效、环境音效各有独立的音量滑块。M 切换全部声音。所有音频随游戏安装，运行时可离线播放。

- [战斗事件](Source/Songfeng/Battle/Commands.cpp) 使用 `Cue` 和 `CueAt`。前者居中，后者根据地图坐标、镜头位置和缩放计算声像。同帧多种声音可同时进入队列。
- [声音列表](Source/Songfeng/Audio/Cues.inl) 为每种音效指定片段数、最短间隔、优先级、音高变化与增益。新增同类片段时将文件命名为事件名加连续序号，例如 `Cannon3.wav`，并更新片段数。
- [游戏音频](Source/Songfeng/Core/Effects.cpp) 选择布防、交战和巨像主题。音乐实际进度独立于游戏倍速。战果乐走音乐音量，升级提示走游戏音效。游戏、录制和测试共用[立体声混音器](Source/Songfeng/Audio/Mixer.cpp)。混音器最多同时保留 24 个短音，另有独立的配乐和环境层。
- [音频目录](Content/Soundscape) 已含全部成品。原始录音由 Sound 生成，经[准备脚本](Tools/PrepareSound.py) 裁切、滤波、合成和处理循环接点。音频为标准 44 字节文件头的 32 kHz 双声道 16 位 PCM WAV，随配置中的 `DirectoriesToAlwaysStageAsUFS` 装入游戏。直接构建只需成品。要用原始 WAV 重新处理，安装 numpy、scipy、soundfile 后运行 `python Tools/PrepareSound.py 原始录音目录 --out 新目录`，核对后再替换成品。
- 默认音乐 60、音效 80、环境 45。初次读取旧进度时采用新字段的默认值并保留原静音状态。音量拖动时实时预听，松开才保存。

### v0.3.4 塔旁轮盘

点已建成的塔或等级牌，图标沿塔身排列。悬停约 0.1 秒可查看当前图标的说明，移开即收起。可直接点另一座塔切换。再次点塔、点叉号、右键或 Esc 都可收起。缩放到角落时，操作会沿屏幕内的圆弧排列。平移到看不见塔身时收起轮盘。

- 双箭头把 1 级塔升到 2 级。悬停显示费用、伤害、出手间隔、射程变化和缺少的金币。青色虚线圈仅在预览升级时出现。
- 升到 2 级后，双箭头会分成两个专精图标。移入可比较具体效果，点一个就升满。悬停王冠查看 3 级专精和战绩。
- 四种目标对应准星、盾牌、闪电和三点。当前目标带青色对勾。悬停铜钱查看可退金额，战中再次点击确认出售。
- 快捷键不变。U 未选塔时定位，选中时升级或选第一项专精，I 选第二项，T 换目标，X 出售。备战时 Z 撤销，Y 重做。

[Levels.cpp](Source/Songfeng/UI/Levels.cpp) 绘制等级牌和鼠标提示。[WheelLayout.h](Source/Songfeng/UI/WheelLayout.h) 计算圆弧、屏幕边界和邻塔避让。[WheelIcons.h](Source/Songfeng/UI/WheelIcons.h) 绘制图标并登记圆形可点击区域。装饰和提示均不接收点击。

打开 `E:\GameBuilds\Songfeng\Preview\v0.3.4\index.html` 可浏览八张实机操作图解。同目录的 `Songfeng-Wheel-1440p.mp4` 记录从建造、悬停、升级、选专精到换目标的 12 秒操作。

### v0.3.3 点塔升级（历史版本）

点塔身或塔脚等级牌即可打开操作菜单。点原塔、关闭按钮、右键或 Esc 收起。塔身左右保留操作区，靠屏幕边缘时向内排布。底部卡片一直用于建塔。

- 等级牌出现向上箭头表示金币足够。点“升至 2 级”，再选一项专精升到 3 级。青色虚线圈显示下一级射程。悬停专精可看到该分支的属性。
- 用鼠标选择最前、强敌、快兵或密集。备战出售全额退款，战斗中需要再次确认，返还 72% 并向下取整。
- 没选塔时按 U 只定位一座可升级的塔。选中 1 级塔后按 U 升级，选中 2 级塔后按 U 或 I 选上方或下方专精。备战时按 Z 撤销，Y 重做。
- 开局 250 金就能试完连弩的两次升级。建造花 70，升至 2 级花 58，选连珠或破甲花 96，剩 26 金。
- `Pass::Offer`、实际扣款和图鉴共用关卡费用与战斗公式。旧版布阵和战绩仍使用原存档格式。

打开 `E:\GameBuilds\Songfeng\Preview\v0.3.3\index.html` 可以逐步查看点塔、升级、选专精、改目标和出售的实机画面。同目录的 `Songfeng-Towers-1440p.mp4` 是 12 秒的完整操作演示。

### v0.3.2 界面与操作

点路边的加号打开塔楼选择，悬停查看射程、覆盖路长和费用，确认塔型后扣款。直接按数字键 1 到 5 或点底部塔楼卡片可连续建造。右键、Esc 或重复选择同种塔可收起。备战时按 Z 撤销、Y 重做。对选中的塔可直接点击四个攻击优先级，或用 T 循环切换。放大后按住中键拖动画面。

主菜单、暂停和设置可用 Tab、Shift + Tab 或方向键移动焦点，回车确认。图鉴用左右键翻页，上下键或数字 1 至 5 选塔。P 打开暂停菜单。返回战场会保留原有战术暂停状态。

打开本机的 `E:\GameBuilds\Songfeng\Preview\v0.3.2\index.html` 查看 13 张原生 2560×1440 界面截图。可切换旧版、新版或拖动分隔线对照。选择“30 秒实机演示”查看第一波操作，视频文件为同目录的 `Songfeng-UI-1440p.mp4`。页面只使用本地文件。旧版与新版均有截图的场景才提供对照。

## 画质与实机对比

“游戏设置”显示实际视口尺寸，可直接点选画质，也可以按 V 循环切换。选择随本地进度保存。旧战役存档可继续使用。首次启动默认以无边框全屏匹配当前桌面分辨率，保留 Windows 的缩放比例。F11 或 Alt + 回车可以切换窗口和全屏。游戏内默认上限为 75 帧，实际表现受配置、显示器和窗口尺寸影响。

| 档位 | 每轴渲染比例 | 抗锯齿 | 动态阴影贴图分辨率上限 |
| --- | --- | --- | --- |
| 精细（默认） | 135% | FXAA 加超采样缩小 | 4096 |
| 均衡 | 100% | TAA | 2048 |
| 流畅 | 80% | TAA 上采样 | 1024 |

画质仅影响独立游戏实例的渲染设置，编辑器视口沿用自己的设置。界面在场景渲染后按实际窗口像素绘制，按钮和血条边缘采用渐变过渡。滚轮可推近至 2.1 倍，按 WASD 平移，F 还原。

### v0.3.1 分辨率

本机的 `E:\GameBuilds\Songfeng\Preview\v0.3.1\index.html` 包含六个机位。左侧为旧版无边框全屏输出 2048×1152，右侧为新版输出 2560×1440。切换到 4K 可查看额外离屏录制的 3840×2160 画面。1∶1 模式会计入浏览器设备像素比，可按住鼠标拖动画面，点击还原。查看原图可直接打开旁边的 PNG。页面没有联网请求。

同目录的 `Songfeng-1440p.mp4` 是 29.8 秒实战片段。通过独立的 Shipping 测试进程和 `-SFTest=1 -SFStyle=1 -SFShots -SFFilm` 录制，包含 894 帧 2560×1440 游戏画面和同步音效。每秒 30 帧为视频播放速率。此段从布防到三星结算的音画均来自游戏。录制在 894 帧时结束，未满足录制工具中固定的 900 帧校验。没有填充尾帧。常规五波流程由独立的非录像测试 1 验证。

同机位素材来自测试 10。`Tools/ResolutionGallery.html` 对应这一组固定的三档尺寸。更新时分别将六个 `g10_*.png` 场景文件复制到页面相邻的 `Before`、`Native`、`4K` 文件夹，跳过测试标记 `g10_pass.png`。换用其他桌面尺寸时，请同步调整页面的尺寸和标签。

`Config/DefaultEngine.ini` 的 `[/Script/Engine.UserInterfaceSettings]` 控制游戏的高 DPI 支持。`Config/DefaultGameUserSettings.ini` 中无边框全屏模式为 1，桌面分辨率开关为 `bUseDesktopResolution=True`，首次启动用零宽高触发检测。画质档位里的渲染比例只控制三维场景采样。最终画面像素数由游戏视口决定。

### 历史画质对照

在本机打开 `E:\GameBuilds\Songfeng\Preview\v0.3.0\index.html`，拖动分隔线对照六组新旧实机截图。该页只读同目录的 PNG，分享游戏无需附带它。重建对比时，可在两个版本分别用测试 10 录制 1920×1080 游戏截图，然后执行 `Tools\MakeGallery.ps1 -Before 旧版截图目录 -After 新版截图目录 -Output 新建的目录`。两个输入目录都应直接包含 `g10_field.png` 等六张图片。

## 发给朋友试玩

上一次分享包保留在 `E:\GameBuilds\Songfeng\Share\松风关-Win64-v0.3.4.zip`。把 ZIP 发给使用 Windows 的朋友，对方先完整解压，再打开 Songfeng 文件夹中的 Songfeng.exe。操作、首次启动和运行库说明都在包内。只需发送这一个压缩包。

日常开发只更新本地游戏和工程。需要给别人试玩时，再单独制作 ZIP。制作前更新 `Config/DefaultGame.ini` 的 ProjectVersion 和 `Docs/玩法说明.txt` 的版本号。完成 Package 和 TestWindows 后，在工程根目录执行以下命令。

```powershell
.\Tools\MakePlaytest.ps1 -Output 'E:\GameBuilds\Songfeng\Share'
```

脚本从 Shipping 打包清单和五个封包文件建立运行包，附上 UE 随附的微软 x64 运行库与玩法说明。它会核对压缩包内每个条目的 SHA-256，再输出 ZIP。相同版本已存在时，可选择其他输出目录制作候选包。分享前可使用 `Expand-Archive` 解压到新建目录，然后运行 `.\Tools\TestWindows.ps1 -Build '解压路径\Songfeng' -Cases 10,9,1` 验证实际发布文件。

## 本机开发

已安装的引擎位于 `E:\UnrealEngine\UE_5.8`。双击 `Songfeng.uproject` 打开编辑器，默认关卡为 `/Game/Maps/PinePass`。地图中只有一个玩家出生点和一个动态战场，打开时自动构建预览。修改 C++ 后关闭使用本工程的编辑器，再从 PowerShell 构建。首次从源码压缩包恢复时，先执行 Editor 构建。

```powershell
Set-Location -LiteralPath 'E:\UnrealProjects\Songfeng'
.\Tools\BuildWindows.ps1 -Mode Editor
.\Tools\BuildWindows.ps1 -Mode Play
.\Tools\BuildWindows.ps1 -Mode Package
.\Tools\TestWindows.ps1
```

三种构建模式可单独执行。Play 会启动独立预览，使用 `E:\UnrealCache\Songfeng\DesignTests` 作为测试目录。Package 生成 `Saved\StagedBuilds\Windows`，不会替换本机发布版。引擎路径、缓存路径和并发数可分别传 `-EngineRoot`、`-CacheRoot`、`-Jobs`。重新生成 Visual Studio 解决方案可右击 uproject 使用 Generate Visual Studio project files。

## 关卡与代码结构

| 位置 | 负责的内容 |
| --- | --- |
| [Pass.json](Content/Design/Pass.json) | 两关共用的塔楼、兵种和技能。另含第一关的经济、路线、塔位与五波数据 |
| [Frostford.json](Content/Design/Frostford.json) | 第二关经济、路线、塔位与五波数据。南路 `southRoad` 的末点必须位于北路 `road` 的中间节点。每个 `units` 字符都对应一个 `entries` 字符，N 为北桥，S 为南桥 |
| [Rules.cpp](Source/Songfeng/Battle/Rules.cpp) | 配置读取、路段相交、存档编解码和收支校验 |
| [Commands.cpp](Source/Songfeng/Battle/Commands.cpp) | 建造、升级、锁敌优先级、出售、撤销重做和主动技能 |
| [Simulation.cpp](Source/Songfeng/Battle/Simulation.cpp) | 固定步长模拟、投射物、控制效果、巨像、战果和计分 |
| [Collapse.cpp](Source/Songfeng/Battle/Collapse.cpp) | 受击方向、各兵种落地时点、停留和消散周期 |
| [Fall.cpp](Source/Songfeng/Scene/Fall.cpp) | 头与四肢转动、落地回弹、武器脱手、碎片消散 |
| [Flow.cpp](Source/Songfeng/Core/Flow.cpp) | 菜单、输入、缩放、胜负切换和存档时机 |
| [Stage.cpp](Source/Songfeng/Core/Stage.cpp) | UE 场景、光照、镜头、材质和编辑器预览 |
| [Path.cpp](Source/Songfeng/Scene/Path.cpp)、[Forest.cpp](Source/Songfeng/Scene/Forest.cpp) | 坡地、石道、植被、落叶与底部阴影 |
| [Creek.cpp](Source/Songfeng/Scene/Creek.cpp)、[Valley.cpp](Source/Songfeng/Scene/Valley.cpp) | 水岸、木桥、城楼、灯笼和塔座 |
| [Towers.cpp](Source/Songfeng/Scene/Towers.cpp)、[Units.cpp](Source/Songfeng/Scene/Units.cpp)、[Giant.cpp](Source/Songfeng/Scene/Giant.cpp) | 塔身与武器、士兵、巨像模型和姿态 |
| [Form.h](Source/Songfeng/Core/Form.h) | 表面编码、斜角几何体、旋转体、共享顶点与网格提交 |
| [Materials](Tools/Materials) | 静态地貌和动态模型的表面着色代码 |
| [UI](Source/Songfeng/UI) | 战斗信息、操作栏、图鉴、结算与菜单 |
| [Tests](Source/Songfeng/Tests) | 阵容、规则断言、模拟输入与实机录像 |
| [Tools](Tools) | 关卡数据和场景校验、编辑器工程构建与 Win64 回归 |

单位采用厘米和秒。出场字符串按字符读取，0 为步兵、1 为疾行、2 为甲兵、3 为巨像。塔、敌人和波次数组的顺序有含义。基础射程上每级加 33 厘米，范围显示按半径与每条直线段交集计算，实战还会受到敌人的横向位置影响。地形装饰按当前山道手工布置，修改路线时应同步检查桥、城门和镜头。

战斗以每秒 60 个逻辑步推进。空格战术暂停允许布阵与操作技能，Esc 菜单则冻结战场。连弩在命中前预留已射出的伤害，避免多座塔持续齐射即将倒下的敌人。战斗中的塔带独立序号，拆掉重建后不会把旧弹药的击败算到新塔。默认三种倍速不改规则。

致命伤在同一逻辑步结算，阵亡单位离开可攻击列表。独立的短时模型保留最后的步态与来袭方向，步兵后仰、疾行兵前扑、甲兵屈膝侧倒、巨像松锤砸地。倒地与消散按画面时间推进，战术暂停和加速沿用其他特效的计时方式。进入暂停菜单会冻结画面，重试时清空残留模型。阵亡模型不参与瞄准、金币、城防、计分或存档。五波通关时等最后的倒地播放完毕再显示战报。

### 修改材质

五个 UE 材质资源已在 `Content/Art` 内。静态场景从 [Hillside.hlsl](Tools/Materials/Hillside.hlsl) 取得草地、石材、木头、枝叶和溪水纹理，移动物体使用 [Miniature.hlsl](Tools/Materials/Miniature.hlsl) 处理金属、漆面和冰晶。实色网格用顶点 Alpha 字节标记 `Coat`，每个面的标记保持一致。半透明的 `M_Wash` 则直接将 Alpha 用作覆盖率。光晕和接触阴影分别合并在原有网格组件的第二个区段。

修改 HLSL 后，在工程根目录执行下列命令写回材质，确认日志出现 `PINE_SURFACE complete` 再打包。只改地图或几何体无需重建材质。

```powershell
$editor = 'E:\UnrealEngine\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$project = (Resolve-Path -LiteralPath '.\Songfeng.uproject').Path
$scriptPath = (Resolve-Path -LiteralPath '.\Tools\CreateMaterials.py').Path
& $editor $project "-ExecutePythonScript=$scriptPath" -nullrhi -unattended -NoSplash -NoP4 -NoLiveCoding -culture=en
```

## 存档和进度

备战时保存当前阵容，开战后保留波首快照，重试恢复波首城防、金币、冷却、累计战果与塔。备战阶段最多保留 64 步撤销和重做记录。撤销后修改布阵会清空重做记录，跨进程和开战后清空两种记录。通关会清除本关的布阵，分别保留两关的最高分、星数和胜利次数。旧版存档的四个原始字段继续对应松风关，新增的 `Frostford` 记录寒川渡进度。`LastChapter` 指向上次实际进入的关卡。

存档中的布阵有独立的格式号。旧布阵继续使用格式 2，第四项伤害仍是陨火。布阵内有引雷、回刃或已有这两种塔的伤害记录时，使用格式 3，在原塔位列表之前增加两个伤害值。v0.6.0 可以读取两种格式。带新塔的布阵不支持退回旧版继续玩。

游戏存档槽为 `Songfeng_Campaign_02`，通过 UE SaveGame 写入当前用户的 Saved/SaveGames。正式 Windows 版通常在 `%LOCALAPPDATA%\Songfeng\Saved\SaveGames`。调整计价、兵种索引或波次等会影响旧进度解释的配置时，先处理兼容性，再变更对应关卡的 `version`，两关使用不同的值。存档数据不符时不恢复该局进度。测试使用独立 UserDir，跨进程存档测试另用 `Songfeng_TestProfile`。

## 验证改动

[本版本的验证和阵容结果](Docs/验证与平衡.md) 附有每关 22 组原有阵容和 10 组[新塔阵容](Docs/Arsenal.csv)的对照数据。

```powershell
$engine = 'E:\UnrealEngine\UE_5.8\Engine'
$project = (Resolve-Path -LiteralPath '.\Songfeng.uproject').Path
& "$engine\Binaries\ThirdParty\Python3\Win64\python.exe" -B '.\Tools\CheckDesign.py'
& "$engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project -game -nullrhi -nosound -unattended -NoP4 -NoLiveCoding -SFTest=8 -stdout -FullStdOutLogOutput
```

也可以直接运行 `Tools\RunDiagnostics.ps1 -Sweep`，自动检查编辑器里的角色与九个网格组件、阵容和时序，生成 `E:\UnrealCache\Songfeng\Diagnostics\Balance.csv` 和同目录的 `Frostford.csv`。新阵容单独输出至 `Arsenal.csv`。省略 `-Sweep` 可跳过额外的生命值扫描。只测战斗时可传 `-SkipMap`。场景检查在独立进程里用英文运行，不会改动本机编辑器或游戏的界面语言。

检查日志里是否出现 `PINE_TEST 8 PASS`。附加 `-SFSweep` 可在内存中扫描巨像基础生命，不写配置。打包验证命令为 `Tools\TestWindows.ps1`，默认逐个运行下表中的图形测试，输出记录在 `Saved\LocalQA`。若只查输入，可传 `-Cases 3,12,14`。存档测试按 `-Cases 6,7,21,22,25` 顺序共用同一个输出目录。测试 21 也可以从旧版测试 6 写出的 `SavedPair` 副本开始。

验证 Windows 显示缩放时需要真实游戏窗口。运行 `.\Tools\TestWindows.ps1 -Desktop -Width 2560 -Height 1440`，将宽高改为当前桌面的实际像素。默认在 `Saved\DisplayQA` 检查菜单和六个机位，期间会短暂显示游戏窗口，完成后自动退出。此时脚本只将宽高用于核对截图，启动参数中不指定窗口模式、分辨率或无人值守。首次启动测试可使用新的 `-Output` 目录。每次测试读取 PNG 文件头核对实际宽高。对照结果保存在 [Display.csv](Docs/Display.csv)。

| 测试 | 预期行为 |
| --- | --- |
| 0 | 主菜单和图鉴往返 |
| 1 | 正常布阵、主动技能、暂停、镜头缩放、五波通关。加 `-MixedChapter 1` 或 `-MixedChapter 2` 可在对应关卡改用引雷和回刃搭配的阵容 |
| 2 | 零塔确认开战、失守结算、回到本波 |
| 3 | 通过 PlayerController 按键队列、HUD 点击区与视口投影验证操作、三档画质循环和暂停恢复 |
| 4 | 连弩 1 级、2 级、3 级分支和费用 |
| 6、7 | 结束第一波，退出并重新启动程序，校验读回的布阵与均衡画质 |
| 8 | 只用于开发版，规则断言、逐帧着地检查、不同阵容和帧率倍速组合 |
| 9 | 同一张地图上依次演示步兵、疾行兵、甲兵、陨火群体击败和巨像，自动核对奖励与清理 |
| 10 | 固定机位的菜单、布防、全景、溪桥、城门、塔楼截图 |
| 11 | 开发版单独执行。预热后分别在全景与近景采样 720 帧，日志筛选 `PINE_VISUAL` |
| 12 | [81 步操作](Source/Songfeng/Tests/Interface.cpp)，检查设置、图鉴、拖出取消、选址消费、重做、瞄准、中键拖动、返回与键盘焦点 |
| 13 | [30 秒操作演示](Source/Songfeng/Tests/Walkthrough.cpp)，使用测试进程自身的鼠标和按键输入，核对目标塔、施法、击败数与缩放 |
| 14 | [点塔操作](Source/Songfeng/Tests/LevelChecks.cpp)，通过点击塔身、等级牌和塔旁按钮检查全部塔位、圆形点击范围、悬停、邻塔切换、原有六项专精、连点、缩放、满级和出售 |
| 15 | [声音设置与混音](Source/Songfeng/Tests/SoundChecks.cpp)，验证音频文件、循环、音量滑块、静音与恢复、声像、快速重开和序列化 |
| 16 | [敌情与复盘](Source/Songfeng/Tests/FieldChecks.cpp)，悬停、固定、取消、失守回看、定位重试、手动只改一个目标后通关 |
| 17 | 陨火预览和实际命中、击败、碎冰、伤害核对，霜塔助攻和通关回看 |
| 18 | 空阵建议和建塔定位、撤销。战中卖掉主塔再换建，核对回看、重试、金币与两座塔的独立战绩 |
| 19 | 鼠标和数字键选关、敌情、图鉴、轮盘和两关独立重置 |
| 20 | 寒川渡从开局到五波无损胜利、回看和独立战绩 |
| 21、22 | 跨进程读取山道进度并写入寒川渡布阵，回到第一关通关，进入第二关续玩并获胜 |
| 23 | 两座桥都有漏敌时失守，回看与重试恢复波首快照 |
| 24 | 实景纹理、选关页输入、图鉴往返、战中换关提示、取消重开和原阵续玩 |
| 25 | 通过 `-SFSelect` 直达选关，用上次通关存档验证两关战绩和只读浏览 |
| 26 | 仅用于生成两张无界面地形图，不计入 Windows 回归 |
| 27 | 四类敌兵和编队过弯，按路程验证 5 个固定机位 |
| 28 | 用游戏控制器模拟鼠标和键盘输入，检查两种新塔、升级、两条专精、图鉴、暂停瞄准和第一波战斗。附加 `-SFChapter=2` 可在寒川渡检查另一组分支 |
| 29 | 两关的 3 个布阵片段，检查连城跨路、飞轮往返、双塔对抗巨像 |
| 30、31 | 独立测试档 `ArsenalPair` 写入两关的波末布阵，重启读取塔型、伤害统计与进度 |

复测画质开销时，可运行 `Tools\MeasureGraphics.ps1 -Width 2560 -Height 1440 -Quality 2`。脚本在独立开发版游戏进程中先测全景和近景，再跑五波战斗，默认将两份日志和 Graphics.csv 保存在 `E:\UnrealCache\Songfeng\VisualTests`。为了便于比较，测量期间请尽量避免同时运行其他游戏或录制程序。见[本机采样结果](Docs/Graphics.csv)。

图形测试只给测试进程的控制器输入事件。用 `-SFQuality=0`、`1` 或 `2` 在自动测试实例中指定流畅、均衡或精细。测试 1 不附加 `-SFShots` 或 `-SFFilm` 时还会输出 `PINE_LIVE`，统计五波中未暂停的战斗帧。

录像参数为 `-SFTest=0`、`-SFTest=1`、`-SFTest=9`、`-SFTest=13` 或 `-SFTest=14` 配合 `-SFFilm -benchmark -fps=30`，剪辑点按当前关卡和阵容的帧号设置，变更数值后需重新检查。录制保留游戏内的配乐、环境和战斗声。测试 13 连续输出 900 帧，保留光标和点击提示，文件在独立 UserDir 的 `Saved/Screenshots/Reel` 中。声音为双声道、32 kHz、16 位有符号小端 PCM，与每秒 30 帧的画面同步。

### 生成寒川渡实机图册

本机可直接打开 `E:\GameBuilds\Songfeng\Preview\v0.5.0\FrostfordGuide\index.html`。从已打包的 Windows 版重新生成时，在工程根目录运行以下命令，输出目录选用空闲路径。

```powershell
.\Tools\TestWindows.ps1 -Width 2560 -Height 1440 -Cases 19,20,23 -Output '.\Saved\CampaignQA'
.\Tools\MakeFieldGuide.ps1 -Campaign -Screens '.\Saved\CampaignQA' -Output '.\Saved\FrostfordGuide'
```

图册支持键盘左右翻页、数字键跳转、点击放大与 Esc 关闭大图。「开局」页可以显示或隐藏三座塔的标记，放大时显示原始画面。

### 生成 v0.3.6 实机手册

运行下列命令可从同一份 Windows 游戏取得战报、敌情和陨火截图。测试使用独立目录。`MakeFieldGuide.ps1` 会核对用例结果、14 张 PNG 的实际尺寸和复制后的文件哈希，并创建一个新的手册目录。

```powershell
$run = Join-Path 'E:\UnrealCache\Songfeng' ('FieldQA-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
.\Tools\TestWindows.ps1 -Build 'E:\GameBuilds\Songfeng' -Cases 18,16,17 -Width 2560 -Height 1440 -Output $run
.\Tools\MakeFieldGuide.ps1 -Screens $run -Output (Join-Path $run 'Guide')
```

打开生成目录里的 `Guide\index.html` 查看手册。F、Q、E 分别切换三个栏目，方向键翻图，Esc 关闭放大画面。示例数值对应 v0.3.6 的三组实机测试，改动兵种、波次或策略后需同步核对 [FieldGuide.html](Tools/FieldGuide.html) 的图注。

### 复现 v0.6.0 的 60 帧演示

在 PowerShell 7 运行。新塔演示使用实机战斗规则和预置队形，录制期间关闭界面。需要带 libx264、AAC 和 drawtext 的 FFmpeg，字幕使用 Windows 的微软雅黑。录像和输出请用新目录。

```powershell
$exe = 'E:\GameBuilds\Songfeng\Songfeng.exe'
$ffmpeg = (Get-Command ffmpeg.exe).Source
$out = Join-Path $PWD 'Saved\NewTowers'
$argsLine = '-UserDir="' + $out + '" -game -SFTest=29 -SFFilm -SFShots -SFQuality=2 -benchmark -fps=60 -RenderOffscreen -windowed -ForceRes -ResX=1920 -ResY=1080 -unattended -nosound'
$run = Start-Process -FilePath $exe -ArgumentList $argsLine -WindowStyle Hidden -PassThru
$run.WaitForExit()
.\Tools\EncodeReel.ps1 -Encoder $ffmpeg -Reel "$out\Saved\Screenshots\Reel" -Output "$out\引雷塔与回刃塔.mp4"
```

单独看新版行军取景时，用 `-SFTest=27` 和 `-ResY=540`。前后对比还需带相同测试镜头的旧动作录像，编码时加 `-Before <旧动作的 Reel 目录>`。每次录制各 900 帧，编码脚本会核对帧数、尺寸、音频和解码结果。

[本地演示页](Tools/ArsenalGuide.html) 需要两段录像和游戏截图。将行军对比成片放到 `$out\行军动作对比.mp4`。运行下面的命令后，打开输出目录的 `index.html`。如已在单独目录运行寒川渡的测试 28，可以给[生成脚本](Tools/MakeArsenalGuide.ps1) 加 `-Winter 该目录`，替换传导预览图。

```powershell
$shots = Join-Path $PWD 'Saved\ArsenalShots'
.\Tools\TestWindows.ps1 -Build (Split-Path $exe) -Width 2560 -Height 1440 -Cases 28,29,30,31 -Audio -Output $shots
.\Tools\MakeArsenalGuide.ps1 -Screens $shots -Motion "$out\行军动作对比.mp4" -Towers "$out\引雷塔与回刃塔.mp4" -Encoder $ffmpeg -Output "$out\Guide"
```

### 复现演示视频与历史截图

在工程根目录用 PowerShell 7 执行以下命令。先准备本机安装的 FFmpeg，或把 `$ffmpeg` 指向支持 H.264 与 AAC 的可执行文件。用一个新目录收集录像，原始 PNG 约需 5 GB。录制时可以保留 `-nosound`，测试会用相同的混音器单独写入游戏音轨。

```powershell
$ffmpeg = (Get-Command ffmpeg.exe).Source
$run = Join-Path $PWD ('Saved\UI-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
$exe = (Resolve-Path -LiteralPath '.\Saved\StagedBuilds\Windows\Songfeng.exe').Path
[void][IO.Directory]::CreateDirectory($run)
$argsLine = '-UserDir="' + $run + '" -SFTest=13 -SFFilm -SFShots -RenderOffscreen -windowed -ForceRes -ResX=2560 -ResY=1440 -benchmark -fps=30 -unattended -nosound -NoSplash -NoAnalytics -culture=zh-Hans'
$game = Start-Process -FilePath $exe -ArgumentList $argsLine -WindowStyle Hidden -Wait -PassThru
if ($game.ExitCode) { throw 'Capture failed' }
.\Tools\EncodeInterface.ps1 -Reel "$run\Saved\Screenshots\Reel" -Encoder $ffmpeg -Output "$run\Songfeng-UI-1440p.mp4"
```

录制五波实战精剪时，使用 `-SFTest=1 -SFStyle=1` 和编码参数 `-Battle`。成片为 30 秒，共 900 帧。若要保留主菜单和选关画面，再给游戏加 `-SFIntro`，编码参数用 `-Battle -Intro`，共 36 秒、1080 帧。在 `TestWindows.ps1` 中，`-Cases 15 -Audio` 会启用实际设备，计数后将声音置零，不改系统音量。基准模式会禁用音频设备，所以设备测试使用实时模式。对其他图形测试加 `-Audio` 会在各自的 `Saved/SoundQA` 下保留原始 `Session.pcm` 和事件次数 `Events.csv`。测试 28、29 和使用 `-MixedChapter` 的测试 1 会额外核对引雷、抛刃和折返音效均已触发。

录制点塔操作时将上面命令中的 `-SFTest=13` 改为 `-SFTest=14`，使用空目录接收 360 帧画面，在编码命令后加 `-Towers`。演示段只用初始预算和玩家输入。后续测试用的满塔与分支阵容只在未开录像时运行，均禁用写盘。另在 2560×1440 下运行测试 12 与 14 生成轮盘说明页所需的八张截图。用 `Tools\MakeTowerGuide.ps1 -Screens 测试输出目录 -Movie 录像路径 -Output 新建目录` 制作本机点塔说明页。

用 `TestWindows.ps1` 的 `-Cases 0,1,3,10,12,13 -Width 2560 -Height 1440` 生成新版截图。旧版 v0.3.1 只需要 0、1、3、10。两个版本分别提供 `-Build` 和 `-Output` 目录。运行 [MakeInterfaceGallery.ps1](Tools/MakeInterfaceGallery.ps1)，传入 `-Before` 和 `-After` 两份截图输出目录、`-Movie` 已编码的 MP4 路径以及 `-Output` 新目录。脚本会校验截图尺寸以及页面、图片和视频的复制结果。

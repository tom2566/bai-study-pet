# 开发与验证

适用于 `exp/p19-breakthrough` 上的小白 4.0 Preview 19 实验版。请先阅读 [预览说明](PREVIEW.md)。正式版为 `main` 上的 3.0。请在提交前检查远端开发分支最新 SHA，并在其他贡献者推送后合并改动。

## Windows 原生构建

在有 Windows SDK 的 x64 Native Tools Command Prompt 中运行 `build.cmd`。此路径用 MSVC、资源编译器与系统导入库生成带应用清单、图标和全部角色图像的 GUI 程序。

`tests/windows-smoke.ps1` 供干净的 Windows 测试账户或 CI 使用。它先检查没有既有桌宠，给子进程指定临时配置目录，检查分层窗口、动作页、姿势切换、保存和正常退出。不要在有其他实例运行时测试。工作流只请求仓库内容读取权限。

开发分支每次 push 在 windows-2025 上原生编译并运行冒烟测试。环境变量 `BAI_QA_PANELS=1` 会让测试程序用 PrintWindow 捕获测试账户中自己的面板，输出到 `obj/`。CI 的 `Bai-panel-check` 存放这些窗口截图 7 天，`Bai-4.0-P19-Exp-Win11-x64` 存放测试过的 EXE 与两份说明 30 天。

### 可选的 Windows 原生动作回放

开发分支推送的最后一次提交标题含 `[native-reel]` 时，工作流额外编译 `tests/NativeReel.cpp`，在独立临时账户目录中先模拟长按和轻点，再播放「演示全部动作」。与成品共用 MSVC 编译参数、程序入口、资源和窗口事件。测试构建仅在 UpdateLayeredWindow 成功后取自己的角色位图，按实际时钟采集约 32 秒。不会读取屏幕或其他窗口。正常构建不定义 BAI_NATIVE_REEL，不含采集代码。成品使用另一次独立冒烟测试。

`Bai-native-reel` 中的 `windows-reel.gz` 解压后为连续帧。每帧开头 6 个小端 int32 分别为经过的毫秒、左上角 X、Y、宽、高、全局不透明度（0 到 255）。随后为宽 × 高 × 4 字节，每个字节与上帧相同位置的字节异或即还原 BGRA 预乘透明度，字节总数变化时前帧视为全零。显示时另外乘全局不透明度。数据不含操作系统背景、气泡或托盘。

## Linux 交叉构建

开发环境为 Debian 13 x86-64、GCC 14、Python 3、libLLVM 19 和 GNU binutils 2.44。需要支持 i386pep 的 GNU ld。预览另需 libcairo.so.2、FFmpeg、Noto Sans CJK SC 与 Noto Serif CJK SC。

```sh
python3 tools/cross.py
python3 tests/verify.py
bash tests/run.sh
bash tests/gestures.sh
bash tests/preview.sh
```

- `cross.py` 让 GCC 产生 Microsoft x64 调用约定的汇编，经 LLVM MC 和 GNU ld 构建。版本信息与资源从 `app.rc` 读取。这个构建途径的运行库和异常处理不同于 MSVC。
- `verify.py` 用于上面的交叉产物，检查 PE、入口、导入表、版本、清单、图标组和每一张嵌入的原始图片。MSVC 链接的导入表可能不同。
- `run.sh` 在 AddressSanitizer 与 UndefinedBehaviorSanitizer 下验证计时、存档、对话与模拟消息流。网络测试使用本地模拟响应。
- `gestures.sh` 用 Cairo 适配图片载入与内存画布，把鼠标和消息投递给应用实际的处理函数，检查点击位置、换装、飞行中断、隐藏、专注、节能及纹理和画布释放。测试不打开真机窗口。
- `preview.sh` 在数个尺寸上逐帧检查透明度、画布边缘、工作区坐标和空白帧，最后输出 `obj/Bai-Preview.mp4`。用 `bash tests/preview.sh 386 sample` 单独做一组静帧采样。模拟桌面与真实图形驱动的性能可能不同。
- 可选把 `Bai-panel-check` 里的 wardrobe.png、closeup.png、memories.png、reveal.png 放在 `obj/panel/` 下，再执行 `bash tests/preview.sh`。这会在 42 秒互动渲染后接入 10 秒原生面板截图，缺少部分图片会中止。无截图时仅播放前 42 秒。演示使用脚本投递指针与计时事件，专注流程有明确标注的时间跳转。
- 眼部定位检查可在捕获环境生成后运行 `g++ -O2 -std=c++17 -fshort-wchar tests/portraits.cpp -l:libcairo.so.2 -o obj/portraits && obj/portraits`。观察三套衣服的阅读、端杯、待机闭眼位置和表情。手部与脸型变化需要逐帧人工查看。
- 如需刷新仓库封面和演示图，先完成预览，再运行 `bash tests/media.sh`。

## P5 画面回归

- 先运行 `python3 tests/mock_windows.py --capture`。在根目录运行 `g++ -O2 -std=c++17 -fshort-wchar tests/optics.cpp -l:libcairo.so.2 -o obj/opt && obj/opt`，得到四组各五张眼部固定时刻裁图。检查半闭时的上睫毛和虹膜交界。另用 `tests/portraits.cpp` 检查三种服饰。
- `tests/loops.cpp` 输出近景与定机位振翼小样，见 `tests/media.sh`。飞行分层轮廓以 627 像素单格为基准，替换图集必须重新配准。检查浅色与深色桌面上的翼根和后发。
- `BAI_PREVIEW_FPS=60 bash tests/preview.sh` 生成每秒 60 帧的离线预览，默认 30。录制按固定时钟渲染，不能用来推断桌面帧率。真实窗口使用 WM_TIMER，近距离互动优先请求 15 ms，画面高度达到 700 像素后至少间隔 30 ms。睡眠、节能、静态和隐藏沿用降频策略。

## 结构

| 文件 | 职责 |
| --- | --- |
| src/bai.cpp | 入口、托盘、消息、定时和演示流程 |
| src/desktop.h | 透明窗口、缓存、角色切换和保存 |
| src/direction.h | 姿势选择、屏幕内路径、视图转换和热点 |
| src/animation.h · motion.h · performance.h | 指针响应、坐姿动作、表情图层、翻页和飞行动画 |
| src/panel.h · badge.h | 十页控制面板和独立的计时浮窗 |
| src/core.h · journal.h · commands.h | 本地互动、专注、好感度、指令和七天记录 |
| src/starbook.h | 三条专注预设和存档校验 |
| src/gallery.h | 三套试穿、四种姿态与回忆卡编辑 |
| src/keepsakes.h | 本机复习间隔、30 天记录、情绪与日期计算 |
| src/network.h · json.h · win.h | WinHTTP、系统接口声明与 JSON 处理 |

## 兼容与渲染

继续沿用 2.0 的 profile.dat 和 1.0 的 3432 字节前缀。新的视图、巡游和减少动态选项单独保存在 16 字节的 appearance.dat 中。异常主存档会触发临时模式。飞行轨迹不会写入角色的常驻位置。一个账户内的不同版本共用单实例锁。

预览目录为 `%LOCALAPPDATA%\BaiDesktopPreview`。保留 P3 的 `stars.dat`（220 字节）。`keepsakes.dat`（704 字节）独立校验，用临时文件写入并替换。草稿和短期情绪仅在进程内。卡片、学习记录不参与在线请求组装。修改数据结构时保留长度和版本校验，验证损坏文件、写入失败和日期边界。

日常最多缓存四张按当前画布缩放的纹理。飞行时只解码一次图集，从上方两格提取一个身体和一张翼膜，近翼与远翼绕不同肩点转动。每周期 568 毫秒，远翼滞后 26 毫秒，返程保持朝向并反向侧倾。切换画幅会释放上个画幅的缓存。隐藏时释放角色纹理，恢复时按需读取。眨眼仅在眼区采样闭眼图，不再分配整帧眼皮缓存。读书时把翻页的手、书和眼睛分别合成，三种近景服饰共用表情局部。动画使用位图关键帧和程序合成，项目不含模型权重或 Live2D 工程。

## 本次验证范围

已在 Linux 上完成交叉构建、模拟交互和多尺寸渲染检查。初次发布前尚未在 Windows 11 真机、真实多显示器及在线模型服务上验证。Windows CI 检查结果请以仓库的实际执行记录为准。

## P6 触碰测试

运行 `bash tests/tactile.sh`，验证五档尺寸和六种触碰。视频使用程序原绘制路径和模拟鼠标事件。原生测试包中的 windows-present.bin 是连续小端 uint32 的微秒时间戳，记录成功提交窗口的时间。预载在单独线程上执行，最多保存三张候用图，另有四张日常纹理。退出前等待解码完成。Linux 测试适配器同步模拟解码完成。

## P7 画质与回放
`src/optics.h` 包含两倍中间表面缩小、八抽头滤波、局部瞳色与光线、冷色层次处理。仅限合适尺寸与素材；飞行图集继续原解码路径。原始 PNG 不改动。测试可执行：

```sh
python3 tests/mock_windows.py --capture
g++ -O2 -std=c++17 -fshort-wchar tests/quality.cpp -l:libcairo.so.2 -o obj/quality
obj/quality
g++ -O2 -std=c++17 -fshort-wchar tests/replay.cpp -l:libcairo.so.2 -o obj/replay
gzip -dc windows-reel.gz | obj/replay windows-cues.bin | ffmpeg -f rawvideo -pix_fmt bgra -s 1280x928 -framerate 30 -i - -pix_fmt yuv420p obj/native.mp4
```

画质测试输出 30 张固定时刻 PNG。回放器不插帧，复用实际采样并添加背景字幕，P9 及以上录制包需要同一次录制生成的时点文件。时间记录仍来自 Windows 原生测试版，无法证明其他硬件上的帧率。

## P9 手势与换装

- 三套图集为 131 至 133 号资源，名称依次是 snow.png、palm_knit.png 和 palm_night.png。每套四格 576 × 336，原点 (96,560)。肘关节 (531,758)，腕关节随袖口移动。最后一格是共用的侧掌画。原有 30 张独立 PNG 未改。缓存按资源号和画幅匹配，切换画幅或隐藏会释放手臂缓存。
- 轻点的时间线为 2260 毫秒。按住超过 135 毫秒开始抬手，在第 1040 毫秒停留。独立时钟继续驱动手腕、粒子、蝶翼和卫星。松开后恢复动作进度。拖动、失去捕获、切换视图和减少动态等路径清理手势。
- 运行下列命令。检查 obj/snow-服饰号-高度-帧号.png，重点看第 12 至 26 帧和收手时的手腕、指尖与衣料边缘。服饰号后加 all 输出每一帧。测试以 60 Hz 固定时钟送入消息，不代表设备速度。

```sh
mkdir -p obj
python3 tests/mock_windows.py --capture
g++ -O2 -fshort-wchar -std=c++17 tests/snow.cpp -l:libcairo.so.2 -o obj/snow
for size in 160 260 386 580 960; do
  for suit in 0 1 2; do obj/snow "$size" "$suit"; done
done
```

原生录像先向隔离测试窗口投递手部按下和松开消息，星轨夜航长按，霜雪居家轻点，然后用月白机能播放原有演示。windows-cues.bin 保存四个小端 uint32 毫秒数，依次为首次松手、换上针织、托蝶、月白演示开始。windows-present.bin 记录所有成功提交，windows-reel.gz 的位图采样间隔至少 30 毫秒。成品无录制代码。

### 展示素材

运行 `bash tests/short.sh` 写出 obj/Short.mp4。它按 60 Hz 的脚本时间通过 PetProc 触发动作，检查点击命中和表情变化。演示指针与文字仅用于成片。开发分支的 docs/p9.mp4 使用这个输出。封面循环使用 tests/cover.cpp，编码参数见 tests/media.sh 末尾。原生演示另取自 CI 的 Bai-native-reel，可按上文的回放命令复现。

## P10 星光流转与边缘质量
- `src/lumina.h` 统一 Q8 轨迹、随手势时间的凝聚与放飞、反光和拖尾。独立时钟在长按停留期间继续驱动颗粒。反光不改变原像素 Alpha。
- `src/snow.h` 中间转向优先使用侧掌，中间区有限锐化覆盖度；`src/motion.h` 使用就近舍入混合与精确预乘 source-over，礼物离开时局部原画嘴角形变和闭眼联动。
- `src/desktop.h` 在绘制主体后建立一字节每像素的命中缓存；粒子层单独绘制。源 PNG、图集、存档格式完全不变。鼠标移入主体后加速互动刷新，密集鼠标消息不重复绘制；大尺寸保持 30ms 限制。
- 新增 `tests/lumina.cpp`，验证全 256×256 覆盖组合、光照不改变 Alpha、长按/放飞时间、三档大小的装饰像素命中，执行 `bash tests/lumina.sh`。

P10 README 封面：编译 `tests/cover.cpp` 后用 `obj/cover | ffmpeg -f rawvideo -pix_fmt bgra -s 1120x524 -framerate 24 -i - -vf fps=15,scale=896:420:flags=lanczos -c:v libwebp_anim -quality 82 -loop 0 docs/p10.webp`。旧版本封面保留。

## P11 初见问候
- `assets/greeting_hand.png` 是独立生成的原创透明右手素材。资源 134，354×586；原有 33 张 PNG 和图标不改动。
- `src/greeting.h` 从三套 Happy 画面注册袖口，独立手腕与肘部变换；`Frame::draw` 复用整体身体变换并在抓取命中区域前合成挥手。击掌命中与同帧掌心变换对齐，不增加点击计数或好感度；拖动、捕获丢失及时取消。逐帧检查参见 `tests/greeting.cpp`。
- `ResponseMotion` 只保留当前挥手、离开时刻、冷却时刻等数据，不记录鼠标轨迹或上传；`HELLO_WAVE` 为动作页控制 220。袖口和手的本地纹理在隐藏和画幅变更时释放。
- `bash tests/greeting.sh` 执行三个服饰的带 ASan/UBSan 回归。也可编译同名测试并以 160、260、386、580、960 为第一参数，服饰号为第二参数，第三参数 all 逐帧保存。
- P11 NativeReel 时点文件新增挥手开始（五个 uint32），其余方式不变；replay.cpp 同时接受 P9/P10 四时点或 P11 五时点格式。

## P12 坐姿上身
src/posture.h 以 1055 × 1491 画幅为基准，按行计算骨盆、胸廓和颈部角度的逆映射。前臂单独继承肘部位移，手掌绘制与点击分别使用 Arm::local 和 Arm::screen。仍为分层二维合成。运行 bash tests/greeting.sh，或用同一测试程序传入高度、套装序号和 quiet 跳过图片导出。逐毫秒检查动作幅度、连续性、坐姿锚点和掌心坐标往返，窗口模拟按 60 Hz 检查实际掌心命中。


## P13 坐姿展卷

src/pickup.h 管理 0–1520 ms 的双向时钟和临时画布，复用三套原画与托星图集中的膝部和前臂。src/desktop.h 只为同服装的坐姿待机和阅读启用它，释放、打断和回退均沿用原有窗口流程。src/motion.h 按展开程度混合腰、胸、颈、双翼和腿部运动。姿势衔接含局部贴图混合，不是完整手指骨骼绑定。

运行 python3 tests/mock_windows.py --capture 后，编译 g++ -O2 -std=c++17 -fshort-wchar tests/pickup.cpp -l:libcairo.so.2 -o obj/pickup，再执行 obj/pickup 386 0。套装为 0/1/2。附加 film 参数会向标准输出写 150 帧、30 Hz、386 高度下 297×410 的预乘 BGRA。Windows 录制测试构建在旧录像前单独检查打开、收回各四段成功提交，通过 windows-book.bin 验证。原生回放本身仍从托星开始，正式程序无记录器。


## P14 托书与低头

`src/pickup.h` 在两侧书边保留固定宽度的握持区，在两块书页内分别分摊透视压缩。使用手腕旋转、袖口跟随和肘部固定的逆向采样。回稳在融合结束原画前完成。面部单独处理眼周和下颌。使用原始 34 张 PNG，无新增贴图。阅读起始时刻在正反向之间共享，避免姿势时钟重启。

`tests/pickup.cpp` 增加看书与半途反向的计时检查。带 `[native-reel]` 的推送会从成功显示的第一帧展卷开始记录。7 个时点依次为收书、开始托星、松手、居家服、蝴蝶、挥手、常规演示。回放工具兼容旧 4、5 时点文件。正式程序无录屏代码。

## P15 连贯展卷

`src/pickup.h` 使用分服装头部网格与下肢对应点，对 idle/study 双源进行逆向采样，保留静态原画。源坐标 y=930 原先硬切换的进度场改为连续带；月白机能后鞋跟单独校正。 `src/motion.h` 使指针跟随量沿当前展开进度衰减，而非跟随即时菜单状态。

`tests/pickup.cpp` 在相同相位、相同时间和非零残余视线参数下比较 Read/Idle 的真实绘制像素。原有透明边界、状态与取消流程测试仍保留。五档尺寸 × 三套服装可运行同一测试程序。视觉比较与性能测试请使用相同输入、背景、尺寸与服装，离线渲染不等于 Windows 真机体验。

## P16 舒展龙翼

`StretchPose` 在 `src/animation.h` 维护 3400 ms 一次性时间轨迹。两翼根与翼尖有独立延迟；`src/seated.h` 对同一原画做根部固定、远端弯曲及适度透视压缩，同时保护尾翼交界。躯干由 `src/posture.h` 的骨盆/腰/胸/颈链驱动；发梢的惯性不再叠加到大幅尾巴动作上，保持轮廓干净。

`tests/stretch.cpp` 通过实际 PetProc 投递左翼点击，帧 15 按下、第 20 帧松手，30 Hz，共 150 帧。第三参数 film 输出原始预乘 BGRA；386 名义高度对应 297×410 画布。测试覆盖状态、冷却、两侧相位、取消及透明边界。Windows 原生测试在坐姿展卷之后投递真实翼部按下/松开消息，独立 `windows-stretch.bin` 保存两个小端 uint32：四个成功提交的相位位掩码（15）和首次呈现相对录制开始的毫秒位置。不改变既有七个 cue 格式。原始 Windows CI 实录与实体设备测试应明确区分。

P16 同时将 `src/pickup.h` 的静态注册场（Q8 有符号短整型）与逐列权重按表面大小、服装缓存，失败时回退旧计算；过渡结束调用 clear 释放。960 px 额外临时缓存约 2.50 MiB，非全局常驻。15 组组合的 675 帧合成哈希完全一致，386 px 三套 450 帧应用渲染 SHA256 一致。Linux 模拟合成测试 386 中位 4.200→2.419 ms，960 中位 24.411→15.314 ms，不是 Windows 整体帧率。README P16 封面为相同脚本程序渲染的实际帧，非生成的虚假动作或实体录屏。

## P17 生命感实验

仅月白机能，保存原画手袖与局部口型，src/life.h 用肩—肘—腕前向/逆向绑定与 160 三角形局部逆仿射采样；源像素预乘 Alpha 合成，保留前景膝部与袖口遮挡。tests/life.cpp 通过实际额头按下/松开输入进行 240 帧 30 Hz 比较。独立网格原型发现大幅广域网格翻面风险，故选择刚性骨段加局部腕网格，未宣称广域全身骨骼。Windows 原生成功提交的独立 windows-life.bin 保存四相位掩码与动作首次呈现毫秒，P16 旧 cue 不变。只在实验分支打包，不宣称物理 Windows 11 验证。


## P18 共用动作绑定

- `LifeBeat::at()` 保留 P17 轨迹，`LifeBeat::greeting(t, impactAge)` 为月白机能 4100 ms 问候写独立时间轨道：伸掌、重心、目光、口型、腕和局部指尖、接触回弹。P18 的接触时间单独计至 1400 ms，旧问候计时不变。
- `ArmChannels` 为肩、肘、腕、指尖、遮挡与伸展投影提供显式参数。`LifeMesh::start(art, beat, channels)` 可由其他动作调用；固定网格节点、前向关节、局部腕部网格、逆仿射四点采样、前景膝部遮挡与预乘 Alpha 仍共用，手掌中心由相同变形计算。
- `LifeArt::extract` 可用原比耶手或既有五指掌 `greeting_hand.png` 配同一原始月白袖口及表情源。指尖位移限制在源像素数，首版未处理 Q8 单位导致手掌瞬隐，已淘汰。大幅旋转仍需要合适遮挡图层；各衣服要重新注册坐标与袖口，不能直接通用。
- 测试 `tests/p18_wave.cpp` 编译方式与 life.cpp 相同；`obj/p18-wave 386 0 new film` 输出 180 帧 / 30 Hz 的 297×410 预乘 BGRA；旧基准在 P17 checkout 用相同文件与 `old film`。`contactfilm` 在第63帧点击各版本当时命中区域，输出相同帧数。`tests/p18_mesh.cpp` 验证接触/时间组合下网格方向和独立掌指层 alpha。所有结果须结合真实画面，不能把逐像素断言数量当作功能数。
- 原生测试构建增加 `recordWaveInput` 和实际呈现标记；正式 EXE 无该记录器。`windows-wave.bin` 三个小端 uint32（四相位掩码、首帧与末帧相对于记录开始的 ms）；`windows-wave-input.bin` 与 `windows-wave-contact.bin` 记录测试时的四个 int32（动作 age/x/y/radius）。CI 原生环境与真实物理 Windows 桌面仍需区分。
- P17/P16/main 分支锁定，仅 P18 实验分支构建。比较使用实际程序输出而非生成动画或补帧。扩展第三动作仍需关键帧、对应纹理、遮挡策略和逐帧审查。


## P19 攻坚样板

- `StepBeat`（4600ms）控制近远膝踝、腰胸颈、翼尾和表情。 `LegMotion` 逐部位遮挡、固定轮廓与逆映射，隐藏远靴由原图可见纹理复用；无额外新绘制原画。每帧LUT缓存关节逆系数，不改变输出。原图局部补图不足，不能宣传为真实分层原画。
- `FaceBlend` 利用 `tools/faceflow.py` 的原画配准（离线 OpenCV+NumPy+Pillow，仅开发依赖），使用经过离线分析的双向场与原PNG精确裁切、预乘像素。运行时无第三方依赖、无需解码新图；只作用于面内区域，权重0输出完全相同，α轮廓不变，嘴唇、眼睑、视线分别采样。
- 两条实质不同方案：A 同图分层逆变换，B 多关键姿态几何驱动的逆TPS网格。B淘汰经典坐姿到飞行全图网格（多三角翻面、肢体遮挡断裂）及飞行两张全图纹理交叉变形（发/尾拓扑不一致）；最终 `FlightRig` 保持单一有翼身躯板纹理，由原原画解剖点和近刚性靴约束标定，独立翼拍与闭眼板。离线复现 `tools/fit_flight_rig.py`。旧的坐飞硬切未解决。
- `PreviewCache` 安全复用工作线程，单独派生板槽、过期淘汰、至多2次请求/10s退避；原有队列优先。不得阻塞交互等待，未完成时回退同步。模拟完成缓存的首次命令 CPU 时间有显著下降，非物理Windows验证。
- `tests/p19_step.cpp` 同输入下点 f15、松开 f18，210帧30Hz，386名义画幅实际297×410。 `tests/p19_flight.cpp` 第15帧真实FLY，240帧30Hz，每条记录6个小端int32(ms,x,y,w,h,opacity)+原始预乘BGRA；相同窗口轨迹。 `tests/p19_face.cpp` 验证面内变化、透明轮廓、零权重和释放。 `tests/prewarm_wave.cpp` 验证缓存所有权。 `tests/p19_flight_rig.cpp` 检查5ms网格方向；所有测试须配真实画面检查。
- NativeReel 测试专用 step/flight 四相位记录，正式 EXE 无记录器。P19只在独立实验分支，CI虚拟机非物理Windows。评估真实视觉、冷暖性能及大尺寸。图像生成工具本轮实际遇429，未绕过限制、未伪造新艺术。

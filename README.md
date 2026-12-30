# 小白 · Bai Study Pet 4.0 P29 托腮与垂足

[查看使用说明](P29.txt) · [12 秒原速对比](docs/Bai-P29-Compare.mp4) · [高清对比图](docs/Bai-P29-Compare.png)

三套探头近景重画了手指、手腕与袖口，让手搭在另一侧前臂上。掌心星航和接星坐姿都使用独立的前后腿图层，分别控制膝盖和脚踝。对比画面左侧为 P28，右侧为 P29，均由程序离屏渲染。

![P28 和 P29 的托腮与腿部对比](docs/Bai-P29-Compare.png)

---

## 历史版本

# 小白 · Bai Study Pet 4.0 P28 轻眨垂足

[本版改动与使用说明](docs/P28.md) · [Windows x64 预发行](https://github.com/tom2566/bai-study-pet/releases/tag/v4.0-preview28-lilt) · [P27 与 P28 原速对比](docs/Bai-P27-vs-P28.mp4)

![坐姿](docs/Bai-P27-vs-P28-Seat.png)

![眨眼](docs/Bai-P27-vs-P28-Blink.png)

---

## 以下保留 P26 旧版说明


[查看此分支的 Windows 构建](https://github.com/tom2566/bai-study-pet/actions/workflows/windows.yml?query=branch%3Aexp%2Fp26-cradle)　·　[预览说明](PREVIEW.md)　·　[动作与验证](docs/P26.md)

[推荐下载与回退](https://github.com/tom2566/bai-study-pet/blob/main/README.md) · [正常速度演示](docs/Bai-P26.mp4) · [P25 同条件对照](docs/Bai-P25-vs-P26.mp4) · [关闭星光看手势](docs/Bai-P26-Unlit.mp4)


Windows 11 x64 独立预览版，版本号 4.0.0.26，程序未签名。请先退出旧版，备份共用存档 `%LOCALAPPDATA%\BaiDesktopPreview`，解压到新目录，运行 `Bai.exe`。初次启动保留经典造型。

1. 右键小白，选第一项「星落指间 · P26」。把鼠标从远处移到她身边，等她将手抬到心口，另一只手递出星星。
2. 先试试中途移开。再靠近，点金星或托星的手，看看她的笑容和两只脚。点额头可让她闭眼。下次接星前记得先移远，再靠近。
3. 可以拖动、滚轮缩放。关闭目光跟随后，可点上身邀请。专注、安静、省电、减少动态和鼠标穿透会限制演出。
4. 勾选「启动时使用『星落指间』」可保留造型，沿用 P24 的 starlight.dat 偏好。右键选「回到经典」可取消。掌心星航、读书和换装仍保留各自的原画与入口。

接星时看她先收拢指尖，等星星飞向领结后再抬眼。摸头时她会笑着往你的手边靠。此次只更新接星场景，其他造型沿用原版。躯干、大腿与裙子仍有共享区域。真实多屏、跨屏缩放和长期待机仍待验证。

![P25 和 P26 · 同一轨迹，默认 386 像素](docs/Bai-P25-vs-P26.png)

Direct3D 11 为可选实验。见 [测试步骤和范围](docs/P26.md)。

## 上一版 · P23

**[下载 Windows 11 x64 完整版](https://github.com/tom2566/bai-study-pet/releases/download/v4.0-preview23-moonlight/Bai-4.0-P23-Moonlight-Win11-x64.zip)**　·　[13 秒动作演示](https://github.com/tom2566/bai-study-pet/releases/download/v4.0-preview23-moonlight/Bai-P23.mp4)　·　[查看高清对照](https://github.com/tom2566/bai-study-pet/releases/download/v4.0-preview23-moonlight/Bai-P23.png)

先退出正在运行的小白。4.0 预览版共用存档，建议先备份 `%LOCALAPPDATA%\BaiDesktopPreview`。完整解压后运行 `Bai.exe`，**在 P23 中右键小白，点第一项「掌心星航 · P23」**。启动时仍显示经典造型。

- 小白伸出手托起星光，低身蓄力、展翼追星，再慢慢落回原位。试试点她的额头，等落座后再点摊开的手掌。
- 银白长发、分节龙角和淡紫色眼睛保留。新坐姿把双靴错开，裙摆、手腕、头发和双腿各有自己的运动节奏。左右翼和鳞尾独立绘制。
- 飞行中目光追随星光。空闲时，开启原有的眼神跟随后，她会望向附近的鼠标。
- 可照常拖动和滚轮缩放。再次点右键首项就回到经典造型。专注、安静、省电、减少动态或鼠标穿透启用时，新演出暂不开放。

**范围**　新原画用于「掌心星航」。日常换装、读书、喝咖啡、经典「飞一圈」及「月光来信」继续使用各自原有的素材。新动作使用二维关节动画，视角固定，发丝和裙摆仍存在联动。演示视频由程序绘图代码离屏输出，背景、文字和点击标记仅用于演示。

此包是未签名的 4.0.0.23 预览版，提供 SHA-256 校验文件。保留 [P21 Atelier](https://github.com/tom2566/bai-study-pet/releases/tag/v4.0-preview21-atelier) 与 [3.0 正式版](https://github.com/tom2566/bai-study-pet/releases/tag/v3.0)。

![P21 经典坐姿与 P23 掌心星航](docs/Bai-P23.png)

## 历史开发记录

---

[![小白 · P19 靴尖互动 · 真实程序绘制](docs/p19-step.webp)](https://raw.githubusercontent.com/tom2566/bai-study-pet/exp/p19-breakthrough/docs/p19-step.mp4)

# 小白 · Bai Study Pet　4.0 Preview 19 攻坚样板

[看 P19 正常速度示范](https://raw.githubusercontent.com/tom2566/bai-study-pet/exp/p19-breakthrough/docs/p19-step.mp4)　·　[看 P18 正常速度示范](https://raw.githubusercontent.com/tom2566/bai-study-pet/exp/p18-motion-rig/docs/p18-wave.mp4)　·　[看 P17 13 秒实验动作](https://raw.githubusercontent.com/tom2566/bai-study-pet/exp/p17-life-motion/docs/p17-life.mp4)　·　[看 P16 三套服装舒展演示](https://raw.githubusercontent.com/tom2566/bai-study-pet/dev/bai-4-art/docs/p16-stretch.mp4)　·　[看 P9 的 14 秒互动短片](https://raw.githubusercontent.com/tom2566/bai-study-pet/dev/bai-4-art/docs/p9.mp4)　·　[试用 Windows 预览版](https://github.com/tom2566/bai-study-pet/actions/workflows/windows.yml?query=branch%3Aexp%2Fp19-breakthrough)　·　[3.0 正式版](https://github.com/tom2566/bai-study-pet/releases)　·　[使用说明](PREVIEW.md)

**P19 攻坚实验分支 exp/p19-breakthrough**（从 P18 接续，历史不覆盖）。月白机能经典坐姿轻点靴子：先看向脚尖，双腿错拍摆动，嘟嘴再笑、自然回稳。原有「飞一圈」增加肩髋、收腿与蹬腿、发尾和闭眼表情，飞行路线不改变。所有原始 PNG 保留。

**P18 历史实验分支 exp/p18-motion-rig**。在月白机能经典坐姿下选择「挥手问候」并点击伸出的掌心：主动伸掌、目光跟随、接触回弹、露笑与回坐。P17 比耶和 P18 伸掌共用二维肩肘腕与局部网格，稳定版、P16/P17、原画均保留。其它两套服装仍用原问候动作。

**P17 历史独立实验分支 exp/p17-life-motion**。主开发分支 dev/bai-4-art 仍保留 P16，main 保留 3.0。仅月白机能经典坐姿样板：长按额头约半秒后松开，角色先探身，再独立抬手比耶、露笑与眨眼，最后自然回坐。原画与稳定表情未改变。

P16 · 轻点龙翼，小白先收肩蓄势，再让双翼错拍舒展、闭眼放松，最后缓缓回坐。原始坐姿和 34 张美术 PNG 未改。

P15 · 通过原画对应点校正头部、膝部和双靴的展开与收回过渡。消除膝部直线断层，降低龙角与鞋跟的半透明重影。原画、原始脸型和坐姿不变。

P14 · 低头时眼睛与下巴分别对齐，手掌转向封面后再展开书页。收书时沿用阅读姿态的计时，避免反向瞬间肩膀跳动。

P13 · 在经典坐姿下选「看书」，再选「恢复日常」。展开与收起可以中途反向，三套服饰都可用。

P12 上身联动 · 在经典坐姿下选「挥手问候」，等她抬起手后点击掌心，观察肩背后撤、回稳和发梢跟随。上方封面仍是 P11。

小白是一只住在 Windows 桌面上的白龙娘。P11 保留全部原画，新增三套服装的自然挥手：右键「表情与动作 → 挥手问候」，抬手时点击她的手心可以击掌。**按住她膝上的手，等一颗小行星浮起来。** 只要你还没松手，卫星就会一直绕着它转。换件衣服，她也会换一份礼物。

**Windows 11 x64**　·　C++17 / Win32　·　免安装　·　默认离线　·　可选大模型对话

右键选「换装 → 星轨夜航」和「大小与位置 → 经典坐姿」，在待机时长按手背。换成霜雪居家会唤来琥珀蝶，月白机能会凝出雪晶。轻点也能看一遍。完整互动请退出专注计时，关闭穿透、安静陪伴、省电和减少动态。

P11 动态封面由当前程序按固定时钟绘制；14 秒互动短片仍为 P9。P11 Windows 实际窗口录制由 CI 生成。短片按固定时钟投递模拟鼠标消息，星空、指针标记与字幕只用于展示。

## 碰到角了？摸摸头就和好

![小白的微笑、侧目和露牙笑](docs/p6-faces.webp)

在探头近景碰一下龙角，再摸摸头。待机时按住额头半秒，等她轻轻闭眼再松开。关闭安静陪伴、省电和减少动态可体验完整反馈。

## 看她眨眼，陪她飞一圈

<p align="center"><img src="docs/p5-wink.webp" width="44%" alt="星轨夜航近景，单眼眨眼与自然闭眼">　<img src="docs/p5-wings.webp" width="44%" alt="月白机能，前后翼错开节拍展翼"></p>

把鼠标停在额头，等小白向你眨眼。右键选「飞一圈」，看她展翼、侧倾，再滑回原位。上面是 P5 的局部循环，飞行镜头固定在角色身上。桌宠本身背景透明。

## 月下衣橱与回忆

<p align="center"><img src="docs/p4-wardrobe.png" width="48%" alt="三套近景试穿"><img src="docs/p4-memories.png" width="48%" alt="近三十天专注图和本机复习卡"></p>

这两张面板图来自 P4 的 Windows 测试中捕获的小白窗口。试穿可以并排看三套衣服的四种姿势。进「回忆」写一张小卡片，小白会先把答案遮住，等你想过再翻开。

## 第一次见面

1. 试用 4.0 请在上方「试用 Windows 预览版」中打开实验分支最近成功的推送，登录 GitHub 后在 **Artifacts** 下载 `Bai-4.0-P19-Exp-Win11-x64`（保留 30 天）。退出已有实例，单独解压并运行 `Bai.exe`。稳定版继续从 Releases 下载。
2. 按住小白拖动，滚轮调整大小。右键打开 **表情与动作 → 演示全部动作**。想中途结束，点一下小白。
3. 在聊天里输入 `专注 25 分钟 看完第一章`。点倒计时可以暂停。合上房间后她会继续计时。

<p align="center"><img src="docs/tour.gif" width="416" alt="小白的坐姿、近景表情、展翼飞行、翻书和抱星入睡演示"></p>

上方动图展示 3.0 沿用至今的基础动作。星空、标题和进度线只用于演示。日常使用时角色背景透明。

## 试试这些互动

| 想做的事 | 操作 |
| --- | --- |
| 留住一颗星 | 星轨夜航的经典坐姿中，按住膝上的手，松开后她会将行星送出。移动鼠标拖走她可以取消。 |
| 轻轻顺毛 | 待机时，不按鼠标键，在额头左右往返两次。需要开启跟随，关闭省电、减少动态和安静陪伴。 |
| 留一张回忆卡 | 发 `/记住 一光年是时间还是距离|距离`，再发 `回忆`。隔 1、3、7 天回顾。 |
| 迈出第一步 | 发 `陪我五分钟` 开始短专注。已有计时会保留。输入 `心情` 听她说说近况。 |
| 让她看过来 | 把鼠标移到她身边，在额头停一会儿。点龙角、头发、翅膀或尾巴看看区别。 |
| 专心工作 | 在动作页选「探头近景」，或用「随大小切换」缩到 260 px 及以下。穿透后左击托盘图标即可恢复。 |
| 一起看书 | 输入 `读星图`，点击书页或输入 `翻页`。想让她休息就输入 `抱星入眠`。 |
| 去兜个圈 | 输入 `飞一圈` 或使用右键菜单。自动巡游默认关闭，计时期间不会自动起飞。 |
| 换件衣服 | 选月白机能、星轨夜航或霜雪居家，也可按早晚自动换装。三套都有全身和近景。飞行与横卧动作穿月白机能装。 |
| 看学习记录 | 输入 `今日进度` 或查看「手帐」。支持每日目标、七天专注统计及计时中断恢复。 |
| 少些打扰 | 在设置页开启安静陪伴或省电模式。动作页可开启减少动态。隐藏后停止绘制，保留提醒。 |

[使用说明](使用说明.txt)　·　[构建与验证](DEVELOPMENT.md)　·　[版本记录](CHANGELOG.md)　·　[素材说明](assets/README.md)

## 构建

仓库包括完整程序源码、34 张透明 PNG 和图标。在装有 Visual Studio C++ 桌面工作负载和 Windows SDK 的 **x64 Native Tools Command Prompt** 中运行下列命令。

```bat
build.cmd
Bai.exe
```

应用程序使用 Win32 分层窗口和 GDI+，图像嵌入可执行文件。用户运行时无需 Python、Node 或模型账号。开发者可以在 Linux 上运行逻辑与渲染测试，详见开发说明。

## 数据与网络

- 默认使用本地台词和指令。没有遥测或自动下载模型。提醒仅利用本机时间与系统最后一次输入的时间间隔。
- 在线聊天由你在「模型」页主动开启。普通聊天会把角色设定、当前文字及最近至多三轮在线对话发给你填写的服务。请确认服务地址、数据处理方式和费用。
- 星笺、回忆和学习统计以明文存放在本机，不自动发送给模型。不要把私密信息填入这些位置。
- 密钥由当前 Windows 用户的 DPAPI 保护。偏好、任务及养成数据保存在 `%LOCALAPPDATA%\BaiDesktopPreview`。请勿在 Issue 中贴出密钥、存档或含私人内容的截图。
- 本版本为未签名的个人作品。保留系统防护，按需检查下载文件的 SHA-256 或自行编译。

## 关于项目

小白采用独立设计的角色形象。项目使用 AI 辅助编程与绘图，与 OpenAI 或其他桌宠项目无官方关联。当前未指定开源许可证，未另行授予素材商用或再分发许可。

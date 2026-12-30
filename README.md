# 小白 · Bai Study Pet

住在 Windows 桌面上的白龙娘。她会陪你读书、计时，也会在你靠近时把星星递给你。

## 推荐体验 · 4.0 P26「星落指间」

**[下载 Windows 11 x64 完整包 · 86.4 MiB](https://github.com/tom2566/bai-study-pet/releases/download/v4.0-preview26-cradle/Bai-4.0-P26-Cradle-Win11-x64.zip)**　·　[发行说明与校验](https://github.com/tom2566/bai-study-pet/releases/tag/v4.0-preview26-cradle)　·　[3.0 稳定版](https://github.com/tom2566/bai-study-pet/releases/tag/v3.0)

先把鼠标移近，再中途离开。她会停一下，把指尖慢慢收回来。第二次靠近，点一下掌心的金星，看看她什么时候抬眼找你。

[![同一脚本下点击后 0.3 秒的 P25 和 P26，默认 386 像素](https://raw.githubusercontent.com/tom2566/bai-study-pet/440180d0638b1e1e02d1cb6e3923716741682619/docs/Bai-P25-vs-P26.png)](https://github.com/tom2566/bai-study-pet/releases/download/v4.0-preview26-cradle/Bai-P25-vs-P26.mp4)

[看 12 秒演示](https://github.com/tom2566/bai-study-pet/releases/download/v4.0-preview26-cradle/Bai-P26.mp4)　·　[P25 与 P26 并排对照](https://github.com/tom2566/bai-study-pet/releases/download/v4.0-preview26-cradle/Bai-P25-vs-P26.mp4)　·　[关闭星光看手势](https://github.com/tom2566/bai-study-pet/releases/download/v4.0-preview26-cradle/Bai-P26-Unlit.mp4)

### 第一次见面

1. 退出旧版，备份 `%LOCALAPPDATA%\BaiDesktopPreview`。解压到新目录，运行 `Bai.exe`。预览版未签名。
2. 新存档默认显示经典造型。**右键小白，选第一项「星落指间 · P26」**。点星星接住它，点额头看她笑着靠过来。
3. 右键可勾选下次启动时使用此造型，也可以切回经典。关闭目光跟随后可点上身邀请。专注、安静、省电、减少动态和鼠标穿透会限制演出。

### 找对版本

| 你的目的 | 从这里开始 |
| --- | --- |
| 接手开发 | [交接文档](CODEX_HANDOFF.md) · [当前推荐清单](latest.json) · [P26 源码](https://github.com/tom2566/bai-study-pet/tree/440180d0638b1e1e02d1cb6e3923716741682619) · [源码 ZIP](https://github.com/tom2566/bai-study-pet/archive/440180d0638b1e1e02d1cb6e3923716741682619.zip) |
| 复现动画与回归 | [动作与构建](https://github.com/tom2566/bai-study-pet/blob/440180d0638b1e1e02d1cb6e3923716741682619/docs/P26.md) · [最终 CI](https://github.com/tom2566/bai-study-pet/actions/runs/52723540581) |
| 使用正式版 | [3.0 发行页](https://github.com/tom2566/bai-study-pet/releases/tag/v3.0) · 默认分支 `main` 的程序源码 |
| 找回老版本 | [P25 藏在心口的星星](https://github.com/tom2566/bai-study-pet/releases/tag/v4.0-preview25-heartstar) · [历次发行](https://github.com/tom2566/bai-study-pet/releases) · [实验分支](https://github.com/tom2566/bai-study-pet/branches/all) · [版本记录](CHANGELOG.md) |

GitHub 的 Latest 标记用于正式版。自动化工具可读取 [latest.json](latest.json) 的 `recommended.commit` 定位推荐预览版。

## 3.0 稳定版指南

按住小白拖动，滚轮调整大小。右键打开「动作与近景 → 演示全部动作」。在聊天中输入 `专注 25 分钟 看完第一章`，点倒计时可以暂停。

下面的操作、构建与存档路径适用于 main 的 3.0。P26 请看上方入口。

<p align="center"><img src="docs/tour.gif" width="416" alt="小白的坐姿、近景表情、展翼飞行、翻书和抱星入睡演示"></p>

演示由桌宠的动作代码离屏绘制。视频里的星空、标题和进度线只用于展示。日常使用时角色背景透明。

## 试试这些互动

| 想做的事 | 操作 |
| --- | --- |
| 让她看过来 | 把鼠标移到她身边，在额头停一会儿。点龙角、头发、翅膀或尾巴看看区别。 |
| 专心工作 | 在动作页选「探头近景」，或用「随大小切换」缩到 260 px 及以下。穿透后左击托盘图标即可恢复。 |
| 一起看书 | 输入 `读星图`，点击书页或输入 `翻页`。想让她休息就输入 `抱星入眠`。 |
| 去兜个圈 | 输入 `飞一圈` 或使用右键菜单。自动巡游默认关闭，计时期间不会自动起飞。 |
| 换件衣服 | 选月白机能、星轨夜航或软绒居家，也可按早晚自动换装。三套都有全身和近景。飞行与横卧动作穿月白机能装。 |
| 看学习记录 | 输入 `今日进度` 或查看「手帐」。支持每日目标、七天专注统计及计时中断恢复。 |
| 少些打扰 | 在设置页开启安静陪伴或省电模式。动作页可开启减少动态。隐藏后停止绘制，保留提醒。 |

[使用说明](使用说明.txt)　·　[构建与验证](DEVELOPMENT.md)　·　[版本记录](CHANGELOG.md)　·　[素材说明](assets/README.md)

## 构建 3.0

仓库包括完整程序源码、30 张透明 PNG 和图标。在装有 Visual Studio C++ 桌面工作负载和 Windows SDK 的 **x64 Native Tools Command Prompt** 中运行下列命令。

```bat
build.cmd
Bai.exe
```

应用程序使用 Win32 分层窗口和 GDI+，图像嵌入可执行文件。用户运行时无需 Python、Node 或模型账号。开发者可以在 Linux 上运行逻辑与渲染测试，详见开发说明。

## 3.0 数据与网络

- 默认使用本地台词和指令。没有遥测或自动下载模型。提醒仅利用本机时间与系统最后一次输入的时间间隔。
- 在线聊天由你在「模型」页主动开启。普通聊天会把角色设定、当前文字及最近至多三轮在线对话发给你填写的服务。请确认服务地址、数据处理方式和费用。
- 密钥由当前 Windows 用户的 DPAPI 保护。偏好、任务及养成数据保存在 `%LOCALAPPDATA%\BaiDesktop`。请勿在 Issue 中贴出密钥、存档或含私人内容的截图。
- 本版本为未签名的个人作品。保留系统防护，按需检查下载文件的 SHA-256 或自行编译。

## 关于项目

小白采用独立设计的角色形象。项目使用 AI 辅助编程与绘图，与 OpenAI 或其他桌宠项目无官方关联。当前未指定开源许可证，未另行授予素材商用或再分发许可。

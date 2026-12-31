<div align="center">

<img src="docs/Bai-4.0.0.png" width="100%" alt="小白伸手递来一颗星星，背后展开淡紫色的双翼">

# 小白 · 白龙娘桌面伙伴

在 Windows 桌面接一颗星星，陪自己读完一章书。
番茄钟、提醒、复习卡片和角色互动都能离线使用。

[![下载小白 4.0.0 Windows x64](https://img.shields.io/badge/下载小白_4.0.0-Windows_x64-7460b5?style=for-the-badge&logo=windows)](https://github.com/tom2566/bai-study-pet/releases/download/v4.0.0/Bai-4.0.0-Windows-x64.zip)

**[直接下载 Windows x64 完整包](https://github.com/tom2566/bai-study-pet/releases/download/v4.0.0/Bai-4.0.0-Windows-x64.zip)** · [原速演示](https://github.com/tom2566/bai-study-pet/releases/download/v4.0.0/Bai-4.0.0-Demo.mp4) · [校验文件](https://github.com/tom2566/bai-study-pet/releases/download/v4.0.0/SHA256SUMS.txt) · [更新记录](CHANGELOG.md)

</div>

## 她会把星星递给你

<table>
<tr>
<td width="50%"><img src="docs/Catch.webp" width="100%" alt="掌心接星的实际运行片段"></td>
<td>

**把鼠标慢慢移近。** 她会抬眼，展开手掌。点一下掌中的星，或者中途移开，看她怎么回应。

**想换个心情？** 点额头看她闭眼，右键选「掌心星航」看她振翼。回到经典坐姿，还可以摸头、击掌、翻书、喝咖啡。

**现在开始学习。** 在「聊聊天」输入 `专注 25 分钟 大学物理`。小白会捧起书，倒计时可以暂停，退出后也能接着来。

</td>
</tr>
</table>

![月白机能、霜雪居家、星轨夜航三套近景](docs/Wardrobe.webp)

衣橱可手动换装，也可跟随早晚变化。上图是三套探头近景。掌心接星和星航有独立的服装与动作。

## 把她放到桌面

1. 下载 [4.0.0 正式版](https://github.com/tom2566/bai-study-pet/releases/download/v4.0.0/Bai-4.0.0-Windows-x64.zip)，解压到固定目录，双击 **Bai.exe**。适用于 Windows 11 x64，无需管理员权限或模型账号。程序未签名，可在 PowerShell 运行 `Get-FileHash .\Bai-4.0.0-Windows-x64.zip` 与[发布摘要](https://github.com/tom2566/bai-study-pet/releases/download/v4.0.0/SHA256SUMS.txt)比对。
2. 按住拖动，滚轮缩放。右键小白或托盘图标打开「小白的房间」。开启穿透或找不到她时，再次运行 Bai.exe 即可唤回。
3. 在「专注与提醒」设时长，常用任务存入「星笺」。七天手帐看进度，「回忆」支持 30 天记录和间隔复习。试试输入 `/记住 一光年是什么|距离`。

**旧版升级**　先关闭原版开机启动、退出并备份旧档。4.0 在 `%LOCALAPPDATA%\BaiDesktop4` 独立保存。首次启动从 P29、P28、P27、共用预览目录和 3.0 中选择最近修改且可读的一份主档，按同一来源迁移辅助档。保留旧文件，多个版本的记录不会累加。

**数据与在线聊天**　日常互动、计时与手帐在本机完成。在线聊天可选，启用后普通对话会发送给所选服务商并可能计费。密钥使用当前 Windows 账户的 DPAPI 保护，复习卡和星笺是本机明文文件。不要在其中保存敏感资料。

[详细使用说明](使用说明.txt) · [4.0.0 发行页](https://github.com/tom2566/bai-study-pet/releases/tag/v4.0.0) · [反馈问题](https://github.com/tom2566/bai-study-pet/issues)

## 从 P29 到 4.0

掌心星航改用与接星相同的 25 格眼睑遮挡。抬臂时龙角和发际线保持完整。重新描绘托星指尖，收腕跟随肘部，前后膝踝分开运动。翼膜、裙边和尾梢在起飞时有各自的跟随节奏。

[查看 P29 与 4.0 同帧对照](docs/Bai-4.0.0-Compare.png) · [35 秒窗口录制](https://github.com/tom2566/bai-study-pet/releases/download/v4.0.0/Bai-4.0.0-Demo.mp4)

录制取自 Windows 分层窗口提交的角色像素，使用可重放的输入轨迹。背景、指针标记及字幕后期添加。开头按 386 px 档原速并排播放，之后展示星航、衣橱和阅读。部分独立姿势之间仍会直接切换。

## 原生实现与维护

C++17、Win32 分层窗口、GDI+、透明区域命中检测。默认 CPU 绘制，掌心接星可选 D3D11。80 张 PNG 内嵌在程序里，压缩只处理构建副本。保留原始贴图、离线绘制脚本及历史提交。

[构建与测试](DEVELOPMENT.md) · [源码包](https://github.com/tom2566/bai-study-pet/releases/download/v4.0.0/Bai-4.0.0-Source.zip) · [版本与归档](docs/HISTORY.md) · [发布清单](latest.json)

源码可查阅。代码及美术未统一授予 MIT，使用前请阅读 [权利说明](LICENSE) 与 [第三方组件及素材来源](THIRD_PARTY.md)。

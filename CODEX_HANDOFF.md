# 小白桌宠 · P26 开发交接

2026 年 12 月 30 日更新。当前推荐体验是 **P26「星落指间」**，Windows 11 x64，版本 4.0.0.26。[推荐清单](https://github.com/tom2566/bai-study-pet/blob/main/latest.json) · [完整程序](https://github.com/tom2566/bai-study-pet/releases/download/v4.0-preview26-cradle/Bai-4.0-P26-Cradle-Win11-x64.zip) · [对应源码](https://github.com/tom2566/bai-study-pet/tree/440180d0638b1e1e02d1cb6e3923716741682619) · [构建和复现](https://github.com/tom2566/bai-study-pet/blob/440180d0638b1e1e02d1cb6e3923716741682619/docs/P26.md)

## 下一次从这里开始

> 先读 main 上的 AGENTS.md、latest.json 和 CODEX_HANDOFF.md，检查工作区、远端分支和 recommended.commit 之后的工作。保留旧版、未提交修改和现有标签。用 386 像素、正常速度看一次接近后撤回，再看一次接星和摸头。接下来优先解决侧脸转向时的眼睑与发束遮挡，肩膀到手肘之间的体积，以及上身重心移动时腰胯和裙子的衔接。用相同输入与 P26 对照。先以正常尺寸判断观感，再用 960 像素查接缝。保留小白原来的脸、白龙角、淡紫色和安静的性格。

| 用途 | 固定入口 |
| --- | --- |
| 继续预览开发 | [exp/p26-cradle](https://github.com/tom2566/bai-study-pet/tree/exp/p26-cradle) · [`440180d0638b1e1e02d1cb6e3923716741682619`](https://github.com/tom2566/bai-study-pet/commit/440180d0638b1e1e02d1cb6e3923716741682619) |
| 已发布版本 | [v4.0-preview26-cradle](https://github.com/tom2566/bai-study-pet/releases/tag/v4.0-preview26-cradle) · [最终 CI](https://github.com/tom2566/bai-study-pet/actions/runs/52723540581) · [发布检查](https://github.com/tom2566/bai-study-pet/actions/runs/52724723288) |
| 回到 P25 | [下载](https://github.com/tom2566/bai-study-pet/releases/download/v4.0-preview25-heartstar/Bai-4.0-P25-Heartstar-Win11-x64.zip) · [对应源码](https://github.com/tom2566/bai-study-pet/tree/a7584347005c91a2f5b4b0727e184fc480d252c6) · [当时的交接](https://github.com/tom2566/bai-study-pet/blob/96b42b61549acdcabad4e9e39dfbe82fd6e04034/CODEX_HANDOFF.md) |
| 维护稳定版 | [3.0](https://github.com/tom2566/bai-study-pet/releases/tag/v3.0) · 默认分支 main 的程序源码 |

`release/p26-cradle` 仅用来发布已验证的 ZIP 和演示。它不含后续开发。推荐与正式版使用不同入口，保留所有旧标签。新实验请从确认过的开发提交另开分支。发布流程见 [cradle.yml](https://github.com/tom2566/bai-study-pet/blob/8ec8bdac5650b923f0e6460f28ab73815b1c7b4c/.github/workflows/cradle.yml)。第一次尝试读取视频时发生二进制转码错误，改为获取 Git blob 后按 Base64 解码，并逐个验证 SHA-256。下面的命令适用于新的克隆目录。

```powershell
git clone https://github.com/tom2566/bai-study-pet.git
Set-Location bai-study-pet
git status --short --branch
git branch -a
$rec = (Get-Content latest.json -Raw -Encoding utf8 | ConvertFrom-Json).recommended
git show -s --format="%H %s" $rec.commit
git log --oneline "$($rec.commit)..origin/$($rec.branch)"
```

如果分支已有新工作，先检查差异再选起点。预览分支看不到 main 上的交接文件时可以用 `git show origin/main:CODEX_HANDOFF.md`。若 Git 不可用，下载[固定源码 ZIP](https://github.com/tom2566/bai-study-pet/archive/440180d0638b1e1e02d1cb6e3923716741682619.zip)。保留本机偏好、存档和密钥，提交前核对变更范围。

## 第一次运行

退出旧版，备份 `%LOCALAPPDATA%\BaiDesktopPreview`。解压到新目录后启动 `Bai.exe`。程序未签名。新存档保留经典造型。右键选择第一项「星落指间 · P26」。沿用 P24、P25 的 starlight.dat 偏好，已勾选的用户可直接进入。右键能切回经典。若无法进入，检查专注、安静、省电、减少动态和鼠标穿透。关闭跟随后，点上身即可邀请。

- ZIP 为 90,564,824 字节，SHA-256 为 `3858a533dbb1d9d0654a4143f8bfd9a1aca1208eab8ec190ee6874624ff03a94`。
- EXE 的 SHA-256 为 `a928514f45875bc41cbb0b8c3c803cf73cdc5eb6d7f114973703d9054003aef8`。包内另有 PREVIEW.md 和使用说明.txt。
- 已匿名下载公开 ZIP，与 Actions 创建的原始文件核对。检查了 x64、嵌入版本、清单、菜单、说明和 76 个图像资源。今后只在体验确有改善、原生回归通过和下载复核完成后，同一提交更新 main 的 README、latest.json 和本文件。

## 怎么看动作

[正常速度演示](https://github.com/tom2566/bai-study-pet/releases/download/v4.0-preview26-cradle/Bai-P26.mp4) · [P25 并排对照](https://github.com/tom2566/bai-study-pet/releases/download/v4.0-preview26-cradle/Bai-P25-vs-P26.mp4) · [无光效动作](https://github.com/tom2566/bai-study-pet/releases/download/v4.0-preview26-cradle/Bai-P26-Unlit.mp4) · [静帧](https://raw.githubusercontent.com/tom2566/bai-study-pet/440180d0638b1e1e02d1cb6e3923716741682619/docs/Bai-P25-vs-P26.png)

1. 约 2.5 至 3 秒，指针离开。P26 先停一下，手指拢回，贴在心口的手晚一点落下。另可停留几秒不点击，观察她追加一次歪头邀请。
2. 第 7 秒点星。约 7.3 秒，手指弯起，金星留在掌中。随后手腕向身体收，翅膀展开，她笑着把星送到领结，再抬眼。关掉星光也能读出收指与放开的时机。
3. 约 10.2 秒摸头。这一段用较小的笑容、轻靠和摆腿回应，暂时抑制下一次递星。

对照记录中，第 210 帧两版的掌心锚点都在窗口坐标 (132, 132)。接下来一秒内，P25 的掌心最多向身体方向横移 7 像素，P26 为 33 像素。第 219 帧星心与掌心锚点间距分别约为 18 和 10 像素。这些数值取自演示脚本的输出，便于检查以后改动有没有把接星变回原地翻腕。

三段演示基于 Windows 本机编译的离屏程序，使用真实的角色绘制与点击处理，底色和指针由脚本提供。30 fps 共 368 帧。两版的接近与接星轨迹相同，摸头按每版实时头部位置定位。录像不能证明所有机器的实测帧率。发布的 MSVC 预览包由 GitHub Windows runner 另行构建并做原生窗口回归。

## 这次改了什么

| 位置 | 改动和边界 |
| --- | --- |
| tools/draw_cradle.cjs、assets/cradle.png | 根据小白原画的手腕坐标重新绘制五指和掌面。三组主姿势、25 格动作图集，资源号 176。无需外部绘画软件即可构建。 |
| src/star_layers.h、src/star_gpu.cpp | 透明像素滤波、窄腕部拼接、相邻手型采样。D3D11 同步更新动态手掌和面部矩形。 |
| src/stargift.h | 指节收拢时机、手腕与肘转角、接星落势、眼神、眼睑、笑口、摸头、等待与撤回。翼尖和膜面错峰跟随，尾尖与裙摆稍后回稳。 |
| src/moonlight.h | 手与领结驱动星轨，摸头抑制重复邀请，光效单独关闭。CPU 为默认。退出其他实例后可在 PowerShell 中设 `$env:BAI_STARS_D3D='1'` 再启动，实验只适用于接星。 |
| tests、tools/cradle_reel.cjs | Windows 离屏原始帧、演示封装、持续悬停、重复点击与网格检查。完整命令见 [P26.md](https://github.com/tom2566/bai-study-pet/blob/440180d0638b1e1e02d1cb6e3923716741682619/docs/P26.md)。 |

## 验证与判断

[Windows 日志](https://github.com/tom2566/bai-study-pet/actions/runs/52723540581/job/163175032707) 覆盖 PE 版本及运行标题、透明窗口、接星命中与释放、切回经典、两次重启偏好、飞行、停靠、换装、记忆、专注和退出。[输入回归](https://github.com/tom2566/bai-study-pet/actions/runs/52723540581/job/163175032603) 在 140、260、386、580、960 像素检查接近、反向、中断、复点、关闭跟随、拖动、模式切换与资源释放。386 像素额外测试等待邀请。486 组姿势下托星袖的 979,776 个三角形含透明边缘，反向数为 0，最小行列式 23.020。该结果只适用于抽样范围内的托星袖。

| 高度 | CPU 中位 | 默认 D3D11 含读回 | WARP 含读回 | 默认设备最大有效区通道平均绝对差 | 最多命中差异像素 |
| --- | --- | --- | --- | --- | --- |
| 386 px | 3.644 ms | 3.263 ms | 3.290 ms | 0.1495 | 8 |
| 960 px | 14.026 ms | 8.547 ms | 8.571 ms | 0.1358 | 28 |

各档预热后取 29 帧。CPU 一列为默认设备对照组，另跑的 WARP 对照组 CPU 为 3.556 和 13.925 ms。含角色、光效、命中和读回，不含初始化、窗口提交或显示器延迟。两个设备均报告 1414/008c，不能外推真实独显的性能和耗电。

按默认尺寸看，P26 让“犹豫、接住、回应摸头”有了三种不同的动作。这是推荐它替代 P25 的理由。27/30 仍是目标，本次没有独立盲评。托星手仍是有限角度的手型，另一只手仍主要靠变形。局部发束、肩、腰胯和大腿与原画共享网格。其他服装、飞行和读书保留原有动作。真实多屏、跨 DPI、独显和长时待机仍需实机验证。

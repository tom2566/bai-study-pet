# 小白桌宠 · Codex 接手指南

**本次交接基线为 P25「藏在心口的星星」**，Windows 11 x64，4.0.0.25。交接日期 2026 年 12 月 30 日。

[当前推荐清单](https://github.com/tom2566/bai-study-pet/blob/main/latest.json) · [交接时的源码](https://github.com/tom2566/bai-study-pet/tree/a7584347005c91a2f5b4b0727e184fc480d252c6) · [下载完整程序](https://github.com/tom2566/bai-study-pet/releases/download/v4.0-preview25-heartstar/Bai-4.0-P25-Heartstar-Win11-x64.zip) · [P25 画面对照](https://github.com/tom2566/bai-study-pet/blob/a7584347005c91a2f5b4b0727e184fc480d252c6/docs/Bai-P25.png)

## 把这段发给新会话

> 接手 tom2566/bai-study-pet。先检查 git status、远端分支和 main 上的 latest.json、CODEX_HANDOFF.md。按 recommended.commit 找到已验收预览版，同时排查是否有后续未发布工作。保护本地改动和旧标签。先用 386 像素看实际演示，复现接近、取消、接星、摸头、复位。首要目标是脸、手和全身动作的艺术表现。下一轮先做托星手的半收与轻拢，两种关键手型要能看出手指关节和腕部受力。先做可运行的样片，正常速度比较，验收后再扩展。交付原生 Windows 包、同条件对照、真实测试记录、提交号和遗留问题。未经要求不覆盖稳定版。

## 找对工作目录

默认分支 main 保留 3.0 稳定源码。项目的预览版另有开发分支。切换分支后 main 上的交接文件可能看不到，可用 `git show origin/main:CODEX_HANDOFF.md` 回看。以下命令适用于装有 Git 的 PowerShell，在新的空目录中执行。

```powershell
git clone https://github.com/tom2566/bai-study-pet.git
Set-Location bai-study-pet
git status --short --branch
git branch -a
$rec = (Get-Content -Raw -Encoding utf8 latest.json | ConvertFrom-Json).recommended
git show -s --format="%H %s" $rec.commit
git log --oneline -5 "origin/$($rec.branch)"
```

如果分支比推荐提交更新，先比较改动。已有工作区可单独创建 worktree，不要重置或清理现有文件。下面的命令适用于确认从推荐提交开始、并且分支名和目录均未被占用的情况。

```powershell
git worktree add -b exp/heartstar-next ../bai-next $rec.commit
Set-Location ../bai-next
git rev-parse HEAD
```

在 x64 Native Tools 命令行进入新目录运行 `build.cmd`。无 Git 访问时可下载[固定源码包](https://github.com/tom2566/bai-study-pet/archive/a7584347005c91a2f5b4b0727e184fc480d252c6.zip)。没有实机时按 [P25 复现文档](https://github.com/tom2566/bai-study-pet/blob/a7584347005c91a2f5b4b0727e184fc480d252c6/docs/P25.md) 跑离屏演示。若使用外部中转服务，只提供公开仓库链接和本文件。请把个人密钥、会话令牌、真实存档和聊天记录留在本机。

## 如何维护版本入口

1. 新实验先在独立分支验证。检查 Windows 工作流的分支触发范围和打包条件。保留已发布标签和 main 稳定版。
2. 只有在体验确实胜出、原生包通过回归、Release 文件可下载且摘要核对无误后，才更新推荐。即使 P26 已有代码，也不自动取代 P25。
3. 同一个文档提交更新 main 的 latest.json、README 首屏与 CODEX_HANDOFF.md。推荐版由 recommended 指定，正式版由 stable 指定。避免使用有期限的 Actions 下载地址作为首页主链接。
4. 用未登录用户视角检查下载入口，确认解压后的版本、首次进入方式、源码提交、回滚入口一致。旧发行保留在 Releases，旧实验保留在 Branches。

## 先看她在等什么

把鼠标移到小白身边，等她把一只手放到心口。第一次移开，留意手和头停顿的先后。第二次点金星，观察她抬起的手、靴子、笑容以及领口的落点。第一次启动是经典造型，需右键选择 P25。

仓库内的截图和演示生成程序可直接使用。对应的 P24 对照基线是 `c235ba95f5d529a15892ea13536326d4d8a66a22`。将 P25 的 tests/starlight_take.cpp 复制到 P24 的测试目录并分别构建，可获得同轨迹回放。不要直接从 release/p25-heartstar 维护开发代码，它只用于发布。

## 如何运行

先完全退出旧版。旧版和预览版共用 %LOCALAPPDATA%\\BaiDesktopPreview，建议先备份。把 Bai-4.0-P25-Heartstar-Win11-x64.zip 单独解压，运行 Bai.exe。首次仍是经典造型，右键小白选择第一项「藏在心口的星星 · P25」。若程序不进入演出，检查专注、安静、省电、减少动态和鼠标穿透。关闭目光跟随后，可点上身邀请。右键可回经典，默认造型的偏好沿用 P24 的 starlight.dat。

程序未签名。包大小为 90,347,886 字节，含 Bai.exe、PREVIEW.md 和使用说明.txt。以下摘要与 GitHub 原始构建产物一致。

- ZIP SHA-256 为 `160892f38d45ff8194f0194dc5a473afe776299cd9fed5815d4ac225d96d22a9`
- EXE SHA-256 为 `4a633d384731fc893ba5731fdb1c8c5d1305157eec07914589dd7c50a6749a86`

## 哪些变化能接着用

| 位置 | 本轮实际改动 |
| --- | --- |
| src/star_layers.h | 从原画沿手指与袖缘切出第二只前臂，另备柔和投影。两侧膝盖、脚踝和小腿有独立旋转。袖口、手腕、手指按不同时间发力。 |
| 资源 174、175 | 三张以小白原画为参考的生成式美术稿，分别补齐裙面、笑眼和嘴角、腿后的衬裙。只打包需要的局部，总计 705,301 字节。tools/pack_starlight.sh 展示裁切方法。构建用的两张 PNG 已在仓库。 |
| src/stargift.h | 接近时先看掌心，另一只手抬到心口。中途离开有短暂停顿，回落时手和头错开。笑眼过渡先对齐睫毛。 |
| src/moonlight.h | 按层画翼尾、人物、远近小腿、托星袖、投影和抬手袖。接星后按当前的手和领结位置算弧线，移动中的光效不扩张命中区域。 |
| src/star_gpu.cpp、src/star_gpu.h | 复用角色几何与图集，独立的 D3D11 纹理三角形绘制，读回透明 BGRA，沿用窗口与交互。发生设备错误时同一帧回退 CPU。 |
| tests/stargift.cpp、tests/star_gpu.cpp、tests/starlight_take.cpp | 分别覆盖交互和靴长、D3D 对照和耗时、正常速度的同轨迹演示。Windows 的实际命中验证在 tests/windows-smoke.ps1。 |

## 验证边界

[最终 CI](https://github.com/tom2566/bai-study-pet/actions/runs/52683910152) 的四组检查通过。Windows 云端使用 MSVC x64 构建并核对 PE 版本和启动标题。已检测接近、原生窗口命中、点击释放、恢复窗口边界、保持偏好后重启、再次启动回经典、P23 起降与停靠、换装和专注等路径。下载后复核了压缩包、EXE 架构、说明文件和 75 份 RCDATA 图像，均与对应源码内容一致。独立的离屏交互测试在 140、260、386、580、960 像素通过，覆盖中断、快速复点、关闭跟随、拖动、切换和资源释放。

### 渲染测量

| 角色高度 | CPU 中位 | D3D11 默认设备含读回 | WARP 含读回 |
| --- | ---: | ---: | ---: |
| 386 px | 3.553 ms | 3.520 ms | 3.567 ms |
| 960 px | 14.964 ms | 9.954 ms | 9.754 ms |

同一原生 CI，默认设备与 CPU 对照，每档预热后取 29 帧。WARP 单独跑了一组，CPU 对照为 3.602 和 14.949 ms。耗时包括角色绘制、像素读回、命中与光效，不含设备初始化、窗口提交和显示器延迟。默认设备和 WARP 都报告 1414/008c。只能推断这台云端机器的结果，不能用于承诺独显、省电或长时间表现。

D3D11 对 CPU 的有效区域最大逐帧通道平均绝对差为 0.1522 和 0.1390，个别通道最大差 5 和 23。以 alpha 大于 40 比较，单帧最多 8 和 27 个像素的分类不同。CPU 仍为默认。试验时先退出旧实例，用 PowerShell 在解压目录运行以下命令。该开关只影响 P25 接星场景。

```powershell
$env:BAI_STARS_D3D = '1'
Start-Process -FilePath .\\Bai.exe
Remove-Item Env:BAI_STARS_D3D
```

### 还没解决的细节

- 托星手沿用原手势。袖口接缝的透明边缘仍有局部网格翻面。诊断副本剔除非翼尾反向三角形后，同输入的 386 像素回放有 2 帧各差 1 个像素，最大单通道差 8。最高差值在第 229 帧，画面坐标约为 (128, 165)。这是诊断差值，不能推断所有 DPI 都没有问题。
- 腰胯、大腿、上臂衔接、部分头发仍在共同网格上。手腕和手指可局部弯曲，不能完整转到另一面。其他服装、飞行、读书未套用新分层。
- 未做真实多显示器、不同 DPI 切换、独显和整晚耗电测试。不要从离屏视频的 30 fps 推断所有电脑的帧率。

## 下一轮建议

先在新分支做一段「她把星星轻轻拢住，抬眼确认你还在」的无光效样片。先补托星手半收与合掌两张匹配原画的手型，画出拇指根、掌心内侧和被袖口挡住的腕部，再做肩、肘、腕的受力变化。优先修复袖口翻面，手型需要真正画出侧面。保留原脸、眉眼间距、白龙角和淡紫色。播放两遍，一次接星，一次途中抽走鼠标。盲看 386 像素、正常速度能读出两种情绪后再决定是否推广。保留 P25 稳定样片，勿覆盖旧标签或擅自更改默认发布分支。

# 小白 · 资源来源与第三方组件

## 授权现状

本项目公开源码，便于查阅、核对版本和反馈问题。P29 的 [项目说明](https://github.com/tom2566/bai-study-pet/blob/174f4e7d0f20210c7345f6ee15bf791089e72a5e/README.md) 记载了 AI 辅助编程和绘图，也明确写明当时未指定开源许可证。本次核查没有找到覆盖全部历史代码的再许可依据，因此没有将其改为 MIT。法律、平台条款和已有授权分别适用。

角色设定、图标、立绘、分层素材、表情与动作图集、演示图和视频的权利归各自权利人。项目未另行授予单独提取、商用或再分发这些素材的许可。涉及改编、商业发行或复用时，请先核实相应素材的权利范围并取得必要授权。可通过[仓库议题](https://github.com/tom2566/bai-study-pet/issues)列出文件路径、版本和拟用范围进行咨询，请勿在公开议题中附上私人凭证。

## 美术与声音

下表按 [P29 资源表](https://github.com/tom2566/bai-study-pet/blob/174f4e7d0f20210c7345f6ee15bf791089e72a5e/app.rc) 追溯进入 4.0 的素材。资源编号表示贴图在程序中的位置。原画、脚本及历史演示的出处说明可用来复核制作过程，不能替代单项授权证明。

| 资源 | 用途与来源 |
| --- | --- |
| 101–134、Bai.ico | 三套经典服装、近景、阅读、睡眠、飞行和手势。项目原有的[美术记录](https://github.com/tom2566/bai-study-pet/blob/174f4e7d0f20210c7345f6ee15bf791089e72a5e/assets/README.md)记载使用了 AI 辅助绘图。P29 更新了三套探头近景。 |
| 135–151 | 伸手与环飞的手臂和全身图块。见 [P21 制作记录](https://github.com/tom2566/bai-study-pet/blob/174f4e7d0f20210c7345f6ee15bf791089e72a5e/docs/P21_AUTHORED_MOTION.md)。 |
| 152–171 | 月光来信的底图和逐帧图集。见 [Atelier 复现资料](https://github.com/tom2566/bai-study-pet/tree/174f4e7d0f20210c7345f6ee15bf791089e72a5e/artwork/atelier_a)。部分高分辨率参考图由项目方另存。 |
| 172–176 | 掌心星航的人物和翼尾、递星时的裙面、表情和内衬，以及按指节绘制的手型图集。见 [P25](https://github.com/tom2566/bai-study-pet/blob/174f4e7d0f20210c7345f6ee15bf791089e72a5e/docs/P25.md) 和 [P26](https://github.com/tom2566/bai-study-pet/blob/174f4e7d0f20210c7345f6ee15bf791089e72a5e/docs/P26.md)。 |
| 177–180 | 在本项目原图上配准的眼睑、外裙和双腿。见 `tools/lilt_lids.py`、`tools/lilt_seat.py` 和 [P29 修改记录](https://github.com/tom2566/bai-study-pet/commit/174f4e7d0f20210c7345f6ee15bf791089e72a5e)。 |

P29 资源表没有音频条目。对该版本仓库中 12 段 MP4 的检查未发现音轨。检查未覆盖仓库以外的早期制作文件。历史技术调研引用了 Live2D 和 VPet 的公开资料，应用使用本项目的 C++ 绘制代码，未发现随包提供的 Cubism Core 或 VPet 动画。

## 运行环境和工具

| 范围 | 组件与用途 |
| --- | --- |
| Windows | Win32、GDI/GDI+、Shell、COM、WinHTTP、系统数据保护服务以及可选的 Direct3D 11 和着色器编译器来自 Windows。界面调用系统字体，项目没有随包提供字体文件。 |
| 原生构建 | 标准构建使用 Microsoft Visual C++ 与 Windows SDK，`/MT` 静态链接运行库。工具与可再发行组件适用相应版本的 [Microsoft 许可条款](https://visualstudio.microsoft.com/license-terms/)。本地 CPU 和 GPU 构建也支持 [Zig](https://ziglang.org/)。 |
| 贴图与校准 | 部分离线脚本使用 [Python](https://docs.python.org/3/license.html)、[Pillow](https://pillow.readthedocs.io/en/stable/about.html#license)、[NumPy](https://numpy.org/doc/stable/license.html)、[SciPy](https://github.com/scipy/scipy/blob/main/LICENSE.txt)、[OpenCV](https://opencv.org/license/)、[Node.js](https://github.com/nodejs/node/blob/main/LICENSE) 和 [@napi-rs/canvas](https://github.com/Brooooooklyn/canvas)。 |
| 测试与演示 | Linux 离屏测试使用 [Cairo](https://www.cairographics.org/) 读取位图。部分演示由 [FFmpeg](https://ffmpeg.org/legal.html) 封装，具体许可取决于所用构建及其选项。 |

用户运行桌宠无需安装上述绘图、测试或视频工具。其名称和链接仅用于识别依赖，第三方软件和服务继续适用各自的许可及使用条款。

## 新增素材的维护要求

请随提交记录原始文件、来源、制作者、适用条款、权利范围和衍生步骤。保留原图、生成记录和必要的授权凭证，公开文档中仅放可公开的信息。若未来采用代码许可证，应先核实各项代码贡献的许可范围，并明确列出独立处理的角色资源、媒体和第三方组件。

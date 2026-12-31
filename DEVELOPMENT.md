# 开发与验证

以 `main` 为集成主线。修复用 `fix/主题`，特性用 `feat/主题`，候选验证用 `rc/主.次.修订`。正式标签 `v主.次.修订` 指向通过验收的提交。测试包不能覆盖已发布附件。预发行标签增加 `-rc.序号`，在 GitHub 标为 prerelease。

## Windows 11 x64

在装有 C++ 工作负载和 Windows SDK 的 Visual Studio x64 Native Tools 命令行中运行以下命令。发布构建使用 Python 3.10+ 和 Pillow 压缩资源，日常调试可不设置 BAI_PACK。

```bat
python -m pip install Pillow
set BAI_PACK=1
build.cmd
```

也可以在 PowerShell 用 Zig 0.14.1 构建。去掉 -Gpu 可编译纯 CPU 版本，去掉 -Pack 可直接嵌入原图。

```powershell
.\build-zig.ps1 -Zig zig.exe -Python python -Pack -Gpu
python tests/version_contract.py
.\tests\windows-release.ps1 -Exe .\Bai.exe -CheckMigration -Seconds 60
```

版本唯一入口为 `src/version.h`。正式构建的第四段必须为 0。生成器写入 obj 下的 VERSIONINFO 和清单，并回读 EXE 验证 x64、中文名称、版本及正式标志。运行无需 Python 或 VC 运行库安装器。

## 源码导航

| 路径 | 职责 |
| --- | --- |
| src/bai.cpp、desktop.h、panel.h | 消息、透明窗口、房间与本地设置 |
| src/migrate.h | 缺少新主档时，按时间和结构选择一个旧目录，以临时文件提交，不改旧文件 |
| src/moonlight.h、stargift.h、star_layers.h | 宽窗口、分层网格、眼睑、接星轨迹与下肢关节 |
| src/star_gpu.cpp | 可选 D3D11 栅格化及回读，启动前设 BAI_STARS_D3D=1 才启用，失败回到 CPU |
| assets、artwork、app.rc | 运行贴图、创作资料、资源 ID 映射 |
| tools、tests | 离线绘制、打包、原生及离屏回归 |
| docs | 实际画面、版本索引和历史实验记录 |

### 素材边界

80 张 PNG 由资源表注册。压缩脚本只在 obj/packed 生成副本与 obj/packed.json 清单，检查尺寸、像素与透明度，仅允许清空完全透明像素的隐藏颜色。签名元数据留在原文件。新增服装先记录原稿来源、衣服 ID、姿势覆盖、图集尺寸和锚点，随后更新映射与测试。不要直接删掉看似重复的全帧页。

外部资源包可沿用资源 ID 和版本清单，在解码入口核对格式、尺寸、摘要和授权，缺少资源时回到内嵌包。本版保持单 EXE，尚未加载外部换装包。独立资源会增加下载、缓存和兼容性管理成本。

## 验收与发布

- 将窗口测试放到没有其他 Bai 4 实例的会话运行。脚本仅操作测试进程、在临时 LOCALAPPDATA 下启动，检查透明区域、换装、星航、滚轮、计时和写入失败。拖动测试用私有指针，布局输入覆盖 96、120、144、192 DPI。
- 以 Windows 分层窗口 386 px 档原速检查接近、撤回、递星、点击和摸头，再看飞行抬臂和闭眼。850 px 档查边缘，核对三套衣服、读书和咖啡。录制器为 tests/window_take.cpp 与 tests/release_take.cpp，使用同一 obj/bai.res，链接程序的 Win32 库及 winmm。输出预乘 BGRA，标准错误第一行为宽高，后续为每帧定位和时间。
- 默认 CPU 跳过空透明区。硬件路径只用于接星，独显唤醒和回读成本因机器而异。核对 WARP 和默认设备的画面与命中差异。实际跨屏、长期运行和网络服务单独记录。
- 在候选分支运行 [校验流程](.github/workflows/windows.yml)，核对 Linux 与 Windows 结果和 MSVC 包。将同一棵源码树合入 main，用通过校验的构建产物制作发布包。验证标签尚不存在，附源码、演示、对比、说明和 SHA-256 文件。正式 Release 标记 Latest，回下载校验并在独立目录运行。
- 发布时同步 README、CHANGELOG、latest.json 与 CODEX_HANDOFF.md。退役分支先核对 SHA、归档并回读，分支前进则暂停清理。旧版本通过 [历史索引](docs/HISTORY.md) 还原。

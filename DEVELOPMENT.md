# 开发与验证

## Windows 原生构建

在有 Windows SDK 的 x64 Native Tools Command Prompt 中运行 `build.cmd`。此路径用 MSVC、资源编译器与系统导入库生成带应用清单、图标和全部角色图像的 GUI 程序。

`tests/windows-smoke.ps1` 供干净的 Windows 测试账户或 CI 使用。它先检查没有既有桌宠，给子进程指定临时配置目录，检查分层窗口、动作页、姿势切换、保存和正常退出。不要在有其他实例运行时测试。工作流只请求仓库内容读取权限。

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
- 如需刷新仓库封面和演示图，先完成预览，再运行 `bash tests/media.sh`。

## 结构

| 文件 | 职责 |
| --- | --- |
| src/bai.cpp | 入口、托盘、消息、定时和演示流程 |
| src/desktop.h | 透明窗口、缓存、角色切换和保存 |
| src/direction.h | 姿势选择、屏幕内路径、视图转换和热点 |
| src/animation.h · motion.h · performance.h | 指针响应、坐姿动作、表情图层、翻页和飞行动画 |
| src/panel.h · badge.h | 七页控制面板和独立的计时浮窗 |
| src/core.h · journal.h · commands.h | 本地互动、专注、好感度、指令和七天记录 |
| src/network.h · json.h · win.h | WinHTTP、系统接口声明与 JSON 处理 |

## 兼容与渲染

继续沿用 2.0 的 profile.dat 和 1.0 的 3432 字节前缀。新的视图、巡游和减少动态选项单独保存在 16 字节的 appearance.dat 中。异常主存档会触发临时模式。飞行轨迹不会写入角色的常驻位置。一个账户内的不同版本共用单实例锁。

日常最多缓存四张按当前画布缩放的纹理。飞行时只解码一次图集，用四个姿势配合路径、转向与缩放。切换画幅会释放上个画幅的缓存。读书时把翻页的手、书和眼睛分别合成，三种近景服饰共用表情局部。动画使用位图关键帧和程序合成，项目不含模型权重或 Live2D 工程。

## 本次验证范围

已在 Linux 上完成交叉构建、模拟交互和多尺寸渲染检查。初次发布前尚未在 Windows 11 真机、真实多显示器及在线模型服务上验证。Windows CI 检查结果请以仓库的实际执行记录为准。

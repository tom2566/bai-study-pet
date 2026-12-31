# 小白 4.0.0 开发交接

开发主线为 main，稳定版用 `git rev-parse v4.0.0^{commit}` 定位。P29 是本次美术基线，历史分支见 [版本索引](docs/HISTORY.md)。[构建与验证](DEVELOPMENT.md) · [下载](https://github.com/tom2566/bai-study-pet/releases/tag/v4.0.0)

新的存档在 `%LOCALAPPDATA%\BaiDesktop4`。测试用临时目录。不要提交存档、日志或模型密钥。旧版测试需先确认窗口类和注册表值。桌宠在线模型与开发工具的模型各自独立。

后续优先检查真实多屏跨 DPI、长时间睡眠恢复、独立立绘切换停顿和模型服务兼容性。不要把布局参数测试写成物理多屏实测。外部资源包仍在设计阶段。授权现状见 [第三方声明](THIRD_PARTY.md)。

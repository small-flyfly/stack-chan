# Copilot / AI 助手 使用说明（简明）

目标：让 AI 编码代理快速理解本仓库的结构、关键工作流、约定和可执行命令，便于安全、准确地修改代码并提出可操作的补丁。

1. 项目“大局观”（高阶组件）
- 三个主要子项目：
  - `app/`：iOS（SwiftUI）客户端，Xcode 工程在 `app/StackChan/StackChan.xcodeproj`。
  - `firmware/`：运行在 ESP32-S3 的固件，基于 ESP-IDF（C/C++、CMake）。主要源码在 `firmware/main/` 下。
  - `server/`：Go 后端（API、设备交互），入口为 `server/main.go`。

2. 典型开发/构建流程（必须精确执行）
- 固件：在 `firmware/` 目录下先拉取组件，然后使用 ESP-IDF 工具链。
  - 拉取依赖：`python3 ./fetch_repos.py`
  - 环境：使用 ESP-IDF v5.5.1（在 `firmware/README.md` 中指定）并激活 idf 环境。
  - 构建：`idf.py build`
  - 烧录：`idf.py flash`

- iOS 客户端：在 macOS 上使用 Xcode 打开 `app/StackChan/StackChan.xcodeproj`。
  - 在运行前，需在 `app/StackChan/Network/Urls.swift` 中把 `url` 修改为运行服务器的 IP（示例位于该文件）。
  - 配置签名（Signing & Capabilities）以在真机上运行。

- Server：在 `server/` 目录下
  - 安装依赖：`go mod download`
  - 构建：`go build -o StackChan main.go`
  - 运行：`./StackChan` 或 `StackChan.exe`（Windows）

3. 项目约定与注意事项（可被自动化工具依赖）
- 固件使用 `components/` 与 `managed_components/` 来组织第三方/外部组件：不要直接修改 `managed_components/` 中的第三方源，除非在补丁中明确说明并同步 upstream。
- 固件的高层模块示例：`firmware/main/stackchan/animation/animation.cpp`（表情、动作逻辑），`firmware/main/main.cpp`（程序入口）。
- 网络端点配置由客户端硬编码基础 URL（见 `app/StackChan/Network/Urls.swift`），修改服务器或移动端功能时请同时考虑此处设置。
- 升级/分区：参见 `firmware/xiaozhi-esp32/partitions/` 与 `xiaozhi-esp32/README.md`（注意 v1/v2 分区不兼容的说明）。

4. 交互与集成点（AI 需要优先检查的文件）
- iOS ↔ Server：`app/StackChan/Network/Urls.swift`, `server/api/`（API 实现）
- Firmware ↔ Server/Cloud：固件通过 Wi-Fi 与 server 通信（查看 `firmware/main/` 内的网络与协议实现）
- 硬件相关：驱动和组件在 `managed_components/` 与 `components/`，例如 LCD、摄像头、按键等。

5. 代码风格与 PR 要点（简短、可执行）
- 修改固件时：优先在 `firmware/main/` 的文件内做小范围改动并在 commit message 中说明 target board/IDF 版本。
- 如果改动会影响运行时配置（IP、端口、feature flags），请同时更新 `app/StackChan/Network/Urls.swift` 或在补丁描述中注明需要的手动步骤。

6. 示例：常见任务与关键参考文件
- 更改客户端后端地址：编辑 `app/StackChan/Network/Urls.swift`。
- 添加固件表情/动画：查看并修改 `firmware/main/stackchan/animation/animation.cpp` 与伴随的资源。
- 服务端路由/模型变更：参考 `server/main.go` 及 `server/internal/` 下的实现。

7. 额外说明
- 测试：仓库内无统一自动化测试框架；在修改后尽量在对应环境（Xcode、ESP-IDF、Go）本地验证。
- 构建环境：固件需要 ESP-IDF 环境（`idf.py` 可用）；iOS 相关需要 macOS + Xcode；server 需要 Go 1.24+。

如果以上某处不明确或需要我把某个子模块（例如 `firmware/main/stackchan`）的详细指南展开为进一步的操作步骤，请指出要优先补充的部分。

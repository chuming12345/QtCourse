# 实验4 多线程网络聊天室（Qt5 / C++）

## 功能
- C/S 模型：服务器 `ChatServer` + 客户端 `ChatClient`（subdirs 工程）。
- 客户端消息广播到全部成员；私聊（选做）由服务器中转。
- 每客户端一个工作线程：`QThread` + `moveToThread(ClientWorker)`。
- `QSemaphore` 限制并发 30；`QMutex` 保护共享用户表；`QThreadPool` 异步写日志。
- JSON 协议（行分隔，\\n 解决 TCP 粘包）。

## JSON 协议
| 方向 | type | 字段 |
|---|---|---|
| C→S | login | user |
| S→C | login_ack | user |
| C→S | chat | to(all/昵称), text |
| S→C | chat / private | from, to, text, time |
| S→C | system | text |
| S→C | users | users[] |

## 编译运行
1. Qt Creator 打开 `ChatRoom.pro`，选 Qt 5.15.2 MinGW 构建。
2. 先运行 `ChatServer`，点“启动服务器”（默认 8888）。
3. 运行多个 `ChatClient`，填昵称连接；双击在线用户可私聊。
4. 辅助调试：`ChatServer.exe --auto --port 8888` 可命令行自动启动监听。

## 测试（参考模型协议一致性验证，7 项全通过）
3 客户端在线用户列表一致、广播不重复不遗漏、私聊隔离、异常断开后列表一致且服务器存活。
完整 GUI 端到端测试请按实验报告“测试结果”录屏。

## AI 辅助开发过程
- 问题：多客户端广播时如何避免重复/遗漏、如何保证界面不卡死。
- 提示词：给出一个 Qt5 QTcpServer + QThread 多客户端聊天室，用 JSON 行分隔通信。
- AI 方案：每连接一线程 + 服务器集中广播。
- 验证：编译 + 参考模型并发测试（广播/私聊/断线）。
- 发现的问题与修改：① 必须 \n 分帧解决粘包；② socket 必须在所属线程创建；
  ③ 共享用户表加锁；④ 异常断开要归还信号量并广播用户列表。

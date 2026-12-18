# 多客户端聊天室（实验四）

Qt 6 + QTcpServer/QTcpSocket 实现的多线程聊天室，对应《Qt 应用程序开发》实验四
“多线程程序设计”。工程为 **subdirs 项目**，包含公共协议库、服务器和客户端三个子工程。

## 功能

- 客户端/服务器模型，支持 3 个及以上客户端同时在线
- 广播消息：服务器把消息转发给所有在线用户，发送者也会收到服务器回显，消息不重复、不遗漏
- 私聊（选做）：通过服务器中转，发送方与接收方都能看到，第三方看不到
- 登录校验：昵称唯一、长度与空白字符检查，重复昵称会被拒绝
- 用户列表：加入/退出/异常断开后由服务器广播权威列表，所有客户端保持一致
- 异常处理：服务器未启动/拒绝连接、服务器关闭、客户端进程被强制结束、数据库无
- 界面响应：网络读写全部在子线程完成，主线程只负责界面刷新
- 服务器日志：同时显示在界面和写入 `server.log`，包含线程名与完整 JSON
- 界面顶部与底部显示开发者：陈文灏 2024414290304

## 工程结构

```
exp4_chat/
├─ chat.pro                  # TEMPLATE = subdirs
├─ chatcommon/               # 公共静态库：JSON 行协议与拆包器
│  ├─ chatprotocol.h/.cpp
│  └─ chatcommon.pro
├─ chatserver/               # 服务器
│  ├─ main.cpp
│  ├─ serverwindow.h/.cpp    # 界面：启动/停止、在线用户、日志
│  ├─ chatserver.h/.cpp      # 主线程逻辑：用户表、广播、私聊、JSON 分发
│  ├─ clientsession.h/.cpp   # 每个客户端一个对象 + 一个 QThread
│  ├─ logthread.h/.cpp       # 继承 QThread 的日志线程，QSemaphore 队列
│  └─ chatserver.pro
├─ chatclient/               # 客户端
│  ├─ main.cpp
│  ├─ clientwindow.h/.cpp    # 登录页 + 聊天页
│  ├─ chatclient.h/.cpp      # 工作对象 moveToThread，负责套接字收发
│  └─ chatclient.pro
├─ icons/
├─ screenshots/
└─ docs/
```

## 线程模型

| 线程 | 负责的任务 | 与其他线程的通信 |
|------|-----------|------------------|
| 服务器 UI 主线程 | QTcpServer 监听、用户表、广播/私聊分发、界面刷新 | 通过队列信号接收会话线程的 JSON；通过 `QMetaObject::invokeMethod` 让会话线程发送数据 |
| ClientSession 线程（每个连接一个） | 创建并读写属于该连接的 QTcpSocket，按行拆 JSON | `jsonReceived` / `disconnected` / `failed` 信号；`sendObject` / `closeSession` 槽 |
| LogThread（继承 QThread） | 从队列取日志，写 `server.log` 并通知界面 | `post()` 由任意线程调用，`QSemaphore` 计数，`lineWritten` 信号回 UI |
| 客户端 ChatClient 线程 | QTcpSocket 连接、登录、收发 JSON、自动超时 | `loginSucceeded` / `messageReceived` 等信号；连接/发送槽由主线程队列调用 |

用户表只在服务器主线程访问，因此无需加锁；每个套接字只在其所属线程读写；
线程之间不共享可变对象，所有跨线程调用都通过队列连接完成。

## 通信协议

一条 JSON 占一行（Compact JSON + `\n`），`Chat::JsonLineParser` 维护缓冲区处理粘包/半包，
单行超过 256KB 会被断开，避免内存被恶意数据撑大。

| type | 方向 | 字段 |
|------|------|------|
| login | C→S | username |
| login_ok / login_fail | S→C | username,userlist / reason |
| userlist | S→C | userlist |
| message | C↔S | sender,text（广播） |
| private | C↔S | sender,target,text |
| error | S→C | text |
| logout | C→S | — |
| server_shutdown | S→C | — |

## 构建与运行

要求 Qt 6（Widgets + Network 模块）与 MinGW/MSVC。

```bash
qmake chat.pro
mingw32-make -j8
```

生成：

- `chatserver/release/chatserver.exe`
- `chatclient/release/chatclient.exe`

运行顺序：

1. 启动 `chatserver.exe`，点击“启动服务器”（默认端口 8888）；
2. 启动多个 `chatclient.exe`，IP 填 127.0.0.1，端口 8888，昵称分别填 wliu、wliu1、wliu2；
3. 在底部选择“所有人（广播）”或某个在线用户（私聊），输入消息发送；
4. 服务器日志保存在 `chatserver.exe` 同目录的 `server.log`。

## 已完成的测试

- 3 个客户端同时在线，用户列表一致
- 广播消息：3 个客户端都能看到，且每人只看到一次
- 私聊：发送方、接收方可见，第三方不可见
- 连续快速发送 8 条消息：每条在接收端只出现一次
- 客户端主动退出：列表从 3 人变为 2 人，系统消息提示
- 客户端进程被强制结束：服务器记录“异常断开”，列表从 2 人变为 1 人，服务器不崩溃
- 停止服务器：客户端提示“服务器已关闭”并回到登录页
- 服务器未启动时登录：提示“服务器未启动或拒绝连接”
- 服务器重启后重新登录成功
- 重复昵称被拒绝

运行截图见 `screenshots/`，录屏脚本见 `docs/实验四录屏操作指南.md`。

## 开发者

陈文灏 2024414290304

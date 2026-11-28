# 合账 Ledger（实验三实现）

多人共享记账系统的 C++ 服务端 + Python Tkinter 桌面客户端。设计来自实验一的需求分析与实验二的 UML，实现采用客户端-服务器结构：

```
┌────────────────────┐        TCP + JSON Lines        ┌──────────────────────────┐
│ Python Tkinter GUI │  ───────────────────────────▶  │ C++17/20 服务端           │
│ 多进程客户端        │  ◀───────────────────────────  │ 每连接一个线程 + SQLite WAL│
└────────────────────┘                                └──────────────────────────┘
```

## 目录

```
code/
├── CMakeLists.txt
├── server/
│   ├── include/ledger/       # 领域、仓储、服务、API、网络头文件
│   ├── src/                  # 实现
│   └── third_party/          # SQLite amalgamation、nlohmann/json（第三方）
├── client/
│   ├── main.py               # 客户端入口
│   └── ledger_ui/            # api / theme / app / pages
├── tests/
│   ├── cpp/test_main.cpp     # 金额、分摊、状态机、权限、SHA-256 单元测试
│   └── python/               # 并发集成测试、界面截图脚本
└── run/                      # 运行时数据库（不提交）
```

## 构建（Windows + MinGW g++ + CMake + Ninja）

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

产物：`build/ledger_server.exe`、`build/ledger_tests.exe`。

## 运行

```powershell
# 1) 启动服务端（首次自动写入演示数据）
.\build\ledger_server.exe --port 8765 --db .\run\demo.db

# 2) 启动客户端（可以开多个进程模拟多个用户并发使用）
python client\main.py --host 127.0.0.1 --port 8765
```

## Windows 便携版（双击启动）

```powershell
cd client
powershell -ExecutionPolicy Bypass -File build_portable.ps1
```

输出 `client\dist\合账\合账.exe`，双击即可。启动器会自动在后台拉起随包携带的
`ledger_server.exe`（仅监听 127.0.0.1），数据写入 `%APPDATA%\HeZhang\`，关闭窗口时
自动结束后台服务端。首次启动会写入演示数据。

多人共享时，在一台机器上运行 `ledger_server.exe --host 0.0.0.0 --port 8765`，
其他机器用 `合账.exe --connect 192.168.1.10:8765` 连接。

演示账号（密码规则：首字母大写 + 数字）：

| 用户名 | 密码 | 角色 |
|---|---|---|
| alice | Alice1234 | 管理员 + 审核员 |
| bob | Bob12345 | 审核员 |
| carol | Carol123 | 普通成员 |
| dave | Dave1234 | 普通成员 |

演示账本：`Graduation Trip 2026`，包含已审核、待审核、已驳回、已作废记录与 2026 年当前月预算。

## 测试

```powershell
.\build\ledger_tests.exe                      # C++ 单元测试
python tests\python\test_concurrency.py       # 启动真实服务端，多客户端并发测试
python tests\python\make_screenshots.py       # 生成报告截图（需先启动服务端）
```

## 代码风格

- C++：Google C++ Style（100 列，命名空间内缩进为项目约定）；`cppcheck` 与 `cpplint`。
- Python：PEP 8 风格，`python -m compileall` 通过。

## 说明

- 邮件验证码在演示模式下直接返回给客户端，不发送真实邮件。
- SQLite 使用 WAL、`BEGIN IMMEDIATE`、唯一约束与条件更新保证并发一致性。
- 第三方目录 `third_party/` 不属于手写代码，统计代码规模时已排除。

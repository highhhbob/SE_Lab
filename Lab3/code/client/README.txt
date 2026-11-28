# 合账 Ledger 便携版使用说明

## 启动

双击 `合账.exe` 即可。启动器会自动在后台启动 `ledger_server.exe`（仅监听本机 127.0.0.1），
然后打开登录窗口；关闭窗口时会自动结束后台服务端。

首次启动会在 `%APPDATA%\HeZhang\` 下创建数据库并写入演示数据：

| 用户名 | 密码 | 角色 |
|---|---|---|
| alice | Alice1234 | 管理员 + 审核员 |
| bob | Bob12345 | 审核员 |
| carol | Carol123 | 普通成员 |
| dave | Dave1234 | 普通成员 |

演示账本：`Graduation Trip 2026`。正式使用前可删除
`%APPDATA%\HeZhang\ledger.db`，重新注册真实账号并创建账本。

## 数据与日志

- 数据库：`%APPDATA%\HeZhang\ledger.db`
- 服务端日志：`%APPDATA%\HeZhang\server.log`
- 启动错误：`%APPDATA%\HeZhang\launcher-error.log`

## 多人共享（可选）

如果希望多台电脑共用一个账本，请在一台机器上手动运行服务端：

```powershell
.\ledger_server.exe --host 0.0.0.0 --port 8765 --db .\ledger.db
```

其他机器双击本客户端的快捷方式时带参数连接：

```powershell
合账.exe --connect 192.168.1.10:8765
```

注意：当前版本没有 TLS，建议只在可信局域网内使用；公网部署前请先补充 HTTPS/VPN。

## 卸载

删除本文件夹，并删除 `%APPDATA%\HeZhang\` 即可。

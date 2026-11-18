# 实验三 大模型交互记录

- **工具与模型**：DeepSeek V4 Flash（网页端）
- **时间**：2026-11-18
- **使用人**：李昀韬（251220027）
- **说明**：以下为实验三实现过程中与模型的交互整理，包含提示要点、生成结果、问题与人工修改。报告第六章为归纳版本。

---

## 会话一：从单机 DLL 改为真正的 C/S 并发

**使用场景**：实验二设计为 B/S，实验三要求 C++ 实现且“真正客户端-服务器/多进程并发”。

**用户提示（节选）**：

```text
我要用 C++ 实现服务端、Python Tkinter 实现客户端。要求两个以上的客户端进程可以同时
登录、记账、审核，审核同一条记录时只能有一个成功。请给出进程/线程模型、通信协议、
数据库并发方案，并说明 SQLite 如何避免 database is locked。
```

**模型生成结果（节选）**：

```text
建议把 C++ 编译成 DLL，由 Python 通过 ctypes 调用；所有逻辑在同一进程内完成，
用一把全局互斥锁保护数据库。协议可以直接传 Python 对象。
SQLite 建议每个请求开一个连接，不需要 WAL。
```

**人工审查意见**：

1. DLL + 单进程不满足“真正的 C/S / 多进程并发”，无法同时开多个客户端。
2. 全局互斥锁会把并发请求串行化，且与多进程无关。
3. 每个请求开关连接会放大开销，也没有处理写锁竞争；应使用 WAL + busy_timeout + 每线程独立连接。
4. “直接传 Python 对象”无法跨进程，必须定义字节协议。

**修改后的结果**：改为 TCP 服务端，`accept` 后每个连接一个 `std::thread`；协议为逐行 JSON（UTF-8，`\n` 分隔）；每个工作线程持有独立 `sqlite3*`，启动时设置 WAL，写事务使用 `BEGIN IMMEDIATE`，并设置 5 秒 `busy_timeout`；客户端每个进程一条 TCP 连接。最终实现见 `server/src/net/server.cpp`。

---

## 会话二：数据库 schema 与并发控制

**使用场景**：把实验二的 15 张表落成 SQLite schema，并保证审核、邀请码、幂等的并发正确性。

**用户提示（节选）**：

```text
请给出 SQLite 建表语句：users、sessions、verification_codes、ledgers、memberships、
invitations、categories、entries、entry_shares、corrections、budgets、settlements、
settlement_lines、operation_logs，以及幂等键表。要求：
- 金额用分为单位；
- 同一账本同一用户只有一条成员关系；
- 邀请码只能使用一次；
- 同一记录只能有一个有效审核结果；
- 同一 request_key 只能生成一条记录。
```

**模型生成结果（节选）**：

```sql
CREATE TABLE entries (... amount REAL, status TEXT ...);
CREATE TABLE memberships (...);
-- 没有唯一索引；审核通过时先 SELECT 判断状态，再 UPDATE
```

**人工审查意见**：

1. `REAL` 存金额会引入浮点误差，改为 `INTEGER amount_cents`。
2. 缺少唯一索引：成员关系、邀请码、request_key、预算、结算区间都需要唯一约束。
3. “先 SELECT 再 UPDATE”在并发下会两个请求同时成功，必须使用条件更新 `WHERE status='PENDING' AND version=?`。
4. 成员角色需要支持“管理员 + 审核员”叠加，用逗号分隔的文本保存角色集合。

**修改后的结果**：schema 使用 `amount_cents INTEGER`、`roles TEXT`、唯一索引 `uk_membership`、`uk_entry_request`、`uk_idempotency`、`uk_budget`、`uk_settlement`；审核使用 `approve_entry` 的条件更新并返回影响行数；邀请码 `mark_invitation_used` 以 `status='UNUSED' AND expires_at > now` 为条件。并发测试结果：双审核只成功一次、20 个并发同 request_key 只生成一条记录、邀请码并发只成功一人。

---

## 会话三：服务层实现

**使用场景**：按领域模型实现认证、账本成员、录入、审核、统计、预算、结算与日志。

**用户提示（节选）**：

```text
按 CMake 工程生成服务层骨架：AuthService、LedgerService、EntryService、ReviewService、
ReportService。金额使用分，状态机只允许合法迁移，审核要检查“非提交人 + 审核权限”，
结算只使用已审核支出，快照不可变。
```

**模型生成结果（节选）**：

```cpp
double amount = std::stod(data["amount"]);
if (entry.status == "PENDING") entry.status = "APPROVED";  // 直接改状态
void settle() {
  // 直接用当前记录重新计算并 UPDATE 旧快照
}
```

**人工审查意见**：

1. `std::stod` 与 `double` 违反精度要求，应使用 `Money::parse`（按分）。
2. 直接改状态绕过了状态机，非法迁移（如待审核直接作废）无法拦截。
3. 更正/作废后直接改旧快照，违反“快照不可变”；应在下一期生成调整项。
4. 审核缺少“非提交人”和角色检查，且没有使用条件更新。
5. 缺少事务边界：录入需要同时写 entry、entry_shares、idempotency_keys 与日志。

**修改后的结果**：

- 所有金额经 `Money::parse` 转为分；`Money::split_average` 处理尾差。
- `EntryStateMachine` 集中定义合法迁移，非法迁移抛 `STATE_CONFLICT`。
- `ReviewService` 校验 `require_reviewer`、`submitter_id != self.id`，并使用 `approve_entry` 条件更新。
- 结算仅查询 `status='APPROVED'` 的支出；已结算记录被更正/作废时，下一期写 `ADJUSTMENT` 明细，旧快照只读。
- `EntryService::create_entry` 用事务写入记录、分摊、幂等键和日志；并发唯一键冲突时回查并返回已有记录。

---

## 会话四：Tkinter 客户端

**使用场景**：实现登录、账本、总览、记账、记录、统计、结算、成员、日志等界面。

**用户提示（节选）**：

```text
用 Tkinter 实现桌面客户端，连接 127.0.0.1:8765。需要登录/注册/找回密码、账本切换、
总览、记一笔（平均/自定义分摊）、记录列表与详情审核、统计预算、结算、成员邀请、日志。
要求使用中文界面、与实验二配色接近，网络错误要提示。
```

**模型生成结果（节选）**：

```python
# 所有请求直接在主线程 socket.recv()，窗口会卡住
# 一个 2000 行的 app.py，页面、网络、业务混在一起
```

**人工审查意见**：

1. 网络调用放在 Tk 主线程会冻结界面；原型阶段虽然本地调用很快，但仍需超时与错误处理。
2. 单文件过大，不利于维护；拆分为 `api.py`、`theme.py`、`app.py`、`pages.py`。
3. 未处理 Windows DPI 缩放，截图与窗口内容会被裁剪；启动时设置 `SetProcessDpiAwareness(2)`。
4. 缺少错误码提示（如 `STATE_CONFLICT`、`FORBIDDEN`），用户不知道操作失败原因。
5. 记一笔未处理“业务日期早于账本创建日”的二次确认与重复提示。

**修改后的结果**：客户端分为 4 个模块；`ApiError` 统一弹窗显示错误码；按 DPI 感知启动；记一笔支持平均/自定义分摊、收款人与参与成员、NEED_CONFIRM 二次确认、重复提示；记录详情按状态显示审核/撤回/更正/作废按钮，并支持更正申请的审批；界面截图见 `screenshots/`。

---

## 会话五：并发测试与代码风格

**使用场景**：验证多进程并发，清理静态检查告警。

**用户提示（节选）**：

```text
请设计测试：两个客户端同时审核同一条记录、20 个客户端用同一 request_key 提交、
两个用户同时使用同一邀请码。要求启动真实 C++ 服务端，不能用 mock。
再帮我分析 cppcheck 与 cpplint 的输出。
```

**模型生成结果（节选）**：

```text
建议用 unittest.mock 模拟数据库，让两个线程调用 service 方法。
cpplint 报错大多是行长度和命名空间缩进，可以全部忽略。
```

**人工审查意见**：

1. mock 数据库无法验证 SQLite 行锁、唯一索引与条件更新，必须启动真实服务端。
2. 行长度与命名空间缩进属于项目约定（100 列、命名空间内缩进），可以在报告中说明并过滤；但 include 缺失、if/else 大括号、`unsigned short` 等问题应修复。
3. 测试要覆盖“一个成功、一个冲突”的断言，而不是只检查不抛异常。

**修改后的结果**：`tests/python/test_concurrency.py` 启动真实服务端与多个 TCP 客户端，13 项检查全部通过；`cppcheck` 对核心/DB/仓储 12 个文件 0 issue；`cpplint` 在项目约定过滤后 0 error（默认规则下剩余告警主要是行长度与命名空间缩进）。

---

## 总结

模型适合快速给出协议、schema、服务骨架与界面框架，但会默认选择“演示能跑”的方案（DLL、double、直接改状态、mock 测试），这些选择在并发、精度和不可变快照上都不成立。有效做法是把硬约束写进提示（多进程、金额按分、快照不可变、条件更新），要求模型输出可验证产物（SQL、接口、测试），再用真实并发测试与静态检查反推修改。

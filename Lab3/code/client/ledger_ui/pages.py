"""客户端页面：账本、总览、记录、统计、结算、成员、日志与录入/详情对话框。"""
from __future__ import annotations

import calendar
import uuid
from datetime import date
from tkinter import messagebox, simpledialog, ttk
import tkinter as tk

from theme import COLORS, FONT, FONT_SMALL

STATUS_TEXT = {
    "PENDING": "待审核",
    "APPROVED": "已审核",
    "REJECTED": "已驳回",
    "WITHDRAWN": "已撤回",
    "CORRECTED": "已更正",
    "VOIDED": "已作废",
}
TYPE_TEXT = {"EXPENSE": "支出", "INCOME": "收入"}
ROLE_TEXT = {"ADMIN": "管理员", "REVIEWER": "审核员", "MEMBER": "普通成员"}
LEVEL_TEXT = {"OK": "正常", "WARNING": "接近预算", "OVER": "超支"}
DEFAULT_MONTH = date.today().strftime("%Y-%m")
PAGE_TITLES = {
    "ledgers": "我的账本",
    "dashboard": "总览",
    "records": "记录中心",
    "stats": "统计与预算",
    "settlement": "结算中心",
    "members": "成员与邀请",
    "logs": "审计日志",
}


def card(parent, padding=14):
    frame = ttk.Frame(parent, style="Card.TFrame", padding=padding)
    return frame


def make_tree(parent, columns, height=10):
    tree = ttk.Treeview(parent, columns=[c[0] for c in columns], show="headings", height=height)
    for key, title, width in columns:
        tree.heading(key, text=title)
        tree.column(key, width=width, minwidth=40, anchor="w", stretch=True)
    return tree


def set_rows(tree: ttk.Treeview, rows: list[dict], mapping: dict[str, tuple]) -> None:
    tree.delete(*tree.get_children())
    for row in rows:
        values = tuple(row.get(field, "") for field in mapping["fields"])
        tree.insert("", "end", iid=str(row.get("iid", row.get("id", ""))), values=values)


def choose(root, title, prompt):
    return simpledialog.askstring(title, prompt, parent=root)


def money_of(entry: dict) -> str:
    amount = entry.get("amount")
    if isinstance(amount, dict):
        return amount.get("text", "")
    return str(amount or "")


class BasePage(ttk.Frame):
    def __init__(self, app, parent, main):
        super().__init__(parent)
        self.app = app
        self.main = main
        self._members: list[dict] = []
        self.build()

    @property
    def ledger_id(self) -> int:
        return (self.app.ledger or {}).get("id", 0)

    def members(self, force: bool = False) -> list[dict]:
        if force or not self._members:
            data = self.app.call("ledger.members", {"ledger_id": self.ledger_id})
            self._members = data.get("members", []) if data else []
        return [m for m in self._members if m.get("status") == "ACTIVE"]

    def member_names(self) -> dict[int, str]:
        return {m["id"]: m["username"] for m in self.members()}


class LedgersPage(BasePage):
    def build(self):
        header = ttk.Frame(self)
        header.pack(fill="x", pady=(0, 10))
        ttk.Label(header, text="我的账本", style="Title.TLabel").pack(side="left")
        ttk.Button(header, text="新建账本", style="Primary.TButton", command=self.create_ledger).pack(side="right", padx=4)
        ttk.Button(header, text="使用邀请码加入", command=self.join_ledger).pack(side="right", padx=4)

        holder = card(self)
        holder.pack(fill="both", expand=True)
        columns = [
            ("name", "账本", 220),
            ("roles", "我的角色", 160),
            ("members", "成员数", 70),
            ("expense", "本月支出", 110),
            ("created", "创建时间", 140),
        ]
        self.tree = make_tree(holder, columns, height=14)
        self.tree.pack(fill="both", expand=True, padx=8, pady=8)
        self.tree.bind("<Double-1>", lambda _event: self.open_selected())
        ttk.Button(holder, text="打开选中的账本", style="Primary.TButton", command=self.open_selected).pack(pady=(0, 10))

    def refresh(self):
        data = self.app.call("ledger.list") if self.app.token else None
        self.rows = data.get("ledgers", []) if data else []
        self.tree.delete(*self.tree.get_children())
        for row in self.rows:
            self.tree.insert(
                "",
                "end",
                iid=str(row["id"]),
                values=(
                    row["name"],
                    " / ".join(ROLE_TEXT.get(r, r) for r in row.get("roles", [])),
                    row.get("member_count", 0),
                    row.get("month_expense", ""),
                    row.get("created_time", ""),
                ),
            )

    def open_selected(self):
        selection = self.tree.selection()
        if not selection:
            messagebox.showinfo("提示", "请先选择一个账本。", parent=self)
            return
        ledger_id = int(selection[0])
        self.main.select_ledger(ledger_id)
        self.main.show_page("dashboard")

    def create_ledger(self):
        name = choose(self, "新建账本", "账本名称：")
        if not name:
            return
        data = self.app.call("ledger.create", {"name": name.strip()})
        if data:
            self.main.select_ledger(data["ledger"]["id"])
            self.main.show_page("dashboard")

    def join_ledger(self):
        code = choose(self, "加入账本", "一次性邀请码：")
        if not code:
            return
        data = self.app.call("ledger.join", {"code": code.strip().upper()})
        if data:
            self.main.select_ledger(data["ledger"]["id"])
            self.main.show_page("dashboard")


class DashboardPage(BasePage):
    def build(self):
        header = ttk.Frame(self)
        header.pack(fill="x", pady=(0, 10))
        ttk.Label(header, text=f"账本总览 · {DEFAULT_MONTH}", style="Title.TLabel").pack(side="left")

        kpis = ttk.Frame(self)
        kpis.pack(fill="x", pady=(0, 10))
        for column in range(3):
            kpis.columnconfigure(column, weight=1, uniform="kpi")
        self.kpi_labels = {}
        for index, (key, title) in enumerate(
            [("income", "本月收入"), ("expense", "本月支出"), ("balance", "当前结余")]
        ):
            box = card(kpis, padding=12)
            box.grid(row=0, column=index, sticky="nsew", padx=(0 if index == 0 else 8, 0))
            ttk.Label(box, text=title, style="CardMuted.TLabel").pack(anchor="w")
            label = ttk.Label(box, text="—", style="Big.TLabel")
            label.pack(anchor="w")
            self.kpi_labels[key] = label

        body = ttk.Frame(self)
        body.pack(fill="both", expand=True)
        left = card(body)
        left.pack(side="left", fill="both", expand=True, padx=(0, 8))
        ttk.Label(left, text="待审核记录", style="CardTitle.TLabel").pack(anchor="w", padx=10, pady=(10, 4))
        self.pending = make_tree(
            left,
            [("date", "日期", 80), ("category", "类别", 90), ("amount", "金额", 90), ("submitter", "提交人", 90)],
            height=8,
        )
        self.pending.pack(fill="both", expand=True, padx=8, pady=(0, 10))

        right = card(body)
        right.pack(side="left", fill="both", expand=True)
        ttk.Label(right, text="预算进度", style="CardTitle.TLabel").pack(anchor="w", padx=10, pady=(10, 4))
        self.budget = make_tree(
            right,
            [("category", "类别", 90), ("usage", "已用", 90), ("amount", "预算", 90), ("level", "状态", 80)],
            height=8,
        )
        self.budget.pack(fill="both", expand=True, padx=8, pady=(0, 10))

    def refresh(self):
        stats = self.app.call("stats.summary", {"ledger_id": self.ledger_id, "month": DEFAULT_MONTH})
        if stats:
            self.kpi_labels["income"].configure(text=f"¥{stats.get('income', '0.00')}")
            self.kpi_labels["expense"].configure(text=f"¥{stats.get('expense', '0.00')}")
            self.kpi_labels["balance"].configure(text=f"¥{stats.get('balance', '0.00')}")
        pending = self.app.call("entry.list", {"ledger_id": self.ledger_id, "status": "PENDING", "page_size": 20})
        self.pending.delete(*self.pending.get_children())
        if pending:
            for entry in pending.get("entries", []):
                self.pending.insert(
                    "",
                    "end",
                    iid=str(entry["id"]),
                    values=(entry["business_date"][5:], entry.get("category_name", ""), money_of(entry), entry.get("submitter_name", "")),
                )
        budgets = self.app.call("budget.list", {"ledger_id": self.ledger_id, "month": DEFAULT_MONTH})
        self.budget.delete(*self.budget.get_children())
        if budgets:
            for item in budgets.get("budgets", []):
                self.budget.insert(
                    "",
                    "end",
                    values=(
                        item.get("category_name", ""),
                        item.get("usage", ""),
                        item.get("amount", ""),
                        LEVEL_TEXT.get(item.get("level", ""), item.get("level", "")),
                    ),
                )


class RecordsPage(BasePage):
    def build(self):
        header = ttk.Frame(self)
        header.pack(fill="x", pady=(0, 8))
        ttk.Label(header, text="记录中心", style="Title.TLabel").pack(side="left")
        ttk.Button(header, text="＋ 记一笔", style="Primary.TButton", command=lambda: open_entry_dialog(self.app, self.main, on_done=self.refresh)).pack(side="right")

        filters = card(self, padding=10)
        filters.pack(fill="x", pady=(0, 8))
        self.status_var = tk.StringVar(value="全部状态")
        self.type_var = tk.StringVar(value="全部类型")
        self.from_var = tk.StringVar(value="")
        self.to_var = tk.StringVar(value="")
        ttk.Label(filters, text="状态", style="CardMuted.TLabel").grid(row=0, column=0, sticky="w")
        ttk.Combobox(
            filters,
            textvariable=self.status_var,
            values=["全部状态", "待审核", "已审核", "已驳回", "已撤回", "已更正", "已作废"],
            width=10,
            state="readonly",
        ).grid(row=1, column=0, padx=(0, 8))
        ttk.Label(filters, text="类型", style="CardMuted.TLabel").grid(row=0, column=1, sticky="w")
        ttk.Combobox(filters, textvariable=self.type_var, values=["全部类型", "支出", "收入"], width=8, state="readonly").grid(row=1, column=1, padx=(0, 8))
        ttk.Label(filters, text="开始日期", style="CardMuted.TLabel").grid(row=0, column=2, sticky="w")
        ttk.Entry(filters, textvariable=self.from_var, width=12).grid(row=1, column=2, padx=(0, 8))
        ttk.Label(filters, text="结束日期", style="CardMuted.TLabel").grid(row=0, column=3, sticky="w")
        ttk.Entry(filters, textvariable=self.to_var, width=12).grid(row=1, column=3, padx=(0, 8))
        ttk.Button(filters, text="查询", style="Primary.TButton", command=self.apply_filters).grid(row=1, column=4, padx=4)
        ttk.Button(filters, text="重置", command=self.reset_filters).grid(row=1, column=5)

        holder = card(self, padding=6)
        holder.pack(fill="both", expand=True)
        columns = [
            ("date", "日期", 85),
            ("type", "类型", 48),
            ("category", "类别", 75),
            ("note", "摘要", 260),
            ("payer", "付款人", 62),
            ("status", "状态", 62),
            ("amount", "金额", 80),
            ("submitter", "提交人", 62),
        ]
        self.tree = make_tree(holder, columns, height=12)
        self.tree.pack(fill="both", expand=True, padx=6, pady=6)
        self.tree.bind("<Double-1>", lambda _event: self.open_detail())
        pager = ttk.Frame(holder)
        pager.pack(fill="x", padx=6, pady=(0, 6))
        self.page_label = ttk.Label(pager, text="第 1 页", style="CardMuted.TLabel")
        self.page_label.pack(side="left")
        ttk.Button(pager, text="上一页", command=lambda: self.turn(-1)).pack(side="right", padx=3)
        ttk.Button(pager, text="下一页", command=lambda: self.turn(1)).pack(side="right", padx=3)
        self.page = 1
        self.rows: list[dict] = []

    def status_value(self):
        text = self.status_var.get()
        reverse = {v: k for k, v in STATUS_TEXT.items()}
        return reverse.get(text, "")

    def type_value(self):
        reverse = {v: k for k, v in TYPE_TEXT.items()}
        return reverse.get(self.type_var.get(), "")

    def apply_filters(self):
        self.page = 1
        self.refresh()

    def reset_filters(self):
        self.status_var.set("全部状态")
        self.type_var.set("全部类型")
        self.from_var.set("")
        self.to_var.set("")
        self.page = 1
        self.refresh()

    def turn(self, delta: int):
        if self.page + delta < 1:
            return
        self.page += delta
        self.refresh()

    def refresh(self):
        payload = {
            "ledger_id": self.ledger_id,
            "status": self.status_value(),
            "type": self.type_value(),
            "date_from": self.from_var.get().strip(),
            "date_to": self.to_var.get().strip(),
            "page": self.page,
            "page_size": 20,
        }
        data = self.app.call("entry.list", payload)
        self.rows = data.get("entries", []) if data else []
        total = data.get("total", 0) if data else 0
        self.page_label.configure(text=f"第 {self.page} 页 · 共 {total} 条")
        self.tree.delete(*self.tree.get_children())
        for entry in self.rows:
            self.tree.insert(
                "",
                "end",
                iid=str(entry["id"]),
                values=(
                    entry["business_date"],
                    TYPE_TEXT.get(entry["type"], entry["type"]),
                    entry.get("category_name", ""),
                    entry.get("note", ""),
                    entry.get("payer_name", ""),
                    STATUS_TEXT.get(entry["status"], entry["status"]),
                    money_of(entry),
                    entry.get("submitter_name", ""),
                ),
            )

    def open_detail(self):
        selection = self.tree.selection()
        if not selection:
            return
        DetailDialog(self.app, int(selection[0]), on_done=self.refresh)


class StatsPage(BasePage):
    def build(self):
        header = ttk.Frame(self)
        header.pack(fill="x", pady=(0, 8))
        ttk.Label(header, text="统计与预算", style="Title.TLabel").pack(side="left")
        controls = ttk.Frame(header)
        controls.pack(side="right")
        self.month_var = tk.StringVar(value=DEFAULT_MONTH)
        ttk.Label(controls, text="月份", style="CardMuted.TLabel").pack(side="left", padx=(0, 4))
        ttk.Entry(controls, textvariable=self.month_var, width=10).pack(side="left", padx=(0, 6))
        ttk.Button(controls, text="查询", style="Primary.TButton", command=self.refresh).pack(side="left", padx=4)
        ttk.Button(controls, text="设置预算", command=self.set_budget).pack(side="left", padx=4)

        summary = card(self, padding=12)
        summary.pack(fill="x", pady=(0, 8))
        self.summary_labels = {}
        for key, title in [("income", "收入"), ("expense", "支出"), ("balance", "结余")]:
            ttk.Label(summary, text=title, style="CardMuted.TLabel").pack(side="left", padx=(0, 4))
            label = ttk.Label(summary, text="—", style="CardTitle.TLabel")
            label.pack(side="left", padx=(0, 24))
            self.summary_labels[key] = label

        body = ttk.Frame(self)
        body.pack(fill="both", expand=True)
        left = card(body)
        left.pack(side="left", fill="both", expand=True, padx=(0, 8))
        ttk.Label(left, text="分类支出", style="CardTitle.TLabel").pack(anchor="w", padx=10, pady=(8, 2))
        self.categories = make_tree(left, [("name", "类别", 120), ("amount", "金额", 100)], height=6)
        self.categories.pack(fill="both", expand=True, padx=8, pady=(0, 8))
        ttk.Label(left, text="成员实付", style="CardTitle.TLabel").pack(anchor="w", padx=10)
        self.members_tree = make_tree(left, [("name", "成员", 120), ("amount", "金额", 100)], height=6)
        self.members_tree.pack(fill="both", expand=True, padx=8, pady=(0, 8))

        right = card(body)
        right.pack(side="left", fill="both", expand=True)
        ttk.Label(right, text="月度汇总", style="CardTitle.TLabel").pack(anchor="w", padx=10, pady=(8, 2))
        self.months = make_tree(right, [("month", "月份", 90), ("income", "收入", 90), ("expense", "支出", 90)], height=6)
        self.months.pack(fill="both", expand=True, padx=8, pady=(0, 8))
        ttk.Label(right, text="预算使用", style="CardTitle.TLabel").pack(anchor="w", padx=10)
        self.budgets = make_tree(right, [("category", "类别", 90), ("usage", "已用", 80), ("amount", "预算", 80), ("level", "状态", 70)], height=6)
        self.budgets.pack(fill="both", expand=True, padx=8, pady=(0, 8))

    def refresh(self):
        month = self.month_var.get().strip() or DEFAULT_MONTH
        data = self.app.call("stats.summary", {"ledger_id": self.ledger_id, "month": month})
        if data:
            self.summary_labels["income"].configure(text=f"¥{data['income']}")
            self.summary_labels["expense"].configure(text=f"¥{data['expense']}")
            self.summary_labels["balance"].configure(text=f"¥{data['balance']}")
            self.categories.delete(*self.categories.get_children())
            for item in data.get("categories", []):
                self.categories.insert("", "end", values=(item["name"], item["amount"]))
            self.members_tree.delete(*self.members_tree.get_children())
            for item in data.get("members", []):
                self.members_tree.insert("", "end", values=(item["username"], item["amount"]))
            self.months.delete(*self.months.get_children())
            for item in data.get("months", []):
                self.months.insert("", "end", values=(item["month"], item["income"], item["expense"]))
        budgets = self.app.call("budget.list", {"ledger_id": self.ledger_id, "month": month})
        self.budgets.delete(*self.budgets.get_children())
        if budgets:
            for item in budgets.get("budgets", []):
                self.budgets.insert(
                    "",
                    "end",
                    values=(item["category_name"], item["usage"], item["amount"], LEVEL_TEXT.get(item["level"], item["level"])),
                )

    def set_budget(self):
        dialog = BudgetDialog(self.app, self)
        if dialog.result:
            self.refresh()


class SettlementPage(BasePage):
    def build(self):
        header = ttk.Frame(self)
        header.pack(fill="x", pady=(0, 8))
        ttk.Label(header, text="结算中心", style="Title.TLabel").pack(side="left")
        last_day = calendar.monthrange(int(DEFAULT_MONTH[:4]), int(DEFAULT_MONTH[5:7]))[1]
        self.start_var = tk.StringVar(value=f"{DEFAULT_MONTH}-01")
        self.end_var = tk.StringVar(value=f"{DEFAULT_MONTH}-{last_day:02d}")
        controls = ttk.Frame(header)
        controls.pack(side="right")
        ttk.Label(controls, text="开始", style="CardMuted.TLabel").pack(side="left", padx=(0, 4))
        ttk.Entry(controls, textvariable=self.start_var, width=11).pack(side="left", padx=(0, 8))
        ttk.Label(controls, text="结束", style="CardMuted.TLabel").pack(side="left", padx=(0, 4))
        ttk.Entry(controls, textvariable=self.end_var, width=11).pack(side="left", padx=(0, 8))
        ttk.Button(controls, text="生成结算", style="Primary.TButton", command=self.create_settlement).pack(side="left")

        holder = card(self)
        holder.pack(fill="both", expand=True)
        columns = [("period", "结算区间", 200), ("total", "区间支出", 110), ("status", "状态", 90), ("created", "创建时间", 140)]
        self.tree = make_tree(holder, columns, height=14)
        self.tree.pack(fill="both", expand=True, padx=8, pady=8)
        self.tree.bind("<Double-1>", lambda _event: self.open_detail())
        ttk.Button(holder, text="查看选中快照", command=self.open_detail).pack(pady=(0, 10))

    def refresh(self):
        data = self.app.call("settlement.list", {"ledger_id": self.ledger_id})
        self.tree.delete(*self.tree.get_children())
        if data:
            for item in data.get("settlements", []):
                self.tree.insert(
                    "",
                    "end",
                    iid=str(item["id"]),
                    values=(
                        f"{item['period_start']} ~ {item['period_end']}",
                        item.get("total_paid", ""),
                        "已确认" if item.get("status") == "CONFIRMED" else item.get("status", ""),
                        item.get("created_time", ""),
                    ),
                )

    def create_settlement(self):
        data = self.app.call(
            "settlement.create",
            {"ledger_id": self.ledger_id, "period_start": self.start_var.get().strip(), "period_end": self.end_var.get().strip()},
        )
        if data:
            self.refresh()
            SettlementDetailDialog(self.app, data)

    def open_detail(self):
        selection = self.tree.selection()
        if not selection:
            messagebox.showinfo("提示", "请选择一个结算快照。", parent=self)
            return
        data = self.app.call("settlement.get", {"settlement_id": int(selection[0])})
        if data:
            SettlementDetailDialog(self.app, data)


class MembersPage(BasePage):
    def build(self):
        header = ttk.Frame(self)
        header.pack(fill="x", pady=(0, 8))
        ttk.Label(header, text="成员与邀请", style="Title.TLabel").pack(side="left")
        ttk.Button(header, text="生成邀请码", style="Primary.TButton", command=self.create_invite).pack(side="right", padx=4)
        ttk.Button(header, text="调整角色", command=self.change_roles).pack(side="right", padx=4)
        ttk.Button(header, text="移除成员", style="Danger.TButton", command=self.remove_member).pack(side="right", padx=4)
        ttk.Button(header, text="退出账本", command=self.leave).pack(side="right", padx=4)

        holder = card(self)
        holder.pack(fill="both", expand=True)
        columns = [("username", "成员", 140), ("email", "邮箱", 200), ("roles", "角色", 180), ("status", "状态", 90), ("joined", "加入时间", 120)]
        self.tree = make_tree(holder, columns, height=14)
        self.tree.pack(fill="both", expand=True, padx=8, pady=8)

    def refresh(self):
        data = self.app.call("ledger.members", {"ledger_id": self.ledger_id})
        self.members_data = data.get("members", []) if data else []
        self.tree.delete(*self.tree.get_children())
        for member in self.members_data:
            self.tree.insert(
                "",
                "end",
                iid=str(member["id"]),
                values=(
                    member["username"],
                    member.get("email", ""),
                    " / ".join(ROLE_TEXT.get(role, role) for role in member.get("roles", [])),
                    "正常" if member.get("status") == "ACTIVE" else ("已退出" if member.get("status") == "LEFT" else "已移除"),
                    member.get("joined_time", ""),
                ),
            )

    def member_chosen(self):
        selection = self.tree.selection()
        if not selection:
            messagebox.showinfo("提示", "请选择一名成员。", parent=self)
            return None
        return int(selection[0])

    def create_invite(self):
        data = self.app.call("ledger.invite.create", {"ledger_id": self.ledger_id})
        if data:
            self.clipboard_clear()
            self.clipboard_append(data["code"])
            messagebox.showinfo(
                "邀请码已生成",
                f"邀请码：{data['code']}\n24 小时内有效，成功加入一人后失效。\n（已复制到剪贴板）",
                parent=self,
            )

    def change_roles(self):
        membership_id = self.member_chosen()
        if not membership_id:
            return
        dialog = RoleDialog(self.app, membership_id)
        if dialog.result:
            self.refresh()

    def remove_member(self):
        membership_id = self.member_chosen()
        if not membership_id:
            return
        if not messagebox.askyesno("确认", "确定要移除该成员吗？其待审核/已驳回记录会变为已撤回。", parent=self):
            return
        if self.app.call("ledger.member.remove", {"ledger_id": self.ledger_id, "membership_id": membership_id}):
            self.refresh()

    def leave(self):
        if not messagebox.askyesno("确认", "确定退出当前账本吗？", parent=self):
            return
        if self.app.call("ledger.leave", {"ledger_id": self.ledger_id}):
            self.main.bootstrap()


class LogsPage(BasePage):
    def build(self):
        header = ttk.Frame(self)
        header.pack(fill="x", pady=(0, 8))
        ttk.Label(header, text="审计日志", style="Title.TLabel").pack(side="left")
        self.action_var = tk.StringVar(value="")
        ttk.Label(header, text="操作类型", style="CardMuted.TLabel").pack(side="right", padx=(8, 2))
        ttk.Entry(header, textvariable=self.action_var, width=14).pack(side="right")
        ttk.Button(header, text="查询", style="Primary.TButton", command=self.refresh).pack(side="right", padx=4)
        ttk.Button(header, text="导出 CSV", command=self.export).pack(side="right", padx=4)

        holder = card(self)
        holder.pack(fill="both", expand=True)
        columns = [("time", "时间", 130), ("actor", "操作人", 90), ("action", "操作", 150), ("target", "目标", 120), ("result", "结果", 60), ("detail", "详情", 220)]
        self.tree = make_tree(holder, columns, height=15)
        self.tree.pack(fill="both", expand=True, padx=8, pady=8)

    def refresh(self):
        payload = {"ledger_id": self.ledger_id, "page_size": 100}
        if self.action_var.get().strip():
            payload["action"] = self.action_var.get().strip()
        data = self.app.call("log.list", payload)
        self.logs = data.get("logs", []) if data else []
        self.tree.delete(*self.tree.get_children())
        for log in self.logs:
            self.tree.insert(
                "",
                "end",
                values=(log.get("time", ""), log.get("actor_name", ""), log.get("action", ""), f"{log.get('target_type','')}#{log.get('target_id','')}", log.get("result", ""), log.get("detail", "")),
            )

    def export(self):
        from tkinter import filedialog

        path = filedialog.asksaveasfilename(defaultextension=".csv", filetypes=[("CSV", "*.csv")], parent=self)
        if not path:
            return
        with open(path, "w", encoding="utf-8-sig", newline="") as handle:
            handle.write("time,actor,action,target_type,target_id,result,detail\n")
            for log in self.logs:
                handle.write(
                    f"{log.get('time','')},{log.get('actor_name','')},{log.get('action','')},"
                    f"{log.get('target_type','')},{log.get('target_id','')},{log.get('result','')},\"{log.get('detail','')}\"\n"
                )
        messagebox.showinfo("导出成功", f"已导出到 {path}", parent=self)


class EntryDialog(tk.Toplevel):
    def __init__(self, app, main, entry=None, correction=False, on_done=None):
        super().__init__(main)
        self.app = app
        self.main = main
        self.entry = entry
        self.correction = correction
        self.on_done = on_done
        self.title("发起更正" if correction else ("编辑记录" if entry else "记一笔"))
        self.geometry("780x720")
        self.grab_set()
        self.members_list = []
        self.categories = []
        self.result = None
        self._build()

    def _build(self):
        body = ttk.Frame(self, padding=18)
        body.pack(fill="both", expand=True)

        form = card(body)
        form.pack(fill="x")

        ttk.Label(form, text="类型", style="CardMuted.TLabel").grid(row=0, column=0, sticky="w", padx=6, pady=4)
        self.type_var = tk.StringVar(value=TYPE_TEXT[(self.entry or {}).get("type", "EXPENSE")])
        type_box = ttk.Combobox(form, textvariable=self.type_var, values=["支出", "收入"], state="readonly", width=10)
        type_box.grid(row=1, column=0, padx=6, sticky="w")
        type_box.bind("<<ComboboxSelected>>", lambda _e: self.on_type_change())

        ttk.Label(form, text="类别", style="CardMuted.TLabel").grid(row=0, column=1, sticky="w", padx=6)
        self.category_var = tk.StringVar()
        self.category_box = ttk.Combobox(form, textvariable=self.category_var, state="readonly", width=16)
        self.category_box.grid(row=1, column=1, padx=6, sticky="w")

        ttk.Label(form, text="金额", style="CardMuted.TLabel").grid(row=0, column=2, sticky="w", padx=6)
        self.amount_var = tk.StringVar(value=(self.entry or {}).get("amount", {}).get("text", ""))
        ttk.Entry(form, textvariable=self.amount_var, width=12).grid(row=1, column=2, padx=6, sticky="w")

        ttk.Label(form, text="业务日期", style="CardMuted.TLabel").grid(row=2, column=0, sticky="w", padx=6, pady=(8, 0))
        self.date_var = tk.StringVar(value=(self.entry or {}).get("business_date", date.today().isoformat()))
        ttk.Entry(form, textvariable=self.date_var, width=12).grid(row=3, column=0, padx=6, sticky="w")

        ttk.Label(form, text="付款人", style="CardMuted.TLabel").grid(row=2, column=1, sticky="w", padx=6, pady=(8, 0))
        self.payer_var = tk.StringVar()
        self.payer_box = ttk.Combobox(form, textvariable=self.payer_var, state="readonly", width=16)
        self.payer_box.grid(row=3, column=1, padx=6, sticky="w")

        ttk.Label(form, text="分摊方式", style="CardMuted.TLabel").grid(row=2, column=2, sticky="w", padx=6, pady=(8, 0))
        self.split_var = tk.StringVar(value="平均分摊" if (self.entry or {}).get("split_mode", "AVERAGE") == "AVERAGE" else "自定义")
        self.split_box = ttk.Combobox(form, textvariable=self.split_var, values=["平均分摊", "自定义"], state="readonly", width=10)
        self.split_box.grid(row=3, column=2, padx=6, sticky="w")
        self.split_box.bind("<<ComboboxSelected>>", lambda _e: self.render_participants())

        ttk.Label(form, text="备注", style="CardMuted.TLabel").grid(row=4, column=0, sticky="w", padx=6, pady=(8, 0))
        self.note_var = tk.StringVar(value=(self.entry or {}).get("note", ""))
        ttk.Entry(form, textvariable=self.note_var, width=60).grid(row=5, column=0, columnspan=3, padx=6, sticky="we")

        self.reason_var = tk.StringVar()
        self.reason_frame = ttk.Frame(form)
        self.reason_frame.grid(row=6, column=0, columnspan=3, sticky="we", padx=6, pady=(8, 0))
        ttk.Label(self.reason_frame, text="更正原因", style="CardMuted.TLabel").pack(anchor="w")
        ttk.Entry(self.reason_frame, textvariable=self.reason_var, width=60).pack(fill="x")
        if not self.correction:
            self.reason_frame.grid_remove()

        participants = card(body)
        participants.pack(fill="both", expand=True, pady=8)
        self.participant_head = ttk.Label(participants, text="参与成员（支出需要至少一人）", style="CardTitle.TLabel")
        self.participant_head.pack(anchor="w", padx=6, pady=(4, 6))
        self.participant_rows = ttk.Frame(participants)
        self.participant_rows.pack(fill="both", expand=True, padx=6)

        buttons = ttk.Frame(body)
        buttons.pack(fill="x", pady=(4, 0))
        ttk.Button(buttons, text="保存", style="Primary.TButton", command=self.save).pack(side="right")
        ttk.Button(buttons, text="取消", command=self.destroy).pack(side="right", padx=6)

        self.load_data()

    def load_data(self):
        members = self.app.call("ledger.members", {"ledger_id": self.app.ledger["id"]})
        self.members_list = [m for m in members.get("members", []) if m.get("status") == "ACTIVE"]
        self.payer_box.configure(values=[m["username"] for m in self.members_list])
        if self.entry:
            payer = self.entry.get("payer_name")
            if payer:
                self.payer_var.set(payer)
        elif self.members_list:
            me = next((m for m in self.members_list if m["user_id"] == self.app.user["id"]), self.members_list[0])
            self.payer_var.set(me["username"])
        categories = self.app.call("ledger.categories", {"ledger_id": self.app.ledger["id"]})
        self.categories = categories.get("categories", []) if categories else []
        self.on_type_change()
        self.render_participants()

    def on_type_change(self):
        want = "INCOME" if self.type_var.get() == "收入" else "EXPENSE"
        names = [c["name"] for c in self.categories if c["type"] == want]
        self.category_box.configure(values=names)
        if names:
            if self.entry and self.entry.get("category_name") in names:
                self.category_var.set(self.entry["category_name"])
            elif not self.category_var.get() or self.category_var.get() not in names:
                self.category_var.set(names[0])
        state = "disabled" if want == "INCOME" else "readonly"
        self.split_box.configure(state=state)
        self.render_participants()

    def render_participants(self):
        for child in self.participant_rows.winfo_children():
            child.destroy()
        income = self.type_var.get() == "收入"
        if income:
            ttk.Label(self.participant_rows, text="收入不参与成员分摊与结算。", style="CardMuted.TLabel").pack(anchor="w")
            return
        shares = {item["membership_id"]: item["amount"]["text"] for item in (self.entry or {}).get("shares", [])} if self.entry else {}
        self.participant_vars = {}
        self.share_vars = {}
        for member in self.members_list:
            row = ttk.Frame(self.participant_rows)
            row.pack(fill="x", pady=2)
            checked = member["id"] in shares if shares else True
            var = tk.BooleanVar(value=checked)
            share_var = tk.StringVar(value=shares.get(member["id"], ""))
            ttk.Checkbutton(row, text=f"{member['username']} ({member['id']})", variable=var).pack(side="left")
            entry = ttk.Entry(row, textvariable=share_var, width=10)
            entry.pack(side="right")
            if self.split_var.get() == "平均分摊":
                entry.configure(state="disabled")
            self.participant_vars[member["id"]] = var
            self.share_vars[member["id"]] = share_var

    def collect(self) -> dict:
        want = "INCOME" if self.type_var.get() == "收入" else "EXPENSE"
        category = next((c for c in self.categories if c["name"] == self.category_var.get() and c["type"] == want), None)
        payer = next((m for m in self.members_list if m["username"] == self.payer_var.get()), None)
        if not category or not payer:
            raise ValueError("请选择类别与付款人")
        payload = {
            "ledger_id": self.app.ledger["id"],
            "type": want,
            "category_id": category["id"],
            "amount": self.amount_var.get().strip(),
            "business_date": self.date_var.get().strip(),
            "payer_id": payer["id"],
            "split_mode": "AVERAGE" if self.split_var.get() == "平均分摊" else "CUSTOM",
            "note": self.note_var.get().strip(),
        }
        if want == "EXPENSE":
            if payload["split_mode"] == "AVERAGE":
                payload["participant_ids"] = [mid for mid, var in self.participant_vars.items() if var.get()]
            else:
                payload["shares"] = [
                    {"membership_id": mid, "amount": var.get().strip()}
                    for mid, var in self.share_vars.items()
                    if var.get().strip()
                ]
        return payload

    def save(self):
        try:
            payload = self.collect()
        except ValueError as error:
            messagebox.showerror("校验失败", str(error), parent=self)
            return
        try:
            if self.correction:
                payload["entry_id"] = self.entry["id"]
                payload["reason"] = self.reason_var.get().strip()
                data = self.app.call("correction.request", payload)
            elif self.entry:
                payload["entry_id"] = self.entry["id"]
                payload["version"] = self.entry["version"]
                data = self.app.call("entry.update", payload)
            else:
                payload["request_key"] = uuid.uuid4().hex
                data = self.app.call("entry.create", payload)
                if data and data.get("duplicate_hint"):
                    messagebox.showwarning("疑似重复", "存在金额、类别和日期相同的记录，请确认是否重复记账。", parent=self)
        except Exception as error:  # noqa: BLE001
            messagebox.showerror("保存失败", str(error), parent=self)
            return
        if data is None:
            return
        self.result = data
        if self.on_done:
            self.on_done()
        self.destroy()


def open_entry_dialog(app, main, entry=None, correction=False, on_done=None):
    EntryDialog(app, main, entry=entry, correction=correction, on_done=on_done)


class DetailDialog(tk.Toplevel):
    def __init__(self, app, entry_id: int, settlement=None, on_done=None):
        super().__init__(app)
        self.app = app
        self.entry_id = entry_id
        self.on_done = on_done
        self.title("记录详情")
        self.geometry("760x640")
        self.grab_set()
        self.entry = None
        self._build()

    def _build(self):
        self.body = ttk.Frame(self, padding=16)
        self.body.pack(fill="both", expand=True)
        if self.entry_id == 0:
            return
        data = self.app.call("entry.get", {"entry_id": self.entry_id})
        if not data:
            self.destroy()
            return
        self.entry = data["entry"]
        entry = self.entry
        header = card(self.body)
        header.pack(fill="x")
        ttk.Label(header, text=entry.get("note", "") or "（无备注）", style="CardTitle.TLabel").pack(anchor="w", padx=10, pady=(8, 2))
        ttk.Label(
            header,
            text=f"{entry['business_date']} · {entry.get('category_name','')} · {TYPE_TEXT.get(entry['type'], entry['type'])} · {STATUS_TEXT.get(entry['status'], entry['status'])}",
            style="CardMuted.TLabel",
        ).pack(anchor="w", padx=10)
        ttk.Label(header, text=f"¥{money_of(entry)}", style="Big.TLabel").pack(anchor="w", padx=10, pady=(4, 8))

        info = card(self.body)
        info.pack(fill="x", pady=8)
        details = [
            ("付款人", entry.get("payer_name", "")),
            ("提交人", entry.get("submitter_name", "")),
            ("分摊方式", "平均分摊" if entry.get("split_mode") == "AVERAGE" else "自定义"),
            ("审核人", entry.get("reviewer_name", "") or "—"),
            ("驳回原因", entry.get("reject_reason", "") or "—"),
            ("作废原因", entry.get("void_reason", "") or "—"),
        ]
        for index, (label, value) in enumerate(details):
            ttk.Label(info, text=label, style="CardMuted.TLabel").grid(row=index // 3, column=(index % 3) * 2, sticky="w", padx=8, pady=4)
            ttk.Label(info, text=str(value), style="Card.TLabel").grid(row=index // 3, column=(index % 3) * 2 + 1, sticky="w", padx=8)

        shares = data.get("shares", [])
        if shares:
            share_card = card(self.body)
            share_card.pack(fill="both", expand=True, pady=8)
            ttk.Label(share_card, text="分摊明细", style="CardTitle.TLabel").pack(anchor="w", padx=8, pady=(6, 2))
            tree = make_tree(share_card, [("name", "成员", 140), ("amount", "承担金额", 120)], height=min(6, len(shares)))
            tree.pack(fill="both", expand=True, padx=8, pady=(0, 8))
            for item in shares:
                tree.insert("", "end", values=(item["username"], item["amount"]["text"]))

        actions = ttk.Frame(self.body)
        actions.pack(fill="x", pady=(4, 0))
        is_submitter = entry.get("submitter_id") == self.app.membership_id
        can_review = self.app.can_review() and not is_submitter
        if entry["status"] == "PENDING" and can_review:
            ttk.Button(actions, text="通过审核", style="Primary.TButton", command=self.approve).pack(side="left", padx=4)
            ttk.Button(actions, text="驳回", style="Danger.TButton", command=self.reject).pack(side="left", padx=4)
        if entry["status"] in ("PENDING", "REJECTED") and is_submitter:
            ttk.Button(actions, text="编辑", command=self.edit).pack(side="left", padx=4)
        if entry["status"] == "PENDING" and is_submitter:
            ttk.Button(actions, text="撤回", command=self.withdraw).pack(side="left", padx=4)
        if entry["status"] == "APPROVED" and can_review:
            ttk.Button(actions, text="作废", style="Danger.TButton", command=self.void).pack(side="left", padx=4)
        if entry["status"] == "APPROVED":
            ttk.Button(actions, text="发起更正", command=self.correct).pack(side="left", padx=4)
        ttk.Button(actions, text="关闭", command=self.destroy).pack(side="right", padx=4)

        self.pending_corrections = []
        if entry["status"] == "APPROVED" and self.app.can_review():
            corrections = self.app.call("correction.list", {"ledger_id": entry["ledger_id"], "pending_only": True})
            if corrections:
                self.pending_corrections = [c for c in corrections.get("corrections", []) if c["original_entry_id"] == entry["id"]]
                if self.pending_corrections and self.pending_corrections[0]["requested_by"] != self.app.membership_id:
                    ttk.Button(actions, text="通过更正", style="Primary.TButton", command=self.approve_correction).pack(side="left", padx=4)
                    ttk.Button(actions, text="驳回更正", command=self.reject_correction).pack(side="left", padx=4)

    def done(self):
        if self.on_done:
            self.on_done()
        self.destroy()

    def approve(self):
        if self.app.call("review.approve", {"entry_id": self.entry_id}):
            self.done()

    def reject(self):
        reason = choose(self, "驳回记录", "驳回原因：")
        if reason and self.app.call("review.reject", {"entry_id": self.entry_id, "reason": reason.strip()}):
            self.done()

    def withdraw(self):
        if messagebox.askyesno("确认", "撤回后不能继续审核，确定撤回？", parent=self):
            if self.app.call("entry.withdraw", {"entry_id": self.entry_id, "version": self.entry["version"]}):
                self.done()

    def void(self):
        reason = choose(self, "作废记录", "作废原因：")
        if reason and self.app.call("review.void", {"entry_id": self.entry_id, "reason": reason.strip()}):
            self.done()

    def edit(self):
        EntryDialog(self.app, self.master, entry=self.entry, on_done=self.done)

    def correct(self):
        EntryDialog(self.app, self.master, entry=self.entry, correction=True, on_done=self.done)

    def approve_correction(self):
        correction = self.pending_corrections[0]
        if self.app.call("correction.approve", {"correction_id": correction["id"]}):
            self.done()

    def reject_correction(self):
        correction = self.pending_corrections[0]
        reason = choose(self, "驳回更正", "驳回原因：")
        if reason and self.app.call("correction.reject", {"correction_id": correction["id"], "reason": reason.strip()}):
            self.done()


class SettlementDetailDialog(tk.Toplevel):
    def __init__(self, app, settlement):
        super().__init__(app)
        self.title("结算快照")
        self.geometry("720x520")
        self.grab_set()
        ttk.Label(self, text=f"结算区间 {settlement['period_start']} ~ {settlement['period_end']}", style="Title.TLabel").pack(anchor="w", padx=16, pady=(14, 4))
        ttk.Label(self, text=f"区间支出 ¥{settlement['total_paid']} · 已确认快照", style="Muted.TLabel").pack(anchor="w", padx=16)
        columns = [("name", "成员", 100), ("paid", "实付", 80), ("share", "应分摊", 80), ("net", "净额", 80), ("kind", "类型", 70)]
        tree = make_tree(self, columns, height=12)
        tree.pack(fill="both", expand=True, padx=16, pady=12)
        for line in settlement.get("lines", []):
            tree.insert("", "end", values=(line["username"], line["paid"], line["share"], line["net"], line["kind"]))
        ttk.Button(self, text="关闭", command=self.destroy).pack(pady=(0, 12))


class RoleDialog(tk.Toplevel):
    def __init__(self, app, membership_id):
        super().__init__(app)
        self.app = app
        self.membership_id = membership_id
        self.result = None
        self.title("调整角色")
        self.geometry("360x260")
        self.grab_set()
        body = ttk.Frame(self, padding=16)
        body.pack(fill="both", expand=True)
        ttk.Label(body, text="角色可叠加：管理员不自动包含审核权。", style="Muted.TLabel").pack(anchor="w", pady=(0, 8))
        self.vars = {role: tk.BooleanVar() for role in ("MEMBER", "REVIEWER", "ADMIN")}
        for role, label in (("MEMBER", "普通成员"), ("REVIEWER", "审核员"), ("ADMIN", "管理员")):
            ttk.Checkbutton(body, text=label, variable=self.vars[role]).pack(anchor="w", pady=2)
        ttk.Button(body, text="保存", style="Primary.TButton", command=self.save).pack(pady=12)
        self.refresh()

    def refresh(self):
        data = self.app.call("ledger.members", {"ledger_id": self.app.ledger["id"]})
        if data:
            member = next((m for m in data.get("members", []) if m["id"] == self.membership_id), None)
            if member:
                for role, var in self.vars.items():
                    var.set(role in member.get("roles", []))

    def save(self):
        roles = [role for role, var in self.vars.items() if var.get()]
        if not roles:
            messagebox.showerror("错误", "至少保留一个角色。", parent=self)
            return
        if self.app.call("ledger.roles.set", {"ledger_id": self.app.ledger["id"], "membership_id": self.membership_id, "roles": roles}):
            self.result = True
            self.destroy()


class BudgetDialog(tk.Toplevel):
    def __init__(self, app, page):
        super().__init__(app)
        self.app = app
        self.page = page
        self.result = None
        self.title("设置预算")
        self.geometry("420x300")
        self.grab_set()
        body = ttk.Frame(self, padding=16)
        body.pack(fill="both", expand=True)
        self.month_var = tk.StringVar(value=page.month_var.get() or DEFAULT_MONTH)
        self.category_var = tk.StringVar(value="总预算")
        self.amount_var = tk.StringVar()
        ttk.Label(body, text="月份", style="Muted.TLabel").pack(anchor="w")
        ttk.Entry(body, textvariable=self.month_var).pack(fill="x", pady=(0, 8))
        ttk.Label(body, text="类别", style="Muted.TLabel").pack(anchor="w")
        categories = self.app.call("ledger.categories", {"ledger_id": page.ledger_id})
        names = ["总预算"] + [c["name"] for c in categories.get("categories", []) if c["type"] == "EXPENSE"]
        ttk.Combobox(body, textvariable=self.category_var, values=names, state="readonly").pack(fill="x", pady=(0, 8))
        ttk.Label(body, text="预算金额", style="Muted.TLabel").pack(anchor="w")
        ttk.Entry(body, textvariable=self.amount_var).pack(fill="x", pady=(0, 12))
        ttk.Button(body, text="保存", style="Primary.TButton", command=self.save).pack()

    def save(self):
        category_id = 0
        if self.category_var.get() != "总预算":
            data = self.app.call("ledger.categories", {"ledger_id": self.page.ledger_id})
            category = next((c for c in data.get("categories", []) if c["name"] == self.category_var.get()), None)
            if category:
                category_id = category["id"]
        if self.app.call(
            "budget.set",
            {
                "ledger_id": self.page.ledger_id,
                "month": self.month_var.get().strip(),
                "category_id": category_id,
                "amount": self.amount_var.get().strip(),
            },
        ):
            self.result = True
            self.destroy()


PAGES = {
    "ledgers": LedgersPage,
    "dashboard": DashboardPage,
    "records": RecordsPage,
    "stats": StatsPage,
    "settlement": SettlementPage,
    "members": MembersPage,
    "logs": LogsPage,
}

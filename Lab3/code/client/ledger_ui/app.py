"""合账桌面客户端：登录窗口 + 主窗口（侧边栏导航）。"""
from __future__ import annotations

import tkinter as tk
from tkinter import messagebox, ttk

import pages
from api import ApiError, LedgerApi
from theme import COLORS, FONT, FONT_BIG, FONT_SMALL, apply_theme


class App(tk.Tk):
    def __init__(self, host: str = "127.0.0.1", port: int = 8765) -> None:
        super().__init__()
        self.title("合账 Ledger · 多人共享记账")
        self.geometry("1200x880+0+0")
        self.minsize(1080, 760)
        apply_theme(self)
        self.api = LedgerApi(host, port)
        self.token = ""
        self.user: dict = {}
        self.ledger: dict | None = None
        self.roles: list[str] = []
        self.membership_id = 0
        self.main_window: MainWindow | None = None
        self.login_frame: LoginFrame | None = None
        self.protocol("WM_DELETE_WINDOW", self.on_close)
        self.show_login()

    # ---------- helpers ----------
    def call(self, action: str, data: dict | None = None, silent: bool = False):
        try:
            return self.api.call(action, data or {}, self.token)
        except ApiError as error:
            if not silent:
                messagebox.showerror("操作失败", f"[{error.code}] {error.message}", parent=self)
            return None

    def can_review(self) -> bool:
        return "REVIEWER" in self.roles

    def is_admin(self) -> bool:
        return "ADMIN" in self.roles

    # ---------- screens ----------
    def clear(self) -> None:
        for child in self.winfo_children():
            child.destroy()

    def show_login(self) -> None:
        self.clear()
        self.ledger = None
        self.roles = []
        self.membership_id = 0
        self.login_frame = LoginFrame(self)
        self.login_frame.pack(fill="both", expand=True)

    def on_login(self, user: dict, token: str) -> None:
        self.user = user
        self.token = token
        self.clear()
        self.main_window = MainWindow(self)
        self.main_window.pack(fill="both", expand=True)

    def logout(self) -> None:
        if self.token:
            self.api.call("auth.logout", {}, self.token)
        self.token = ""
        self.user = {}
        self.show_login()

    def on_close(self) -> None:
        try:
            self.api.close()
        finally:
            self.destroy()


class LoginFrame(ttk.Frame):
    def __init__(self, app: App) -> None:
        super().__init__(app)
        self.app = app
        wrapper = ttk.Frame(self)
        wrapper.place(relx=0.5, rely=0.5, anchor="center")
        card = ttk.Frame(wrapper, style="Card.TFrame", padding=26)
        card.pack()
        ttk.Label(card, text="合账 Ledger", style="CardTitle.TLabel", font=("Noto Sans SC", 18, "bold")).pack(anchor="w")
        ttk.Label(
            card,
            text="多人共享记账系统 · 登录后按账本级权限访问",
            style="CardMuted.TLabel",
        ).pack(anchor="w", pady=(4, 14))

        notebook = ttk.Notebook(card)
        notebook.pack(fill="x")
        notebook.add(self._login_tab(notebook), text="登录")
        notebook.add(self._register_tab(notebook), text="注册")
        notebook.add(self._reset_tab(notebook), text="找回密码")

    def _field(self, parent, label: str, show: str | None = None):
        ttk.Label(parent, text=label, style="CardMuted.TLabel").pack(anchor="w", pady=(6, 2))
        entry = ttk.Entry(parent, width=34, show=show)
        entry.pack(fill="x")
        return entry

    def _login_tab(self, parent):
        tab = ttk.Frame(parent, style="Card.TFrame", padding=(0, 12), height=410)
        tab.pack_propagate(False)
        self.login_user = self._field(tab, "用户名或邮箱")
        self.login_password = self._field(tab, "密码", "•")
        button = ttk.Button(tab, text="登录", style="Primary.TButton", command=self.do_login)
        button.pack(fill="x", pady=(14, 6))
        ttk.Label(tab, text="演示账号：alice / Alice1234", style="CardMuted.TLabel").pack(anchor="w")
        return tab

    def _register_tab(self, parent):
        tab = ttk.Frame(parent, style="Card.TFrame", padding=(0, 12), height=410)
        tab.pack_propagate(False)
        self.reg_user = self._field(tab, "用户名（3-30 字符）")
        self.reg_email = self._field(tab, "邮箱")
        self.reg_password = self._field(tab, "密码（8-64 位，含字母和数字）", "•")
        ttk.Button(tab, text="注册并获取验证码", style="Primary.TButton", command=self.do_register).pack(fill="x", pady=(12, 6))
        self.reg_code = self._field(tab, "邮箱验证码")
        ttk.Button(tab, text="验证邮箱", command=self.do_verify).pack(fill="x", pady=(6, 0))
        self.reg_hint = ttk.Label(tab, text="", style="CardMuted.TLabel", wraplength=320)
        self.reg_hint.pack(anchor="w", pady=(8, 0))
        return tab

    def _reset_tab(self, parent):
        tab = ttk.Frame(parent, style="Card.TFrame", padding=(0, 12), height=410)
        tab.pack_propagate(False)
        self.reset_email = self._field(tab, "注册邮箱")
        ttk.Button(tab, text="发送验证码", command=self.do_request_reset).pack(fill="x", pady=(10, 6))
        self.reset_code = self._field(tab, "验证码")
        self.reset_password = self._field(tab, "新密码", "•")
        ttk.Button(tab, text="重置密码", style="Primary.TButton", command=self.do_confirm_reset).pack(fill="x", pady=(10, 0))
        self.reset_hint = ttk.Label(tab, text="", style="CardMuted.TLabel", wraplength=320)
        self.reset_hint.pack(anchor="w", pady=(8, 0))
        return tab

    # ---------- actions ----------
    def do_login(self) -> None:
        try:
            data = self.app.api.call(
                "auth.login",
                {"username": self.login_user.get().strip(), "password": self.login_password.get()},
            )
            self.app.on_login(data["user"], data["token"])
        except ApiError as error:
            messagebox.showerror("登录失败", f"[{error.code}] {error.message}", parent=self)

    def do_register(self) -> None:
        try:
            data = self.app.api.call(
                "auth.register",
                {
                    "username": self.reg_user.get().strip(),
                    "email": self.reg_email.get().strip(),
                    "password": self.reg_password.get(),
                },
            )
            self.reg_hint.configure(text=f"验证码（演示模式，不发送真实邮件）：{data.get('dev_code', '')}")
        except ApiError as error:
            messagebox.showerror("注册失败", f"[{error.code}] {error.message}", parent=self)

    def do_verify(self) -> None:
        try:
            self.app.api.call(
                "auth.verify",
                {"email": self.reg_email.get().strip(), "code": self.reg_code.get().strip()},
            )
            messagebox.showinfo("验证成功", "邮箱已验证，请切换到登录页登录。", parent=self)
        except ApiError as error:
            messagebox.showerror("验证失败", f"[{error.code}] {error.message}", parent=self)

    def do_request_reset(self) -> None:
        try:
            data = self.app.api.call("auth.request_reset", {"email": self.reset_email.get().strip()})
            code = data.get("dev_code")
            self.reset_hint.configure(text=f"验证码（演示模式）：{code}" if code else data.get("message", "已发送"))
        except ApiError as error:
            messagebox.showerror("发送失败", f"[{error.code}] {error.message}", parent=self)

    def do_confirm_reset(self) -> None:
        try:
            self.app.api.call(
                "auth.confirm_reset",
                {
                    "email": self.reset_email.get().strip(),
                    "code": self.reset_code.get().strip(),
                    "password": self.reset_password.get(),
                },
            )
            messagebox.showinfo("重置成功", "密码已更新，请重新登录。", parent=self)
        except ApiError as error:
            messagebox.showerror("重置失败", f"[{error.code}] {error.message}", parent=self)


class MainWindow(ttk.Frame):
    def __init__(self, app: App) -> None:
        super().__init__(app)
        self.app = app
        self.current_page = ""
        self.nav_buttons: dict[str, ttk.Button] = {}
        self._build()

    def _build(self) -> None:
        sidebar = tk.Frame(self, bg=COLORS["sidebar"], width=220)
        sidebar.pack(side="left", fill="y")
        sidebar.pack_propagate(False)

        brand = tk.Frame(sidebar, bg=COLORS["sidebar"])
        brand.pack(fill="x", padx=16, pady=(18, 10))
        tk.Label(brand, text="合账", bg=COLORS["sidebar"], fg="#FFFFFF", font=("Noto Sans SC", 17, "bold")).pack(anchor="w")
        tk.Label(brand, text="SHARED LEDGER", bg=COLORS["sidebar"], fg="#5B7395", font=("Noto Sans SC", 7)).pack(anchor="w")

        self.ledger_label = tk.Label(
            sidebar,
            text="未选择账本",
            bg="#12294A",
            fg="#E2E8F0",
            anchor="w",
            padx=10,
            pady=7,
            font=("Noto Sans SC", 9),
        )
        self.ledger_label.pack(fill="x", padx=10, pady=(6, 12))

        nav = [
            ("我的账本", "ledgers"),
            ("总览", "dashboard"),
            ("记录中心", "records"),
            ("统计与预算", "stats"),
            ("结算中心", "settlement"),
            ("成员与邀请", "members"),
            ("审计日志", "logs"),
        ]
        for label, key in nav:
            button = ttk.Button(sidebar, text=label, style="Side.TButton", command=lambda k=key: self.show_page(k))
            button.pack(fill="x", padx=10, pady=1)
            self.nav_buttons[key] = button

        ttk.Button(
            sidebar,
            text="＋ 记一笔",
            style="Primary.TButton",
            command=lambda: pages.open_entry_dialog(self.app, self),
        ).pack(fill="x", padx=10, pady=(14, 4))

        bottom = tk.Frame(sidebar, bg=COLORS["sidebar"])
        bottom.pack(side="bottom", fill="x", padx=12, pady=12)
        self.user_label = tk.Label(
            bottom,
            text="",
            bg=COLORS["sidebar"],
            fg="#CBD5E1",
            anchor="w",
            font=("Noto Sans SC", 9),
        )
        self.user_label.pack(fill="x")
        ttk.Button(bottom, text="退出登录", command=self.app.logout).pack(fill="x", pady=(6, 0))

        right = ttk.Frame(self)
        right.pack(side="left", fill="both", expand=True)
        topbar = ttk.Frame(right, style="Card.TFrame", padding=(16, 10))
        topbar.pack(fill="x")
        self.page_title = ttk.Label(topbar, text="总览", style="CardTitle.TLabel", font=("Noto Sans SC", 13, "bold"))
        self.page_title.pack(side="left")
        self.top_ledger = ttk.Label(topbar, text="", style="CardMuted.TLabel")
        self.top_ledger.pack(side="left", padx=14)
        ttk.Button(topbar, text="刷新", command=self.refresh).pack(side="right", padx=4)
        ttk.Button(topbar, text="切换账本", command=lambda: self.show_page("ledgers")).pack(side="right", padx=4)

        self.content = ttk.Frame(right)
        self.content.pack(fill="both", expand=True, padx=16, pady=12)
        self.user_label.configure(text=f"{self.app.user.get('username', '')} · 已登录")
        self.after(60, self.bootstrap)

    def bootstrap(self) -> None:
        ledgers = self.app.call("ledger.list", silent=True)
        items = ledgers.get("ledgers", []) if ledgers else []
        if not items:
            self.show_page("ledgers")
            return
        self.app.ledger = items[0]
        first = items[0]
        self.select_ledger(first["id"], show=False)
        self.show_page("dashboard")

    def select_ledger(self, ledger_id: int, show: bool = True) -> None:
        data = self.app.call("ledger.get", {"ledger_id": ledger_id})
        if not data:
            return
        self.app.ledger = data["ledger"]
        self.app.roles = data.get("roles", [])
        self.app.membership_id = data.get("membership_id", 0)
        self.ledger_label.configure(text=data["ledger"]["name"])
        self.top_ledger.configure(text=f"当前账本：{data['ledger']['name']} · {' / '.join(self.app.roles)}")
        if show:
            self.refresh()

    def show_page(self, name: str) -> None:
        page_class = pages.PAGES.get(name)
        if page_class is None:
            return
        for child in self.content.winfo_children():
            child.destroy()
        self.current_page = name
        for key, button in self.nav_buttons.items():
            button.configure(style="SideActive.TButton" if key == name else "Side.TButton")
        page = page_class(self.app, self.content, self)
        page.pack(fill="both", expand=True)
        self.page_title.configure(text=pages.PAGE_TITLES.get(name, name))
        self.refresh()

    def refresh(self) -> None:
        if not self.current_page:
            return
        page = self.content.winfo_children()
        if page and hasattr(page[0], "refresh"):
            page[0].refresh()

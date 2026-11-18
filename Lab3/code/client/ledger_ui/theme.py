"""Tkinter 主题：与实验二界面设计保持一致的配色与控件样式。"""
from __future__ import annotations

import tkinter as tk
from tkinter import ttk

COLORS = {
    "bg": "#F5F7FB",
    "card": "#FFFFFF",
    "sidebar": "#0B1B33",
    "sidebar_muted": "#93A7C4",
    "sidebar_active": "#1D4ED8",
    "primary": "#1D4ED8",
    "primary_dark": "#1E40AF",
    "text": "#0F172A",
    "muted": "#7C8BA1",
    "line": "#E2E8F0",
    "green": "#047857",
    "red": "#B91C1C",
    "amber": "#B45309",
    "soft": "#EEF2F7",
}

FONT = ("Noto Sans SC", 10)
FONT_SMALL = ("Noto Sans SC", 9)
FONT_TITLE = ("Noto Sans SC", 15, "bold")
FONT_BIG = ("Noto Sans SC", 20, "bold")


def apply_theme(root: tk.Tk) -> None:
    style = ttk.Style(root)
    style.theme_use("clam")
    root.configure(bg=COLORS["bg"])

    style.configure(".", font=FONT, background=COLORS["bg"], foreground=COLORS["text"])
    style.configure("TFrame", background=COLORS["bg"])
    style.configure("Card.TFrame", background=COLORS["card"], relief="flat")
    style.configure("TLabel", background=COLORS["bg"], foreground=COLORS["text"])
    style.configure("Card.TLabel", background=COLORS["card"])
    style.configure("Muted.TLabel", background=COLORS["bg"], foreground=COLORS["muted"], font=FONT_SMALL)
    style.configure("CardMuted.TLabel", background=COLORS["card"], foreground=COLORS["muted"], font=FONT_SMALL)
    style.configure("Title.TLabel", background=COLORS["bg"], font=FONT_TITLE)
    style.configure("Big.TLabel", background=COLORS["card"], font=FONT_BIG)
    style.configure("CardTitle.TLabel", background=COLORS["card"], font=("Noto Sans SC", 11, "bold"))
    style.configure("Green.TLabel", background=COLORS["card"], foreground=COLORS["green"])
    style.configure("Red.TLabel", background=COLORS["card"], foreground=COLORS["red"])

    style.configure(
        "TButton",
        font=FONT,
        padding=(10, 6),
        background=COLORS["card"],
        foreground=COLORS["text"],
        bordercolor=COLORS["line"],
        focusthickness=0,
    )
    style.map("TButton", background=[("active", COLORS["soft"])])
    style.configure(
        "Primary.TButton",
        font=FONT,
        padding=(12, 7),
        background=COLORS["primary"],
        foreground="#FFFFFF",
        bordercolor=COLORS["primary"],
    )
    style.map("Primary.TButton", background=[("active", COLORS["primary_dark"])])
    style.configure(
        "Danger.TButton",
        font=FONT,
        padding=(10, 6),
        background="#FEF2F2",
        foreground=COLORS["red"],
        bordercolor="#FECACA",
    )
    style.configure(
        "Side.TButton",
        font=FONT,
        padding=(12, 9),
        background=COLORS["sidebar"],
        foreground=COLORS["sidebar_muted"],
        borderwidth=0,
        anchor="w",
    )
    style.map("Side.TButton", background=[("active", "#12294A")], foreground=[("active", "#FFFFFF")])
    style.configure(
        "SideActive.TButton",
        font=("Noto Sans SC", 10, "bold"),
        padding=(12, 9),
        background=COLORS["sidebar_active"],
        foreground="#FFFFFF",
        borderwidth=0,
        anchor="w",
    )

    style.configure(
        "Treeview",
        font=FONT_SMALL,
        rowheight=26,
        background=COLORS["card"],
        fieldbackground=COLORS["card"],
        bordercolor=COLORS["line"],
    )
    style.configure(
        "Treeview.Heading",
        font=("Noto Sans SC", 9, "bold"),
        background="#F1F5F9",
        foreground="#475569",
        relief="flat",
        padding=(4, 4),
    )
    style.map("Treeview", background=[("selected", "#DBEAFE")], foreground=[("selected", COLORS["text"])])
    style.configure("TNotebook", background=COLORS["bg"], borderwidth=0)
    style.configure("TNotebook.Tab", font=FONT, padding=(14, 7))
    style.configure("TEntry", fieldbackground="#FFFFFF", bordercolor=COLORS["line"], padding=4)
    style.configure("TCombobox", fieldbackground="#FFFFFF", padding=4)
    style.configure("TSpinbox", padding=4)

#!/usr/bin/env python3
"""生成多人共享记账系统的高保真 UI 设计稿（10 个界面）。

运行后输出 Lab2/src/ui/out/*.html，再交给 shot_ui.py 用无头浏览器截图。
所有页面共用同一套设计系统（颜色、字体、栅格、组件），
数据围绕同一个示例账本"云南毕业旅行"保持一致。
"""
from __future__ import annotations

from pathlib import Path

OUT = Path(__file__).resolve().parent / "out"

BRAND = "合账"
BRAND_SUB = "SHARED LEDGER"

# ---------------------------------------------------------------- icons
ICONS = {
    "home": "<path d='M3 10.5 12 3l9 7.5'/><path d='M5.5 9.5V20a1 1 0 0 0 1 1H10v-5h4v5h3.5a1 1 0 0 0 1-1V9.5'/>",
    "list": "<path d='M8 6h13M8 12h13M8 18h13'/><circle cx='3.5' cy='6' r='1'/><circle cx='3.5' cy='12' r='1'/><circle cx='3.5' cy='18' r='1'/>",
    "plus": "<path d='M12 5v14M5 12h14'/>",
    "check": "<path d='m4 12.5 5 5L20 6.5'/>",
    "pie": "<path d='M12 3a9 9 0 1 0 9 9h-9V3Z'/><path d='M15 3.5A9 9 0 0 1 20.5 9H15V3.5Z'/>",
    "wallet": "<path d='M3 7.5A2.5 2.5 0 0 1 5.5 5H19v14H5.5A2.5 2.5 0 0 1 3 16.5v-9Z'/><path d='M3 8h13'/><circle cx='16.5' cy='12' r='1.2'/>",
    "users": "<circle cx='9' cy='8' r='3.2'/><path d='M3 20c0-3.3 2.7-6 6-6s6 2.7 6 6'/><path d='M16 5.5a3 3 0 0 1 0 5.6M17.5 14.2c2.1.7 3.5 2.6 3.5 5.8'/>",
    "file": "<path d='M14 3H6.5A1.5 1.5 0 0 0 5 4.5v15A1.5 1.5 0 0 0 6.5 21h11a1.5 1.5 0 0 0 1.5-1.5V8l-5-5Z'/><path d='M14 3v5h5M8.5 13h7M8.5 17h5'/>",
    "bell": "<path d='M18 8a6 6 0 1 0-12 0c0 6-2 7-2 7h16s-2-1-2-7'/><path d='M10.3 20a2 2 0 0 0 3.4 0'/>",
    "search": "<circle cx='11' cy='11' r='6.5'/><path d='m16 16 4.5 4.5'/>",
    "chevron": "<path d='m6 9 6 6 6-6'/>",
    "settings": "<circle cx='12' cy='12' r='3'/><path d='M19.4 15a1.7 1.7 0 0 0 .3 1.9l.1.1a2 2 0 1 1-2.8 2.8l-.1-.1a1.7 1.7 0 0 0-2.9 1.2 2 2 0 1 1-4 0 1.7 1.7 0 0 0-2.9-1.2l-.1.1a2 2 0 1 1-2.8-2.8l.1-.1A1.7 1.7 0 0 0 3 15a2 2 0 1 1 0-4 1.7 1.7 0 0 0 1.5-2.5l-.1-.1a2 2 0 1 1 2.8-2.8l.1.1A1.7 1.7 0 0 0 10 4.6a2 2 0 1 1 4 0 1.7 1.7 0 0 0 2.9 1.2l.1-.1a2 2 0 1 1 2.8 2.8l-.1.1A1.7 1.7 0 0 0 19.4 11a2 2 0 1 1 0 4Z'/>",
    "logout": "<path d='M9 21H5.5A1.5 1.5 0 0 1 4 19.5v-15A1.5 1.5 0 0 1 5.5 3H9'/><path d='m16 16 4-4-4-4M20 12H9'/>",
    "arrow-up": "<path d='M12 19V5M6 11l6-6 6 6'/>",
    "arrow-down": "<path d='M12 5v14M18 13l-6 6-6-6'/>",
    "clock": "<circle cx='12' cy='12' r='8.5'/><path d='M12 7.5V12l3.2 2'/>",
    "filter": "<path d='M4 5h16l-6.2 7.5V20l-3.6-2v-5.5L4 5Z'/>",
    "download": "<path d='M12 4v10M7.5 10l4.5 4.5L16.5 10'/><path d='M5 19.5h14'/>",
    "more": "<circle cx='6' cy='12' r='1.4'/><circle cx='12' cy='12' r='1.4'/><circle cx='18' cy='12' r='1.4'/>",
    "arrow-left": "<path d='M19 12H5M11 18l-6-6 6-6'/>",
    "lock": "<rect x='4.5' y='10.5' width='15' height='10' rx='2'/><path d='M8 10.5V8a4 4 0 0 1 8 0v2.5'/>",
    "mail": "<rect x='3' y='5' width='18' height='14' rx='2'/><path d='m3.8 6.5 8.2 6 8.2-6'/>",
    "copy": "<rect x='9' y='9' width='11' height='11' rx='2'/><path d='M15 9V6a2 2 0 0 0-2-2H6a2 2 0 0 0-2 2v7a2 2 0 0 0 2 2h3'/>",
    "shield": "<path d='M12 3 5 6v5.5c0 4.4 3 7.8 7 9.5 4-1.7 7-5.1 7-9.5V6l-7-3Z'/><path d='m9 12 2 2 4-4'/>",
    "chart": "<path d='M4 20V10M10 20V4M16 20v-7M22 20H2'/>",
    "coins": "<ellipse cx='9' cy='6.5' rx='5.5' ry='2.5'/><path d='M3.5 6.5v4c0 1.4 2.5 2.5 5.5 2.5s5.5-1.1 5.5-2.5v-4'/><path d='M14.5 9.2c2.5.3 4.5 1.2 4.5 2.3v4c0 1.4-2.5 2.5-5.5 2.5-1 0-2-.1-2.8-.4'/>",
    "sparkle": "<path d='M12 3v4M12 17v4M3 12h4M17 12h4M5.6 5.6l2.8 2.8M15.6 15.6l2.8 2.8M18.4 5.6l-2.8 2.8M8.4 15.6l-2.8 2.8'/>",
    "calendar": "<rect x='3.5' y='5' width='17' height='15.5' rx='2'/><path d='M3.5 10h17M8 3.5V6M16 3.5V6'/>",
    "edit": "<path d='M4 20h4l10-10-4-4L4 16v4Z'/><path d='m13.5 6.5 4 4'/>",
    "alert": "<path d='M12 4 3 20h18L12 4Z'/><path d='M12 10v4M12 17.2v.2'/>",
    "send": "<path d='M21 3 10.5 13.5M21 3l-6.5 18-4-8-8-4L21 3Z'/>",
}


def icon(name: str, size: int = 18, cls: str = "") -> str:
    return (
        f"<svg class='ic {cls}' width='{size}' height='{size}' viewBox='0 0 24 24' "
        f"fill='none' stroke='currentColor' stroke-width='1.8' stroke-linecap='round' "
        f"stroke-linejoin='round'>{ICONS[name]}</svg>"
    )


# ---------------------------------------------------------------- css
CSS = """
*{box-sizing:border-box;margin:0;padding:0}
html,body{width:1440px;height:900px;overflow:hidden}
body{font-family:"Noto Sans SC",-apple-system,"Segoe UI",sans-serif;background:#F5F7FB;color:#0F172A;
     font-size:13px;line-height:1.55;-webkit-font-smoothing:antialiased}
.ic{display:inline-block;vertical-align:middle;flex:0 0 auto}
a{text-decoration:none;color:inherit}
h1,h2,h3,h4{font-weight:600;letter-spacing:.2px}
.muted{color:#7C8BA1}
.small{font-size:11.5px}
.num{font-variant-numeric:tabular-nums;font-feature-settings:"tnum"}
.mono{font-family:"Cascadia Mono","Consolas",monospace}

/* ---------- app shell ---------- */
.app{display:flex;height:900px}
.sidebar{width:228px;flex:0 0 228px;background:#0B1B33;display:flex;flex-direction:column;padding:18px 14px 16px}
.brand{display:flex;align-items:center;gap:10px;padding:2px 8px 16px}
.logo{width:34px;height:34px;border-radius:10px;background:linear-gradient(135deg,#3B82F6,#1D4ED8);
      display:grid;place-items:center;color:#fff;font-weight:700;font-size:16px;box-shadow:0 6px 14px rgba(37,99,235,.4)}
.brand-name{color:#fff;font-size:16px;font-weight:600}
.brand-sub{font-size:9px;color:#5B7395;letter-spacing:1.6px}
.ledger-pill{margin:0 4px 14px;padding:9px 11px;border-radius:9px;background:#12294A;border:1px solid #1E3A5F;
             display:flex;align-items:center;gap:8px;color:#E2E8F0;font-size:12px}
.ledger-pill .dot{width:7px;height:7px;border-radius:50%;background:#34D399;box-shadow:0 0 0 3px rgba(52,211,153,.16)}
.ledger-pill .chev{margin-left:auto;color:#7B93B5}
.nav{display:flex;flex-direction:column;gap:2px}
.nav-label{font-size:9.5px;color:#4C6486;letter-spacing:1.4px;padding:14px 12px 6px}
.nav a{display:flex;align-items:center;gap:10px;padding:8.5px 12px;border-radius:8px;color:#93A7C4;font-size:12.5px}
.nav a .badge{margin-left:auto;background:#DC2626;color:#fff;border-radius:9px;min-width:18px;text-align:center;
              font-size:10px;line-height:16px;padding:0 5px}
.nav a.active{background:#1D4ED8;color:#fff;box-shadow:0 8px 18px rgba(29,78,216,.35)}
.sidebar-foot{margin-top:auto;border-top:1px solid #1B2E4A;padding:12px 6px 0;display:flex;align-items:center;gap:9px;color:#CBD5E1}
.avatar{width:30px;height:30px;border-radius:50%;display:grid;place-items:center;font-size:11px;font-weight:600;
        background:#1E3A5F;color:#BFDBFE;flex:0 0 auto}
.avatar.g{background:#134E4A;color:#6EE7B7}.avatar.o{background:#4C3517;color:#FCD34D}
.avatar.p{background:#3B1D4E;color:#D8B4FE}.avatar.b{background:#12294A;color:#93C5FD}
.user-name{color:#E7EDF7;font-size:12px}
.user-role{font-size:10px;color:#7B93B5}

.main{flex:1;min-width:0;display:flex;flex-direction:column}
.topbar{height:62px;flex:0 0 62px;background:#fff;border-bottom:1px solid #E8EDF5;display:flex;align-items:center;
        gap:14px;padding:0 26px}
.crumb{display:flex;align-items:center;gap:8px;font-size:12.5px;color:#7C8BA1}
.crumb b{color:#0F172A;font-weight:600;font-size:13.5px}
.crumb .sep{color:#CBD5E1}
.top-search{margin-left:auto;display:flex;align-items:center;gap:8px;background:#F5F7FB;border:1px solid #E8EDF5;
            border-radius:9px;padding:7px 12px;width:230px;color:#94A3B8;font-size:12px}
.icon-btn{width:34px;height:34px;border-radius:9px;border:1px solid #E8EDF5;background:#fff;display:grid;
          place-items:center;color:#64748B;position:relative}
.icon-btn .dot{position:absolute;top:7px;right:8px;width:6px;height:6px;border-radius:50%;background:#DC2626;border:1.5px solid #fff}
.top-user{display:flex;align-items:center;gap:8px;padding-left:6px}
.page{flex:1;min-height:0;padding:20px 26px 0}

/* ---------- generic ---------- */
.card{background:#fff;border:1px solid #E8EDF5;border-radius:14px;box-shadow:0 1px 2px rgba(15,23,42,.03)}
.card-pad{padding:16px 18px}
.row{display:flex;align-items:center;gap:10px}
.between{display:flex;align-items:center;justify-content:space-between}
.grow{flex:1;min-width:0}
.page-head{display:flex;align-items:flex-start;justify-content:space-between;margin-bottom:16px}
.page-title{font-size:19px;font-weight:600;letter-spacing:.3px}
.page-sub{color:#7C8BA1;font-size:12px;margin-top:2px}
.btn{display:inline-flex;align-items:center;gap:6px;border-radius:9px;padding:8px 14px;font-size:12.5px;
     border:1px solid #DCE4EF;background:#fff;color:#334155;cursor:pointer;font-weight:500;white-space:nowrap}
.btn.primary{background:#1D4ED8;border-color:#1D4ED8;color:#fff;box-shadow:0 6px 14px rgba(29,78,216,.28)}
.btn.ghost{background:#F8FAFC}
.btn.danger{color:#B91C1C;border-color:#FECACA;background:#FEF2F2}
.btn.sm{padding:5px 10px;font-size:11.5px;border-radius:7px}
.btn.link{border:none;background:none;color:#1D4ED8;padding:0}
.tag{display:inline-flex;align-items:center;gap:5px;border-radius:6px;padding:2px 8px;font-size:11px;font-weight:500;white-space:nowrap}
.tag.green{background:#ECFDF5;color:#047857}.tag.red{background:#FEF2F2;color:#B91C1C}
.tag.amber{background:#FFFBEB;color:#B45309}.tag.blue{background:#EFF6FF;color:#1D4ED8}
.tag.gray{background:#F1F5F9;color:#475569}.tag.purple{background:#F5F3FF;color:#6D28D9}
.tag .d{width:5px;height:5px;border-radius:50%;background:currentColor}
.divider{height:1px;background:#EEF2F7;margin:12px 0}
.kpi{padding:14px 16px;border-radius:14px;background:#fff;border:1px solid #E8EDF5}
.kpi .label{color:#7C8BA1;font-size:11.5px;display:flex;align-items:center;gap:6px}
.kpi .value{font-size:23px;font-weight:600;margin-top:6px;letter-spacing:.2px}
.kpi .foot{font-size:11px;color:#94A3B8;margin-top:4px}
.kpi .icon{width:28px;height:28px;border-radius:8px;display:grid;place-items:center}
.g-up{color:#DC2626}.g-down{color:#059669}

table{width:100%;border-collapse:collapse}
th{font-size:11px;color:#8A99AE;font-weight:500;text-align:left;padding:9px 10px;background:#F8FAFC;
   border-bottom:1px solid #EEF2F7;white-space:nowrap}
td{padding:9px 10px;border-bottom:1px solid #F1F5F9;font-size:12.5px;vertical-align:middle;white-space:nowrap}
tr:last-child td{border-bottom:none}
.t-right{text-align:right}.t-center{text-align:center}
.amount{font-weight:600;font-variant-numeric:tabular-nums}
.amount.in{color:#047857}.amount.out{color:#0F172A}
.amount.neg{color:#B91C1C}
.who{display:flex;align-items:center;gap:7px}
.avatar.xs{width:22px;height:22px;font-size:9.5px}
.avatar.sm{width:26px;height:26px;font-size:10px}
.avatar.lg{width:38px;height:38px;font-size:13px}
.stack{display:flex;flex-direction:column;gap:14px}
.grid{display:grid;gap:14px}
.chip{display:inline-flex;align-items:center;gap:6px;border:1px solid #E2E8F0;border-radius:8px;padding:5px 10px;
      font-size:12px;color:#475569;background:#fff}
.chip.on{border-color:#BFDBFE;background:#EFF6FF;color:#1D4ED8;font-weight:500}
.chip .x{color:#94A3B8;font-size:14px;line-height:1}
select,input[type=text],input[type=date],input[type=password],textarea{
  font-family:inherit;font-size:12.5px;color:#0F172A;border:1px solid #DCE4EF;border-radius:8px;
  background:#fff;padding:7px 10px;outline:none;width:100%}
select{appearance:none;background-image:url("data:image/svg+xml,%3Csvg xmlns='http://www.w3.org/2000/svg' width='12' height='12' viewBox='0 0 24 24' fill='none' stroke='%2394A3B8' stroke-width='2'%3E%3Cpath d='m6 9 6 6 6-6'/%3E%3C/svg%3E");
       background-repeat:no-repeat;background-position:right 9px center;padding-right:26px}
.field label{display:block;font-size:11.5px;color:#7C8BA1;margin-bottom:5px}
.seg{display:inline-flex;background:#F1F5F9;border-radius:9px;padding:3px;gap:2px}
.seg span{padding:5px 12px;border-radius:7px;font-size:12px;color:#64748B;cursor:pointer}
.seg span.on{background:#fff;color:#0F172A;font-weight:600;box-shadow:0 1px 3px rgba(15,23,42,.1)}
.progress{height:7px;border-radius:99px;background:#EEF2F7;overflow:hidden}
.progress i{display:block;height:100%;border-radius:99px;background:#2563EB}
.progress.warn i{background:#D97706}.progress.bad i{background:#DC2626}.progress.ok i{background:#059669}
.tabs{display:flex;gap:20px;border-bottom:1px solid #E8EDF5}
.tabs a{padding:9px 0 10px;font-size:13px;color:#7C8BA1;position:relative}
.tabs a.on{color:#0F172A;font-weight:600}
.tabs a.on:after{content:"";position:absolute;left:0;right:0;bottom:-1px;height:2px;background:#1D4ED8;border-radius:2px}
.tabs a .badge{background:#FEE2E2;color:#B91C1C;border-radius:8px;font-size:10px;padding:1px 6px;margin-left:6px}
.pager{display:flex;align-items:center;gap:6px;justify-content:flex-end;font-size:12px;color:#64748B}
.pager b{display:grid;place-items:center;width:26px;height:26px;border-radius:7px;background:#1D4ED8;color:#fff;font-weight:500}
.pager span{display:grid;place-items:center;width:26px;height:26px;border-radius:7px;border:1px solid #E8EDF5;background:#fff}
.note{display:flex;gap:9px;border-radius:10px;padding:10px 12px;font-size:11.5px;line-height:1.6}
.note.amber{background:#FFFBEB;color:#92400E;border:1px solid #FDE68A}
.note.blue{background:#EFF6FF;color:#1E40AF;border:1px solid #BFDBFE}
.note.red{background:#FEF2F2;color:#991B1B;border:1px solid #FECACA}
.note .ic{margin-top:2px}

/* ---------- login ---------- */
.login{display:flex;height:900px}
.login-left{width:800px;background:linear-gradient(150deg,#0B1B33 0%,#12305C 55%,#1D4ED8 130%);
            padding:56px 64px;position:relative;overflow:hidden;color:#fff;display:flex;flex-direction:column}
.login-left .glow{position:absolute;width:520px;height:520px;border-radius:50%;right:-160px;top:-120px;
                  background:radial-gradient(circle,rgba(59,130,246,.55),transparent 62%)}
.login-left .glow2{position:absolute;width:420px;height:420px;border-radius:50%;left:-140px;bottom:-180px;
                   background:radial-gradient(circle,rgba(16,185,129,.25),transparent 65%)}
.login-brand{display:flex;align-items:center;gap:12px;position:relative}
.login-brand .logo{width:42px;height:42px;font-size:19px;border-radius:12px}
.login-brand div b{font-size:19px;display:block}
.login-brand div span{font-size:9.5px;color:#93C5FD;letter-spacing:2px}
.login-title{font-size:38px;line-height:1.3;font-weight:600;margin-top:78px;position:relative;letter-spacing:1px}
.login-title em{font-style:normal;color:#93C5FD}
.login-desc{margin-top:16px;color:#B9CBE6;font-size:13.5px;line-height:1.9;position:relative}
.login-points{margin-top:34px;display:flex;flex-direction:column;gap:14px;position:relative}
.login-points div{display:flex;gap:11px;align-items:flex-start;font-size:12.5px;color:#D7E3F5}
.login-points i{width:22px;height:22px;border-radius:7px;background:rgba(147,197,253,.16);display:grid;place-items:center;
                color:#93C5FD;flex:0 0 auto;margin-top:1px}
.login-stats{margin-top:auto;display:flex;gap:38px;position:relative;padding-top:30px;border-top:1px solid rgba(147,197,253,.2)}
.login-stats b{font-size:22px;display:block;font-weight:600}
.login-stats span{font-size:11px;color:#8FA9CC}
.login-right{flex:1;display:flex;align-items:center;justify-content:center;background:#fff;position:relative}
.login-card{width:360px}
.login-card h2{font-size:22px;margin-bottom:4px}
.login-card .sub{color:#7C8BA1;font-size:12.5px;margin-bottom:22px}
.login-tabs{display:flex;gap:22px;border-bottom:1px solid #EEF2F7;margin-bottom:20px}
.login-tabs a{padding-bottom:10px;font-size:13.5px;color:#94A3B8;position:relative}
.login-tabs a.on{color:#0F172A;font-weight:600}
.login-tabs a.on:after{content:"";position:absolute;left:0;right:0;bottom:-1px;height:2px;background:#1D4ED8}
.login-field{margin-bottom:14px}
.login-field label{font-size:11.5px;color:#7C8BA1;display:block;margin-bottom:6px}
.login-input{display:flex;align-items:center;gap:8px;border:1px solid #DCE4EF;border-radius:10px;padding:10px 12px;background:#fff}
.login-input input{border:none;padding:0;font-size:13px;background:transparent}
.login-input .ic{color:#94A3B8}
.login-input:focus-within{border-color:#93C5FD;box-shadow:0 0 0 3px #EFF6FF}
.code-btn{border:none;background:none;color:#1D4ED8;font-size:11.5px;white-space:nowrap;font-weight:500}
.login-btn{width:100%;justify-content:center;padding:11px;font-size:13.5px;border-radius:10px;margin-top:6px}
.login-meta{display:flex;justify-content:space-between;align-items:center;font-size:11.5px;color:#7C8BA1;margin-top:2px}
.login-meta label{display:flex;align-items:center;gap:6px}
.login-sep{display:flex;align-items:center;gap:12px;color:#CBD5E1;font-size:10.5px;margin:20px 0 16px}
.login-sep:before,.login-sep:after{content:"";height:1px;background:#EEF2F7;flex:1}
.login-demo{border:1px dashed #DCE4EF;border-radius:10px;padding:10px 12px;font-size:11.5px;color:#64748B;background:#FAFCFF}
.login-demo b{color:#334155}
.login-foot{position:absolute;bottom:26px;left:0;right:0;text-align:center;color:#A8B6C9;font-size:11px}

/* ---------- dashboards ---------- */
.kpi-grid{display:grid;grid-template-columns:repeat(4,1fr);gap:14px}
.kpi .icon.blue{background:#EFF6FF;color:#1D4ED8}.kpi .icon.green{background:#ECFDF5;color:#047857}
.kpi .icon.red{background:#FEF2F2;color:#B91C1C}.kpi .icon.amber{background:#FFFBEB;color:#B45309}
.ledger-grid{display:grid;grid-template-columns:repeat(3,1fr);gap:16px}
.ledger-card{padding:18px;border-radius:14px;background:#fff;border:1px solid #E8EDF5;display:flex;flex-direction:column;gap:12px}
.ledger-card .top{display:flex;align-items:flex-start;gap:10px}
.ledger-icon{width:40px;height:40px;border-radius:11px;display:grid;place-items:center;color:#fff;font-weight:600;font-size:14px}
.ledger-card h3{font-size:14.5px}.ledger-card .meta{font-size:11px;color:#94A3B8}
.ledger-card .figs{display:flex;gap:22px;padding:10px 0;border-top:1px dashed #EEF2F7;border-bottom:1px dashed #EEF2F7}
.ledger-card .figs b{font-size:15px;display:block;font-variant-numeric:tabular-nums}
.ledger-card .figs span{font-size:10.5px;color:#94A3B8}
.avatars{display:flex}
.avatars .avatar{margin-left:-8px;border:2px solid #fff}
.avatars .avatar:first-child{margin-left:0}
.invite-card{border:1.5px dashed #C7D6EA;border-radius:14px;padding:18px;display:flex;flex-direction:column;
             justify-content:center;align-items:center;gap:10px;background:#FAFCFF;text-align:center}
.invite-card .big{width:46px;height:46px;border-radius:14px;background:#EFF6FF;color:#1D4ED8;display:grid;place-items:center}
.quick{display:flex;gap:10px;flex-wrap:wrap}

/* ---------- entry form ---------- */
.entry-grid{display:grid;grid-template-columns:1.55fr .95fr;gap:16px;align-items:start}
.form-card{padding:18px 20px}
.form-row{display:grid;grid-template-columns:1fr 1fr;gap:14px;margin-bottom:13px}
.amount-box{display:flex;align-items:center;gap:8px;border:1px solid #DCE4EF;border-radius:11px;padding:10px 14px;background:#FAFCFF}
.amount-box .cur{color:#94A3B8;font-size:18px}
.amount-box input{border:none;background:transparent;font-size:26px;font-weight:600;padding:0;letter-spacing:.5px}
.amount-box .hint{margin-left:auto;font-size:10.5px;color:#94A3B8}
.cat-grid{display:flex;gap:8px;flex-wrap:wrap}
.member-pick{display:flex;gap:8px;flex-wrap:wrap}
.member-chip{display:flex;align-items:center;gap:7px;border:1px solid #E2E8F0;border-radius:9px;padding:5px 10px 5px 6px;
             font-size:12px;background:#fff;color:#475569}
.member-chip.on{border-color:#BFDBFE;background:#EFF6FF;color:#1D4ED8;font-weight:500}
.member-chip .ck{width:14px;height:14px;border-radius:4px;border:1.5px solid #CBD5E1;display:grid;place-items:center;color:#fff}
.member-chip.on .ck{background:#1D4ED8;border-color:#1D4ED8}
.share-row{display:flex;align-items:center;gap:8px;padding:7px 0;border-bottom:1px dashed #EEF2F7;font-size:12px}
.share-row:last-child{border-bottom:none}
.share-row .amt{width:92px;margin-left:auto}
.share-row input{padding:5px 8px;text-align:right;font-variant-numeric:tabular-nums}
.sum-line{display:flex;justify-content:space-between;font-size:12px;padding:6px 0;color:#64748B}
.sum-total{display:flex;justify-content:space-between;align-items:center;background:#EFF6FF;border-radius:10px;
           padding:10px 12px;margin-top:8px}
.sum-total b{font-size:17px;color:#1D4ED8;font-variant-numeric:tabular-nums}
.recent-tpl{display:flex;align-items:center;gap:9px;padding:8px 0;border-bottom:1px dashed #EEF2F7;font-size:12px}
.recent-tpl:last-child{border-bottom:none}
.recent-tpl .add{margin-left:auto;color:#1D4ED8;font-size:11px}

/* ---------- records / review ---------- */
.filter-bar{display:grid;grid-template-columns:repeat(6,1fr) auto;gap:10px;align-items:end;padding:14px 16px}
.filter-bar .field label{margin-bottom:4px}
.record-table td{padding:6px 10px}
.record-table th{padding:8px 10px}
.status-dot{width:6px;height:6px;border-radius:50%;display:inline-block;margin-right:6px}
.queue-item{padding:12px 14px;border-radius:10px;border:1px solid #E8EDF5;background:#fff;display:flex;gap:10px;cursor:pointer}
.queue-item.on{border-color:#BFDBFE;background:#F8FBFF;box-shadow:0 0 0 2px #EFF6FF}
.detail-meta{display:grid;grid-template-columns:repeat(3,1fr);gap:12px 18px;font-size:12px}
.detail-meta span{color:#94A3B8;display:block;font-size:10.5px;margin-bottom:2px}
.timeline{position:relative;padding-left:18px}
.timeline:before{content:"";position:absolute;left:4px;top:6px;bottom:6px;width:1.5px;background:#E8EDF5}
.timeline .tl{position:relative;padding-bottom:16px}
.timeline .tl:last-child{padding-bottom:0}
.timeline .tl:before{content:"";position:absolute;left:-18px;top:5px;width:9px;height:9px;border-radius:50%;
                     background:#fff;border:2px solid #CBD5E1}
.timeline .tl.ok:before{border-color:#059669;background:#059669}
.timeline .tl.now:before{border-color:#1D4ED8;background:#1D4ED8;box-shadow:0 0 0 4px #EFF6FF}
.timeline .tl b{font-size:12px;display:block}
.timeline .tl span{font-size:11px;color:#94A3B8}
.action-card{padding:16px}
.action-card .btn{width:100%;justify-content:center;margin-bottom:8px}
.entry-amount{font-size:30px;font-weight:600;font-variant-numeric:tabular-nums;letter-spacing:.5px}

/* ---------- stats ---------- */
.chart-card{padding:16px 18px}
.legend{display:flex;gap:14px;font-size:11px;color:#7C8BA1}
.legend i{width:8px;height:8px;border-radius:2px;display:inline-block;margin-right:5px}
.bar-line{display:flex;align-items:center;gap:10px;font-size:12px}
.bar-line .track{flex:1;height:6px;background:#F1F5F9;border-radius:99px;overflow:hidden}
.bar-line .track i{display:block;height:100%;border-radius:99px;background:#2563EB}
.donut-wrap{display:flex;align-items:center;gap:18px}
.donut-legend{display:flex;flex-direction:column;gap:7px;font-size:11.5px;color:#64748B}
.donut-legend i{width:8px;height:8px;border-radius:2px;display:inline-block;margin-right:6px}

/* ---------- settlement / members / audit ---------- */
.summary-strip{display:grid;grid-template-columns:repeat(4,1fr);gap:12px}
.member-row{display:flex;align-items:center;gap:10px;padding:9px 0;border-bottom:1px solid #F1F5F9}
.member-row:last-child{border-bottom:none}
.invite-box{border:1px dashed #BFDBFE;background:#F8FBFF;border-radius:12px;padding:14px;text-align:center}
.invite-code{font-family:"Cascadia Mono","Consolas",monospace;font-size:24px;letter-spacing:3px;font-weight:600;color:#1D4ED8}
.pill-list{display:flex;gap:6px;flex-wrap:wrap}
.kv{display:flex;justify-content:space-between;font-size:12px;padding:5px 0;color:#64748B}
.kv b{color:#0F172A;font-weight:500}
"""


def esc(text: str) -> str:
    return text.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")


def avatar(name: str, color: str = "b", size: str = "") -> str:
    return f"<div class='avatar {color} {size}'>{name[0]}</div>"


NAV = [
    ("总览", "home", "dashboard.html", None),
    ("记录中心", "list", "records.html", None),
    ("统计与预算", "chart", "stats.html", None),
    ("结算中心", "wallet", "settlement.html", None),
    ("成员与邀请", "users", "members.html", None),
    ("审计日志", "shield", "audit.html", None),
]


def shell(title: str, crumb: str, body: str, active: str = "", subtitle: str = "") -> str:
    nav_html = ""
    for label, ic, href, badge in NAV:
        cls = "active" if href == active else ""
        badge_html = f"<span class='badge'>{badge}</span>" if badge else ""
        nav_html += f"<a class='{cls}' href='{href}'>{icon(ic)}{label}{badge_html}</a>"
    return f"""<!doctype html>
<html lang="zh-CN"><head><meta charset="utf-8"><title>{esc(title)}</title><style>{CSS}</style></head>
<body><div class="app">
  <aside class="sidebar">
    <div class="brand"><div class="logo">合</div><div><div class="brand-name">{BRAND}</div><div class="brand-sub">{BRAND_SUB}</div></div></div>
    <div class="ledger-pill"><span class="dot"></span>云南毕业旅行<span class="chev">{icon('chevron', 14)}</span></div>
    <div class="nav-label">工作台</div>
    <nav class="nav">
      {nav_html}
      <div class="nav-label">账本</div>
      <a href="members.html">{icon('settings')}账本设置</a>
      <a href="login.html">{icon('logout')}退出登录</a>
    </nav>
    <div class="sidebar-foot">
      <div class="avatar b">李</div>
      <div class="grow"><div class="user-name">李昀韬</div><div class="user-role">管理员 · 云南毕业旅行</div></div>
      {icon('more', 16)}
    </div>
  </aside>
  <main class="main">
    <header class="topbar">
      <div class="crumb">{icon('home', 15)}<span class="sep">/</span><span>{esc(crumb)}</span><span class="sep">/</span><b>{esc(title)}</b></div>
      <div class="top-search">{icon('search', 15)}搜索记录、成员或操作…</div>
      <div class="icon-btn">{icon('bell', 17)}<span class="dot"></span></div>
      <div class="icon-btn">{icon('settings', 17)}</div>
      <div class="top-user"><div class="avatar b">李</div></div>
    </header>
    <div class="page">{body}</div>
  </main>
</div></body></html>"""


def page_head(title: str, sub: str, actions: str = "") -> str:
    return f"""<div class="page-head"><div><div class="page-title">{title}</div><div class="page-sub">{sub}</div></div>
    <div class="row">{actions}</div></div>"""


# ---------------------------------------------------------------- pages
def login_page() -> str:
    return f"""<!doctype html>
<html lang="zh-CN"><head><meta charset="utf-8"><title>登录 · 合账</title><style>{CSS}</style></head>
<body><div class="login">
  <div class="login-left">
    <div class="glow"></div><div class="glow2"></div>
    <div class="login-brand"><div class="logo">合</div><div><b>合账</b><span>SHARED LEDGER</span></div></div>
    <div class="login-title">把每一笔共同开支<br>算得<em>清清楚楚</em></div>
    <div class="login-desc">为朋友、家人、室友和团队设计的多人共享记账工具。<br>
      一次录入，审核留痕，统计、预算与结算自动保持一致。</div>
    <div class="login-points">
      <div><i>{icon('shield', 13)}</i><span>账本级权限隔离：不同账本中的角色互不影响</span></div>
      <div><i>{icon('check', 13)}</i><span>六态审核流转：待审核 → 已审核 / 已驳回 / 已撤回</span></div>
      <div><i>{icon('coins', 13)}</i><span>按"分"分摊：100.00 元 3 人分摊为 33.34 / 33.33 / 33.33</span></div>
    </div>
    <div class="login-stats">
      <div><b>31</b><span>条已确认需求</span></div>
      <div><b>9</b><span>个功能模块</span></div>
      <div><b>6</b><span>种记录状态</span></div>
    </div>
  </div>
  <div class="login-right">
    <div class="login-card">
      <h2>欢迎回来</h2>
      <div class="sub">登录后即可继续记录与审核共同开支</div>
      <div class="login-tabs"><a class="on" href="#">登录</a><a href="#">注册新账号</a><a href="#">重置密码</a></div>
      <div class="login-field"><label>用户名或注册邮箱</label>
        <div class="login-input">{icon('mail', 16)}<input type="text" value="liyuntao" ></div></div>
      <div class="login-field"><label>密码</label>
        <div class="login-input">{icon('lock', 16)}<input type="password" value="••••••••••"></div></div>
      <div class="login-meta"><label><input type="checkbox" checked> 30 分钟内保持登录</label><a class="btn link" href="#">忘记密码？</a></div>
      <button class="btn primary login-btn">{icon('send', 15)} 登录</button>
      <div class="login-sep">或使用邮箱验证码登录</div>
      <div class="row" style="gap:8px">
        <div class="login-input grow">{icon('mail', 16)}<input type="text" value="3090794942@qq.com"></div>
        <button class="btn ghost" style="padding:10px 12px"><span class="code-btn">发送验证码</span></button>
      </div>
      <div class="login-demo" style="margin-top:16px">演示账号：<b>liyuntao</b> / <b>demo1234</b>　当前账本：云南毕业旅行（管理员）</div>
      <div class="login-foot">© 2026 合账 · 软件工程实验二 UI 设计稿</div>
    </div>
  </div>
</div></body></html>"""


def ledgers_page() -> str:
    cards = [
        ("云南毕业旅行", "2026-07-15 创建", "5,000.00", "4", "b", "管理员", "刚刚", ["李", "杨", "王", "陈"]),
        ("合租 · 望江公寓", "2026-08-15 创建", "3,240.00", "3", "g", "审核员", "2 小时前", ["李", "王", "赵"]),
        ("周末露营小队", "2026-09-20 创建", "680.00", "6", "o", "成员", "昨天", ["李", "陈", "周", "吴"]),
    ]
    cards_html = ""
    colors = ["#1D4ED8", "#059669", "#D97706"]
    for i, (name, created, month, members, av, role, updated, people) in enumerate(cards):
        avs = "".join(avatar(p, c) for p, c in zip(people, ["b", "g", "o", "p"]))
        cards_html += f"""<div class="ledger-card">
          <div class="top"><div class="ledger-icon" style="background:linear-gradient(135deg,{colors[i]},{colors[i]}cc)">{name[0]}</div>
            <div class="grow"><h3>{name}</h3><div class="meta">{created} · {members} 名成员</div></div>
            <span class="tag {'blue' if role=='管理员' else 'green' if role=='审核员' else 'gray'}">{role}</span></div>
          <div class="figs"><div><b>¥{month}</b><span>本月支出</span></div>
            <div><b>{members}</b><span>成员</span></div><div><b>{updated}</b><span>最近更新</span></div></div>
          <div class="between"><div class="avatars">{avs}</div>
            <div class="row" style="gap:12px"><a class="btn link" href="dashboard.html">进入账本 {icon('arrow-left', 13)}</a></div></div>
        </div>"""
    return shell("我的账本", "我的账本", f"""
      {page_head("我的账本", "共 3 个账本 · 你在不同账本中的角色与权限相互独立",
                 f'<button class="btn ghost">{icon("users", 15)} 成员与邀请</button><button class="btn primary">{icon("plus", 15)} 新建账本</button>')}
      <div class="ledger-grid">{cards_html}
        <div class="invite-card">
          <div class="big">{icon('plus', 22)}</div>
          <div><b style="font-size:13.5px">使用邀请码加入账本</b><div class="small muted" style="margin-top:4px">邀请码 24 小时内有效，仅可使用一次</div></div>
          <div class="row" style="margin-top:4px;width:100%">
            <input type="text" placeholder="例如 H7K9-2M4Q" style="text-align:center;letter-spacing:2px">
            <button class="btn primary" style="padding:8px 12px">加入</button>
          </div>
          <div class="small muted">还没有邀请码？请联系账本管理员</div>
        </div>
      </div>
      <div class="card" style="margin-top:16px">
        <div class="card-pad between"><div><b style="font-size:13px">最近动态</b>
          <div class="small muted" style="margin-top:2px">你在所有账本中的最近操作</div></div>
          <a class="btn link" href="audit.html">查看全部日志 {icon('arrow-left', 13)}</a></div>
        <table>
          <thead><tr><th style="width:120px">时间</th><th style="width:150px">账本</th><th>操作</th><th style="width:120px">操作人</th><th style="width:90px">结果</th></tr></thead>
          <tbody>
            <tr><td class="muted">10:24</td><td>云南毕业旅行</td><td>提交支出「洱海骑行 · 门票」¥180.00</td><td>王雨桐</td><td><span class="tag amber"><span class="d"></span>待审核</span></td></tr>
            <tr><td class="muted">09:58</td><td>云南毕业旅行</td><td>审核通过支出「大理民宿」¥1,280.00</td><td>杨坤</td><td><span class="tag green"><span class="d"></span>成功</span></td></tr>
            <tr><td class="muted">昨天</td><td>合租 · 望江公寓</td><td>生成 2026-09 结算快照</td><td>李昀韬</td><td><span class="tag green"><span class="d"></span>成功</span></td></tr>
          </tbody>
        </table>
      </div>""", active="dashboard.html")


def dashboard_page() -> str:
    rows = [
        ("10-12", "餐饮", "洱海边的菌子火锅", "杨坤", "3 人平均", "待审核", "amber", "100.00", "out"),
        ("10-11", "住宿", "大理古城民宿 2 晚", "杨坤", "4 人平均", "已审核", "green", "1,280.00", "out"),
        ("10-11", "交通", "昆明 → 大理高铁票", "李昀韬", "4 人自定义", "已审核", "green", "2,340.00", "out"),
        ("10-10", "餐饮", "古城年夜饭（团队聚餐）", "李昀韬", "4 人平均", "已审核", "green", "1,200.00", "out"),
        ("10-10", "门票", "洱海骑行 + 观光车", "王雨桐", "4 人平均", "已审核", "green", "180.00", "out"),
        ("10-09", "公费", "出发前收取公共基金", "李昀韬", "—", "已审核", "green", "3,000.00", "in"),
    ]
    trs = ""
    for date, cat, note, payer, split, status, color, amount, kind in rows:
        sign = "+" if kind == "in" else "−"
        trs += f"""<tr><td class="muted">{date}</td><td><span class="tag gray">{cat}</span></td>
          <td>{note}</td><td>{payer}</td><td class="muted">{split}</td>
          <td><span class="tag {color}"><span class="d"></span>{status}</span></td>
          <td class="t-right amount {'in' if kind=='in' else 'out'}">{sign} ¥{amount}</td></tr>"""
    return shell("总览", "云南毕业旅行", f"""
      {page_head("云南毕业旅行", "2026 年 10 月 · 4 名成员 · 管理员：李昀韬",
                 f'<button class="btn ghost">{icon("download", 15)} 导出</button><button class="btn primary">{icon("plus", 15)} 记一笔</button>')}
      <div class="kpi-grid">
        <div class="kpi"><div class="between"><div class="label">本月收入</div><div class="icon green">{icon('arrow-down', 15)}</div></div>
          <div class="value amount in">¥3,000.00</div><div class="foot">公费收取 · 已审核 1 笔</div></div>
        <div class="kpi"><div class="between"><div class="label">本月支出</div><div class="icon red">{icon('arrow-up', 15)}</div></div>
          <div class="value">¥5,000.00</div><div class="foot">共 10 条记录 · 已审核 5 条</div></div>
        <div class="kpi"><div class="between"><div class="label">当前结余</div><div class="icon blue">{icon('wallet', 15)}</div></div>
          <div class="value amount neg">− ¥2,000.00</div><div class="foot">收入减去已审核支出</div></div>
        <div class="kpi"><div class="between"><div class="label">人均支出</div><div class="icon amber">{icon('users', 15)}</div></div>
          <div class="value">¥1,250.00</div><div class="foot">4 名参与成员</div></div>
      </div>
      <div class="grid" style="grid-template-columns:1.62fr 1fr;margin-top:14px">
        <div class="card" style="overflow:hidden">
          <div class="card-pad between"><div><b style="font-size:13px">最近记录</b><div class="small muted" style="margin-top:2px">按业务日期倒序 · 只显示最近 6 条</div></div>
            <a class="btn link" href="records.html">查看全部 {icon('arrow-left', 13)}</a></div>
          <table>
            <thead><tr><th style="width:64px">日期</th><th style="width:64px">类别</th><th>摘要</th><th style="width:62px">付款人</th><th style="width:90px">分摊</th><th style="width:74px">状态</th><th class="t-right" style="width:104px">金额</th></tr></thead>
            <tbody>{trs}</tbody>
          </table>
        </div>
        <div class="stack">
          <div class="card card-pad">
            <div class="between"><b style="font-size:13px">预算进度</b><span class="small muted">2026 年 10 月</span></div>
            <div style="margin-top:12px" class="stack">
              <div><div class="between small" style="margin-bottom:5px"><span>餐饮（¥1,200 / ¥1,500）</span><span class="tag amber">80% 接近预算</span></div>
                <div class="progress warn"><i style="width:80%"></i></div></div>
              <div><div class="between small" style="margin-bottom:5px"><span>交通（¥2,340 / ¥3,000）</span><span class="muted">78%</span></div>
                <div class="progress"><i style="width:78%"></i></div></div>
              <div><div class="between small" style="margin-bottom:5px"><span>住宿（¥1,280 / ¥1,500）</span><span class="muted">85%</span></div>
                <div class="progress"><i style="width:85%"></i></div></div>
            </div>
            <a class="btn link small" href="stats.html" style="margin-top:12px;display:inline-block">查看统计与预算 {icon('arrow-left', 12)}</a>
          </div>
          <div class="card card-pad">
            <div class="between"><b style="font-size:13px">待我审核</b><span class="tag red">3 条</span></div>
            <div class="stack" style="margin-top:10px;gap:8px">
              <div class="between" style="font-size:12px"><span>餐饮 · 菌子火锅</span><b class="amount">¥100.00</b></div>
              <div class="between" style="font-size:12px"><span>交通 · 环洱海包车</span><b class="amount">¥96.00</b></div>
              <div class="between" style="font-size:12px"><span>门票 · 崇圣寺三塔</span><b class="amount">¥240.00</b></div>
            </div>
            <a class="btn primary" href="records.html" style="width:100%;justify-content:center;margin-top:12px">进入审核队列</a>
          </div>
        </div>
      </div>
      <div class="card" style="margin-top:14px">
        <div class="card-pad between"><b style="font-size:13px">成员净额预览（2026-10-01 ~ 2026-10-31）</b>
          <a class="btn link" href="settlement.html">前往结算 {icon('arrow-left', 13)}</a></div>
        <div class="card-pad" style="padding-top:0;display:grid;grid-template-columns:repeat(4,1fr);gap:16px">
          <div><div class="row"><div class="avatar b">李</div><div class="small">李昀韬<div class="muted" style="font-size:10.5px">实付 ¥3,540.00</div></div></div>
            <div class="row" style="margin-top:6px"><div class="progress grow"><i style="width:100%"></i></div><span class="small g-down" style="font-weight:600">+¥2,290.00</span></div></div>
          <div><div class="row"><div class="avatar g">杨</div><div class="small">杨坤<div class="muted" style="font-size:10.5px">实付 ¥1,280.00</div></div></div>
            <div class="row" style="margin-top:6px"><div class="progress grow"><i style="width:36%"></i></div><span class="small g-down" style="font-weight:600">+¥30.00</span></div></div>
          <div><div class="row"><div class="avatar o">王</div><div class="small">王雨桐<div class="muted" style="font-size:10.5px">实付 ¥180.00</div></div></div>
            <div class="row" style="margin-top:6px"><div class="progress grow"><i style="width:6%"></i></div><span class="small g-up" style="font-weight:600">−¥1,070.00</span></div></div>
          <div><div class="row"><div class="avatar p">陈</div><div class="small">陈嘉禾<div class="muted" style="font-size:10.5px">实付 ¥0.00</div></div></div>
            <div class="row" style="margin-top:6px"><div class="progress grow"><i style="width:2%"></i></div><span class="small g-up" style="font-weight:600">−¥1,250.00</span></div></div>
        </div>
      </div>""", active="dashboard.html")


def entry_page() -> str:
    members = [("李", "李昀韬", "b"), ("杨", "杨坤", "g"), ("王", "王雨桐", "o")]
    chips = "".join(f"""<div class="member-chip on"><span class="ck">{icon('check', 9)}</span>{avatar(n, c, 'xs')}{name}</div>"""
                    for n, name, c in members)
    shares = [("李昀韬", "33.34"), ("杨坤", "33.33"), ("王雨桐", "33.33")]
    share_rows = "".join(f"""<div class="share-row"><div class="avatar b xs">{n[0]}</div><span>{n}</span>
        <div class="amt"><input type="text" value="{v}" readonly style="background:#F8FAFC;color:#334155"></div></div>"""
        for n, v in shares)
    return shell("记一笔", "云南毕业旅行", f"""
      {page_head("记一笔", "云南毕业旅行 · 2026-10-12 · 提交后进入待审核",
                 f'<button class="btn ghost">取消</button><button class="btn primary">{icon("check", 15)} 保存并提交</button>')}
      <div class="note amber" style="margin-bottom:14px">{icon('alert', 16)}
        <div><b>疑似重复提交提示：</b>3 分钟前已有 1 条金额 ¥100.00、类别「餐饮」的记录，参与成员为 杨坤、王雨桐、李昀韬。
          请确认这是另一笔真实支出；确认无误后可继续提交，系统不会自动合并。</div></div>
      <div class="entry-grid">
        <div class="card form-card">
          <div class="between" style="margin-bottom:14px">
            <div class="seg"><span class="on">支出</span><span>收入</span></div>
            <span class="small muted">业务日期不可晚于今天</span>
          </div>
          <div class="field" style="margin-bottom:14px"><label>金额（人民币，最多两位小数）</label>
            <div class="amount-box"><span class="cur">¥</span><input type="text" value="100.00"><span class="hint">上限 ¥1,000,000.00</span></div></div>
          <div class="field" style="margin-bottom:13px"><label>类别</label>
            <div class="cat-grid"><span class="chip on">餐饮</span><span class="chip">交通</span><span class="chip">住宿</span>
              <span class="chip">门票</span><span class="chip">购物</span><span class="chip">其他</span></div></div>
          <div class="form-row"><div class="field"><label>业务日期</label><input type="date" value="2026-10-12"></div>
            <div class="field"><label>付款人</label><select><option>杨坤（审核员）</option><option>李昀韬（管理员）</option><option>王雨桐（成员）</option></select></div></div>
          <div class="field" style="margin-bottom:13px"><label>参与成员（3 人）· 平均分摊</label>
            <div class="member-pick">{chips}</div></div>
          <div class="form-row" style="grid-template-columns:1.2fr 1fr;margin-bottom:10px">
            <div class="field"><label>分摊方式</label><div class="seg"><span class="on">平均分摊</span><span>自定义</span></div></div>
            <div class="field"><label>备注</label><input type="text" value="洱海边的菌子火锅"></div></div>
          <div class="note blue">{icon('alert', 15)}<div>平均分摊按"分"取整：100.00 元 ÷ 3 人 = 每人 33.33 元，余 1 分按成员加入顺序补给李昀韬。</div></div>
        </div>
        <div class="stack">
          <div class="card card-pad">
            <div class="between"><b style="font-size:13px">分摊预览</b><span class="tag blue">平均分摊</span></div>
            <div style="margin-top:10px">{share_rows}</div>
            <div class="sum-line" style="margin-top:6px"><span>参与成员合计</span><span>¥100.00</span></div>
            <div class="sum-total"><span>记录总额</span><b>¥100.00</b></div>
            <div class="small muted" style="margin-top:8px">尾差 0.01 元已按加入账本顺序补足，分摊合计与总额一致。</div>
          </div>
          <div class="card card-pad">
            <b style="font-size:13px">最近使用</b>
            <div style="margin-top:8px">
              <div class="recent-tpl"><div class="avatar b xs">餐</div><div class="grow">餐饮 · 3 人平均分摊<div class="muted" style="font-size:10.5px">¥100.00 · 10-12</div></div><span class="add">套用</span></div>
              <div class="recent-tpl"><div class="avatar g xs">交</div><div class="grow">交通 · 4 人平均分摊<div class="muted" style="font-size:10.5px">¥96.00 · 10-06</div></div><span class="add">套用</span></div>
            </div>
          </div>
        </div>
      </div>""", active="records.html")


def records_page() -> str:
    data = [
        ("10-12", "餐饮", "洱海边的菌子火锅", "杨坤", "3 人平均", "待审核", "amber", "100.00", "out", "杨坤"),
        ("10-12", "门票", "崇圣寺三塔门票", "王雨桐", "4 人平均", "待审核", "amber", "240.00", "out", "王雨桐"),
        ("10-11", "住宿", "大理古城民宿 2 晚", "杨坤", "4 人平均", "已审核", "green", "1,280.00", "out", "李昀韬"),
        ("10-11", "交通", "昆明 → 大理高铁票", "李昀韬", "4 人自定义", "已审核", "green", "2,340.00", "out", "李昀韬"),
        ("10-10", "餐饮", "古城年夜饭（团队聚餐）", "李昀韬", "4 人平均", "已审核", "green", "1,200.00", "out", "李昀韬"),
        ("10-10", "门票", "洱海骑行 + 观光车", "王雨桐", "4 人平均", "已审核", "green", "180.00", "out", "王雨桐"),
        ("10-09", "公费", "出发前收取公共基金", "李昀韬", "—", "已审核", "green", "3,000.00", "in", "李昀韬"),
        ("10-08", "餐饮", "喜洲古镇午餐", "陈嘉禾", "4 人平均", "已驳回", "red", "260.00", "out", "陈嘉禾"),
        ("10-07", "购物", "古城伴手礼", "王雨桐", "2 人平均", "已作废", "gray", "180.00", "out", "王雨桐"),
        ("10-06", "交通", "环洱海包车", "李昀韬", "3 人平均", "待审核", "amber", "96.00", "out", "李昀韬"),
    ]
    trs = ""
    for date, cat, note, payer, split, status, color, amount, kind, submitter in data:
        sign = "+" if kind == "in" else "−"
        trs += f"""<tr><td><input type="checkbox"></td><td class="muted">{date}</td><td><span class="tag gray">{cat}</span></td>
          <td>{note}<div class="muted" style="font-size:10.5px">提交人：{submitter}</div></td>
          <td>{payer}</td><td class="muted">{split}</td>
          <td><span class="tag {color}"><span class="d"></span>{status}</span></td>
          <td class="t-right amount {'in' if kind=='in' else 'out'}">{sign} ¥{amount}</td>
          <td class="t-center"><a class="btn link" href="record-detail.html">详情</a></td></tr>"""
    return shell("记录中心", "云南毕业旅行", f"""
      {page_head("记录中心", "10 条记录 · 共 ¥5,000.00 支出 / ¥3,000.00 收入",
                 f'<button class="btn ghost">{icon("download", 15)} 导出</button><button class="btn primary">{icon("plus", 15)} 记一笔</button>')}
      <div class="tabs" style="margin-bottom:14px">
        <a class="on" href="#">全部记录</a><a href="#">待我审核 <span class="badge">3</span></a><a href="#">我提交的</a><a href="#">已驳回</a>
      </div>
      <div class="card" style="margin-bottom:14px">
        <div class="filter-bar">
          <div class="field"><label>类型</label><select><option>全部</option><option>支出</option><option>收入</option></select></div>
          <div class="field"><label>类别</label><select><option>全部类别</option><option>餐饮</option><option>交通</option><option>住宿</option></select></div>
          <div class="field"><label>成员</label><select><option>全部成员</option><option>杨坤</option><option>王雨桐</option></select></div>
          <div class="field"><label>日期范围</label><input type="date" value="2026-10-01"></div>
          <div class="field"><label>&nbsp;</label><input type="date" value="2026-10-31"></div>
          <div class="field"><label>状态</label><select><option>全部状态</option><option>待审核</option><option>已审核</option></select></div>
          <div class="row" style="gap:8px"><button class="btn primary">{icon('filter', 14)} 查询</button><button class="btn ghost">重置</button></div>
        </div>
      </div>
      <div class="card">
        <table class="record-table">
          <thead><tr><th style="width:34px"><input type="checkbox"></th><th style="width:58px">日期</th><th style="width:64px">类别</th><th>摘要</th>
            <th style="width:70px">付款人</th><th style="width:86px">分摊</th><th style="width:80px">状态</th><th class="t-right" style="width:110px">金额</th><th style="width:60px"></th></tr></thead>
          <tbody>{trs}</tbody>
        </table>
        <div class="between card-pad" style="padding-top:12px;padding-bottom:12px">
          <div class="small muted">共 10 条 · 默认每页 20 条，可选 50 条</div>
          <div class="pager"><span>{icon('chevron', 13)}</span><b>1</b><span style="transform:rotate(180deg)">{icon('chevron', 13)}</span></div>
        </div>
      </div>""", active="records.html")


def record_detail_page() -> str:
    return shell("记录详情", "云南毕业旅行", f"""
      <div class="between" style="margin-bottom:14px">
        <div class="row"><a class="btn ghost sm" href="records.html">{icon('arrow-left', 14)} 返回列表</a>
          <div><div class="page-title" style="font-size:18px">洱海边的菌子火锅</div>
            <div class="small muted">记录编号 EX-20261012-0041 · 提交于 2026-10-12 10:24</div></div></div>
        <div class="row"><span class="tag amber"><span class="d"></span>待审核</span>
          <button class="btn" disabled style="color:#A8B6C9;background:#F8FAFC" title="待审核记录不能直接作废">{icon('alert', 14)} 作废</button>
          <button class="btn" disabled style="color:#A8B6C9;background:#F8FAFC" title="仅已审核记录可发起更正">{icon('edit', 14)} 发起更正</button></div>
      </div>
      <div class="grid" style="grid-template-columns:1.55fr 1fr">
        <div class="stack">
          <div class="card card-pad">
            <div class="between"><div class="row"><span class="tag gray">餐饮</span><span class="tag blue">支出</span></div>
              <div class="entry-amount">¥100.00</div></div>
            <div class="divider"></div>
            <div class="detail-meta">
              <div><span>业务日期</span>2026-10-12</div>
              <div><span>付款人</span>杨坤</div>
              <div><span>分摊方式</span>平均分摊（3 人）</div>
              <div><span>提交人</span>杨坤</div>
              <div><span>审核人</span>—（待审核）</div>
              <div><span>最近更新</span>2026-10-12 10:24</div>
            </div>
            <div class="divider"></div>
            <div class="row" style="gap:8px;color:#64748B;font-size:12px">{icon('file', 15)} 备注：洱海边的菌子火锅，含 3 人餐位费。</div>
          </div>
          <div class="card" style="overflow:hidden">
            <div class="card-pad between"><b style="font-size:13px">分摊明细</b><span class="small muted">按"分"计算，尾差 0.01 元补给李昀韬</span></div>
            <table>
              <thead><tr><th>成员</th><th>角色</th><th class="t-right">应分摊</th><th class="t-right">实付</th><th class="t-right">净额</th></tr></thead>
              <tbody>
                <tr><td><div class="who">{avatar('李','b','xs')}<span>李昀韬</span></div></td><td class="muted">管理员 + 审核员</td><td class="t-right amount">¥33.34</td><td class="t-right muted">¥0.00</td><td class="t-right amount g-up">−¥33.34</td></tr>
                <tr><td><div class="who">{avatar('杨','g','xs')}<span>杨坤</span></div></td><td class="muted">审核员 · 付款人</td><td class="t-right amount">¥33.33</td><td class="t-right muted">¥100.00</td><td class="t-right amount g-down">+¥66.67</td></tr>
                <tr><td><div class="who">{avatar('王','o','xs')}<span>王雨桐</span></div></td><td class="muted">普通成员</td><td class="t-right amount">¥33.33</td><td class="t-right muted">¥0.00</td><td class="t-right amount g-up">−¥33.33</td></tr>
                <tr style="background:#F8FAFC"><td><b>合计</b></td><td></td><td class="t-right amount"><b>¥100.00</b></td><td class="t-right amount"><b>¥100.00</b></td><td class="t-right amount"><b>¥0.00</b></td></tr>
              </tbody>
            </table>
          </div>
          <div class="card" style="overflow:hidden">
            <div class="card-pad between"><b style="font-size:13px">操作日志</b><a class="btn link small" href="audit.html">查看完整审计日志</a></div>
            <table>
              <thead><tr><th style="width:130px">时间</th><th style="width:100px">操作人</th><th>操作</th><th style="width:90px">结果</th></tr></thead>
              <tbody>
                <tr><td class="muted">10-12 10:24</td><td>杨坤</td><td>提交记录（待审核）</td><td><span class="tag green">成功</span></td></tr>
              </tbody>
            </table>
          </div>
        </div>
        <div class="stack">
          <div class="card action-card">
            <b style="font-size:13px">审核操作</b>
            <div class="small muted" style="margin:4px 0 12px">当前登录：李昀韬（管理员 + 审核员）。提交人杨坤不是本人，具备审核权限。</div>
            <button class="btn primary">{icon('check', 15)} 通过审核</button>
            <button class="btn ghost">{icon('alert', 15)} 驳回并说明原因</button>
            <div class="divider"></div>
            <div class="note amber">{icon('shield', 15)}<div>待审核记录不能直接作废；驳回必须填写原因。并发审核时仅第一个结果生效，另一个请求提示"记录状态已变化"。</div></div>
          </div>
          <div class="card card-pad">
            <b style="font-size:13px">状态时间线</b>
            <div class="timeline" style="margin-top:12px">
              <div class="tl now"><b>待审核</b><span>2026-10-12 10:24 · 杨坤提交</span></div>
              <div class="tl"><b>已创建</b><span>2026-10-12 10:24</span></div>
            </div>
          </div>
          <div class="card card-pad">
            <div class="between"><b style="font-size:13px">关联记录</b><span class="tag gray">0 条</span></div>
            <div class="small muted" style="margin-top:6px">更正申请通过后会在此显示原记录与替换记录的关联关系。</div>
          </div>
        </div>
      </div>""", active="records.html")


def stats_page() -> str:
    # 柱状图：近 6 个月收支
    months = ["5月", "6月", "7月", "8月", "9月", "10月"]
    income = [0, 0, 0, 0, 800, 3000]
    expense = [0, 0, 0, 1580, 960, 5000]
    max_v = 5000
    bars = ""
    for i, m in enumerate(months):
        h1 = int(income[i] / max_v * 120)
        h2 = int(expense[i] / max_v * 120)
        x = 52 + i * 74
        bars += f"""<rect x="{x}" y="{140-h1}" width="18" height="{h1}" rx="3" fill="#34D399"/>
          <rect x="{x+22}" y="{140-h2}" width="18" height="{h2}" rx="3" fill="#93C5FD"/>
          <text x="{x+20}" y="158" font-size="10" fill="#94A3B8" text-anchor="middle">{m}</text>"""
    grid = "".join(f'<line x1="40" y1="{40+i*25}" x2="470" y2="{40+i*25}" stroke="#F1F5F9"/>'
                   for i in range(5))
    # 环形图：支出分类
    donut_data = [("交通", 47, "#2563EB"), ("住宿", 26, "#34D399"), ("餐饮", 24, "#F59E0B"),
                  ("门票", 3, "#A78BFA")]
    circ = 2 * 3.14159 * 52
    offset = 0
    donut = ""
    for name, pct, color in donut_data:
        dash = circ * pct / 100
        donut += f'<circle cx="70" cy="70" r="52" fill="none" stroke="{color}" stroke-width="18" stroke-dasharray="{dash-2} {circ-dash+2}" stroke-dashoffset="{-offset}" transform="rotate(-90 70 70)"/>'
        offset += dash
    legend = "".join(f'<div><i style="background:{c}"></i>{n}<b style="float:right;margin-left:14px">{p}%</b></div>'
                     for n, p, c in donut_data)
    return shell("统计与预算", "云南毕业旅行", f"""
      {page_head("统计与预算", "只统计当前有效的已审核记录 · 数据截至 2026-10-12 10:30",
                 f'<div class="seg"><span class="on">本月</span><span>近三月</span><span>自定义</span></div><button class="btn ghost">{icon("download", 15)} 导出</button>')}
      <div class="kpi-grid" style="grid-template-columns:repeat(4,1fr)">
        <div class="kpi"><div class="label">收入合计</div><div class="value amount in" style="font-size:20px">¥3,000.00</div></div>
        <div class="kpi"><div class="label">支出合计</div><div class="value" style="font-size:20px">¥5,000.00</div></div>
        <div class="kpi"><div class="label">结余</div><div class="value amount neg" style="font-size:20px">−¥2,000.00</div></div>
        <div class="kpi"><div class="label">记录数</div><div class="value" style="font-size:20px">5 <span class="small muted">/ 10 条</span></div></div>
      </div>
      <div class="grid" style="grid-template-columns:1.5fr 1fr;margin-top:14px">
        <div class="card chart-card">
          <div class="between"><b style="font-size:13px">收支趋势（近 6 个月）</b>
            <div class="legend"><span><i style="background:#34D399"></i>收入</span><span><i style="background:#93C5FD"></i>支出</span></div></div>
          <svg width="100%" height="180" viewBox="0 0 490 175">{grid}{bars}
            <text x="8" y="45" font-size="10" fill="#CBD5E1">5000</text><text x="8" y="95" font-size="10" fill="#CBD5E1">2500</text><text x="8" y="145" font-size="10" fill="#CBD5E1">0</text>
          </svg>
        </div>
        <div class="card chart-card">
          <div class="between"><b style="font-size:13px">支出分类占比</b><span class="small muted">共 ¥5,000.00</span></div>
          <div class="donut-wrap" style="margin-top:6px">
            <svg width="150" height="150" viewBox="0 0 140 140">{donut}
              <text x="70" y="66" font-size="10" fill="#94A3B8" text-anchor="middle">支出</text>
              <text x="70" y="84" font-size="13" fill="#0F172A" text-anchor="middle" font-weight="600">5,000</text>
            </svg>
            <div class="donut-legend grow">{legend}</div>
          </div>
        </div>
      </div>
      <div class="grid" style="grid-template-columns:1fr 1.35fr;margin-top:14px">
        <div class="card chart-card">
          <div class="between"><b style="font-size:13px">成员支出</b><span class="small muted">按实付金额</span></div>
          <div class="stack" style="margin-top:12px;gap:9px">
            <div class="bar-line"><span style="width:44px">李昀韬</span><div class="track"><i style="width:100%"></i></div><span class="num" style="width:66px;text-align:right">¥3,540</span></div>
            <div class="bar-line"><span style="width:44px">杨坤</span><div class="track"><i style="width:36%"></i></div><span class="num" style="width:66px;text-align:right">¥1,280</span></div>
            <div class="bar-line"><span style="width:44px">王雨桐</span><div class="track"><i style="width:5%"></i></div><span class="num" style="width:66px;text-align:right">¥180</span></div>
            <div class="bar-line"><span style="width:44px">陈嘉禾</span><div class="track"><i style="width:1%"></i></div><span class="num" style="width:66px;text-align:right">¥0</span></div>
          </div>
          <div class="note blue" style="margin-top:14px">{icon('alert', 14)}<div>收入不参与成员分摊与结算，仅计入收支统计。</div></div>
        </div>
        <div class="card chart-card">
          <div class="between"><b style="font-size:13px">月度预算</b><span class="seg"><span class="on">2026-10</span></span></div>
          <div class="stack" style="margin-top:12px;gap:11px">
            <div><div class="between small" style="margin-bottom:4px"><span>账本总预算</span><span><b class="num">¥5,000</b> / ¥8,000 · 63%</span></div>
              <div class="progress ok"><i style="width:63%"></i></div></div>
            <div><div class="between small" style="margin-bottom:4px"><span>餐饮</span><span><b class="num">¥1,200</b> / ¥1,500 · 80%</span></div>
              <div class="progress warn"><i style="width:80%"></i></div>
              <div class="small" style="color:#B45309;margin-top:3px">已接近预算（≥80%），请留意后续支出</div></div>
            <div><div class="between small" style="margin-bottom:4px"><span>交通</span><span><b class="num">¥2,340</b> / ¥3,000 · 78%</span></div>
              <div class="progress warn"><i style="width:78%"></i></div></div>
            <div><div class="between small" style="margin-bottom:4px"><span>住宿</span><span><b class="num">¥1,280</b> / ¥1,500 · 85%</span></div>
              <div class="progress warn"><i style="width:85%"></i></div></div>
          </div>
          <div class="small muted" style="margin-top:10px">使用额达到 80% 提示接近预算，达到或超过 100% 显示超支；已撤回、已驳回、已更正、已作废不计入。</div>
        </div>
      </div>""", active="stats.html")


def settlement_page() -> str:
    return shell("结算中心", "云南毕业旅行", f"""
      {page_head("结算中心", "按区间生成不可变结算快照 · 只使用有效的已审核支出",
                 f'<div class="seg"><span class="on">2026-10-01 ~ 2026-10-31</span><span>{icon("calendar", 13)} 自定义</span></div><button class="btn primary">{icon("wallet", 15)} 生成结算</button>')}
      <div class="summary-strip" style="margin-bottom:14px">
        <div class="kpi"><div class="label">区间支出</div><div class="value" style="font-size:20px">¥5,000.00</div><div class="foot">4 笔有效支出</div></div>
        <div class="kpi"><div class="label">参与成员</div><div class="value" style="font-size:20px">4 人</div><div class="foot">含 1 名已退出成员的往来</div></div>
        <div class="kpi"><div class="label">上期差额</div><div class="value" style="font-size:20px">¥0.00</div><div class="foot">无结算后更正 / 作废</div></div>
        <div class="kpi"><div class="label">快照状态</div><div class="value" style="font-size:20px"><span class="tag green" style="font-size:13px"><span class="d"></span>不可变</span></div><div class="foot">2026-10-12 10:30 确认</div></div>
      </div>
      <div class="grid" style="grid-template-columns:1.55fr 1fr">
        <div class="card" style="overflow:hidden">
          <div class="card-pad between"><div><b style="font-size:13px">结算快照 SST-20261012-01</b>
            <div class="small muted" style="margin-top:2px">结算区间 2026-10-01 ~ 2026-10-31 · 生成人 李昀韬</div></div>
            <span class="tag blue">已确认</span></div>
          <table>
            <thead><tr><th>成员</th><th class="t-right">实际付款</th><th class="t-right">应分摊</th><th class="t-right">净应付 / 应收</th><th style="width:96px">说明</th></tr></thead>
            <tbody>
              <tr><td><div class="who">{avatar('李','b','sm')}<div>李昀韬<div class="muted" style="font-size:10.5px">管理员</div></div></div></td>
                <td class="t-right amount">¥3,540.00</td><td class="t-right amount">¥1,250.00</td><td class="t-right amount g-down">+¥2,290.00</td><td><span class="tag green">应收回</span></td></tr>
              <tr><td><div class="who">{avatar('杨','g','sm')}<div>杨坤<div class="muted" style="font-size:10.5px">审核员</div></div></div></td>
                <td class="t-right amount">¥1,280.00</td><td class="t-right amount">¥1,250.00</td><td class="t-right amount g-down">+¥30.00</td><td><span class="tag green">应收回</span></td></tr>
              <tr><td><div class="who">{avatar('王','o','sm')}<div>王雨桐<div class="muted" style="font-size:10.5px">成员</div></div></div></td>
                <td class="t-right amount">¥180.00</td><td class="t-right amount">¥1,250.00</td><td class="t-right amount g-up">−¥1,070.00</td><td><span class="tag red">应补付</span></td></tr>
              <tr><td><div class="who">{avatar('陈','p','sm')}<div>陈嘉禾<div class="muted" style="font-size:10.5px">成员 · 已退出</div></div></div></td>
                <td class="t-right amount">¥0.00</td><td class="t-right amount">¥1,250.00</td><td class="t-right amount g-up">−¥1,250.00</td><td><span class="tag red">应补付</span></td></tr>
              <tr style="background:#F8FAFC"><td><b>合计</b></td><td class="t-right amount"><b>¥5,000.00</b></td><td class="t-right amount"><b>¥5,000.00</b></td>
                <td class="t-right amount"><b>¥0.00</b></td><td class="small muted">平衡校验</td></tr>
            </tbody>
          </table>
          <div class="note blue" style="margin:14px 16px 16px">{icon('shield', 15)}
            <div>结算快照确认后不可修改。若该区间内的记录之后被更正或作废，旧快照保持不变，差额将在下一次结算中以"调整项"冲销或补差。</div></div>
        </div>
        <div class="stack">
          <div class="card card-pad">
            <div class="between"><b style="font-size:13px">历史快照</b><span class="small muted">共 2 次</span></div>
            <div style="margin-top:10px">
              <div class="member-row"><div class="ledger-icon" style="width:34px;height:34px;border-radius:9px;background:#EFF6FF;color:#1D4ED8;font-size:11px">10</div>
                <div class="grow"><b style="font-size:12px">SST-20261012-01</b><div class="small muted">2026-10-01 ~ 2026-10-31 · ¥5,000.00</div></div>
                <span class="tag green">当前</span></div>
              <div class="member-row"><div class="ledger-icon" style="width:34px;height:34px;border-radius:9px;background:#F1F5F9;color:#475569;font-size:11px">09</div>
                <div class="grow"><b style="font-size:12px">SST-20261001-01</b><div class="small muted">2026-09-01 ~ 2026-09-30 · ¥960.00</div></div>
                <a class="btn link small" href="#">查看</a></div>
            </div>
          </div>
          <div class="card card-pad">
            <b style="font-size:13px">结算规则</b>
            <div class="kv" style="margin-top:8px"><span>数据来源</span><b>区间内已审核支出</b></div>
            <div class="kv"><span>收入</span><b>不参与结算</b></div>
            <div class="kv"><span>已退出成员</span><b>保留历史往来</b></div>
            <div class="kv"><span>快照</span><b>只插入，不更新</b></div>
            <div class="divider"></div>
            <div class="small muted">金额按"分"计算，成员净额之和为 0；快照生成采用单事务写入，不会只保存部分明细。</div>
          </div>
        </div>
      </div>""", active="settlement.html")


def members_page() -> str:
    return shell("成员与邀请", "云南毕业旅行", f"""
      {page_head("成员与邀请", "4 名成员 · 任何账本在任何时刻都至少保留 1 名管理员",
                 f'<button class="btn ghost">{icon("shield", 15)} 权限说明</button><button class="btn primary">{icon("plus", 15)} 生成邀请码</button>')}
      <div class="grid" style="grid-template-columns:1.5fr 1fr;align-items:start">
        <div class="stack">
        <div class="card" style="overflow:hidden">
          <div class="card-pad between"><b style="font-size:13px">成员列表</b><div class="row" style="gap:10px"><span class="small muted">角色变更立即生效</span><button class="btn ghost sm">分配角色</button></div></div>
          <table>
            <thead><tr><th>成员</th><th style="width:120px">角色</th><th style="width:130px">加入时间</th><th style="width:110px">状态</th><th style="width:80px">操作</th></tr></thead>
            <tbody>
              <tr><td><div class="who">{avatar('李','b','sm')}<div>李昀韬<div class="muted" style="font-size:10.5px">3090794942@qq.com</div></div></div></td>
                <td><div class="row" style="gap:4px"><span class="tag blue">管理员</span><span class="tag purple">审核员</span><a class="btn link small" href="#">调整</a></div></td><td class="muted">2026-10-01</td>
                <td><span class="tag green"><span class="d"></span>正常</span></td><td><a class="btn link" href="#">移除</a></td></tr>
              <tr><td><div class="who">{avatar('杨','g','sm')}<div>杨坤<div class="muted" style="font-size:10.5px">yang.kun@example.com</div></div></div></td>
                <td><div class="row" style="gap:4px"><span class="tag purple">审核员</span><a class="btn link small" href="#">调整</a></div></td><td class="muted">2026-10-01</td>
                <td><span class="tag green"><span class="d"></span>正常</span></td><td><a class="btn link" href="#">移除</a></td></tr>
              <tr><td><div class="who">{avatar('王','o','sm')}<div>王雨桐<div class="muted" style="font-size:10.5px">wang.yutong@example.com</div></div></div></td>
                <td><div class="row" style="gap:4px"><span class="tag gray">普通成员</span><a class="btn link small" href="#">调整</a></div></td><td class="muted">2026-10-02</td>
                <td><span class="tag green"><span class="d"></span>正常</span></td><td><a class="btn link" href="#">移除</a></td></tr>
              <tr><td><div class="who">{avatar('陈','p','sm')}<div>陈嘉禾<div class="muted" style="font-size:10.5px">已退出 · 历史记录保留</div></div></div></td>
                <td><div class="row" style="gap:4px"><span class="tag gray">普通成员</span></div></td><td class="muted">2026-10-03</td>
                <td><span class="tag gray"><span class="d"></span>已退出</span></td><td><a class="btn link" href="#">记录</a></td></tr>
            </tbody>
          </table>
          <div class="note amber" style="margin:0 16px 16px">{icon('alert', 15)}
            <div>李昀韬是该账本唯一的管理员，不能直接退出；请先将至少一名成员设为管理员并完成转移。</div></div>
        </div>
        <div class="card" style="overflow:hidden">
          <div class="card-pad between"><b style="font-size:13px">邀请与加入记录</b><span class="small muted">最近 30 天</span></div>
          <table>
            <thead><tr><th style="width:110px">时间</th><th style="width:120px">成员</th><th>动作</th><th style="width:120px">邀请码</th><th style="width:80px">结果</th></tr></thead>
            <tbody>
              <tr><td class="muted">10-03 18:40</td><td>陈嘉禾</td><td>使用邀请码加入账本</td><td class="mono small">M4QX-7B2K</td><td><span class="tag green">成功</span></td></tr>
              <tr><td class="muted">10-02 09:12</td><td>王雨桐</td><td>使用邀请码加入账本</td><td class="mono small">T3RN-8WQ2</td><td><span class="tag green">成功</span></td></tr>
              <tr><td class="muted">10-01 20:05</td><td>杨坤</td><td>使用邀请码加入账本</td><td class="mono small">A9KD-5SX7</td><td><span class="tag green">成功</span></td></tr>
              <tr><td class="muted">09-30 21:16</td><td>—</td><td>撤销未使用邀请码</td><td class="mono small">Q2LM-6YT4</td><td><span class="tag gray">已撤销</span></td></tr>
            </tbody>
          </table>
        </div>
        </div>
        <div class="stack">
          <div class="card card-pad">
            <div class="between"><b style="font-size:13px">一次性邀请码</b><span class="tag amber">剩余 18 小时</span></div>
            <div class="invite-box" style="margin-top:12px">
              <div class="small muted">当前有效邀请码</div>
              <div class="invite-code">H7K9-2M4Q</div>
              <div class="small muted">24 小时内有效 · 成功加入 1 人后立即失效</div>
              <div class="row" style="justify-content:center;margin-top:10px;gap:8px">
                <button class="btn ghost sm">{icon('copy', 13)} 复制</button>
                <button class="btn danger sm">撤销</button>
              </div>
            </div>
            <div class="small muted" style="margin-top:10px">生成新的邀请码后，旧邀请码立即失效。多个成员同时使用同一邀请码时，只允许第一个请求成功。</div>
          </div>
          <div class="card card-pad">
            <b style="font-size:13px">账本级权限</b>
            <div class="stack" style="margin-top:10px;gap:8px;font-size:11.5px;color:#475569">
              <div class="row">{icon('check', 13)}<span><b>普通成员</b>：提交记录、维护自己的待审核记录</span></div>
              <div class="row">{icon('check', 13)}<span><b>审核员</b>：审核、驳回、更正、作废他人记录</span></div>
              <div class="row">{icon('check', 13)}<span><b>管理员</b>：邀请、移除成员、分配角色、预算与结算</span></div>
              <div class="row">{icon('alert', 13)}<span>管理员只有同时具备审核权限时才能审核，且任何人都不得审核自己提交的记录</span></div>
            </div>
          </div>
        </div>
      </div>""", active="members.html")


def audit_page() -> str:
    rows = [
        ("10-12 10:24", "王雨桐", "提交记录", "EX-20261012-0041", "¥180.00 洱海骑行", "成功", "green"),
        ("10-12 10:18", "杨坤", "审核通过", "EX-20261011-0032", "大理古城民宿", "成功", "green"),
        ("10-12 09:52", "杨坤", "驳回记录", "EX-20261008-0021", "理由：缺少发票", "成功", "green"),
        ("10-11 21:30", "李昀韬", "设置预算", "BUD-202610-03", "餐饮 ¥1,500.00", "成功", "green"),
        ("10-11 21:20", "李昀韬", "撤销邀请码", "INV-7F2C", "未使用", "成功", "green"),
        ("10-10 18:40", "陈嘉禾", "加入账本", "MB-0004", "使用邀请码 H7K9", "成功", "green"),
        ("10-09 09:12", "李昀韬", "生成结算", "SST-20261001-01", "2026-09 区间", "成功", "green"),
        ("10-08 16:05", "王雨桐", "尝试审核", "EX-20261008-0021", "非本人提交 · 无审核权", "拒绝", "red"),
    ]
    trs = "".join(
        f"""<tr><td class="muted">{t}</td><td><div class="who">{avatar(a,'b','xs')}<span>{a}</span></div></td>
        <td>{op}</td><td class="mono small">{obj}</td><td class="muted">{detail}</td>
        <td><span class="tag {c}"><span class="d"></span>{r}</span></td></tr>""" for t, a, op, obj, detail, r, c in rows)
    return shell("审计日志", "云南毕业旅行", f"""
      {page_head("审计日志", "记录账本内全部关键操作 · 日志不可修改或删除",
                 f'<button class="btn ghost">{icon("download", 15)} 导出 CSV</button>')}
      <div class="card" style="margin-bottom:14px">
        <div class="filter-bar" style="grid-template-columns:repeat(4,1fr) auto">
          <div class="field"><label>操作人</label><select><option>全部成员</option><option>李昀韬</option><option>杨坤</option></select></div>
          <div class="field"><label>操作类型</label><select><option>全部类型</option><option>记录</option><option>审核</option><option>结算</option></select></div>
          <div class="field"><label>开始日期</label><input type="date" value="2026-10-01"></div>
          <div class="field"><label>结束日期</label><input type="date" value="2026-10-31"></div>
          <div class="row" style="gap:8px"><button class="btn primary">{icon('filter', 14)} 查询</button><button class="btn ghost">重置</button></div>
        </div>
      </div>
      <div class="card">
        <table>
          <thead><tr><th style="width:110px">时间</th><th style="width:110px">操作人</th><th style="width:90px">操作</th><th style="width:150px">目标对象</th><th>详情</th><th style="width:80px">结果</th></tr></thead>
          <tbody>{trs}</tbody>
        </table>
        <div class="between card-pad" style="padding-top:12px;padding-bottom:12px">
          <div class="small muted">{icon('shield', 12)} 普通成员只能查看自己的操作历史；管理员与审核员可查看整个账本。</div>
          <div class="pager"><span>{icon('chevron', 13)}</span><b>1</b><span>2</span><span>3</span><span style="transform:rotate(180deg)">{icon('chevron', 13)}</span></div>
        </div>
      </div>""", active="audit.html")


PAGES = [
    ("01_登录与注册", "登录与注册", login_page),
    ("02_我的账本", "我的账本", ledgers_page),
    ("03_账本总览", "账本总览", dashboard_page),
    ("04_记一笔", "记一笔", entry_page),
    ("05_记录中心", "记录中心", records_page),
    ("06_记录详情", "记录详情", record_detail_page),
    ("07_统计与预算", "统计与预算", stats_page),
    ("08_结算中心", "结算中心", settlement_page),
    ("09_成员与邀请", "成员与邀请", members_page),
    ("10_审计日志", "审计日志", audit_page),
]


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    for slug, title, fn in PAGES:
        html = fn()
        path = OUT / f"{slug}.html"
        path.write_text(html, encoding="utf-8")
        print(f"[ui] {path.name:24s} {len(html)/1024:6.1f} KB  {title}")


if __name__ == "__main__":
    main()

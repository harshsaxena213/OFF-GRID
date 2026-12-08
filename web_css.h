#pragma once

const char PAGE_CSS[] PROGMEM = R"HTML(
:root{--bg:#0b1020;--card:#131a2e;--line:#243056;--tx:#e8ecff;--mut:#8a96bd;--ac:#5b8cff;--ac2:#9b6bff;--ok:#2ecc8f;--warn:#f5b84a;--bad:#ff6b6b}
@media(prefers-color-scheme:light){:root{--bg:#f1f4fb;--card:#fff;--line:#dfe5f3;--tx:#18203d;--mut:#69739a}}
*{box-sizing:border-box}
body{margin:0;background:var(--bg);color:var(--tx);font:14px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
header{position:sticky;top:0;z-index:5;display:flex;align-items:center;gap:12px;padding:12px 16px;background:var(--bg);border-bottom:1px solid var(--line)}
h1{font-size:17px;margin:0}
small,.mut{color:var(--mut)}
.logo{width:34px;height:34px;border-radius:10px;background:linear-gradient(135deg,var(--ac),var(--ac2));display:grid;place-items:center;color:#fff;font-weight:700}
.sp{flex:1}
.chip{padding:3px 10px;border-radius:99px;font-size:12px;font-weight:600;background:rgba(46,204,143,.15);color:var(--ok)}
.chip.off{background:rgba(255,107,107,.15);color:var(--bad)}
select,input,button,.btn{font:inherit;color:var(--tx);background:var(--card);border:1px solid var(--line);border-radius:10px;padding:7px 12px}
button,.btn{cursor:pointer;text-decoration:none;background:var(--ac);border-color:var(--ac);color:#fff;font-weight:600}
button.sec{background:var(--card);color:var(--tx);border-color:var(--line)}
button.bad{background:var(--bad);border-color:var(--bad)}
.grid{display:grid;gap:12px;padding:12px;max-width:1400px;margin:0 auto;grid-template-columns:repeat(auto-fit,minmax(310px,1fr))}
.card{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:14px;min-width:0}
.card h3{margin:0 0 10px;font-size:12px;letter-spacing:.05em;text-transform:uppercase;color:var(--mut);display:flex;justify-content:space-between;gap:8px}
.card h3 b{color:var(--tx);text-transform:none;letter-spacing:0;font-size:14px}
.wide{grid-column:span 2}
@media(max-width:720px){.wide{grid-column:auto}}
.tiles{grid-column:1/-1;display:grid;gap:12px;grid-template-columns:repeat(auto-fit,minmax(150px,1fr))}
.tile{background:var(--card);border:1px solid var(--line);border-radius:16px;padding:12px 14px}
.tile span{color:var(--mut);font-size:12px}
.tile b{display:block;font-size:24px;margin:2px 0}
canvas{width:100%;height:76px;display:block}
.r{display:flex;justify-content:space-between;gap:12px;padding:5px 0;border-bottom:1px dashed var(--line)}
.r:last-child{border:0}
.r span{color:var(--mut)}
.r b{font-weight:600;text-align:right;word-break:break-all}
.tw{overflow:auto}
table{width:100%;border-collapse:collapse;font-size:13px}
th{color:var(--mut);font-weight:600;text-align:left;font-size:12px}
th,td{padding:7px 8px;border-bottom:1px solid var(--line);white-space:nowrap}
tr:last-child td{border:0}
.dot{display:inline-block;width:8px;height:8px;border-radius:50%;background:var(--mut);margin-right:7px}
.dot.on{background:var(--ok);box-shadow:0 0 0 3px rgba(46,204,143,.2)}
.sig{display:inline-flex;gap:2px;align-items:flex-end;height:14px;vertical-align:middle;margin-right:6px}
.sig i{width:4px;background:var(--line);border-radius:1px}
.sig i:nth-child(1){height:4px}.sig i:nth-child(2){height:8px}.sig i:nth-child(3){height:11px}.sig i:nth-child(4){height:14px}
.q4 i,.q3 i:nth-child(-n+3){background:var(--ok)}
.q2 i:nth-child(-n+2){background:var(--warn)}
.q1 i:nth-child(1){background:var(--bad)}
.bar{height:8px;border-radius:99px;background:var(--line);overflow:hidden}
.bar i{display:block;height:100%;background:var(--ac);border-radius:99px}
.bar i.warn{background:var(--warn)}.bar i.bad{background:var(--bad)}
.m{margin:9px 0}
.mh{display:flex;justify-content:space-between;font-size:12px;margin-bottom:4px}
.mh span{color:var(--mut)}
.msg{padding:7px 0;border-bottom:1px dashed var(--line);word-break:break-word}
.msg:last-child{border:0}
.msg small{display:block}
.me{color:var(--ac)}
pre{margin:0;padding:10px;border-radius:10px;background:var(--bg);border:1px solid var(--line);overflow:auto;font-size:12px;white-space:pre-wrap}
form{display:flex;gap:8px;flex-wrap:wrap;margin:8px 0}
form input{flex:1;min-width:140px}
.key{font-family:ui-monospace,Consolas,monospace;font-size:12px}
.hint{color:var(--mut);font-size:12px;margin:6px 0 0}
.ok{color:var(--ok)}.err{color:var(--bad)}
)HTML";

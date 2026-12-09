#pragma once

// Modern look for the ESPUI webinterface (served as /css/custom.css, loaded after ESPUI's own style.css).
// Only CSS - the HTML structure of ESPUI stays unchanged. Light and dark mode follow the device setting.
// The ESPUI card colors (turquoise, carrot, ...) are shown as an accent stripe instead of a full background.
static const char WEBUI_CUSTOM_CSS[] = R"css(
:root{--bg:#dde3ea;--surface:#fff;--text:#0f172a;--muted:#475569;--border:#b8c2cf;--input:#fff;--accent:#1d4ed8;--accent-text:#fff;
--danger:#c81e1e;--ok:#15803d;--radius:6px;--radius-sm:4px;--shadow:0 1px 3px rgba(15,23,42,.18);
--c-turquoise:#14b8a6;--c-emerald:#22c55e;--c-peterriver:#3b82f6;--c-wetasphalt:#64748b;--c-sunflower:#eab308;--c-carrot:#f97316;--c-alizarin:#ef4444;--c-dark:#475569}
@media (prefers-color-scheme:dark){:root{--bg:#020617;--surface:#1e293b;--text:#f8fafc;--muted:#cbd5e1;--border:#64748b;--input:#0f172a;
--accent:#3b82f6;--shadow:0 1px 3px rgba(0,0,0,.6)}}
html{font-size:62.5%}
body{background:var(--bg);color:var(--text);font-family:system-ui,-apple-system,"Segoe UI",Roboto,"Helvetica Neue",Arial,sans-serif;
font-size:1.5rem;line-height:1.45;-webkit-font-smoothing:antialiased}
body>div:first-of-type{position:sticky;top:0;z-index:10;background:var(--surface);box-shadow:var(--shadow)}
body>div:first-of-type h4{margin:0 auto;max-width:1280px;height:52px;box-sizing:border-box;padding:12px 20px;line-height:28px;font-size:2rem;font-weight:650;letter-spacing:0;
display:flex;align-items:center;gap:12px}
body>hr{display:none}
#conStatus{position:static;top:0;margin:0;font-size:1.2rem;font-weight:600;padding:3px 10px;border-radius:var(--radius-sm)}
.container{width:auto!important;max-width:1280px;margin:0 auto!important;padding:0 20px 40px;box-sizing:border-box}
ul.navigation,body div>ul.navigation{display:flex;flex-wrap:wrap;gap:6px;border:0!important;margin:0 0 20px!important;padding:6px;
background:var(--surface);border:1px solid var(--border);border-top:0;border-radius:0 0 var(--radius) var(--radius);box-shadow:var(--shadow);position:sticky;top:52px;z-index:9;overflow:visible}
ul.navigation li{float:none;margin:0}
ul.navigation li a{background:transparent!important;color:var(--muted);font-weight:600;padding:8px 16px;border-radius:var(--radius-sm);
transition:background .15s,color .15s}
ul.navigation li a:hover{color:var(--text);background:var(--bg)!important}
ul.navigation li.active a{background:var(--accent)!important;color:var(--accent-text)}
div.tabscontent>div{padding:0!important;display:grid;grid-template-columns:repeat(auto-fill,minmax(300px,1fr));gap:16px;align-items:start}
div.tabscontent>div:after{display:none}
#row:empty{display:none}
.card,.wide.card{float:none!important;width:auto!important;min-width:0!important;margin:0!important;padding:16px 18px!important;
background:var(--surface)!important;color:var(--text)!important;border:1px solid var(--border)!important;border-top:4px solid var(--c-dark)!important;
border-radius:var(--radius);box-shadow:var(--shadow);min-height:0;text-align:left;box-sizing:border-box}
.wide.card{grid-column:span 2}
.card.turquoise{border-top-color:var(--c-turquoise)!important}.card.emerald{border-top-color:var(--c-emerald)!important}
.card.peterriver{border-top-color:var(--c-peterriver)!important}.card.wetasphalt{border-top-color:var(--c-wetasphalt)!important}
.card.sunflower{border-top-color:var(--c-sunflower)!important}.card.carrot{border-top-color:var(--c-carrot)!important}
.card.alizarin{border-top-color:var(--c-alizarin)!important}
.card h5{margin:0 0 10px;font-size:1.45rem;font-weight:650;line-height:1.35;color:var(--text)}
.card>hr{display:none}
.sectionbreak.columns{grid-column:1/-1;float:none;width:auto;margin:14px 0 0!important;color:var(--muted)}
.sectionbreak.columns h5{margin:0;font-size:1.3rem;font-weight:700;text-transform:uppercase;letter-spacing:.06em;color:var(--muted)}
.sectionbreak.columns hr{height:1px;background:var(--border);margin:6px 0 0}
.card .label{display:block;width:auto;margin:0 0 10px;padding:0;top:0;background:transparent!important;color:var(--text);
font-weight:400;text-align:left;white-space:normal;line-height:1.5}
.card .label small{color:var(--muted);font-size:1.3rem}
.card .label[style*="background-color: #"],#conStatus{color:#fff}
.card .label[style*="background-color: #"]{display:inline-block;padding:3px 12px;border-radius:var(--radius-sm);font-weight:600}
.card .label[style*="#2FCC71"]{background:var(--ok)!important}.card .label[style*="#E74C3C"]{background:var(--danger)!important}
.card table{width:100%;border-collapse:collapse;font-size:1.35rem}
.card tr[style]{border:0!important}
.card td{padding:6px 4px;border-bottom:1px solid var(--border)}
.card tr:last-child td{border-bottom:0}
.card td:last-child{text-align:right;font-weight:600}
input,select{height:40px;margin:0 0 10px;padding:0 12px;width:100%;box-sizing:border-box;color:var(--text)!important;
background:var(--input)!important;border:1px solid var(--border)!important;border-radius:var(--radius-sm);box-shadow:none;font-size:1.5rem;
transition:border-color .15s,box-shadow .15s}
input:focus,select:focus{outline:0;border-color:var(--accent)!important;box-shadow:0 0 0 3px rgba(59,130,246,.35)}
button{background:var(--accent)!important;color:var(--accent-text)!important;border:0;border-radius:var(--radius-sm);padding:10px 18px;
font-size:1.45rem;font-weight:600;cursor:pointer;margin:4px 0 0!important;transition:filter .15s,transform .05s}
button:hover{filter:brightness(1.08)}
button:enabled:active,button.pressed{transform:scale(.97)!important;filter:brightness(.92)}
.card.alizarin button{background:var(--danger)!important}
button:disabled,input:disabled,select:disabled{opacity:.5;cursor:not-allowed}
.switch{width:48px;height:28px;border-radius:999px;background:var(--border)!important;box-shadow:none;margin:4px 0!important;
transition:background .2s;vertical-align:middle}
.switch.checked{background:var(--accent)!important}
.switch .in{top:3px!important;left:3px!important;width:22px;height:22px;border-radius:50%;background:#fff;
box-shadow:0 1px 3px rgba(0,0,0,.3);transition:left .2s}
.switch.checked .in{left:23px!important}
.switch .in:before,.switch .in:after{display:none!important}
.switch input[type=checkbox]{opacity:0;width:22px;height:22px;margin:0;cursor:pointer}
.rkmd-slider input[type=range]+.slider .slider-fill,.rkmd-slider input[type=range]+.slider .slider-handle{background:var(--accent)!important}
/* Settings tab (the only tab with selects): one row per setting, each section is one block */
.tabscontent>div:has(select){grid-template-columns:1fr;gap:0}
.tabscontent>div:has(select) .card{display:grid;grid-template-columns:minmax(0,2fr) minmax(0,3fr);align-items:center;column-gap:20px;
border:1px solid var(--border)!important;border-top:0!important;border-radius:0;box-shadow:none;padding:10px 16px!important}
.tabscontent>div:has(select) .sectionbreak+.card{border-top:1px solid var(--border)!important;border-radius:var(--radius) var(--radius) 0 0}
.tabscontent>div:has(select) .card:has(+.sectionbreak),.tabscontent>div:has(select) .card:last-child{border-radius:0 0 var(--radius) var(--radius)}
.tabscontent>div:has(select) .sectionbreak+.card:has(+.sectionbreak){border-radius:var(--radius)}
.tabscontent>div:has(select) .sectionbreak{margin:22px 0 8px!important}
.tabscontent>div:has(select) .sectionbreak:first-child{margin-top:0!important}
.tabscontent>div:has(select) .sectionbreak hr{display:none}
.tabscontent>div:has(select) .card h5{grid-column:1;margin:0;font-size:1.4rem;font-weight:500}
.tabscontent>div:has(select) .card>*:not(h5){grid-column:2;margin-top:0;margin-bottom:0}
.tabscontent>div:has(select) .card>.label{grid-column:1/-1;margin:6px 0 0}
.tabscontent>div:has(select) .card>.label:only-of-type{margin-top:0}
.tabscontent>div:has(select) .card h5:empty{display:none}
.tabscontent>div:has(select) .card button{justify-self:start}
.tabscontent>div:has(select) .card .switch{justify-self:start}
@media (max-width:700px){.tabscontent>div:has(select) .card{grid-template-columns:1fr}
.tabscontent>div:has(select) .card>*:not(h5),.tabscontent>div:has(select) .card h5{grid-column:1}
.tabscontent>div:has(select) .card h5{margin-bottom:6px}}
@media (max-width:700px){.container{padding:0 10px 30px}.wide.card{grid-column:auto}
div.tabscontent>div{grid-template-columns:1fr}}
)css";

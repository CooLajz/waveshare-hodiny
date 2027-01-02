#pragma once

#include <pgmspace.h>

const char CONFIGURATION_PAGE[] PROGMEM = R"HTML(
<!doctype html>
<html lang="cs">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <meta name="color-scheme" content="dark">
  <title>Waveshare Hodiny</title>
  <style>
    :root{--bg:#101418;--surface:#171c20;--field:#1c2227;--line:#3b444b;--text:#f3f6f8;--muted:#9da7ae;--cyan:#4ccbec;--amber:#ffb843;--green:#65c744;--error:#ff6262;--radius:10px;--space:24px}
    *{box-sizing:border-box}
    .backup-dialog{width:min(480px,calc(100% - 32px));max-height:calc(100dvh - 32px);overflow:auto;margin:auto;padding:26px;border:1px solid var(--line);border-radius:16px;background:var(--surface);color:var(--text);box-shadow:0 24px 90px #0008}
    .backup-dialog::backdrop{background:#000a;backdrop-filter:blur(3px)}
    .backup-dialog h2{margin-bottom:10px}.backup-dialog p{color:var(--muted);line-height:1.5}.backup-fields{display:grid;gap:18px;margin-top:22px}.backup-actions{display:flex;justify-content:flex-end;gap:10px;margin-top:24px}.backup-actions .primary{width:auto}.backup-drop{display:block;width:100%;padding:24px 16px;border:1px dashed var(--line);border-radius:10px;text-align:center;background:var(--field);color:var(--text);cursor:pointer;overflow-wrap:anywhere}.backup-drop.dragging{border-color:var(--cyan);background:#4ccbec15}.backup-meta{padding:12px;border-radius:8px;background:var(--field);font-size:13px;line-height:1.6;white-space:pre-line;overflow-wrap:anywhere}.backup-toggle{display:flex;align-items:center;gap:8px;font-size:14px}.backup-toggle input{width:auto;min-height:auto}.backup-feedback{display:block;margin-top:16px;line-height:1.5;overflow-wrap:anywhere}.backup-progress{width:100%;height:5px;accent-color:var(--cyan);margin-top:16px}

    #notificationTester .actions-inline{display:flex;align-items:center;gap:12px;flex-wrap:wrap}#notificationFeedback{flex:1;min-width:180px}#notificationTester{scroll-margin-top:150px}
    #notificationTester textarea{box-sizing:border-box;width:100%;min-width:0;resize:vertical;padding:12px;border:1px solid var(--line);border-radius:8px;background:var(--field);color:var(--text);font:inherit}#notificationResult{min-width:0}#notificationResult button{margin:8px 0 16px}#notificationJson{font-family:monospace!important;font-size:13px!important}
    html{background:var(--bg);font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",sans-serif;color:var(--text);font-size:16px}
    body{margin:0;background:var(--bg)}
    main{width:min(1180px,calc(100% - 40px));margin:0 auto;padding:38px 0 64px}
    header{position:sticky;top:0;z-index:12;display:flex;align-items:center;justify-content:space-between;gap:24px;min-height:72px;margin:0;padding:10px 0;background:rgba(16,20,24,.96);backdrop-filter:blur(12px)}
    .header-main{min-width:0}.header-main h1{margin-bottom:0}.header-actions{display:flex;align-items:center;gap:12px;flex:0 0 auto}.header-save{flex:0 0 auto}
    .language-switch{display:flex;align-items:center;gap:4px;padding:4px;border:1px solid var(--line);border-radius:12px;background:var(--surface)}
    .language-button{display:grid;place-items:center;width:46px;min-width:46px;height:40px;min-height:40px;padding:0;border:1px solid transparent;border-radius:8px;color:var(--text);background:transparent;font-size:22px;line-height:1;filter:saturate(.65);opacity:.7}
    .language-button:hover{background:rgba(76,203,236,.08);filter:none;opacity:1}.language-button[aria-pressed="true"]{border-color:var(--cyan);background:rgba(76,203,236,.14);box-shadow:0 0 0 2px rgba(76,203,236,.12);filter:none;opacity:1}.language-button:focus-visible{outline:3px solid rgba(76,203,236,.22);outline-offset:2px}.language-button:disabled{cursor:wait}
    h1{font-size:34px;line-height:1.15;margin:0 0 10px;letter-spacing:-.025em}
    section{padding:0 0 28px;margin:0 0 28px;border-bottom:1px solid var(--line)}
    h2{font-size:22px;line-height:1.25;margin:0 0 20px;letter-spacing:-.01em}
    .section-a h2,.section-b h2,.section-left h2,.section-right h2{padding-left:13px;border-left:3px solid var(--cyan)}
    .section-b h2{border-color:var(--amber)}
    .section-right h2{border-color:var(--amber)}
    .tab-nav{position:sticky;top:72px;z-index:11;display:flex;margin:6px 0 34px;border:1px solid var(--line);border-radius:12px;background:rgba(16,20,24,.96);overflow:hidden;box-shadow:0 12px 28px rgba(0,0,0,.18);backdrop-filter:blur(12px)}
    .tab-button{position:relative;display:flex;flex:1 1 0;align-items:center;justify-content:center;gap:10px;min-width:0;min-height:58px;padding:0 16px;border:0;border-right:1px solid var(--line);border-radius:0;color:var(--muted);background:transparent;font-weight:700}
    .tab-button:last-child{border-right:0}.tab-button:hover{background:rgba(76,203,236,.06);color:var(--text)}
    .tab-button::after{content:"";position:absolute;left:16px;right:16px;bottom:0;height:3px;border-radius:3px 3px 0 0;background:transparent}
    .tab-button[aria-selected="true"]{color:var(--cyan);background:rgba(76,203,236,.08)}.tab-button[aria-selected="true"]::after{background:var(--cyan)}
    .tab-button svg{width:20px;height:20px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round;flex:0 0 auto}
    .alarm-row{padding:20px;margin:18px 0;border:1px solid var(--line);border-radius:12px}.alarm-row-head{display:flex;align-items:center;gap:16px;flex-wrap:wrap}.alarm-row-head input[type=time]{width:140px}.alarm-row-head>label{display:flex;gap:8px;align-items:center;margin:0}.alarm-days{display:grid;grid-template-columns:repeat(7,minmax(0,1fr));gap:8px;max-width:420px;margin-top:18px}.alarm-days label{display:flex;flex-direction:column;gap:6px;align-items:center;justify-content:center;margin:0;padding:8px 0;border:1px solid var(--line);border-radius:8px;font-size:13px}.alarm-days label:has(input:checked){border-color:var(--cyan);color:var(--cyan)}.alarm-days input,.alarm-row-head input[type=checkbox]{width:18px;height:18px;min-height:18px;padding:0;margin:0;accent-color:var(--cyan)}.alarm-row-head button{margin-left:auto}
    .tab-panel{min-height:430px}.tab-panel>section:last-child{margin-bottom:0}
    .metric{padding:24px;margin-bottom:22px;border:1px solid var(--line);border-radius:12px;background:rgba(23,28,32,.58)}
    .metric:last-child{margin-bottom:0}.metric h2{margin-bottom:24px}
    .metric-grid{display:grid;grid-template-columns:minmax(0,5fr) minmax(420px,7fr);gap:26px 32px;align-items:start}.metric-fields{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:18px 20px}.metric-fields .wide{grid-column:span 2}.color-editor{display:grid;gap:12px;min-width:0}.color-editor .color-scale,.color-editor .color-scale-actions{grid-column:auto}
    .display-panel>section{padding:24px;margin-bottom:20px;border:1px solid var(--line);border-radius:12px;background:rgba(23,28,32,.42)}
    .subgroup-title{margin-top:8px;padding-top:22px;border-top:1px solid var(--line)}.subgroup-title h3{margin:0;font-size:18px;letter-spacing:-.01em}
    .advanced-band{padding:18px;border:1px solid rgba(76,203,236,.22);border-radius:10px;background:rgba(76,203,236,.055)}
    .seconds-settings{grid-column:span 12;display:grid;gap:18px;margin-top:4px}.seconds-group{padding:18px;border:1px solid var(--line);border-radius:10px;background:rgba(16,20,24,.32)}.seconds-group h3{grid-column:span 12;margin:0 0 2px;font-size:17px;letter-spacing:-.01em}
    .grid{display:grid;grid-template-columns:repeat(12,minmax(0,1fr));gap:18px 20px}
    .span-12{grid-column:span 12}.span-9{grid-column:span 9}.span-8{grid-column:span 8}.span-7{grid-column:span 7}.span-6{grid-column:span 6}.span-5{grid-column:span 5}.span-4{grid-column:span 4}.span-3{grid-column:span 3}.span-2{grid-column:span 2}.span-1{grid-column:span 1}
    label,.field-label{display:block;font-size:14px;font-weight:650;margin:0 0 8px;color:var(--text)}
    input,select,button{font:inherit}
    input,select{width:100%;height:46px;border:1px solid #505a61;border-radius:var(--radius);background:var(--field);color:var(--text);padding:0 13px;outline:none;transition:border-color .16s,box-shadow .16s}
    input:focus,select:focus{border-color:var(--cyan);box-shadow:0 0 0 3px rgba(76,203,236,.15)}
    input:disabled,select:disabled{opacity:.58;cursor:not-allowed}
    input::placeholder{color:#778189}
    .hint{display:block;color:var(--muted);font-size:13px;line-height:1.4;margin-top:7px}.hint a{color:var(--cyan);text-underline-offset:2px}
    #radarSettingsContent{margin-top:18px}
    .token-state{color:var(--green)}
    .actions-inline{display:flex;align-items:end;height:100%}.tmep-actions{gap:10px;flex-wrap:wrap}.tmep-example{display:block;margin-top:7px;overflow-wrap:anywhere}.tmep-example code{color:var(--text);font-size:12px}
    .connection-action,.field-action{align-items:flex-start;padding-top:25px}
    button{min-height:46px;border-radius:var(--radius);border:1px solid var(--cyan);background:transparent;color:var(--cyan);font-weight:700;padding:0 20px;cursor:pointer;transition:background .16s,color .16s,opacity .16s}
    button:hover{background:rgba(76,203,236,.1)}button:disabled{opacity:.5;cursor:wait}
    .primary{background:var(--cyan);color:#092028;border-color:var(--cyan);min-width:190px}.primary:hover{background:#71d7f0}
    .range-row{display:grid;grid-template-columns:1fr 68px;gap:14px;align-items:center}
    input[type=range]{height:26px;padding:0;border:0;background:transparent;accent-color:var(--cyan);box-shadow:none}
    input[type=color]{padding:4px;cursor:pointer}
    .color-scale{grid-column:span 12;display:grid;gap:12px}.color-point{display:grid;grid-template-columns:minmax(0,1fr) 110px 46px;gap:12px;align-items:end}.color-point:first-child{grid-template-columns:minmax(0,1fr) 110px}.color-point label{margin:0}.color-point-remove{min-width:46px;width:46px;padding:0;border-color:var(--error);color:var(--error);font-size:21px}.color-point-remove:hover{background:rgba(255,98,98,.1)}.color-scale-actions{grid-column:span 12;display:flex;align-items:center;gap:14px}.color-scale-add{min-height:40px}.color-scale-add:disabled{cursor:not-allowed}
    .night input[type=range]{accent-color:var(--amber)}
    output{height:42px;display:grid;place-items:center;border:1px solid #505a61;border-radius:8px;background:var(--field);font-variant-numeric:tabular-nums}
    .switch-row{display:flex;align-items:center;justify-content:space-between;gap:15px;min-height:46px}
    .analog-switch-option .switch-row{min-height:0;align-items:flex-start;justify-content:flex-start;flex-direction:column;gap:8px;padding:0;border:0}.analog-switch-option .switch-row .field-label{margin:0}.analog-switch-option>.hint{margin-top:10px}
    .switch{position:relative;width:54px;height:30px;flex:0 0 auto}.switch input{position:absolute;opacity:0;width:1px;height:1px}.switch span{display:block;width:54px;height:30px;border-radius:20px;background:#465058;transition:.16s}.switch span::after{content:"";position:absolute;top:4px;left:4px;width:22px;height:22px;border-radius:50%;background:white;transition:.16s}.switch input:checked+span{background:var(--cyan)}.switch input:checked+span::after{transform:translateX(24px)}.switch input:focus-visible+span{box-shadow:0 0 0 3px rgba(76,203,236,.22)}
    .icon-choices{display:grid;grid-template-columns:repeat(6,minmax(0,1fr));gap:10px}.icon-choice{position:relative;display:grid;justify-items:center;gap:7px;margin:0;padding:11px 6px;border:1px solid #505a61;border-radius:var(--radius);background:var(--field);cursor:pointer;color:var(--muted);font-size:12px;text-align:center}.icon-choice input{position:absolute;opacity:0;width:1px;height:1px}.icon-choice svg{width:25px;height:25px;fill:currentColor}.icon-choice:has(input:checked){border-color:var(--cyan);box-shadow:0 0 0 2px rgba(76,203,236,.15);color:var(--cyan)}.section-right .icon-choice:has(input:checked){border-color:var(--amber);box-shadow:0 0 0 2px rgba(255,184,67,.15);color:var(--amber)}.icon-choice:has(input:focus-visible){outline:3px solid rgba(76,203,236,.2)}
    .clock-style-grid{display:grid;grid-template-columns:repeat(3,minmax(0,180px));gap:16px}.clock-style-card{position:relative;display:grid;justify-items:center;gap:10px;margin:0;padding:10px 10px 13px;border:1px solid #505a61;border-radius:14px;background:var(--field);color:var(--muted);cursor:pointer;transition:border-color .16s,box-shadow .16s,transform .16s}.clock-style-card:hover{transform:translateY(-1px);border-color:#65727a}.clock-style-card input{position:absolute;opacity:0;width:1px;height:1px}.clock-style-card img{display:block;width:140px;height:140px;max-width:100%;border-radius:50%;object-fit:cover;background:#000}.clock-style-card strong{font-size:15px;color:var(--text)}.clock-style-card:has(input:checked){border-color:var(--cyan);box-shadow:0 0 0 2px rgba(76,203,236,.15),0 0 24px rgba(76,203,236,.12)}.clock-style-card:has(input:checked) strong{color:var(--cyan)}.clock-style-card:has(input:focus-visible){outline:3px solid rgba(76,203,236,.22);outline-offset:2px}.clock-style-layout{display:block}.clock-style-feedback{display:block;margin-top:12px}.analog-tone-picker input[type=color]{display:block;width:64px;min-width:64px;height:44px;padding:4px}
    .danger{border-color:var(--error);color:var(--error)}.danger:hover{background:rgba(255,98,98,.1)}.device-tools{display:flex;align-items:center;justify-content:space-between;gap:24px}.device-tools h2{margin-bottom:6px}.device-tools .hint{margin:0}.device-actions{display:flex;gap:10px;flex-wrap:wrap;justify-content:flex-end}
    .password-label-state{color:var(--muted);font-weight:500}.password-label-state.token-state{color:var(--green)}.password-label-state.risk-state{color:var(--error)}.password-action-column{padding-top:25px}.password-actions{display:flex;align-items:center;gap:10px;flex-wrap:wrap}
    .system-panel>section{padding:24px;margin-bottom:20px;border:1px solid var(--line);border-radius:12px;background:rgba(23,28,32,.42)}.system-panel>section:last-child{margin-bottom:0}.firmware-grid{display:grid;grid-template-columns:150px 180px 150px 150px auto;gap:24px;align-items:start;max-width:920px}.firmware-value{font-size:18px;font-weight:750;font-variant-numeric:tabular-nums;line-height:1.35}.firmware-auto-control{display:flex;align-items:center;min-height:46px}.firmware-time-control{min-width:0}.firmware-actions{display:flex;align-items:center;justify-content:flex-start;gap:10px;flex-wrap:wrap;padding-top:25px}.firmware-actions button{width:100%}.firmware-progress{margin:18px 0 0}
    .location-results{grid-column:span 12;display:grid;gap:10px}.location-result{display:flex;align-items:flex-start;gap:11px;margin:0;padding:13px;border:1px solid #505a61;border-radius:var(--radius);background:var(--field);cursor:pointer}.location-result input{width:18px;height:18px;flex:0 0 auto;margin:2px 0 0;padding:0}.location-result:has(input:checked){border-color:var(--cyan);box-shadow:0 0 0 2px rgba(76,203,236,.15)}.location-result-main{display:block;font-weight:700}.location-result-detail{display:block;color:var(--muted);font-size:13px;margin-top:3px}
    .radar-range-grid{display:grid;grid-template-columns:repeat(5,minmax(0,1fr));gap:12px}.radar-range-button{min-width:0;padding:0 12px;border-color:#2c6978;background:#173039;color:#8edff2}.radar-range-button:hover{background:#1d414c}.radar-range-button.is-current{border-color:var(--cyan);background:#267f96;color:#effcff;box-shadow:0 0 0 2px rgba(76,203,236,.18),0 0 18px rgba(76,203,236,.24)}.radar-range-button.is-saved{border-color:#9c712b;background:#493817;color:#d99a35}.radar-range-button.is-saved:hover{background:#59451d}.radar-range-button.is-current.is-saved{border-color:var(--amber);background:var(--amber);color:#302006;box-shadow:0 0 0 2px rgba(255,184,67,.2),0 0 20px rgba(255,184,67,.28)}.radar-range-legend{display:flex;align-items:center;gap:18px;flex-wrap:wrap;margin-top:14px}.radar-range-legend span{display:inline-flex;align-items:center;gap:7px}.radar-range-dot{width:10px;height:10px;border-radius:50%;background:#267f96;box-shadow:0 0 9px rgba(76,203,236,.3)}.radar-range-dot.saved{background:var(--amber);box-shadow:0 0 9px rgba(255,184,67,.3)}
    .diagnostics-link{display:grid;grid-template-columns:auto minmax(0,1fr) auto auto;align-items:center;gap:18px;margin-top:28px;padding:16px 18px;border:1px solid #315765;border-radius:12px;background:linear-gradient(135deg,rgba(76,203,236,.11),rgba(23,28,32,.72));color:var(--text);text-decoration:none;transition:border-color .16s,background .16s,transform .16s}.diagnostics-link:hover{border-color:var(--cyan);background:linear-gradient(135deg,rgba(76,203,236,.17),rgba(23,28,32,.82));transform:translateY(-1px)}.diagnostics-icon{display:grid;place-items:center;width:54px;height:54px;border:1px solid rgba(76,203,236,.5);border-radius:12px;background:#102129;color:var(--cyan)}.diagnostics-icon svg{width:31px;height:31px;fill:none;stroke:currentColor;stroke-width:1.7;stroke-linecap:round;stroke-linejoin:round}.diagnostics-copy{min-width:0}.diagnostics-title{display:block;font-size:16px;font-weight:750}.diagnostics-hint{display:block;margin-top:3px;color:var(--muted);font-size:13px}.diagnostics-values{display:flex;justify-content:flex-end;gap:18px}.diagnostics-value{display:grid;gap:2px;min-width:78px}.diagnostics-value small{color:var(--muted);font-size:11px;font-weight:700;letter-spacing:.06em;text-transform:uppercase}.diagnostics-value strong{color:var(--cyan);font-size:15px;font-variant-numeric:tabular-nums;white-space:nowrap}.diagnostics-arrow{color:var(--cyan);font-size:21px}
    .system-panel .diagnostics-link{margin-top:0}
    .footer{position:sticky;bottom:14px;z-index:9;display:flex;align-items:center;gap:20px;margin-top:28px;padding:14px 16px;border:1px solid var(--line);border-radius:12px;background:rgba(23,28,32,.96);box-shadow:0 14px 34px rgba(0,0,0,.34);backdrop-filter:blur(12px)}.footer .primary{display:none}.feedback{font-size:14px;color:var(--muted)}.feedback.success{color:var(--green)}.feedback.error{color:var(--error)}.feedback.dirty{color:var(--amber)}
    .loading-state{min-height:240px;display:grid;place-items:center;text-align:center}.loading-state h2{margin:0 0 8px}.loading-state p{margin:0;color:var(--muted)}.loading-state button{margin-top:22px}
    .hidden{display:none!important}
    @media(max-width:980px){.metric-grid{grid-template-columns:1fr}.icon-choices{grid-template-columns:repeat(3,minmax(0,1fr))}.firmware-grid{grid-template-columns:1fr 1fr;gap:24px;max-width:620px}.firmware-actions{grid-column:1/-1;padding-top:0}}
    @media(max-width:760px){main{width:min(100% - 32px,620px);padding:8px 0 44px}h1{font-size:26px}.header-save{display:none!important}header{min-height:62px;padding:8px 0}.tab-nav{position:sticky;top:62px;display:flex;overflow-x:auto;margin:3px -16px 28px;padding:0 16px;border-left:0;border-right:0;border-radius:0;box-shadow:none;scrollbar-width:none}.tab-nav::-webkit-scrollbar{display:none}.tab-button{min-width:138px;border-right:0}.tab-button::after{left:12px;right:12px}.tab-panel{min-height:0}.metric,.display-panel>section,.system-panel>section{padding:20px 16px}section{padding-bottom:25px;margin-bottom:25px}.grid{grid-template-columns:1fr;gap:17px}.grid>*{grid-column:1}.connection-action,.field-action{padding-top:0}.actions-inline button{width:100%}.radar-range-grid{grid-template-columns:repeat(3,minmax(0,1fr))}.diagnostics-link{grid-template-columns:auto minmax(0,1fr) auto}.diagnostics-icon{grid-column:1;grid-row:1}.diagnostics-copy{grid-column:2;grid-row:1}.diagnostics-arrow{grid-column:3;grid-row:1}.diagnostics-values{grid-column:2/4;grid-row:2;justify-content:flex-start;flex-wrap:wrap}.footer{bottom:8px;align-items:stretch;flex-direction:column}.footer .primary{display:block}.primary{width:100%}.feedback{text-align:center}.metric-grid{grid-template-columns:1fr}.metric-fields{grid-template-columns:1fr 1fr}.metric-fields .wide{grid-column:span 2}.advanced-band,.seconds-group{padding:16px}}
    @media(max-width:760px){.device-tools{align-items:stretch;flex-direction:column}.device-actions{display:grid;grid-template-columns:1fr 1fr}.device-actions button{padding:0 12px}.device-actions .danger{grid-column:span 2}.password-action-column{padding-top:0}.icon-choices{grid-template-columns:repeat(3,minmax(0,1fr))}.clock-style-layout{grid-template-columns:1fr}.clock-style-grid{grid-template-columns:repeat(2,minmax(0,1fr))}}
    @media(max-width:430px){main{width:calc(100% - 28px)}header{gap:10px}.header-main h1{font-size:21px}.header-actions{gap:8px}.language-button{width:42px;min-width:42px}.tab-nav{margin-left:-14px;margin-right:-14px;padding-left:14px;padding-right:14px}.metric-fields,.firmware-grid{grid-template-columns:1fr}.metric-fields>* , .metric-fields .wide{grid-column:1}.firmware-actions{grid-column:1;justify-content:stretch}.firmware-actions button{width:100%}.color-point,.color-point:first-child{grid-template-columns:minmax(0,1fr) 82px 46px}.color-point:first-child::after{content:""}.color-scale-actions{align-items:stretch;flex-direction:column}.color-scale-add{width:100%}.icon-choices{grid-template-columns:repeat(2,minmax(0,1fr))}.switch-row{border:1px solid #505a61;border-radius:var(--radius);padding:0 12px}.switch-row .field-label{margin:0}}
    .background-heading{display:flex;align-items:center;justify-content:space-between;gap:16px;margin-bottom:18px}.background-heading h2{margin:0}.background-toggle{display:flex;align-items:center;gap:10px;margin:0;white-space:nowrap}.background-heading .switch{flex-shrink:0}
    #backgroundImageLoading{width:100%;max-width:360px;aspect-ratio:1;display:grid;place-items:center;border-radius:50%;background:var(--field);color:var(--muted);text-align:center;padding:24px;box-sizing:border-box}
    .background-editor{display:grid;grid-template-columns:minmax(0,360px) minmax(0,1fr);gap:28px;align-items:start}.background-editor canvas{display:block;width:100%;height:auto;border-radius:50%;background:#000;touch-action:none;cursor:grab;border:1px solid var(--line)}.background-controls{display:grid;gap:10px;min-width:0}.background-controls input[type=file]{height:auto;padding:10px;max-width:100%}.background-controls .actions-inline{display:flex;flex-wrap:wrap;gap:10px}@media(max-width:760px){.background-editor{grid-template-columns:minmax(0,1fr)}.background-editor canvas{max-width:360px;margin:auto}}
    .radar-scales{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:10px;margin-top:8px}
    .radar-scales label{display:grid;grid-template-columns:18px 1fr auto;align-items:center;gap:8px;margin:0;padding:12px;border:1px solid var(--line);border-radius:12px;background:var(--field);cursor:pointer}
    .radar-scales label:has(:checked){border-color:var(--cyan);background:#193039}
    .radar-scales label:focus-within{outline:2px solid var(--cyan);outline-offset:2px}
    .radar-scales input[type=radio]{appearance:auto;position:static;opacity:1;width:16px;height:16px;margin:0;padding:0;accent-color:var(--cyan)}
    .radar-scales canvas,.radar-ticks{grid-column:1/-1;width:100%;min-width:0}
    .radar-scales canvas{height:15px;border-radius:4px}
    .radar-scales small,.radar-ticks{color:var(--muted);font-size:12px;font-weight:400}
    .radar-ticks{display:flex;justify-content:space-between;font-variant-numeric:tabular-nums}
    @media(max-width:640px){.radar-scales{grid-template-columns:1fr}}
  </style>
</head>
<body>
<main>
  <header><div class="header-main"><h1>Waveshare Hodiny</h1></div><div class="header-actions"><div class="language-switch" role="group" aria-label="Jazyk zařízení"><button class="language-button" type="button" data-device-language="cs" aria-label="Čeština" title="Čeština" aria-pressed="false" disabled>🇨🇿</button><button class="language-button" type="button" data-device-language="en" aria-label="English" title="English" aria-pressed="false" disabled>🇬🇧</button></div><button class="primary header-save hidden" id="headerSaveButton" type="submit" form="configForm">Uložit změny</button></div></header>
  <div class="loading-state" id="loadingState" role="status" aria-live="polite"><div><h2 id="loadingTitle">Načítám konfiguraci…</h2><p id="loadingMessage">Čekám na aktuální nastavení zařízení.</p><button class="hidden" id="retryLoading" type="button">Zkusit znovu</button></div></div>
  <form class="hidden" id="configForm">
    <input id="language" name="language" type="hidden" value="cs">
    <nav class="tab-nav hidden" id="sourceTabs" role="tablist" aria-label="Nastavení hodin">
      <button class="tab-button" type="button" role="tab" aria-selected="true" aria-controls="tab-connection" data-tab="connection"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 7h7m4 0h5M11 4v6M4 17h3m4 0h9M7 14v6M4 12h10m4 0h2M14 9v6"/></svg><span>Obecné</span></button>
      <button class="tab-button ha-source-tab" type="button" role="tab" aria-selected="false" aria-controls="tab-values" data-tab="values"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 19V9m5 10V5m6 14v-7m5 7V3"/></svg><span>Hodnoty</span></button>
      <button class="tab-button" type="button" role="tab" aria-selected="false" aria-controls="tab-weather" data-tab="weather"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M16 16.5a4.5 4.5 0 1 0-1.2-8.8A6 6 0 0 0 3.5 10.5 3.5 3.5 0 0 0 7 17h9"/><path d="M17 19v2m3-3v2m-6-1v2"/></svg><span>Počasí</span></button>
      <button class="tab-button" type="button" role="tab" aria-selected="false" aria-controls="tab-radar" data-tab="radar"><svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="9"/><path d="M12 12 18.5 7.5M12 5a7 7 0 0 1 7 7M12 9a3 3 0 0 1 3 3"/></svg><span>Meteoradar</span></button>
      <button class="tab-button" type="button" role="tab" aria-selected="false" aria-controls="tab-display" data-tab="display"><svg viewBox="0 0 24 24" aria-hidden="true"><rect x="2" y="3" width="20" height="14" rx="2"/><path d="M8 21h8m-4-4v4"/></svg><span>Displej</span></button>
      <button class="tab-button" type="button" role="tab" aria-selected="false" aria-controls="tab-alarms" data-tab="alarms"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M5 17h14l-2-3V9a5 5 0 0 0-10 0v5zM10 20h4"/></svg><span>Budík</span></button>
      <button class="tab-button" type="button" role="tab" aria-selected="false" aria-controls="tab-system" data-tab="system"><svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.7 1.7 0 0 0 .3 1.9l.1.1-2.8 2.8-.1-.1a1.7 1.7 0 0 0-1.9-.3 1.7 1.7 0 0 0-1 1.6v.2h-4V21a1.7 1.7 0 0 0-1-1.6 1.7 1.7 0 0 0-1.9.3l-.1.1L4.2 17l.1-.1a1.7 1.7 0 0 0 .3-1.9A1.7 1.7 0 0 0 3 14H2.8v-4H3a1.7 1.7 0 0 0 1.6-1 1.7 1.7 0 0 0-.3-1.9L4.2 7 7 4.2l.1.1A1.7 1.7 0 0 0 9 4.6a1.7 1.7 0 0 0 1-1.6v-.2h4V3a1.7 1.7 0 0 0 1 1.6 1.7 1.7 0 0 0 1.9-.3l.1-.1L19.8 7l-.1.1a1.7 1.7 0 0 0-.3 1.9 1.7 1.7 0 0 0 1.6 1h.2v4H21a1.7 1.7 0 0 0-1.6 1z"/></svg><span>Systém</span></button>
    </nav>
    <div class="tab-panel" id="tab-connection" role="tabpanel" data-tab-panel="connection">
    <section>
      <h2>Zdroj dat</h2>
      <div class="grid"><div class="span-6"><label for="dataSource">Zdroj hodnot na dashboardu</label><select id="dataSource" name="dataSource"><option value="open-meteo">Open-Meteo s TMEP.cz</option><option value="home-assistant">Home Assistant</option></select><span class="hint">Open-Meteo funguje bez účtu. Volitelně k němu lze přidat vlastní čidla TMEP.cz.</span></div></div>
    </section>
    <section class="ha-only">
      <h2>Home Assistant</h2>
      <div class="grid">
        <div class="span-4"><label for="haUrl">Adresa Home Assistantu</label><input id="haUrl" name="haUrl" type="url" placeholder="http://homeassistant.local:8123" autocomplete="url"></div>
        <div class="span-5"><label for="haToken">Long-lived access token</label><input id="haToken" name="haToken" type="password" placeholder="Zadejte nový token" autocomplete="new-password"><span class="hint token-state" id="tokenState">Token zatím není uložen</span></div>
        <div class="span-3 actions-inline connection-action"><button type="button" id="testConnection">Otestovat připojení</button></div>
      </div>
      <p class="hint" id="haFeedback">Ověření zkontroluje adresu a token. ID entit zadejte ručně; token se po uložení už nezobrazí.</p>
    </section>
    <section class="open-meteo-only">
      <h2>TMEP.cz</h2>
      <div class="grid">
        <div class="span-7"><label for="tmepExportUrl">Exportní URL</label><input id="tmepExportUrl" name="tmepExportUrl" type="url" placeholder="Vložte celý exportní odkaz z TMEP.cz" autocomplete="off" spellcheck="false"><span class="hint token-state" id="tmepKeyState">Exportní URL zatím není uložená</span></div>
        <div class="span-5 actions-inline connection-action tmep-actions"><button type="button" id="testTmep">Ověřit a načíst čidla</button><button class="danger hidden" type="button" id="removeTmep">Odebrat TMEP.cz</button></div>
        <div class="span-12"><span class="hint" id="tmepFeedback">Vložte URL ze sekce „Rozšířený JSON – se všemi čidly“. Po ověření se hodnoty TMEP objeví přímo ve výběrech hodnot počasí.</span><span class="hint tmep-example">Příklad: <code>https://tmep.cz/vystup-json.php?id=11746&amp;export_key=XXXXXXXXsd&amp;extended=1&amp;all=1</code></span></div>
      </div>
    </section>
    <section>
      <h2>Poloha zařízení</h2>
      <div class="grid">
        <div class="span-7"><label for="openMeteoCity">Město</label><input id="openMeteoCity" name="openMeteoCity" maxlength="63" value="Brno" placeholder="Brno"><input id="openMeteoLatitude" name="openMeteoLatitude" type="hidden"><input id="openMeteoLongitude" name="openMeteoLongitude" type="hidden"><input id="timeZone" name="timeZone" type="hidden"><input id="openMeteoCountry" name="openMeteoCountry" type="hidden" value="CZ"><span class="hint">Poloha určuje časové pásmo hodin, střed meteoradaru a při použití Open-Meteo také místo pro počasí.</span><span class="hint">Letní čas se přepíná automaticky podle polohy.</span><span class="hint"><span>Časové pásmo: </span><span id="timeZoneState">Europe/Prague</span></span></div>
        <div class="span-5 actions-inline field-action"><button type="button" id="findOpenMeteoCity">Vyhledat město</button></div>
        <div class="span-12"><span class="hint token-state" id="openMeteoFeedback">Výchozí lokalita: Brno, Česko</span></div>
        <div class="location-results hidden" id="openMeteoLocationResults"></div>
      </div>
    </section>
    </div>
    <div class="tab-panel hidden" id="tab-weather" role="tabpanel" data-tab-panel="weather">
    <section class="open-meteo-only" id="openMeteoSettings">
      <h2>Open-Meteo s TMEP.cz</h2>
      <div class="grid metric-grid" id="openMeteoSlots"></div>
    </section>
    <section id="weatherSettings">
      <h2>Počasí</h2>
      <div class="grid">
        <div class="span-4 ha-only"><label for="weatherEntity">Entita počasí</label><input id="weatherEntity" name="weatherEntity" placeholder="weather.domov"><span class="hint">Používá se pro ikonu počasí u obou horních hodnot.</span></div>
        <div class="span-5" id="weatherIconField"><label for="weatherIconMode">Provedení ikon počasí</label><select id="weatherIconMode" name="weatherIconMode"><option value="static-monochrome">Statické monochromatické ikony</option><option value="animated-flat">Animované Flat</option><option value="animated-line">Animované Line</option><option value="animated-monochrome">Animované monochromatické</option></select><span class="hint">Statické ikony jsou uložené přímo ve firmware. V nočním režimu se pro animované ikony vždy použije Monochrome. <a id="meteoconsLink" href="https://meteocons.com/icons/?style=monochrome" target="_blank" rel="noopener noreferrer">Prohlédnout tento styl</a></span></div>
        <div class="span-3"><label for="monochromeWeatherIconColor">Barva monochromatické ikony</label><input id="monochromeWeatherIconColor" name="monochromeWeatherIconColor" type="color" value="#ffffff"><span class="hint">Společná pro digitální i analogové hodiny.</span></div>
      </div>
    </section>
    <section id="forecastSettings">
      <h2>Předpověď</h2>
      <p class="hint">Hodinová předpověď pochází z Open-Meteo pro vybranou polohu. Aktuální počasí používá aktivní HA weather, jinak Open-Meteo.</p>
      <div class="grid ha-only">
        <div class="span-12"><label for="forecastTemperatureEntity">Přednostní entita teploty z HA</label><input id="forecastTemperatureEntity" name="forecastTemperatureEntity" maxlength="127" placeholder="sensor.venkovni_teplota"><span class="hint">Volitelné. Tato teplota má přednost před HA weather. Při nedostupnosti se použije HA weather, poté Open-Meteo. Podporované jednotky: °C, °F a K. Hodnoty ostatních polí se nepoužívají.</span></div>
      </div>
    </section>
    </div>
    <div class="tab-panel hidden" id="tab-radar" role="tabpanel" data-tab-panel="radar">
    <section>
      <h2>Meteoradar</h2>
      <label for="radarMode">Výběr meteoradaru</label>
      <select id="radarMode" name="radarMode">
        <option value="auto">Automaticky podle polohy</option>
        <option value="chmi">ČHMÚ – Česko</option>
        <option value="shmu">SHMÚ – Slovensko</option>
        <option value="imgw">IMGW – Polsko</option>
        <option value="off">Vypnuto</option>
      </select>
      <p class="hint hidden" id="radarUnavailable">V automatickém režimu se radar mimo Česko, Slovensko a Polsko nezobrazuje. Vyberte některý ze tří radarů.</p>
      <p class="hint hidden" id="radarDisabled">Hodiny meteoradar nezobrazují ani nestahují snímky na pozadí.</p>
      <p class="hint hidden" id="radarManual">Poloha pro počasí se nezmění. Pokud město leží mimo mapu radaru, přiblížení se zaměří na střed vybrané země.</p>
      <div class="grid" id="radarSettingsContent">
        <div class="span-12 hidden" id="radarSlovakSource"><span class="field-label">SHMÚ – Slovensko</span><span class="hint">Radarová data SHMÚ (CC BY 4.0) poskytuje server Nebovidy Radar. Dostupných je nejvýše 10 snímků.</span></div>
        <div class="span-12 hidden" id="radarPolishSource">
          <label for="radarPolishProduct">Varianta snímku IMGW</label>
          <select id="radarPolishProduct" name="radarPolishProduct">
            <option value="cmax">CMAX – maximální odrazivost</option>
            <option value="sri">SRI – srážky u země</option>
          </select>
          <span class="hint">CMAX ukazuje nejsilnější odraz v celém sloupci. SRI odhaduje intenzitu srážek u země. Obě varianty poskytuje IMGW-PIB. Dostupných je nejvýše 10 snímků.</span>
          <details class="hint"><summary>Původ a zpracování dat IMGW</summary><span lang="pl">Źródłem pochodzenia danych jest Instytut Meteorologii i Gospodarki Wodnej – Państwowy Instytut Badawczy. Dane Instytutu Meteorologii i Gospodarki Wodnej – Państwowego Instytutu Badawczego zostały przetworzone.</span></details>
        </div>
        <div class="span-12"><label for="radarSource">Varianta snímku ČHMÚ</label><select id="radarSource" name="radarSource"><option value="0">ČHMÚ – MAX Z (původní)</option><option value="1">ČHMÚ – MAX Z s maskou</option></select><span class="hint">Maska zesvětluje oblasti, kde srážky pravděpodobně nedopadají na zem. Jde o odhad, nikoli měření srážek u země.</span></div>
        <div class="span-12">
          <span class="field-label" id="radarPaletteTitle">Barevná škála</span>
          <div class="radar-scales" role="radiogroup" aria-labelledby="radarPaletteTitle">
            <label><input type="radio" name="radarPalette" value="0" checked><span>Automaticky</span><small></small><canvas width="360" height="1" aria-hidden="true"></canvas><span class="radar-ticks"></span></label>
            <label><input type="radio" name="radarPalette" value="1"><span>Česká</span><small></small><canvas width="360" height="1" aria-hidden="true"></canvas><span class="radar-ticks"></span></label>
            <label><input type="radio" name="radarPalette" value="2"><span>Slovenská</span><small></small><canvas width="360" height="1" aria-hidden="true"></canvas><span class="radar-ticks"></span></label>
            <label><input type="radio" name="radarPalette" value="3"><span>Polská</span><small></small><canvas width="360" height="1" aria-hidden="true"></canvas><span class="radar-ticks"></span></label>
          </div>
          <span class="hint">Automatická škála odpovídá zvolenému radaru. Při přímém načítání PNG z ČHMÚ se vždy použijí české barvy.</span>
        </div>
        <div class="span-12">
          <label for="radarLegend">Legenda na displeji</label>
          <select id="radarLegend" name="radarLegend">
            <option value="1">Vlevo (svisle)</option>
            <option value="3">Vpravo (svisle)</option>
            <option value="2">Dole (vodorovně)</option>
            <option value="0" selected>Vypnutá</option>
          </select>
        </div>
        <div class="span-12">
          <span class="field-label">Rozsah meteoradaru</span>
          <input id="radarRadiusKm" name="radarRadiusKm" type="hidden" value="0">
          <div class="radar-range-grid" id="radarRangeButtons">
            <button class="radar-range-button" type="button" data-radar-radius="25">25 km</button>
            <button class="radar-range-button" type="button" data-radar-radius="50">50 km</button>
            <button class="radar-range-button" type="button" data-radar-radius="100">100 km</button>
            <button class="radar-range-button" type="button" data-radar-radius="200">200 km</button>
            <button class="radar-range-button" type="button" data-radar-radius="0">ČR</button>
          </div>
          <div class="radar-range-legend hint"><span><i class="radar-range-dot"></i>Právě zobrazený rozsah</span><span><i class="radar-range-dot saved"></i>Uložený výchozí rozsah</span></div>
          <span class="hint" id="radarRangeFeedback">Načítám stav rozsahu…</span>
        </div>
        <div class="span-4"><label for="radarFrameCount">Počet snímků</label><input id="radarFrameCount" name="radarFrameCount" type="number" min="1" max="15" step="1" value="6"><span class="hint">1 = statický snímek, 2 až 15 = animace (Slovensko a Polsko nejvýše 10).</span></div>
        <div class="span-4"><label for="radarPauseSeconds">Pauza animace</label><input id="radarPauseSeconds" name="radarPauseSeconds" type="number" min="0" max="30" step="1" value="5"><span class="hint">0 = bez pauzy, maximálně 30 sekund.</span></div>
        <div class="span-4"><label for="radarMapOpacity">Viditelnost mapy</label><div class="range-row"><input id="radarMapOpacity" name="radarMapOpacity" type="range" min="0" max="100" step="1" value="100"><output id="radarMapOpacityValue">100 %</output></div><span class="hint">0 % mapu skryje, radarové srážky zůstanou viditelné.</span></div>
        <div class="span-12">
          <div class="switch-row"><label for="radarHatching" class="field-label">Šrafovat oblasti bez dat</label><label class="switch"><input id="radarHatching" name="radarHatching" type="checkbox" aria-describedby="radarHatchingHint"><span></span></label></div>
          <span class="hint" id="radarHatchingHint">Zapnutím zvýrazníte místa bez radarových dat šedými čarami. Jinak zůstanou černá.</span>
        </div>
        <div class="span-12"><span class="field-label">Zdroj a obnovování</span><span class="hint">Nový snímek se kontroluje každých 5 minut.</span></div>
      </div>
    </section>
    </div>
    <div class="tab-panel hidden" id="tab-values" role="tabpanel" data-tab-panel="values">
    <section class="section-left metric ha-only" data-prefix="left">
      <h2>Hodnota vlevo</h2>
      <div class="metric-grid"><div class="metric-fields">
        <input id="leftMode" name="leftMode" type="hidden" value="preset">
        <div class="span-2"><label for="leftPreset">Typ</label><select id="leftPreset" name="leftPreset" class="preset-select"></select></div>
        <div class="span-3 wide"><label for="leftEntity">Home Assistant entita</label><input id="leftEntity" name="leftEntity" placeholder="sensor.hodnota"></div>
        <div class="span-2"><label for="leftName">Vlastní název</label><input id="leftName" name="leftName" maxlength="31"></div>
        <div class="span-2"><label for="leftSuffix">Suffix</label><input id="leftSuffix" name="leftSuffix" maxlength="15"></div>
        <div class="span-1"><label for="leftDecimals">Desetinná místa</label><select id="leftDecimals" name="leftDecimals"><option>0</option><option>1</option><option>2</option></select></div>
        <div class="span-2 wide"><label for="leftWeatherIconColor">Barva ikony</label><input id="leftWeatherIconColor" name="leftWeatherIconColor" type="color" value="#ffffff"><span class="hint">Použije se pro ikony jiné než počasí.</span></div>
        <div class="span-2 wide digital-clock-only"><span class="field-label">Ikona</span><div class="icon-choices">
          <label class="icon-choice"><input type="radio" name="leftIcon" value="weather" checked><svg viewBox="0 0 24 24"><path d="M6.76 4.84 5.35 3.43 3.93 4.84l1.42 1.42zM1 10h3V8H1zm10-9H9v3h2zm5.66 2.42-1.41 1.42 1.41 1.41 1.42-1.41zM17.5 12a5.5 5.5 0 0 0-10.83-1.35A4.5 4.5 0 0 0 7.5 19h9a3.5 3.5 0 0 0 1-7z"/></svg><span>Počasí</span></label>
          <label class="icon-choice"><input type="radio" name="leftIcon" value="home"><svg viewBox="0 0 24 24"><path d="M10 20v-6h4v6h5v-8h3L12 3 2 12h3v8z"/></svg><span>Domeček</span></label>
          <label class="icon-choice"><input type="radio" name="leftIcon" value="living-room"><svg viewBox="0 0 24 24"><path d="M21 10c-1.1 0-2 .9-2 2v3H5v-3c0-1.1-.9-2-2-2s-2 .9-2 2v5c0 1.1.9 2 2 2h1v2h2v-2h12v2h2v-2h1c1.1 0 2-.9 2-2v-5c0-1.1-.9-2-2-2zm-4 3v-3c0-1.1-.9-2-2-2H9c-1.1 0-2 .9-2 2v3z"/></svg><span>Sedačka</span></label>
          <label class="icon-choice"><input type="radio" name="leftIcon" value="bedroom"><svg viewBox="0 0 24 24"><path d="M7 13c1.66 0 3-1.34 3-3S8.66 7 7 7s-3 1.34-3 3 1.34 3 3 3zm12-6h-8v7H3V5H1v15h2v-3h18v3h2v-9c0-2.21-1.79-4-4-4z"/></svg><span>Postel</span></label>
          <label class="icon-choice"><input type="radio" name="leftIcon" value="kitchen"><svg viewBox="0 0 24 24"><path d="M11 9H9V2H7v7H5V2H3v7c0 2.12 1.66 3.84 3.75 3.97V22h2.5v-9.03C11.34 12.84 13 11.12 13 9V2h-2zm5-3v8h2.5v8H21V2c-2.76 0-5 2.24-5 4z"/></svg><span>Kuchyně</span></label>
          <label class="icon-choice"><input type="radio" name="leftIcon" value="none"><svg viewBox="0 0 24 24"><path d="M5.27 4 4 5.27 8.73 10H4v2h6.73l8 8L20 18.73zM20 12v-2h-5.18l2 2z"/></svg><span>Bez ikony</span></label>
        </div></div>
        </div><div class="color-editor">
        <div class="color-scale" id="leftValueColorScale"></div>
        <div class="color-scale-actions"><button class="color-scale-add" type="button" data-color-add="leftValueColor">+ Přidat barvu</button><span class="hint">Maximálně 10 bodů. Mezi body se barvy plynule prolínají.</span></div>
        </div></div>
    </section>
    <section class="section-right metric ha-only" data-prefix="right">
      <h2>Hodnota vpravo</h2>
      <div class="metric-grid"><div class="metric-fields">
        <input id="rightMode" name="rightMode" type="hidden" value="preset">
        <div class="span-2"><label for="rightPreset">Typ</label><select id="rightPreset" name="rightPreset" class="preset-select"></select></div>
        <div class="span-3 wide"><label for="rightEntity">Home Assistant entita</label><input id="rightEntity" name="rightEntity" placeholder="sensor.hodnota"></div>
        <div class="span-2"><label for="rightName">Vlastní název</label><input id="rightName" name="rightName" maxlength="31"></div>
        <div class="span-2"><label for="rightSuffix">Suffix</label><input id="rightSuffix" name="rightSuffix" maxlength="15"></div>
        <div class="span-1"><label for="rightDecimals">Desetinná místa</label><select id="rightDecimals" name="rightDecimals"><option>0</option><option>1</option><option>2</option></select></div>
        <div class="span-2 wide"><label for="rightWeatherIconColor">Barva ikony</label><input id="rightWeatherIconColor" name="rightWeatherIconColor" type="color" value="#ffffff"><span class="hint">Použije se pro ikony jiné než počasí.</span></div>
        <div class="span-2 wide digital-clock-only"><span class="field-label">Ikona</span><div class="icon-choices">
          <label class="icon-choice"><input type="radio" name="rightIcon" value="weather"><svg viewBox="0 0 24 24"><path d="M6.76 4.84 5.35 3.43 3.93 4.84l1.42 1.42zM1 10h3V8H1zm10-9H9v3h2zm5.66 2.42-1.41 1.42 1.41 1.41 1.42-1.41zM17.5 12a5.5 5.5 0 0 0-10.83-1.35A4.5 4.5 0 0 0 7.5 19h9a3.5 3.5 0 0 0 1-7z"/></svg><span>Počasí</span></label>
          <label class="icon-choice"><input type="radio" name="rightIcon" value="home" checked><svg viewBox="0 0 24 24"><path d="M10 20v-6h4v6h5v-8h3L12 3 2 12h3v8z"/></svg><span>Domeček</span></label>
          <label class="icon-choice"><input type="radio" name="rightIcon" value="living-room"><svg viewBox="0 0 24 24"><path d="M21 10c-1.1 0-2 .9-2 2v3H5v-3c0-1.1-.9-2-2-2s-2 .9-2 2v5c0 1.1.9 2 2 2h1v2h2v-2h12v2h2v-2h1c1.1 0 2-.9 2-2v-5c0-1.1-.9-2-2-2zm-4 3v-3c0-1.1-.9-2-2-2H9c-1.1 0-2 .9-2 2v3z"/></svg><span>Sedačka</span></label>
          <label class="icon-choice"><input type="radio" name="rightIcon" value="bedroom"><svg viewBox="0 0 24 24"><path d="M7 13c1.66 0 3-1.34 3-3S8.66 7 7 7s-3 1.34-3 3 1.34 3 3 3zm12-6h-8v7H3V5H1v15h2v-3h18v3h2v-9c0-2.21-1.79-4-4-4z"/></svg><span>Postel</span></label>
          <label class="icon-choice"><input type="radio" name="rightIcon" value="kitchen"><svg viewBox="0 0 24 24"><path d="M11 9H9V2H7v7H5V2H3v7c0 2.12 1.66 3.84 3.75 3.97V22h2.5v-9.03C11.34 12.84 13 11.12 13 9V2h-2zm5-3v8h2.5v8H21V2c-2.76 0-5 2.24-5 4z"/></svg><span>Kuchyně</span></label>
          <label class="icon-choice"><input type="radio" name="rightIcon" value="none"><svg viewBox="0 0 24 24"><path d="M5.27 4 4 5.27 8.73 10H4v2h6.73l8 8L20 18.73zM20 12v-2h-5.18l2 2z"/></svg><span>Bez ikony</span></label>
        </div></div>
        </div><div class="color-editor">
        <div class="color-scale" id="rightValueColorScale"></div>
        <div class="color-scale-actions"><button class="color-scale-add" type="button" data-color-add="rightValueColor">+ Přidat barvu</button><span class="hint">Maximálně 10 bodů. Mezi body se barvy plynule prolínají.</span></div>
        </div></div>
    </section>
    <section class="section-a metric ha-only" data-prefix="metricA">
      <h2>Měřená hodnota A</h2>
      <div class="metric-grid"><div class="metric-fields">
        <input id="metricAMode" name="metricAMode" type="hidden" value="preset">
        <div class="span-2"><label for="metricAPreset">Typ</label><select id="metricAPreset" name="metricAPreset" class="preset-select"></select></div>
        <div class="span-3 wide"><label for="metricAEntity">Home Assistant entita</label><input id="metricAEntity" name="metricAEntity" placeholder="sensor.hodnota"></div>
        <div class="span-2"><label for="metricAName">Vlastní název</label><input id="metricAName" name="metricAName" maxlength="23"></div>
        <div class="span-2"><label for="metricASuffix">Suffix</label><input id="metricASuffix" name="metricASuffix" maxlength="15"></div>
        <div class="span-1"><label for="metricADecimals">Desetinná místa</label><select id="metricADecimals" name="metricADecimals"><option>0</option><option>1</option><option>2</option></select></div>
        </div><div class="color-editor">
        <div class="color-scale" id="metricAColorScale"></div>
        <div class="color-scale-actions"><button class="color-scale-add" type="button" data-color-add="metricAColor">+ Přidat barvu</button><span class="hint">Maximálně 10 bodů. Mezi body se barvy plynule prolínají.</span></div>
        </div></div>
    </section>
    <section class="section-b metric ha-only" data-prefix="metricB">
      <h2>Měřená hodnota B</h2>
      <div class="metric-grid"><div class="metric-fields">
        <input id="metricBMode" name="metricBMode" type="hidden" value="preset">
        <div class="span-2"><label for="metricBPreset">Typ</label><select id="metricBPreset" name="metricBPreset" class="preset-select"></select></div>
        <div class="span-3 wide"><label for="metricBEntity">Home Assistant entita</label><input id="metricBEntity" name="metricBEntity" placeholder="sensor.hodnota"></div>
        <div class="span-2"><label for="metricBName">Vlastní název</label><input id="metricBName" name="metricBName" maxlength="23"></div>
        <div class="span-2"><label for="metricBSuffix">Suffix</label><input id="metricBSuffix" name="metricBSuffix" maxlength="15"></div>
        <div class="span-1"><label for="metricBDecimals">Desetinná místa</label><select id="metricBDecimals" name="metricBDecimals"><option>0</option><option>1</option><option>2</option></select></div>
        </div><div class="color-editor">
        <div class="color-scale" id="metricBColorScale"></div>
        <div class="color-scale-actions"><button class="color-scale-add" type="button" data-color-add="metricBColor">+ Přidat barvu</button><span class="hint">Maximálně 10 bodů. Mezi body se barvy plynule prolínají.</span></div>
        </div></div>
    </section>
    </div>
    <div class="tab-panel display-panel hidden" id="tab-display" role="tabpanel" data-tab-panel="display">
    <section>
      <h2>Typ hodin</h2>
      <div class="clock-style-layout">
        <div class="clock-style-grid" role="radiogroup" aria-label="Typ hodin">
          <label class="clock-style-card"><input type="radio" name="clockStyle" value="digital" checked><img src="data:image/jpeg;base64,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" width="140" height="140" alt="Náhled digitálního ciferníku"><strong>Digitální</strong></label>
          <label class="clock-style-card"><input type="radio" name="clockStyle" value="analog"><img src="data:image/jpeg;base64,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" width="140" height="140" alt="Náhled analogového ciferníku"><strong>Analogové</strong></label>
          <label class="clock-style-card"><input type="radio" name="clockStyle" value="retro-lcd"><img src="data:image/png;base64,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" alt="Retro LCD"><strong>Retro LCD</strong></label>
        </div>
        <div>
          <span class="hint clock-style-feedback" id="clockStyleFeedback">Kliknutí vzhled okamžitě ukáže na displeji. Do paměti se uloží až tlačítkem Uložit.</span>
        </div>
      </div>
    </section>
    <section id="backgroundSection">
      <div class="background-heading"><h2 id="backgroundTitle">Obrázek na pozadí</h2><label class="background-toggle"><span id="backgroundEnabledText">Načítání</span><span class="switch"><input id="backgroundEnabled" type="checkbox" disabled aria-labelledby="backgroundTitle backgroundEnabledText"><span></span></span></label></div>
      <span id="backgroundToggleFeedback" class="hint hidden" role="status" aria-live="polite"></span>
      <div id="backgroundDetails" class="hidden">
      <p class="hint">Společné pozadí pro analogový a digitální ciferník. V červeném nočním režimu se úplně skryje.</p>
      <div class="background-editor">
        <div><div id="backgroundImageLoading" class="hidden" role="status">Načítám obrázek…</div><canvas id="backgroundCanvas" width="480" height="480" aria-label="Kulatý náhled pozadí"></canvas><span class="hint">Posunutím obrázku upravte výřez pro kulatý displej 480 × 480. Náhled slouží pouze pro přiblížení a výřez; viditelnost a stíny sledujte přímo na hodinách.</span></div>
        <div class="background-controls">
          <label for="backgroundFile">Vybrat obrázek</label><input id="backgroundFile" type="file" accept="image/jpeg,image/png,image/webp">
          <label for="backgroundZoom">Přiblížení</label><input id="backgroundZoom" type="range" min="1" max="4" step="0.01" value="1">
          <label for="backgroundOpacity">Viditelnost obrázku</label><div class="range-row"><input id="backgroundOpacity" type="range" min="0" max="100" value="35"><output id="backgroundOpacityValue">35 %</output></div>
          <div class="analog-clock-only analog-switch-option"><div class="switch-row"><span class="field-label">Pouze hodiny</span><label class="switch" aria-label="Pouze hodiny"><input id="backgroundClockOnly" type="checkbox"><span></span></label></div><span class="hint">Skryje údaje a ikony. Aktualizace dat pokračuje, animace počasí se pozastaví.</span></div>
          <label for="backgroundShadow">Síla stínu prvků</label><div class="range-row"><input id="backgroundShadow" type="range" min="0" max="100" value="70"><output id="backgroundShadowValue">70 %</output></div><span class="hint">0 % vypne stíny textů, ikon a ručiček.</span>
          <label for="backgroundShadowSize">Vzdálenost stínu</label><div class="range-row"><input id="backgroundShadowSize" type="range" min="0" max="5" value="2"><output id="backgroundShadowSizeValue">2 px</output></div><span class="hint">Větší odsazení stínu zvýrazní vystoupení prvků nad obrázkem.</span>
          <label for="backgroundShadowSpread">Mohutnost stínu</label><div class="range-row"><input id="backgroundShadowSpread" type="range" min="0" max="5" value="0"><output id="backgroundShadowSpreadValue">0 px</output></div><span class="hint">Rozšíří obrys stínu do všech stran, bez změny vzdálenosti.</span>
          <div class="actions-inline"><button type="button" id="backgroundApply">Nahrát pozadí do hodin</button><button type="button" id="backgroundRemove">Odstranit obrázek</button></div>
          <span class="hint" id="backgroundFeedback" role="status">Po puštění posuvníku se viditelnost a stíny zobrazí na hodinách s již nahraným obrázkem. Nastavení potvrďte tlačítkem Uložit nastavení. Nový výřez nahrajte tlačítkem Nahrát pozadí do hodin.</span>
          <span class="hint">Záloha obsahuje obrázek i nastavení pozadí, také při vypnutém pozadí.</span>
        </div>
      </div>
      </div>
    </section>
    <section id="clockAppearanceSection">
      <h2>Vzhled displeje</h2>
      <div class="grid">
        <div class="span-6"><label for="unitProfile">Jednotky počasí</label><select id="unitProfile" name="unitProfile"><option value="legacy" disabled hidden>Neměnit jednotky</option><option value="metric" selected>Metrické</option><option value="american">Americké (US)</option></select></div>
        <div class="span-6">
          <label for="decimalSeparator">Desetinný oddělovač</label>
          <select id="decimalSeparator" name="decimalSeparator">
            <option value="auto">Automaticky podle jazyka</option>
            <option value="comma">Čárka (23,5)</option>
            <option value="dot">Tečka (23.5)</option>
          </select>
        </div>
      </div>
      <div class="grid">
        <div class="span-12 subgroup-title digital-clock-only"><h3>Digitální ciferník</h3></div>
        <div class="span-6 numeric-clock-only"><label for="use12HourFormat">Formát času</label><select id="use12HourFormat" name="use12HourFormat"><option value="0">24 hodin</option><option value="1">12 hodin (AM/PM)</option></select></div>
        <div class="span-6 digital-clock-only"><label for="timeFont">Font hodin</label><select id="timeFont" name="timeFont"><option value="barlow">Barlow Bold</option><option value="liberation">Liberation Sans Bold</option><option value="lcd">DSEG7 Modern Bold (LCD)</option><option value="doto">Doto Bold (Dot Matrix)</option></select><span class="hint">Změna se projeví ihned. Trvale ji uloží tlačítko Uložit.</span></div>
        <div class="span-3 digital-clock-only"><label for="digitalDividerColor">Barva oblouku a čar</label><input id="digitalDividerColor" name="digitalDividerColor" type="color" value="#2f2f2f"></div>
        <div class="span-3 digital-clock-only"><label for="timeColor">Barva hodin</label><input id="timeColor" name="timeColor" type="color" value="#f6f6f6"></div>
        <div class="span-3 numeric-clock-only"><div class="switch-row"><span class="field-label">Úvodní nula hodiny</span><label class="switch" aria-label="Zobrazit úvodní nulu hodiny"><input id="showLeadingHourZero" name="showLeadingHourZero" type="checkbox"><span></span></label></div><span class="hint">Například 08:15 místo 8:15.</span></div>
        <div class="span-3 retro-clock-only"><div class="switch-row"><span class="field-label">Pevné pozice dne</span><label class="switch" aria-label="Pevné pozice dne"><input id="retroFixedWeekday" name="retroFixedWeekday" type="checkbox"><span></span></label></div></div>
        <div class="span-6 retro-clock-only"><label for="retroDateFormat">Formát data LCD</label><select id="retroDateFormat" name="retroDateFormat"><option value="0">30.07.2026</option><option value="7">30.7.2026</option><option value="1">30-07-2026</option><option value="8">30-7-2026</option><option value="2">30/07/2026</option><option value="9">30/7/2026</option><option value="3">07-30-2026</option><option value="10">7-30-2026</option><option value="4">07/30/2026</option><option value="11">7/30/2026</option><option value="5">2026-07-30</option><option value="12">2026-7-30</option><option value="6">2026/07/30</option><option value="13">2026/7/30</option></select><span class="hint">Varianty bez úvodních nul zachovají prázdné pozice a podkres číslic.</span></div>
        <div class="span-6 digital-clock-only"><label for="dateFormat">Formát data</label><select id="dateFormat" name="dateFormat"><option value="numeric">20.08.2026</option><option value="day-month">20.08.</option><option value="weekday-day-month">Čtvrtek, 20. srpna</option><option value="day-month-year">20. srpna 2026</option><option value="weekday-day-month-year">Čtvrtek, 20. srpna 2026</option><option value="hidden">Nezobrazovat datum</option></select><span class="hint">Změna se projeví ihned. Trvale ji uloží tlačítko Uložit.</span></div>
        <div class="span-3 digital-clock-only analog-tone-picker"><label for="dateColor">Barva data</label><input id="dateColor" name="dateColor" type="color" value="#b5b5b5"></div>

        <div class="span-12 subgroup-title analog-clock-only"><h3>Analogový ciferník</h3></div>
        <div class="span-3 analog-clock-only analog-tone-picker"><label for="analogToneColor">Tón ciferníku</label><input id="analogToneColor" name="analogToneColor" type="color" value="#00d6ff"><span class="hint">Určuje zářivý tón ciferníku.</span></div>
        <div class="span-3 analog-clock-only analog-tone-picker"><label for="analogBackgroundColor">Barva podkladu</label><input id="analogBackgroundColor" name="analogBackgroundColor" type="color" value="#000a14"><span class="hint">Použije se bez obrázku. Výchozí namodralá barva: #000A14.</span></div>
        <div class="span-3 analog-clock-only analog-tone-picker"><label for="analogHandToneColor">Barva ručiček</label><input id="analogHandToneColor" name="analogHandToneColor" type="color" value="#00d6ff"><span class="hint">Plné ručičky použijí barevný nádech, obrysové přímo vybranou barvu.</span></div>
        <div class="span-3 analog-clock-only analog-tone-picker"><label for="analogCardinalAccentColor">Barva značek</label><input id="analogCardinalAccentColor" name="analogCardinalAccentColor" type="color" value="#ffab00"><span class="hint">Samostatná barva značek 12/3/6/9.</span></div>
        <div class="span-3 analog-clock-only analog-tone-picker"><label for="analogDateColor">Barva data</label><input id="analogDateColor" name="analogDateColor" type="color" value="#b5b5b5"></div>
        <div class="span-6 retro-clock-only hidden"><label for="retroLeftSource">Levá hodnota LCD</label><select id="retroLeftSource" name="retroLeftSource"><option value="0">Levá hodnota</option><option value="1">Pravá hodnota</option><option value="2" selected>Spodní A</option><option value="3">Spodní B</option><option value="4">Ikona počasí</option></select></div>
        <div class="span-6 retro-clock-only hidden" id="retroDigitsAField"><label for="retroMetricADigits">Počet míst vlevo</label><select id="retroMetricADigits" name="retroMetricADigits"><option>1</option><option>2</option><option selected>3</option><option>4</option></select><span class="hint">Číslice před desetinným oddělovačem. Mínus využije volnou pozici, jinak se zobrazí před číslem. Prázdná místa zůstanou zhasnutá.</span></div>
        <div class="span-6 retro-clock-only hidden"><label for="retroRightSource">Pravá hodnota LCD</label><select id="retroRightSource" name="retroRightSource"><option value="0">Levá hodnota</option><option value="1">Pravá hodnota</option><option value="2">Spodní A</option><option value="3" selected>Spodní B</option><option value="4">Ikona počasí</option></select></div>
        <div class="span-6 retro-clock-only hidden" id="retroDigitsBField"><label for="retroMetricBDigits">Počet míst vpravo</label><select id="retroMetricBDigits" name="retroMetricBDigits"><option>1</option><option>2</option><option>3</option><option selected>4</option></select><span class="hint">Číslice před desetinným oddělovačem. Mínus využije volnou pozici, jinak se zobrazí před číslem. Prázdná místa zůstanou zhasnutá.</span></div>
        <div class="span-6 retro-weather-only hidden"><div class="switch-row"><span class="field-label">Podkladový rastr počasí</span><label class="switch" aria-label="Podkladový rastr počasí"><input id="retroWeatherRaster" name="retroWeatherRaster" type="checkbox" checked><span></span></label></div></div>
        <div class="span-12 retro-clock-only hidden"><label for="retroProgressSource">Spodní ukazatel LCD</label><select id="retroProgressSource" name="retroProgressSource"><option value="4" selected>Vypnuto</option><option value="0">Levá hodnota</option><option value="1">Pravá hodnota</option><option value="2">Spodní A</option><option value="3">Spodní B</option></select><span class="hint">Dílky ukazují zaplnění rozsahu. Pod ukazatelem je název s jednotkou, bez aktuálního čísla.</span></div>
        <div class="span-12 retro-clock-only hidden"><label for="retroProgressSegments">Počet dílků ukazatele <span id="retroProgressSegmentsValue">10</span></label><input id="retroProgressSegments" name="retroProgressSegments" type="range" min="5" max="50" step="1" value="10"></div>
        <div class="span-6 retro-clock-only hidden"><label for="retroProgressMin">Minimum ukazatele<span class="threshold-unit"></span></label><input id="retroProgressMin" name="retroProgressMin" type="number" step="any" value="0" required></div>
        <div class="span-6 retro-clock-only hidden"><label for="retroProgressMax">Maximum ukazatele<span class="threshold-unit"></span></label><input id="retroProgressMax" name="retroProgressMax" type="number" step="any" value="100" required></div>
        <div class="span-6 retro-clock-only hidden"><label for="retroBackgroundColor">Barva pozadí LCD</label><input id="retroBackgroundColor" name="retroBackgroundColor" type="color" value="#b7c1a5"></div>
        <div class="span-6 retro-clock-only hidden"><label for="retroForegroundColor">Barva popředí LCD</label><input id="retroForegroundColor" name="retroForegroundColor" type="color" value="#20261c"></div>
        <div class="span-12 retro-clock-only hidden"><label for="retroGhostOpacity">Intenzita podkresu LCD <span id="retroGhostOpacityValue">5 %</span></label><input id="retroGhostOpacity" name="retroGhostOpacity" type="range" min="0" max="50" step="1" value="5"></div>
        <div class="span-3 analog-clock-only analog-switch-option"><div class="switch-row"><span class="field-label">Značky 12/3/6/9</span><label class="switch" aria-label="Zobrazovat značky 12/3/6/9"><input id="analogCardinalAccentsEnabled" name="analogCardinalAccentsEnabled" type="checkbox" checked><span></span></label></div><span class="hint">Zvýrazní hlavní čtvrtiny ciferníku samostatnou vrstvou.</span></div>
        <div class="span-3 analog-clock-only analog-switch-option"><div class="switch-row"><span class="field-label">Tónované výplně ciferníku</span><input name="analogTintedDialEnabled" type="hidden" value="0"><label class="switch" aria-label="Tónované výplně ciferníku"><input id="analogTintedDialEnabled" name="analogTintedDialEnabled" type="checkbox" value="1"><span></span></label></div><span class="hint">Světlé značky ciferníku použijí zesvětlený tón ciferníku. Vypnuto zachová bílé výplně.</span></div>
        <div class="span-3 analog-clock-only analog-switch-option"><div class="switch-row"><span class="field-label">Tónované výplně ručiček</span><input name="analogTintedHandsEnabled" type="hidden" value="0"><label class="switch" aria-label="Tónované výplně ručiček"><input id="analogTintedHandsEnabled" name="analogTintedHandsEnabled" type="checkbox" value="1"><span></span></label></div><span class="hint">Plné ručičky použijí zesvětlenou barvu ručiček. Vypnuto zachová bílé výplně; obrysové ručičky se nemění.</span></div>
        <div class="span-3 analog-clock-only analog-switch-option"><div class="switch-row"><span class="field-label">Obrysové ručičky</span><input name="analogOutlineHandsEnabled" type="hidden" value="0"><label class="switch" aria-label="Zobrazovat ručičky bez výplně"><input id="analogOutlineHandsEnabled" name="analogOutlineHandsEnabled" type="checkbox" value="1"><span></span></label></div><span class="hint">Ponechá zářivé obrysy a hodnoty pod středem ručiček zůstanou čitelnější.</span></div>
        <div class="span-3 analog-clock-only analog-switch-option"><div class="switch-row"><span class="field-label">Jednotná barva hodnot</span><input id="analogMonochromeValuesStored" name="analogMonochromeValuesEnabled" type="hidden" value="0"><label class="switch" aria-label="Použít tón ciferníku pro všechny analogové hodnoty"><input id="analogMonochromeValuesEnabled" type="checkbox"><span></span></label></div><span class="hint">Datum, počasí a všechny hodnoty použijí tón ciferníku.</span></div>
        <div class="span-3 analog-clock-only analog-switch-option"><div class="switch-row"><span class="field-label">Hodnoty nad ručičkami</span><input id="analogValuesAboveHandsStored" name="analogValuesAboveHandsEnabled" type="hidden" value="0"><label class="switch" aria-label="Zobrazovat analogové hodnoty nad ručičkami"><input id="analogValuesAboveHandsEnabled" type="checkbox"><span></span></label></div><span class="hint">Text zůstane čitelný nad ručičkami díky jemnému černému obrysu.</span></div>
        <div class="span-12 analog-clock-only"><label for="analogDateFormat">Formát data</label><select id="analogDateFormat" name="analogDateFormat"><option value="numeric">20.08.2026</option><option value="day-month">20.08.</option><option value="weekday-day-month">Čtvrtek, 20. srpna</option><option value="day-month-year">20. srpna 2026</option><option value="weekday-day-month-year">Čtvrtek, 20. srpna 2026</option><option value="hidden">Nezobrazovat datum</option></select><span class="hint">Platí pouze pro analogový ciferník.</span></div>
      </div>
      <div class="digital-clock-only">
        <div class="subgroup-title"><h3>Vteřiny</h3></div>
        <div class="grid">
          <div class="span-6"><label for="timeColonEffect">Dvojtečka hodin</label><select id="timeColonEffect" name="timeColonEffect"><option value="steady">Neblikat</option><option value="blink">Blikat</option><option value="fade">Pohasínat</option></select><span class="hint">Blikání je bez přechodu, pohasínání je plynulé.</span></div>
          <div class="span-6"><label for="secondEffect">Efekt vteřin</label><select id="secondEffect" name="secondEffect"><option value="off">Vypnuto</option><option value="dots">Klasické tečky</option><option value="line">Plynulá čára</option><option value="comet">Kometa</option></select><span class="hint">Vteřiny lze přepnout také přímo na hodinách.</span></div>
          <div class="seconds-settings" id="secondEffectSettings">
            <div class="grid seconds-group">
              <h3>Pozadí vteřin</h3>
              <div class="span-3"><label for="secondRingBackgroundDotSize">Velikost pozadí</label><select id="secondRingBackgroundDotSize" name="secondRingBackgroundDotSize"><option value="1">1 px</option><option value="2">2 px</option><option value="3">3 px</option><option value="4">4 px</option><option value="5">5 px</option><option value="6">6 px</option><option value="7">7 px</option><option value="8">8 px</option><option value="9">9 px</option><option value="10">10 px</option></select></div>
              <div class="span-3"><label for="secondRingBackgroundColor">Barva pozadí</label><input id="secondRingBackgroundColor" name="secondRingBackgroundColor" type="color" value="#ffffff"></div>
              <div class="span-6"><label for="secondRingBackgroundBrightness">Jas pozadí</label><div class="range-row"><input id="secondRingBackgroundBrightness" name="secondRingBackgroundBrightness" type="range" min="0" max="255"><output id="secondRingBackgroundBrightnessValue">0</output></div><span class="hint">0 = pozadí vypnuto, 255 = maximální jas</span></div>
            </div>
            <div class="grid seconds-group">
              <h3>Aktivní vteřina</h3>
              <div class="span-3"><label for="secondDotSize">Velikost aktivní</label><select id="secondDotSize" name="secondDotSize"><option value="1">1 px</option><option value="2">2 px</option><option value="3">3 px</option><option value="4">4 px</option><option value="5">5 px</option><option value="6">6 px</option><option value="7">7 px</option><option value="8">8 px</option><option value="9">9 px</option><option value="10">10 px</option></select></div>
              <div class="span-3"><label for="secondDotColor">Barva aktivní</label><input id="secondDotColor" name="secondDotColor" type="color" value="#ffffff"></div>
              <div class="span-6"><label for="secondDotBrightness">Jas aktivní</label><div class="range-row"><input id="secondDotBrightness" name="secondDotBrightness" type="range" min="0" max="255"><output id="secondDotBrightnessValue">175</output></div></div>
            </div>
          </div>
        </div>
      </div>
    </section>
    <section id="automaticRadarRotationSection">
      <h2>Automatické střídání obrazovek</h2>
      <div class="grid">
        <div class="span-12"><div class="switch-row"><span class="field-label">Automaticky střídat obrazovky</span><label class="switch" aria-label="Automaticky střídat obrazovky"><input id="automaticRadarRotation" name="automaticRadarRotation" type="checkbox"><span></span></label></div><span class="hint">Střídá hodiny, předpověď a meteoradar. Hodnota 0 danou obrazovku vynechá. Pokud jsou všechny hodnoty 0, střídání je neaktivní.</span></div>
        <div class="span-12 grid advanced-band hidden" id="automaticRadarRotationSettings">
          <div class="span-6"><label for="clockDisplaySeconds">Hodiny zobrazit</label><input id="clockDisplaySeconds" name="clockDisplaySeconds" type="number" min="0" max="3600" step="1" value="120"><span class="hint">Počet sekund. 0 = vynechat při automatickém střídání.</span></div>
          <div class="span-6"><label for="forecastDisplaySeconds">Předpověď zobrazit</label><input id="forecastDisplaySeconds" name="forecastDisplaySeconds" type="number" min="0" max="3600" step="1" value="20"><span class="hint">Počet sekund. 0 = vynechat při automatickém střídání.</span></div>
          <div class="span-6"><label for="radarDisplaySeconds">Meteoradar zobrazit</label><input id="radarDisplaySeconds" name="radarDisplaySeconds" type="number" min="0" max="3600" step="1" value="20"><span class="hint">Minimální počet sekund. Rozběhnutá animace se vždy dokončí včetně koncové pauzy.</span></div>
        </div>
      </div>
    </section>
    <section>
      <div class="grid"><div class="span-12"><div class="switch-row"><span class="field-label">Animované přechody obrazovek a ciferníků</span><label class="switch" aria-label="Animované přechody obrazovek a ciferníků"><input id="animatedScreenTransitions" name="animatedScreenTransitions" type="checkbox" checked><span></span></label></div><span class="hint">Plynulý posun při přepínání ciferníků a při ručním i automatickém přepínání hodin a meteoradaru.</span></div></div>
    </section>
    <section>
      <h2>Jas a režim DEN/NOC</h2>
      <div class="grid">
        <div class="span-4"><label for="dayBrightness">Denní jas</label><div class="range-row"><input id="dayBrightness" name="dayBrightness" type="range" min="1" max="100"><output id="dayBrightnessValue">35 %</output></div></div>
        <div class="span-4 night"><label for="nightBrightness">Noční jas</label><div class="range-row"><input id="nightBrightness" name="nightBrightness" type="range" min="1" max="100"><output id="nightBrightnessValue">10 %</output></div></div>
        <div class="span-4"><div class="switch-row"><span class="field-label">Automaticky den/noc</span><label class="switch" aria-label="Automaticky den/noc"><input id="automaticDayNight" name="automaticDayNight" type="checkbox"><span></span></label></div><span class="hint" id="automaticDayNightHint">Podle vybrané entity slunce</span></div>
        <div class="span-12 grid advanced-band hidden" id="automaticDayNightSettings">
          <div class="span-6"><label for="sunEntity">SUN entita</label><input id="sunEntity" name="sunEntity" placeholder="sun.sun"></div>
          <div class="span-3"><label for="sunriseOffsetMinutes">Offset ráno</label><select id="sunriseOffsetMinutes" name="sunriseOffsetMinutes"><option value="-60">−60 min</option><option value="-45">−45 min</option><option value="-30">−30 min</option><option value="-15">−15 min</option><option value="0">0 min</option><option value="15">+15 min</option><option value="30">+30 min</option><option value="45">+45 min</option><option value="60">+60 min</option></select><span class="hint">− dříve, + později</span></div>
          <div class="span-3"><label for="sunsetOffsetMinutes">Offset večer</label><select id="sunsetOffsetMinutes" name="sunsetOffsetMinutes"><option value="-60">−60 min</option><option value="-45">−45 min</option><option value="-30">−30 min</option><option value="-15">−15 min</option><option value="0">0 min</option><option value="15">+15 min</option><option value="30">+30 min</option><option value="45">+45 min</option><option value="60">+60 min</option></select><span class="hint">− dříve, + později</span></div>
          <div class="span-12 hint token-state" id="sunTransitionTimes">Časy přechodů zatím nejsou načtené.</div>
          <div class="span-6"><label for="dayNightLightEntity">Entita světla nebo skupiny (volitelné)</label><input id="dayNightLightEntity" name="dayNightLightEntity" placeholder="light.loznice"><span class="hint">V nočním čase stav ON dočasně použije denní režim; OFF vrátí noční režim.</span></div>
        </div>
        <div class="span-6"><label for="nightVisualMode">Vzhled nočního režimu</label><select id="nightVisualMode" name="nightVisualMode"><option value="red">Červený displej</option><option value="brightness">Pouze snížit jas</option></select><span class="hint">Platí pro automatické i ruční přepínání denního a nočního režimu.</span></div>
      </div>
    </section>
    </div>
    <div class="tab-panel hidden" id="tab-alarms" role="tabpanel" data-tab-panel="alarms">
      <section><h2>Budík</h2><p class="hint">Nastavte čas a dny opakování. Budík zastavíte ťuknutím na displej. Bez zásahu se vypne po 10 minutách.</p>
        <div class="switch-row"><span class="field-label">Budíky zapnuté</span><label class="switch" aria-label="Budíky zapnuté"><input type="checkbox" id="alarmsEnabled" checked><span></span></label></div>
        <p class="hint" id="alarmToggleFeedback" aria-live="polite">Zapnutí a vypnutí se ukládá ihned.</p>
        <p class="hint" id="alarmNext" aria-live="polite"></p>
        <p class="hint">Časy platí v časovém pásmu hodin. Změny potvrďte tlačítkem Uložit.</p>
        <div id="alarmList"></div><button type="button" id="addAlarm">Přidat budík</button>
      </section>
    </div>
    <div class="tab-panel system-panel hidden" id="tab-system" role="tabpanel" data-tab-panel="system">
    <section>
      <h2>Firmware</h2>
      <div class="firmware-grid">
        <div><span class="field-label">Aktuální verze</span><div class="firmware-value" id="currentFirmwareVersion">—</div></div>
        <div><span class="field-label">Verze na serveru</span><div class="firmware-value" id="serverFirmwareVersion">Nezkontrolováno</div></div>
        <div><span class="field-label">Automatická aktualizace</span><div class="firmware-auto-control"><label class="switch" aria-label="Automatická aktualizace firmware"><input id="automaticFirmwareUpdate" name="automaticFirmwareUpdate" type="checkbox"><span></span></label></div></div>
        <label class="firmware-time-control" id="firmwareUpdateTimeControl"><span class="field-label">Čas aktualizace</span><input id="firmwareUpdateTime" name="firmwareUpdateTime" type="time" value="04:10" required><span class="hint">Místní čas zařízení</span></label>
        <div class="firmware-actions"><button id="checkFirmware" type="button">Zkontrolovat</button><button class="primary hidden" id="installFirmware" type="button">Aktualizovat</button></div>
      </div>
      <p class="hint firmware-progress" id="firmwareFeedback">Načítám stav firmware…</p>
    </section>
    <section>
      <h2>Webový server a API</h2>
      <div class="grid">
        <div class="span-6"><label for="webMode">Webový server</label><select id="webMode" name="webMode"><option value="timed">Zapnout na 10 minut</option><option value="always">Vždy zapnutý</option><option value="disabled">Vypnutý</option></select><span class="hint">Při vypnutí jej lze znovu povolit na displeji hodin.</span></div>
        <div class="span-6"><label for="controlApiBase">Ovládací API</label><input id="controlApiBase" readonly><span class="hint">Secret je uložený v zařízení a je součástí šifrované kompletní zálohy.</span></div>
        <div class="span-12 advanced-band" id="notificationTester">
          <h3>Notifikace na displeji</h3>
          <div class="grid">
            <div class="span-12"><label for="notificationTitle">Titulek</label><input id="notificationTitle" form="notificationTestForm" required value="Pračka doprala"></div>
            <div class="span-12"><label for="notificationMessage">Text zprávy</label><textarea id="notificationMessage" form="notificationTestForm" required rows="3">Prádlo můžete pověsit.</textarea><span class="hint">Nový řádek vložíte klávesou Enter.</span></div>
            <div class="span-6"><label for="notificationTextColor">Barva textu</label><input id="notificationTextColor" form="notificationTestForm" type="color" value="#ffffff"></div>
            <div class="span-6"><label for="notificationBackgroundColor">Barva pozadí</label><input id="notificationBackgroundColor" form="notificationTestForm" type="color" value="#124734"></div>
            <div class="span-6"><label for="notificationSeconds">Doba zobrazení (s)</label><input id="notificationSeconds" form="notificationTestForm" type="number" min="0" max="86400" step="1" required value="15"><span class="hint">0 = do klepnutí na displej.</span></div>
            <div class="span-6"><label for="notificationBeep">Délka pípnutí (ms)</label><input id="notificationBeep" form="notificationTestForm" type="number" min="0" max="5000" step="1" required value="150"><span class="hint">0 = bez zvuku.</span></div>
            <div class="span-12 actions-inline"><button id="testNotification" type="button">Test</button><span id="notificationFeedback" class="hint" role="status"></span></div>
            <div class="span-12 hidden" id="notificationResult">
              <label for="notificationUrl">URL pro notifikaci (POST)</label><input id="notificationUrl" readonly>
              <button id="copyNotificationUrl" type="button">Kopírovat URL</button>
              <label for="notificationJson">JSON požadavku</label><textarea id="notificationJson" readonly rows="10" spellcheck="false"></textarea>
              <button id="copyNotificationJson" type="button">Kopírovat JSON</button>
              <span class="hint">Odešlete metodou POST s Content-Type: application/json. URL obsahuje ovládací secret.</span>
              <span class="hint" id="notificationCopyFeedback" role="status"></span>
            </div>
          </div>
        </div>
        <div class="span-12 advanced-band" id="webPasswordSettings">
          <div class="grid">
            <div class="span-6"><label for="webPassword">Heslo webového nastavení <span class="password-label-state risk-state" id="webPasswordState">— bez hesla</span></label><input id="webPassword" type="password" minlength="6" maxlength="20" autocomplete="new-password" placeholder="6–20 znaků"><span class="hint">Heslo se ukládá bezpečně v zařízení a není součástí zálohy.</span></div>
            <div class="span-6 password-action-column"><div class="password-actions" id="webPasswordActions"><button id="setWebPassword" type="button">Nastavit</button><button class="hidden" id="changeWebPassword" type="button">Změnit</button><button class="danger hidden" id="clearWebPassword" type="button">Vymazat</button></div><span class="hint" id="webPasswordFeedback" role="status"></span></div>
          </div>
        </div>
      </div>
    </section>
    <section class="device-tools"><div><h2>Zařízení</h2><span class="hint" id="restartFeedback">Šifrovaná záloha obsahuje přístupové údaje. Wi-Fi zůstává beze změny.</span></div><div class="device-actions"><button id="exportConfig" type="button">Exportovat zálohu</button><button id="importConfig" type="button">Importovat zálohu</button><button class="danger" id="restartDevice" type="button">Restartovat zařízení</button></div></section>
    <a class="diagnostics-link" href="/diagnostics" target="_blank" rel="noopener" aria-label="Otevřít diagnostiku zařízení v novém panelu">
      <span class="diagnostics-icon" aria-hidden="true"><svg viewBox="0 0 32 32"><rect x="7" y="7" width="18" height="18" rx="3"/><rect x="12" y="12" width="8" height="8" rx="1"/><path d="M11 3v4m5-4v4m5-4v4M11 25v4m5-4v4m5-4v4M3 11h4m-4 5h4m-4 5h4m18-10h4m-4 5h4m-4 5h4"/></svg></span>
      <span class="diagnostics-copy"><span class="diagnostics-title">Diagnostika zařízení</span><span class="diagnostics-hint">Podrobné údaje o hardwaru, síti a běhu systému</span></span>
      <span class="diagnostics-values"><span class="diagnostics-value"><small>CPU</small><strong id="diagnosticsCpu">—</strong></span><span class="diagnostics-value"><small>Volná RAM</small><strong id="diagnosticsRam">—</strong></span><span class="diagnostics-value"><small>Volná PSRAM</small><strong id="diagnosticsPsram">—</strong></span></span>
      <span class="diagnostics-arrow" aria-hidden="true">↗</span>
    </a>
    </div>
    <div class="footer"><button class="primary" id="saveButton" type="submit">Uložit nastavení</button><span class="feedback" id="saveFeedback" role="status"></span></div>
  </form>
</main>
<form id="notificationTestForm"></form>
<dialog id="backgroundUploadDialog" class="backup-dialog" aria-labelledby="backgroundUploadTitle" aria-describedby="backgroundUploadDescription">
  <h2 id="backgroundUploadTitle">Nahrávání pozadí do hodin</h2>
  <p id="backgroundUploadDescription">Během přenosu a ukládání se displej hodin dočasně deaktivuje a zůstane černý. Po dokončení se automaticky znovu aktivuje.</p>
  <progress id="backgroundUploadProgress" class="backup-progress" max="100" value="0" aria-labelledby="backgroundUploadStatus"></progress>
  <p id="backgroundUploadStatus" role="status" aria-live="polite">Připravuji nahrávání…</p>
  <div class="backup-actions"><button type="button" id="backgroundUploadClose">Zavřít</button></div>
</dialog>
<dialog id="backupDialog" class="backup-dialog" aria-labelledby="backupTitle" aria-describedby="backupDescription">
  <form id="backupForm">
    <h2 id="backupTitle">Exportovat zálohu</h2>
    <p id="backupDescription">Kompletní nastavení včetně přístupových údajů a uloženého obrázku. Bez nastavení Wi-Fi. Při obnově obrázku se displej dočasně vypne.</p>
    <div class="backup-fields">
      <div id="backupFileSection" class="hidden">
        <button type="button" id="backupDrop" class="backup-drop">Přetáhněte soubor sem nebo vyberte soubor</button>
        <input id="importConfigFile" class="hidden" type="file" accept=".whbackup,.json,application/json,application/octet-stream,text/plain">
        <p id="backupFileName" class="hint"></p>
        <div id="backupMetadata" class="backup-meta hidden"></div>
      </div>
      <div id="backupPasswordSection"><label for="backupPassword">Heslo zálohy</label><input id="backupPassword" type="password" autocomplete="new-password" required aria-describedby="backupPasswordHint"><span id="backupPasswordHint" class="hint">Alespoň 8 znaků. Heslo si uschovejte, bez něj zálohu nelze obnovit.</span></div>
      <div id="backupConfirmSection"><label for="backupPasswordConfirm">Potvrzení hesla</label><input id="backupPasswordConfirm" type="password" autocomplete="new-password" required></div>
      <label id="backupShowSection" class="backup-toggle"><input id="backupShowPassword" type="checkbox">Zobrazit heslo</label>
    </div>
    <progress id="backupProgress" class="backup-progress hidden" aria-label="Průběh operace"></progress>
    <span id="backupFeedback" class="backup-feedback" role="status" aria-live="polite"></span>
    <div class="backup-actions"><button id="backupCancel" type="button">Zrušit</button><button id="backupSubmit" type="submit" class="primary" disabled>Exportovat</button><button id="backupOpenSettings" type="button" class="primary hidden">Otevřít nastavení</button></div>
  </form>
</dialog>
<script src="/ui-language.js"></script>
<script>
const presets={auto:{title:"Auto"},temperature:{label:"TEPLOTA",suffix:"°C",decimals:1,title:"Teplota"},co2:{label:"CO₂",suffix:"ppm",decimals:0,title:"CO₂"},voc:{label:"VOC",suffix:"ppb",decimals:0,title:"VOC"},pm25:{label:"PM2.5",suffix:"µg/m³",decimals:0,title:"PM2.5"},pm10:{label:"PM10",suffix:"µg/m³",decimals:0,title:"PM10"},humidity:{label:"VLHKOST",suffix:"%",decimals:0,title:"Vlhkost"},pressure:{label:"TLAK",suffix:"hPa",decimals:0,title:"Tlak"},wind:{label:"VÍTR",suffix:"km/h",decimals:0,title:"Rychlost větru"},rain:{label:"SRÁŽKY",suffix:"mm",decimals:1,title:"Srážky"},snow:{label:"SNÍH",suffix:"cm",decimals:1,title:"Sněžení"},aqi:{label:"AQI",suffix:"",decimals:0,title:"AQI"},illuminance:{label:"SVĚTLO",suffix:"lx",decimals:0,title:"Osvětlení"},noise:{label:"HLUK",suffix:"dB",decimals:0,title:"Hlučnost"},battery:{label:"BATERIE",suffix:"%",decimals:0,title:"Baterie"}};
const openMeteoValues={temperature_2m:"Teplota",apparent_temperature:"Pocitová teplota",relative_humidity_2m:"Relativní vlhkost",pressure_msl:"Atmosférický tlak",surface_pressure:"Povrchový tlak",wind_speed_10m:"Rychlost větru",wind_gusts_10m:"Nárazy větru",wind_direction_10m:"Směr větru",precipitation:"Srážky",rain:"Déšť",showers:"Přeháňky",snowfall:"Sněžení",cloud_cover:"Oblačnost",uv_index:"UV index"};
const openMeteoSlotTitles=["Vlevo nahoře","Vpravo nahoře","Hodnota A","Hodnota B"];
const $=id=>document.getElementById(id);
const colorScales={leftValueColor:[],rightValueColor:[],metricAColor:[],metricBColor:[]};
const metricFields=["left","right","metricA","metricB"];
const colorScalePrefixes=Object.keys(colorScales);
const retroThresholdIds=["retroProgressMin","retroProgressMax"];
const thresholdState=new WeakMap();
let homeAssistantUnits=new Map();
let weatherUnits={definitions:{},profiles:{},openMeteo:{}};
let legacyFahrenheit=false;
let homeAssistantUnitsUrl="";
let homeAssistantUnitRefresh=0;
const sunTimes={sunrise:0,sunset:0};
let activeTab="connection";
let webPasswordConfigured=false;
let savedRadarRadiusKm=0;
let activeRadarRadiusKm=0;
let radarStatePollTimer=0;
let radarAvailable=true;
let savedRadarView="",radarRequestId=0;
let stagedRadarRadiusKm=null;
let formInputDirty=false;
let radarPreviewDirty=false;
let appearancePreviewDirty=false;
let savedClockStyle="digital";
let savedRetroGhostOpacity=5;
let savedUse12HourFormat=false;
let savedRetroWeatherRaster=true;
let savedRetroFixedWeekday=false;
let savedRetroDateFormat=0;
let savedRetroProgressSegments=10;
let savedRetroBackgroundColor="#b7c1a5",savedRetroForegroundColor="#20261c";
let savedAnalogBackgroundColor="#000a14";
let savedAnalogToneColor="#00d6ff";
let savedAnalogHandToneColor="#00d6ff";
let savedAnalogCardinalAccentColor="#ffab00";
let savedAnalogCardinalAccentsEnabled=true;
let savedAnalogOutlineHandsEnabled=false;
let savedAnalogMonochromeValuesEnabled=false;
let savedAnalogValuesAboveHandsEnabled=false;
let savedAnalogDateFormat="weekday-day-month";
let savedAnalogDateColor="#b5b5b5";
let savedMonochromeWeatherIconColor="#ffffff";
let tmepKeyConfigured=false;
let tmepSensors=[];
let tmepLiveCatalogRequested=false;
let configuredOpenMeteoSlots=[];
function encode(data){const body=new URLSearchParams();Object.entries(data).forEach(([k,v])=>body.set(k,v??""));return body}
async function request(url,data){const options={cache:"no-store",signal:AbortSignal.timeout(15000),...(data?{method:"POST",headers:{"Content-Type":"application/x-www-form-urlencoded;charset=UTF-8"},body:encode(data)}:{})};const response=await fetch(url,options);let payload;try{payload=await response.json()}catch{throw new Error(tr("Neplatná odpověď zařízení"))}if(!response.ok||payload?.ok!==true){const error=new Error(tr(payload?.message||"Požadavek se nezdařil"));error.status=response.status;throw error}return payload}
let notificationApiUrl="";
async function sendTestNotification(){
  if($("testNotification").disabled||!$("notificationTestForm").reportValidity())return;
  const feedback=$("notificationFeedback");
  const payload={title:$("notificationTitle").value,message:$("notificationMessage").value,durationSeconds:Number($("notificationSeconds").value),beep:Number($("notificationBeep").value),textColor:$("notificationTextColor").value.toUpperCase(),backgroundColor:$("notificationBackgroundColor").value.toUpperCase()};
  $("notificationUrl").value=notificationApiUrl;
  $("notificationJson").value=JSON.stringify(payload,null,2);
  $("notificationResult").classList.remove("hidden");
  if(!notificationApiUrl){feedback.textContent=tr("URL ovládacího API není dostupná. Obnovte stránku.");return}
  $("testNotification").disabled=true;feedback.textContent=tr("Odesílám notifikaci…");
  try{
    const response=await fetch(notificationApiUrl,{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(payload),cache:"no-store",signal:AbortSignal.timeout(15000)});
    const result=await response.json();
    if(!response.ok||result.ok!==true)throw new Error(tr(result.message||result.error||"Notifikaci se nepodařilo odeslat."));
    feedback.textContent=tr("Notifikace byla odeslána do hodin.");
  }catch(error){feedback.textContent=error.name==="TimeoutError"||error instanceof TypeError?tr("Odeslání nebylo potvrzeno. Zkontrolujte displej před dalším pokusem."):error.message}
  finally{$("testNotification").disabled=false}
}
async function copyNotificationField(id){
  const field=$(id);let copied=false;
  try{if(navigator.clipboard&&window.isSecureContext){await navigator.clipboard.writeText(field.value);copied=true}}catch{}
  if(!copied){field.focus();field.select();try{copied=document.execCommand("copy")}catch{}}
  $("notificationCopyFeedback").textContent=tr(copied?"Zkopírováno.":"Text je označený. Zkopírujte jej ručně.");
}
$("testNotification").addEventListener("click",sendTestNotification);
$("notificationTestForm").addEventListener("submit",event=>{event.preventDefault();sendTestNotification()});
$("notificationTester").addEventListener("input",event=>event.stopPropagation());
$("copyNotificationUrl").addEventListener("click",()=>copyNotificationField("notificationUrl"));
$("copyNotificationJson").addEventListener("click",()=>copyNotificationField("notificationJson"));
function tr(text){return window.clockUiTranslate?.(text)||text}
function createSaveConfirmationId(){const bytes=new Uint8Array(16);if(!globalThis.crypto?.getRandomValues)throw new Error(tr("Prohlížeč nepodporuje bezpečný identifikátor operace."));globalThis.crypto.getRandomValues(bytes);return Array.from(bytes,byte=>byte.toString(16).padStart(2,"0")).join("")}

function confirmTranslated(message){return confirm(window.clockUiTranslate?.(message)||message)}
function populatePresetSelects(){document.querySelectorAll(".preset-select").forEach(select=>{select.innerHTML=Object.entries(presets).map(([id,p])=>`<option value="${id}">${p.title}</option>`).join("")+`<option value="custom">Vlastní</option>`})}
function escapeHtml(value){return String(value).replace(/[&<>"']/g,character=>({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"})[character])}
function radarProvider(){
  const mode=$("radarMode").value,country=$("openMeteoCountry").value;
  return mode==="auto"?(country==="CZ"?"chmi":country==="SK"?"shmu":country==="PL"?"imgw":"off"):mode;
}
function radarViewKey(){
  return [radarProvider(),radarProvider()==="imgw"?$("radarPolishProduct").value:"",$("openMeteoLatitude").value,$("openMeteoLongitude").value].join("/");
}
function canPreviewRadar(){
  return radarAvailable&&stagedRadarRadiusKm===null&&savedRadarView===radarViewKey();
}
function radarCountryLabel(provider){return provider==="imgw"?"PL":provider==="shmu"?"SK":"ČR"}
function radarRadiusLabel(radiusKm){return Number(radiusKm)===0?tr(radarCountryLabel(radarProvider())):`${radiusKm} km`}
function renderRadarRangeState(){
  const live=canPreviewRadar(),selected=stagedRadarRadiusKm??activeRadarRadiusKm;
  document.querySelectorAll("[data-radar-radius]").forEach(button=>{
    const radius=Number(button.dataset.radarRadius);
    button.classList.toggle("is-current",radius===selected);
    button.classList.toggle("is-saved",live&&radius===savedRadarRadiusKm);
    button.setAttribute("aria-pressed",String(radius===selected));
  });
  $("radarRadiusKm").value=String(selected);
  document.querySelector(".radar-range-legend").classList.toggle("hidden",!live);
  const same=selected===savedRadarRadiusKm;
  $("radarRangeFeedback").className="hint"+(live&&same?" token-state":"");
  $("radarRangeFeedback").textContent=!live?"Výběr radaru a rozsah se projeví po uložení změn.":same?
    `Rozsah ${radarRadiusLabel(selected)} je právě zobrazený i uložený.`:
    `Právě se zobrazuje ${radarRadiusLabel(selected)}. Uložený výchozí rozsah je ${radarRadiusLabel(savedRadarRadiusKm)}.`;
}
// Same RGB565 lookup tables and SRI thresholds as RadarPalette.h.
const radarColors=[[0,0,0,0,0,0,0,0,0,14350,14350,14350,14350,14350,14350,14350,14350,12309,12309,12309,12309,12309,12309,12309,12309,31,31,31,31,31,31,31,31,888,888,888,888,888,888,888,888,1280,1280,1280,1280,1280,1280,1280,1280,1504,1504,1504,1504,1504,1504,1504,1504,14016,14016,14016,14016,14016,14016,14016,14016,40672,40672,40672,40672,40672,40672,40672,40672,59104,59104,59104,59104,59104,59104,59104,59104,64896,64896,64896,64896,64896,64896,64896,64896,64544,64544,64544,64544,64544,64544,64544,64544,64192,64192,64192,64192,64192,64192,64192,64192,63488,63488,63488,63488,63488,63488,63488,63488,40960,40960,40960,40960,40960,40960,40960,40960,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535,65535],[0,597,596,628,660,691,723,755,786,818,849,881,912,944,976,1007,1039,1070,1102,1133,1165,1197,1228,1259,1291,1322,1354,1385,1416,1448,1511,1542,1574,1605,1668,1700,1731,1762,1826,1857,1889,1920,1952,4000,8096,10144,14240,16256,20352,22400,26496,28512,32608,36704,38752,42816,44864,48960,51008,55072,57120,61216,63232,63232,65248,65216,65216,65184,65152,65120,65088,65056,65024,65024,64992,64960,64928,64896,64864,64832,64832,64768,64736,64704,64640,64576,64544,64480,64416,64352,64288,64224,64160,64096,64032,63968,63904,63840,63776,63712,63648,63584,61504,61504,61504,59456,59456,59456,57408,55360,55360,53312,51264,49248,49248,47200,45152,43104,41056,39008,39040,36992,36992,37025,37027,37060,37094,39175,39209,41258,41292,43373,43407,45489,45522,47572,47605,49686,49719,51800,51801,53881,53914,55995,56027,58108,60156,60189,60221,62302,62334,62335,64415,64447,64479,64511,64543,64543,64575,64607,64639,64671,64671,64703,64735,64767,64799,64831,64831,64863,64895,64927],[0,52,52,52,52,52,52,52,52,52,52,57,57,57,57,57,57,4895,4895,4895,4895,4895,4895,1471,1471,1471,1471,1471,1471,15999,15999,15999,15999,15999,15999,32575,32575,32575,32575,32575,32575,49055,49055,49055,49055,49055,49055,65535,65535,65535,65535,65535,65535,65459,65459,65459,65459,65459,65459,65382,65382,65382,65382,65382,65382,65091,65091,65091,65091,65091,65091,64384,64384,64384,64384,64384,64384,63712,63712,63712,63712,63712,63712,51200,51200,51200,51200,51200,51200,43010,43010,43010,43010,43010,43010,36869,36869,36869,36869,36869,36869,47119,47119,47119,47119,47119,47119,53395,53395,53395,53395,53395,53395,59671,59671,59671,59671,59671,59671,62010,62010,62010,62010,62010,62010,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348,64348]];
const radarRateStarts=[1, 81, 93, 100, 105, 115, 121, 133, 140, 145, 149, 157, 164, 173, 180, 189],radarRateColors=[57, 4895, 1471, 15999, 32575, 49055, 65535, 65459, 65382, 65091, 64384, 63712, 51200, 43010, 36869, 47119];
function renderRadarScales(provider){
  const sri=provider==="imgw"&&$("radarPolishProduct").value==="sri";
  const automatic=({chmi:1,shmu:2,imgw:3})[provider]||1;
  document.querySelectorAll(".radar-scales label").forEach((label,index)=>{
    const palette=index||automatic;
    label.querySelector("small").textContent=["","ČHMÚ","SHMÚ","IMGW"][palette]+" · "+(sri?"mm/h":"dBZ");
    const canvas=label.querySelector("canvas"),ctx=canvas.getContext("2d");
    for(let i=0;i<canvas.width;i++){
      const f=i/(canvas.width-1),rate=81+Math.round(f*120);
      const code=sri?Math.max(1,47+Math.trunc((rate-121)*4/5)):1+Math.floor(f*140);
      const c=sri&&palette===3?radarRateColors[radarRateStarts.filter(v=>v<=rate).length-1]:radarColors[palette-1][code];
      ctx.fillStyle="rgb("+[(c>>11)*255/31,((c>>5)&63)*255/63,(c&31)*255/31].join(",")+")";
      ctx.fillRect(i,0,1,1);
    }
    const marks=sri?[0.1,1,10,100]:[0,10,20,30,40,50,60,70];
    label.querySelector(".radar-ticks").replaceChildren(...marks.map(v=>{
      const mark=document.createElement("span");mark.textContent=v.toLocaleString(document.documentElement.lang);return mark;
    }));
  });
}
function updateRadarAvailability(){
  ++radarRequestId;
  const mode=$("radarMode").value,provider=radarProvider();
  renderRadarScales(provider);
  radarAvailable=provider==="shmu"||provider==="chmi"||provider==="imgw";
  $("radarSource").closest(".span-12").classList.toggle("hidden",provider!=="chmi");
  $("radarSlovakSource").classList.toggle("hidden",provider!=="shmu");
  $("radarPolishSource").classList.toggle("hidden",provider!=="imgw");
  document.querySelector('[data-radar-radius="0"]').textContent=radarCountryLabel(provider);
  $("radarUnavailable").classList.toggle("hidden",mode!=="auto"||radarAvailable);
  $("radarDisabled").classList.toggle("hidden",mode!=="off");
  $("radarManual").classList.toggle("hidden",mode==="auto"||mode==="off");
  $("radarSettingsContent").classList.toggle("hidden",!radarAvailable);
  $("radarDisplaySeconds").closest(".span-6").classList.toggle("hidden",!radarAvailable);
  renderRadarRangeState();
  updateAutomaticRadarRotationControls();
  scheduleRadarStatePoll();
}
function applyRadarRangeState(state){
  savedRadarRadiusKm=Number(state.savedRadiusKm??state.radarRadiusKm??0);
  activeRadarRadiusKm=Number(state.activeRadiusKm??state.radarActiveRadiusKm??savedRadarRadiusKm);
  renderRadarRangeState();
}
function updateDirtyFeedback(){const dirty=formInputDirty||radarPreviewDirty||appearancePreviewDirty;$("saveFeedback").className="feedback "+(dirty?"dirty":"success");$("saveFeedback").textContent=dirty?"Máte neuložené změny.":"Konfigurace je načtená a beze změn."}
function selectedClockStyle(){return document.querySelector('input[name="clockStyle"]:checked')?.value||"digital"}
function updateRetroValueControls(){const show=selectedClockStyle()==="retro-lcd"&&["Left","Right"].some(side=>$("retro"+side+"Source").value==="4");document.querySelectorAll(".retro-weather-only").forEach(el=>el.classList.toggle("hidden",!show));["Left","Right"].forEach((side,i)=>$("retroDigits"+(i?"B":"A")+"Field").classList.toggle("hidden",selectedClockStyle()!=="retro-lcd"||$("retro"+side+"Source").value==="4"))}
function updateClockStyleControls(){const style=selectedClockStyle();const analog=style==="analog";const retro=style==="retro-lcd";document.querySelectorAll(".numeric-clock-only").forEach(el=>el.classList.toggle("hidden",analog));document.querySelectorAll(".retro-clock-only").forEach(element=>element.classList.toggle("hidden",!retro));document.querySelectorAll(".digital-clock-only").forEach(element=>element.classList.toggle("hidden",style!=="digital"));document.querySelectorAll(".analog-clock-only").forEach(element=>element.classList.toggle("hidden",!analog));updateRetroValueControls()}
function applyAppearanceState(state){$("analogTintedDialEnabled").checked=state.activeAnalogTintedDialEnabled??state.analogTintedDialEnabled??false;$("analogTintedHandsEnabled").checked=state.activeAnalogTintedHandsEnabled??state.analogTintedHandsEnabled??false;$("digitalDividerColor").value=state.activeDigitalDividerColor||state.digitalDividerColor||"#2f2f2f";savedRetroDateFormat=state.retroDateFormat??0;$("retroDateFormat").value=String(state.activeRetroDateFormat??savedRetroDateFormat);savedUse12HourFormat=state.use12HourFormat??false;setUnitProfile(state);
  const savedSeparator=state.decimalSeparator??"auto";
  $("decimalSeparator").value=state.activeDecimalSeparator??savedSeparator;
  $("use12HourFormat").value=(state.activeUse12HourFormat??savedUse12HourFormat)?"1":"0";savedRetroWeatherRaster=state.retroWeatherRaster??true;$("retroWeatherRaster").checked=state.activeRetroWeatherRaster??savedRetroWeatherRaster;savedRetroFixedWeekday=state.retroFixedWeekday??false;$("retroFixedWeekday").checked=state.activeRetroFixedWeekday??savedRetroFixedWeekday;savedRetroProgressSegments=state.retroProgressSegments??10;$("retroProgressSegments").value=String(state.activeRetroProgressSegments??savedRetroProgressSegments);$("retroProgressSegmentsValue").textContent=$("retroProgressSegments").value;savedRetroGhostOpacity=state.retroGhostOpacity??5;setRange("retroGhostOpacity",state.activeRetroGhostOpacity??savedRetroGhostOpacity);savedRetroBackgroundColor=state.retroBackgroundColor||"#b7c1a5";savedRetroForegroundColor=state.retroForegroundColor||"#20261c";$("retroBackgroundColor").value=state.activeRetroBackgroundColor||savedRetroBackgroundColor;$("retroForegroundColor").value=state.activeRetroForegroundColor||savedRetroForegroundColor;savedClockStyle=state.clockStyle||"digital";savedAnalogBackgroundColor=state.analogBackgroundColor||"#000a14";$("analogBackgroundColor").value=state.activeAnalogBackgroundColor||savedAnalogBackgroundColor;savedAnalogToneColor=state.analogToneColor||"#00d6ff";savedAnalogHandToneColor=state.analogHandToneColor||savedAnalogToneColor;savedAnalogCardinalAccentColor=state.analogCardinalAccentColor||"#ffab00";savedAnalogCardinalAccentsEnabled=state.analogCardinalAccentsEnabled!==false;savedAnalogOutlineHandsEnabled=state.analogOutlineHandsEnabled===true;savedAnalogMonochromeValuesEnabled=state.analogMonochromeValuesEnabled===true;savedAnalogDateFormat=state.analogDateFormat||state.dateFormat||"weekday-day-month";savedAnalogDateColor=state.analogDateColor||state.dateColor||"#b5b5b5";savedMonochromeWeatherIconColor=state.monochromeWeatherIconColor||"#ffffff";const candidateStyle=state.activeClockStyle||savedClockStyle;const activeStyle=candidateStyle==="forecast"?(savedClockStyle==="forecast"?"digital":savedClockStyle):candidateStyle;const activeTone=state.activeAnalogToneColor||savedAnalogToneColor;const activeHandTone=state.activeAnalogHandToneColor||savedAnalogHandToneColor;const activeAccentColor=state.activeAnalogCardinalAccentColor||savedAnalogCardinalAccentColor;const activeAccents=typeof state.activeAnalogCardinalAccentsEnabled==="boolean"?state.activeAnalogCardinalAccentsEnabled:savedAnalogCardinalAccentsEnabled;const activeOutlineHands=typeof state.activeAnalogOutlineHandsEnabled==="boolean"?state.activeAnalogOutlineHandsEnabled:savedAnalogOutlineHandsEnabled;const activeMonochromeValues=typeof state.activeAnalogMonochromeValuesEnabled==="boolean"?state.activeAnalogMonochromeValuesEnabled:savedAnalogMonochromeValuesEnabled;const activeDateFormat=state.activeAnalogDateFormat||savedAnalogDateFormat;const activeDateColor=state.activeAnalogDateColor||savedAnalogDateColor;const activeWeatherColor=state.activeMonochromeWeatherIconColor||savedMonochromeWeatherIconColor;const radio=document.querySelector(`input[name="clockStyle"][value="${activeStyle}"]`);if(radio)radio.checked=true;$("analogToneColor").value=activeTone;$("analogHandToneColor").value=activeHandTone;$("analogCardinalAccentColor").value=activeAccentColor;$("analogCardinalAccentsEnabled").checked=activeAccents;$("analogOutlineHandsEnabled").checked=activeOutlineHands;$("analogMonochromeValuesEnabled").checked=activeMonochromeValues;$("analogDateFormat").value=activeDateFormat;$("analogDateColor").value=activeDateColor;$("monochromeWeatherIconColor").value=activeWeatherColor;appearancePreviewDirty=$("decimalSeparator").value!==savedSeparator||
    $("analogTintedDialEnabled").checked!==(state.analogTintedDialEnabled??false)||$("analogTintedHandsEnabled").checked!==(state.analogTintedHandsEnabled??false)||$("analogBackgroundColor").value.toLowerCase()!==savedAnalogBackgroundColor.toLowerCase()||$("digitalDividerColor").value.toLowerCase()!==(state.digitalDividerColor||"#2f2f2f").toLowerCase()||Number($("retroDateFormat").value)!==savedRetroDateFormat||($("use12HourFormat").value==="1")!==savedUse12HourFormat||$("unitProfile").value!==(state.unitProfile??"legacy")||($("unitProfile").value==="legacy"&&legacyFahrenheit!==!!state.useFahrenheit)||$("retroWeatherRaster").checked!==savedRetroWeatherRaster||$("retroFixedWeekday").checked!==savedRetroFixedWeekday||Number($("retroProgressSegments").value)!==savedRetroProgressSegments||Number($("retroGhostOpacity").value)!==savedRetroGhostOpacity||$("retroBackgroundColor").value.toLowerCase()!==savedRetroBackgroundColor.toLowerCase()||$("retroForegroundColor").value.toLowerCase()!==savedRetroForegroundColor.toLowerCase()||activeStyle!==savedClockStyle||activeTone.toLowerCase()!==savedAnalogToneColor.toLowerCase()||activeHandTone.toLowerCase()!==savedAnalogHandToneColor.toLowerCase()||activeAccentColor.toLowerCase()!==savedAnalogCardinalAccentColor.toLowerCase()||activeAccents!==savedAnalogCardinalAccentsEnabled||activeOutlineHands!==savedAnalogOutlineHandsEnabled||activeMonochromeValues!==savedAnalogMonochromeValuesEnabled||activeDateFormat!==savedAnalogDateFormat||activeDateColor.toLowerCase()!==savedAnalogDateColor.toLowerCase()||activeWeatherColor.toLowerCase()!==savedMonochromeWeatherIconColor.toLowerCase();updateClockStyleControls()}
// Coalesce slider/color events; keep one preview request in flight across styles.
const pendingPreviews=new Map();
let previewTimer=0,previewWork=null;
function queuePreview(url,data,key=url){if(settingsSaving||backupRunning)return;pendingPreviews.set(key,{url,data});appearancePreviewDirty=true;updateDirtyFeedback();clearTimeout(previewTimer);previewTimer=setTimeout(()=>flushPreviews(),120)}
async function flushPreviews(){clearTimeout(previewTimer);if(previewWork)return previewWork;previewWork=(async()=>{while(pendingPreviews.size){const [key,{url,data}]=pendingPreviews.entries().next().value;pendingPreviews.delete(key);try{await request(url,data);$("clockStyleFeedback").textContent=tr("Náhled je aktivní pouze do restartu. Uloží se až tlačítkem Uložit.")}catch(error){$("clockStyleFeedback").textContent=error.message}}})();try{await previewWork}finally{previewWork=null}}
function previewClockAppearance(){const style=selectedClockStyle();const tone=$("analogToneColor").value;const handTone=$("analogHandToneColor").value;const accentColor=$("analogCardinalAccentColor").value;const accents=$("analogCardinalAccentsEnabled").checked;const outlineHands=$("analogOutlineHandsEnabled").checked;const monochromeValues=$("analogMonochromeValuesEnabled").checked;const analogDateFormat=$("analogDateFormat").value;const analogDateColor=$("analogDateColor").value;const weatherColor=$("monochromeWeatherIconColor").value;updateClockStyleControls();queuePreview("/api/clock-appearance/preview",{compact:"1",analogBackgroundColor:$("analogBackgroundColor").value,digitalDividerColor:$("digitalDividerColor").value,clockStyle:style,use12HourFormat:$("use12HourFormat").value,retroBackgroundColor:$("retroBackgroundColor").value,retroForegroundColor:$("retroForegroundColor").value,retroGhostOpacity:$("retroGhostOpacity").value,retroWeatherRaster:$("retroWeatherRaster").checked?"1":"0",retroFixedWeekday:$("retroFixedWeekday").checked?"1":"0",retroDateFormat:$("retroDateFormat").value,retroLeftSource:$("retroLeftSource").value,retroRightSource:$("retroRightSource").value,retroProgressSegments:$("retroProgressSegments").value,analogToneColor:tone,analogHandToneColor:handTone,analogCardinalAccentColor:accentColor,analogCardinalAccentsEnabled:accents?"1":"0",analogTintedDialEnabled:$("analogTintedDialEnabled").checked?"1":"0",analogTintedHandsEnabled:$("analogTintedHandsEnabled").checked?"1":"0",analogOutlineHandsEnabled:outlineHands?"1":"0",analogMonochromeValuesEnabled:monochromeValues?"1":"0",analogValuesAboveHandsEnabled:$("analogValuesAboveHandsEnabled").checked?"1":"0",analogDateFormat,analogDateColor,monochromeWeatherIconColor:weatherColor})}
const digitalPreviewFields=["timeFont","timeColor","dateFormat","dateColor","timeColonEffect","showLeadingHourZero","leftWeatherIconColor","rightWeatherIconColor","secondEffect","secondRingBackgroundDotSize","secondRingBackgroundColor","secondRingBackgroundBrightness","secondDotSize","secondDotColor","secondDotBrightness"];
function previewDigitalAppearance(){const data={};digitalPreviewFields.forEach(id=>{const control=$(id);data[id]=control.type==="checkbox"?(control.checked?"1":"0"):control.value});queuePreview("/api/digital-appearance/preview",data)}

const applyAppearanceStateWithoutValueLayer=applyAppearanceState;
applyAppearanceState=function(state){applyAppearanceStateWithoutValueLayer(state);savedAnalogValuesAboveHandsEnabled=state.analogValuesAboveHandsEnabled===true;const activeValuesAboveHands=typeof state.activeAnalogValuesAboveHandsEnabled==="boolean"?state.activeAnalogValuesAboveHandsEnabled:savedAnalogValuesAboveHandsEnabled;$("analogValuesAboveHandsEnabled").checked=activeValuesAboveHands;appearancePreviewDirty=appearancePreviewDirty||activeValuesAboveHands!==savedAnalogValuesAboveHandsEnabled};
function previewAnalogValuesAboveHands(){previewClockAppearance()}
function setLanguageButtonsDisabled(disabled){document.querySelectorAll("[data-device-language]").forEach(button=>button.disabled=disabled)}
function applyDeviceLanguage(value){const language=value==="en"?"en":"cs";$("language").value=language;$("language").setAttribute("value",language);document.querySelectorAll("[data-device-language]").forEach(button=>button.setAttribute("aria-pressed",button.dataset.deviceLanguage===language?"true":"false"));window.clockUiSetLanguage?.(language)}
async function saveDeviceLanguage(language){const previous=$("language").value;if(language===previous)return;setLanguageButtonsDisabled(true);applyDeviceLanguage(language);try{await request("/api/language",{language})}catch(error){applyDeviceLanguage(previous);$("saveFeedback").className="feedback error";$("saveFeedback").textContent=error.message}finally{setLanguageButtonsDisabled(false)}}
// The device still uses the saved provider and location until the form is committed.
// Keep a new range in the form and ignore late responses from the previous view.
async function refreshRadarRangeState(silent=false){
  if(!canPreviewRadar()||settingsSaving||backupRunning)return;
  const id=++radarRequestId;
  try{
    const state=await request("/api/radar/state");
    if(id!==radarRequestId||settingsSaving)return;
    applyRadarRangeState(state);
    if(radarPreviewDirty){radarPreviewDirty=activeRadarRadiusKm!==savedRadarRadiusKm;updateDirtyFeedback()}
  }catch(error){
    if(id===radarRequestId&&!silent){$("radarRangeFeedback").className="hint feedback error";$("radarRangeFeedback").textContent=error.message}
  }
}
function scheduleRadarStatePoll(){
  clearTimeout(radarStatePollTimer);
  if(activeTab!=="radar"||document.hidden||!canPreviewRadar()||settingsSaving||backupRunning)return;
  radarStatePollTimer=setTimeout(async()=>{await refreshRadarRangeState(true);scheduleRadarStatePoll()},1500);
}
async function previewRadarRange(radiusKm){
  if(!radarAvailable)return;
  if(!canPreviewRadar()){
    stagedRadarRadiusKm=radiusKm;
    renderRadarRangeState();
    radarPreviewDirty=radiusKm!==savedRadarRadiusKm;
    updateDirtyFeedback();
    return;
  }
  clearTimeout(radarStatePollTimer);
  const id=++radarRequestId,buttons=[...document.querySelectorAll("[data-radar-radius]")];
  buttons.forEach(button=>button.disabled=true);
  $("radarRangeFeedback").className="hint";
  $("radarRangeFeedback").textContent=`Přepínám meteoradar na ${radarRadiusLabel(radiusKm)}…`;
  try{
    const state=await request("/api/radar/preview",{radiusKm});
    if(id!==radarRequestId||settingsSaving)return;
    applyRadarRangeState(state);
    radarPreviewDirty=activeRadarRadiusKm!==savedRadarRadiusKm;
    updateDirtyFeedback();
  }catch(error){
    if(id===radarRequestId){$("radarRangeFeedback").className="hint feedback error";$("radarRangeFeedback").textContent=error.message}
  }finally{buttons.forEach(button=>button.disabled=false);scheduleRadarStatePoll()}
}
function tmepValueName(field,unit){let name;if(field==="teplota"&&weatherUnitDefinition(unit)?.[0]==="temperature")name="Teplota";else if(field==="vlhkost"&&unit==="%")name="Vlhkost";else if(field==="tlak"&&weatherUnitDefinition(unit)?.[0]==="pressure")name="Tlak";else if(field==="rssi")name="RSSI";else if(field==="napeti")name="Napětí";else name=`Hodnota ${field==="teplota"?1:field==="vlhkost"?2:3}`;return window.clockUiTranslate?.(name)||name}
function renderedOpenMeteoSlots(){if(!$("openMeteoSlot0Value"))return configuredOpenMeteoSlots;return openMeteoSlotTitles.map((_,index)=>{const select=$(`openMeteoSlot${index}Value`);const selected=select.selectedOptions[0];const value=select.value;const parts=value.startsWith("tmep:")?value.split(":"):[];return{value:value.startsWith("tmep:")?(configuredOpenMeteoSlots[index]?.value||["temperature_2m","apparent_temperature","relative_humidity_2m","pressure_msl"][index]):value,name:$(`openMeteoSlot${index}Name`).value,color:$(`openMeteoSlot${index}Color`).value,source:value.startsWith("tmep:")?"tmep":"open-meteo",tmepSensorId:parts[1]||"",tmepField:parts[2]||"",unit:$(`openMeteoSlot${index}Unit`).value||selected?.dataset.unit||"",decimals:Number($(`openMeteoSlot${index}Decimals`).value||selected?.dataset.decimals||0)}})}
function renderOpenMeteoSlots(slots=[]){configuredOpenMeteoSlots=slots.map(slot=>({...slot}));const container=$("openMeteoSlots");container.innerHTML=openMeteoSlotTitles.map((title,index)=>{const slot=slots[index]||{};const slotDecimals=Math.min(2,Math.max(0,Number(slot.decimals??1)));const selectedValue=slot.source==="tmep"?`tmep:${slot.tmepSensorId}:${slot.tmepField}`:slot.value||["temperature_2m","apparent_temperature","relative_humidity_2m","pressure_msl"][index];const openOptions=Object.entries(openMeteoValues).map(([id,label])=>`<option value="${id}" data-name="${escapeHtml(label.toLocaleUpperCase("cs-CZ"))}" data-decimals="1"${id===selectedValue?" selected":""}>${escapeHtml(label)}</option>`).join("");const tmepOptions=tmepSensors.flatMap(sensor=>(sensor.values||[]).map(value=>{const optionValue=`tmep:${sensor.id}:${value.field}`;const metric=tmepValueName(value.field,value.unit);const formatted=Number(value.value).toLocaleString(undefined,{minimumFractionDigits:value.decimals,maximumFractionDigits:value.decimals});const domain=sensor.domain||sensor.title||sensor.id;return`<option value="${escapeHtml(optionValue)}" data-name="${escapeHtml(metric.toLocaleUpperCase("cs-CZ"))}" data-unit="${escapeHtml(value.unit)}" data-decimals="${value.decimals}"${optionValue===selectedValue?" selected":""}>TMEP – ${escapeHtml(domain)} – ${escapeHtml(metric)} · ${escapeHtml(formatted)} ${escapeHtml(value.unit)}</option>`})).join("");const selectedKnown=tmepSensors.some(sensor=>(sensor.values||[]).some(value=>`tmep:${sensor.id}:${value.field}`===selectedValue));const savedValue=window.clockUiTranslate?.("uložená hodnota")||"uložená hodnota";const unavailable=slot.source==="tmep"&&!selectedKnown?`<option value="${escapeHtml(selectedValue)}" data-name="${escapeHtml(slot.name||"TMEP")}" data-unit="${escapeHtml(slot.unit||"")}" data-decimals="${slotDecimals}" selected>TMEP – ${escapeHtml(slot.tmepSensorId||"")} – ${escapeHtml(savedValue)} (${escapeHtml(slot.unit||"")})</option>`:"";const name=escapeHtml(slot.name||["TEPLOTA","POCITOVÁ","VLHKOST","TLAK"][index]);return `<div class="span-12"><h3>${title}</h3></div><div class="span-3"><label for="openMeteoSlot${index}Name">Název</label><input id="openMeteoSlot${index}Name" name="openMeteoSlot${index}Name" maxlength="23" value="${name}"></div><div class="span-5"><label for="openMeteoSlot${index}Value">Hodnota</label><select id="openMeteoSlot${index}Value" name="openMeteoSlot${index}Value"><optgroup label="Open-Meteo">${openOptions}</optgroup>${tmepOptions||unavailable?`<optgroup label="TMEP.cz">${tmepOptions}${unavailable}</optgroup>`:""}</select><input id="openMeteoSlot${index}Unit" name="openMeteoSlot${index}Unit" type="hidden" value="${escapeHtml(slot.unit||"")}"></div><div class="span-2"><label for="openMeteoSlot${index}Decimals">Desetinná místa</label><select id="openMeteoSlot${index}Decimals" name="openMeteoSlot${index}Decimals"><option value="0"${slotDecimals===0?" selected":""}>0</option><option value="1"${slotDecimals===1?" selected":""}>1</option><option value="2"${slotDecimals===2?" selected":""}>2</option></select></div><div class="span-2"><label for="openMeteoSlot${index}Color">Barva</label><input id="openMeteoSlot${index}Color" name="openMeteoSlot${index}Color" type="color" value="${slot.color||["#4ccbec","#ffb843","#65c744","#ffb843"][index]}"></div>`}).join("");openMeteoSlotTitles.forEach((_,index)=>$(`openMeteoSlot${index}Value`).addEventListener("change",event=>{const option=event.currentTarget.selectedOptions[0];$(`openMeteoSlot${index}Unit`).value=option?.dataset.unit||"";$(`openMeteoSlot${index}Decimals`).value=option?.dataset.decimals||"1";if(option?.dataset.name)$(`openMeteoSlot${index}Name`).value=option.dataset.name;refreshWeatherThresholds()}))}
async function loadTmepCatalog(silent=false,retry=0,cachedOnly=silent){const url=$("tmepExportUrl").value;if(!url&&!tmepKeyConfigured){if(!silent){$("tmepFeedback").className="hint feedback error";$("tmepFeedback").textContent="Zadejte exportní URL TMEP."}return}const button=$("testTmep");button.disabled=true;if(!silent){$("tmepFeedback").className="hint";$("tmepFeedback").textContent="Načítám čidla TMEP…"}try{const current=renderedOpenMeteoSlots();const response=await request("/api/tmep/test",{tmepExportUrl:url,cachedOnly:cachedOnly?"1":"0"});tmepSensors=Array.isArray(response.sensors)?response.sensors:[];renderOpenMeteoSlots(current);refreshWeatherThresholds();$("tmepFeedback").className="hint token-state";$("tmepFeedback").textContent=`Načteno čidel: ${tmepSensors.length}${response.truncated?" · seznam byl omezen":""}. Hodnoty TMEP jsou dostupné ve výběrech níže.`;if(!url)$("tmepKeyState").textContent="Uložená exportní URL je funkční"}catch(error){if(silent&&cachedOnly&&retry<8)setTimeout(()=>loadTmepCatalog(true,retry+1,true),1500);else if(!silent){$("tmepFeedback").className="hint feedback error";$("tmepFeedback").textContent=error.message}}finally{button.disabled=false}}
async function refreshTmepCatalogForSelection(){await loadTmepCatalog(true,0,true);if(tmepLiveCatalogRequested)return;tmepLiveCatalogRequested=true;await loadTmepCatalog(true,0,false)}
async function removeTmep(){const button=$("removeTmep");button.disabled=true;$("testTmep").disabled=true;$("tmepFeedback").className="hint";$("tmepFeedback").textContent="Odebírám TMEP.cz…";try{await request("/api/tmep/remove",{});tmepSensors=[];await loadConfig();$("tmepFeedback").className="hint token-state";$("tmepFeedback").textContent="TMEP.cz bylo odebráno. Pozice používají výchozí hodnoty Open-Meteo.";formInputDirty=false;updateDirtyFeedback()}catch(error){$("tmepFeedback").className="hint feedback error";$("tmepFeedback").textContent=error.message}finally{button.disabled=false;$("testTmep").disabled=false}}
function setActiveTab(tab,focus=false){activeTab=tab;document.querySelectorAll("[data-tab]").forEach(button=>{const selected=button.dataset.tab===tab;button.setAttribute("aria-selected",selected?"true":"false");button.tabIndex=selected?0:-1});document.querySelectorAll("[data-tab-panel]").forEach(panel=>{const selected=panel.dataset.tabPanel===tab;panel.classList.toggle("hidden",!selected);panel.setAttribute("aria-hidden",selected?"false":"true")});if(focus)document.querySelector(`[data-tab="${tab}"]`)?.focus();if(tab==="radar"){window.scrollTo(0,0);refreshRadarRangeState(true)}if(tab==="display"||tab==="values")refreshHomeAssistantThresholdUnits();scheduleRadarStatePoll()}
function updateDataSource(){const open=$("dataSource").value==="open-meteo";document.querySelectorAll(".ha-only").forEach(section=>section.classList.toggle("hidden",open));document.querySelectorAll(".open-meteo-only").forEach(section=>section.classList.toggle("hidden",!open));document.querySelectorAll(".ha-source-tab").forEach(tab=>tab.classList.toggle("hidden",open));$("weatherIconField").classList.toggle("span-5",!open);$("weatherIconField").classList.toggle("span-9",open);$("sourceTabs").classList.remove("hidden");if(open&&activeTab==="values")setActiveTab("connection");else setActiveTab(activeTab);updateAutomaticDayNightControls();refreshWeatherThresholds()}
function locationLabel(location){return[location.name,location.admin2,location.admin1,location.country].filter(Boolean).filter((value,index,array)=>array.indexOf(value)===index).join(" · ")}
// The persisted city buffer is 64 bytes including NUL, not 64 Unicode characters.
function storedLocationLabel(location){const encoder=new TextEncoder();const limit=63;const compact={...location};let label=locationLabel(compact);for(const field of ["admin2","admin1","country"]){if(encoder.encode(label).length<=limit)return label;delete compact[field];label=locationLabel(compact)}let result="";for(const character of label){if(encoder.encode(result+character).length>limit)break;result+=character}return result}
function setLocationTimeZone(zone){$("timeZone").value=zone||"";$("timeZoneState").textContent=zone||"Zjišťuje se podle polohy…"}
function chooseOpenMeteoLocation(location){setLocationTimeZone(location.timezone);const countryCode=String(location.country_code||"").toUpperCase();$("openMeteoCity").value=storedLocationLabel(location);$("openMeteoLatitude").value=String(location.latitude);$("openMeteoLongitude").value=String(location.longitude);$("openMeteoCountry").value=countryCode||"OTHER";updateRadarAvailability();$("openMeteoFeedback").className="hint token-state";$("openMeteoFeedback").textContent=`Vybraná lokalita: ${locationLabel(location)}`}
function renderOpenMeteoLocations(locations){const container=$("openMeteoLocationResults");container.replaceChildren();container.classList.toggle("hidden",locations.length<2);locations.forEach((location,index)=>{const label=document.createElement("label");label.className="location-result";const radio=document.createElement("input");radio.type="radio";radio.name="openMeteoLocationChoice";radio.value=String(index);const text=document.createElement("span");const main=document.createElement("span");main.className="location-result-main";main.textContent=location.name;const detail=document.createElement("span");detail.className="location-result-detail";detail.textContent=[location.admin2,location.admin1,location.country].filter(Boolean).filter((value,itemIndex,array)=>array.indexOf(value)===itemIndex).join(" · ");text.append(main,detail);label.append(radio,text);radio.addEventListener("change",()=>chooseOpenMeteoLocation(location));container.append(label)});if(locations.length===1)chooseOpenMeteoLocation(locations[0])}
function updateMetric(prefix,forcePreset=false){
  const preset=$(prefix+"Preset");
  const custom=preset.value==="custom";
  const automatic=preset.value==="auto";
  const name=$(prefix+"Name");
  const suffix=$(prefix+"Suffix");
  $(prefix+"Mode").value=custom?"custom":"preset";
  name.disabled=!custom&&!automatic;
  suffix.disabled=!custom;
  name.placeholder=automatic?"Název entity z Home Assistantu":"";
  suffix.placeholder=automatic?"Podle entity":"";
  if(automatic){
    if(forcePreset&&preset.dataset.previousPreset!=="custom"&&preset.dataset.previousPreset!=="auto")name.value="";
    suffix.value="";
  }else if(!custom&&(forcePreset||!name.value)){
    const defaults=presets[preset.value]||presets.co2;
    name.value=defaults.label;
    suffix.value=defaults.suffix;
    $(prefix+"Decimals").value=defaults.decimals;
  }
  preset.dataset.previousPreset=preset.value;
}
function setMetric(prefix,data){$(prefix+"Preset").value=data.custom?"custom":data.preset||"co2";$(prefix+"Entity").value=data.entityId||"";$(prefix+"Name").value=data.name||"";$(prefix+"Suffix").value=data.suffix||"";$(prefix+"Decimals").value=String(data.decimals??0);updateMetric(prefix)}
function setRange(id,value){$(id).value=value;$(id+"Value").textContent=value+" %"}
function setSide(prefix,data){setMetric(prefix,{custom:data.custom===true,preset:data.preset||"temperature",entityId:data.entityId||data.temperatureEntityId||"",name:data.name||"",suffix:data.suffix??"°C",decimals:data.decimals??1});const icon=document.querySelector(`input[name="${prefix}Icon"][value="${data.icon||"home"}"]`);if(icon)icon.checked=true}
function setUnitProfile(state){
  const profile=state.activeUnitProfile??state.unitProfile??"legacy";
  legacyFahrenheit=!!(state.activeUseFahrenheit??state.useFahrenheit);
  const legacyOption=$("unitProfile").querySelector('option[value="legacy"]');
  legacyOption.hidden=profile!=="legacy";
  legacyOption.textContent=legacyFahrenheit?"Neměnit jednotky (°F)":"Neměnit jednotky (°C)";
  $("unitProfile").value=profile;
}
function setHomeAssistantUnits(config){
  homeAssistantUnitsUrl=config.homeAssistantUrl||"";
  homeAssistantUnits=new Map();
  [config.leftSide,config.rightSide,config.metricA,config.metricB].forEach((metric,slot)=>{
    const unit=config.homeAssistantMetricUnits?.[slot];
    const quantity=config.homeAssistantMetricQuantities?.[slot]||"";
    if(metric?.entityId&&typeof unit==="string")homeAssistantUnits.set(metric.entityId,{unit,quantity});
  });
}
function refreshHomeAssistantThresholdUnits(){
  if(homeAssistantUnitRefresh||settingsSaving||backupRunning||$("dataSource").value!=="home-assistant")return;
  const url=$("haUrl").value.trim();
  if(!url||url!==homeAssistantUnitsUrl)return;
  const waiting=metricFields.some(prefix=>{
    const entity=$(prefix+"Entity").value.trim();
    return entity&&homeAssistantMetricUsesSensorUnit(prefix)&&!homeAssistantUnits.has(entity);
  });
  if(!waiting)return;
  homeAssistantUnitRefresh=setTimeout(async()=>{
    try{
      if(settingsSaving||backupRunning||!["display","values"].includes(activeTab))return;
      const config=await request("/api/config");
      if(config.homeAssistantUrl===$("haUrl").value.trim()){
        setHomeAssistantUnits(config);
        refreshWeatherThresholds();
      }
    }catch{
      // Práce s ostatními hodnotami může pokračovat i při nedostupnosti HA.
    }finally{
      homeAssistantUnitRefresh=0;
    }
  },1500);
}
function weatherUnitDefinition(unit){
  return Object.hasOwn(weatherUnits.definitions,unit)?weatherUnits.definitions[unit]:null;
}
function homeAssistantMetricUsesSensorUnit(prefix){
  const preset=$(prefix+"Preset").value;
  return preset==="auto"||Object.hasOwn(weatherUnits.profiles,preset)||
    (preset==="custom"&&!!weatherUnitDefinition($(prefix+"Suffix").value));
}
function homeAssistantThresholdUnit(slot){
  const prefix=metricFields[slot];
  const preset=$(prefix+"Preset").value;
  const entity=$("haUrl").value.trim()===homeAssistantUnitsUrl
    ?homeAssistantUnits.get($(prefix+"Entity").value.trim()):null;
  const unit=entity?.unit||"";
  if(preset==="auto")return thresholdUnit(unit,entity?.quantity,unit);
  const suffix=preset==="custom"?$(prefix+"Suffix").value:presets[preset]?.suffix||"";
  let quantity=preset;
  if(preset==="custom"){
    quantity=weatherUnitDefinition(suffix)?.[0];
    if(quantity==="rain")quantity=["rain","snow"].includes(entity?.quantity)?entity.quantity:"";
  }
  return thresholdUnit(unit,quantity,suffix);
}
function retroThresholdUnit(){
  const slot=Number($("retroProgressSource").value);
  if(slot>=metricFields.length)return thresholdUnit();
  if($("dataSource").value==="home-assistant")return homeAssistantThresholdUnit(slot);
  const source=$(`openMeteoSlot${slot}Value`);
  if(!source)return thresholdUnit();
  if(source.value.startsWith("tmep:")){
    const unit=source.selectedOptions[0]?.dataset.unit||"";
    const family=weatherUnitDefinition(unit)?.[0];
    return thresholdUnit(unit,family==="rain"?"":family,unit);
  }
  const [unit,quantity]=weatherUnits.openMeteo[source.value]||[];
  return thresholdUnit(unit,quantity,unit);
}
function thresholdUnit(source="",quantity="",fallback=""){
  const profile=$("unitProfile").value;
  const from=weatherUnitDefinition(source);
  const targets=Object.hasOwn(weatherUnits.profiles,quantity)?weatherUnits.profiles[quantity]:null;
  const to=targets?.[profile==="american"||(profile==="legacy"&&legacyFahrenheit)?1:0];
  if(!from||!to||from[0]!==weatherUnitDefinition(to)?.[0])return {nativeUnit:"",displayUnit:fallback};
  if(profile==="legacy"&&quantity!=="temperature")return {nativeUnit:source,displayUnit:source};
  return {nativeUnit:source,displayUnit:to};
}
function convertThreshold(value,from,to){
  if(value===""||!from||!to||from===to)return value;
  const source=weatherUnitDefinition(from);
  const target=weatherUnitDefinition(to);
  if(!source||!target||source[0]!==target[0])return value;
  return String((Number(value)-source[2])*source[1]/target[1]+target[2]);
}
function readThreshold(input){
  const state=thresholdState.get(input);
  if(!state)return input.value;
  if(input.value===state.shownValue)return state.nativeValue;
  return convertThreshold(input.value,state.displayUnit,state.nativeUnit);
}
function renderThreshold(input,nativeValue,{nativeUnit,displayUnit}){
  const converted=convertThreshold(nativeValue,nativeUnit,displayUnit);
  input.value=converted!==nativeValue?String(Number(Number(converted).toPrecision(12))):converted;
  thresholdState.set(input,{nativeUnit,displayUnit,nativeValue,shownValue:input.value});
  const unitLabel=input.labels?.[0]?.querySelector(".threshold-unit");
  if(unitLabel)unitLabel.textContent=displayUnit?` (${displayUnit})`:"";
}
function colorThresholdInputs(prefix){
  return [...$(prefix+"Scale").querySelectorAll('input[type="number"]')];
}
function refreshThreshold(input,unit){
  const state=thresholdState.get(input);
  if(state?.nativeUnit===unit.nativeUnit&&state.displayUnit===unit.displayUnit)return;
  const nativeValue=convertThreshold(readThreshold(input),state?.nativeUnit,unit.nativeUnit);
  renderThreshold(input,nativeValue,unit);
}
function refreshWeatherThresholds(){
  colorScalePrefixes.forEach((prefix,slot)=>{
    const unit=homeAssistantThresholdUnit(slot);
    const metric=metricFields[slot];
    const preset=$(metric+"Preset").value;
    if(preset==="auto"||($("unitProfile").value!=="legacy"&&Object.hasOwn(weatherUnits.profiles,preset)))
      $(metric+"Suffix").value=unit.displayUnit;
    colorThresholdInputs(prefix).forEach(input=>refreshThreshold(input,unit));
  });
  const unit=retroThresholdUnit();
  retroThresholdIds.forEach(id=>refreshThreshold($(id),unit));
  validateRetroProgress();
}
function serializeWeatherThresholds(data){
  colorScalePrefixes.forEach(prefix=>{
    colorThresholdInputs(prefix).forEach(input=>{data[input.name]=readThreshold(input)});
  });
  retroThresholdIds.forEach(id=>{data[id]=readThreshold($(id))});
}
function normalizedColorPoint(point,fallbackColor){const value=Number(point?.value);const color=typeof point?.color==="string"&&/^#[0-9a-f]{6}$/i.test(point.color)?point.color:fallbackColor;return{value:point?.value!==""&&Number.isFinite(value)?String(value):"",color}}
function readColorScale(prefix){return[...$(prefix+"Scale").querySelectorAll(".color-point")].map(row=>({value:readThreshold(row.querySelector("input[type=number]")),color:row.querySelector("input[type=color]").value}))}
function colorScaleFallback(prefix){return prefix==="leftValueColor"?"#4ccbec":prefix==="metricAColor"?"#65c744":"#ffb843"}
function renderColorScale(prefix,points){const unit=homeAssistantThresholdUnit(colorScalePrefixes.indexOf(prefix));const fallback=colorScaleFallback(prefix);colorScales[prefix]=(Array.isArray(points)&&points.length?points:[{value:0,color:fallback}]).slice(0,10).map(point=>normalizedColorPoint(point,fallback));const container=$(prefix+"Scale");container.replaceChildren();const count=document.createElement("input");count.type="hidden";count.name=prefix+"Count";count.value=String(colorScales[prefix].length);container.appendChild(count);colorScales[prefix].forEach((point,index)=>{const row=document.createElement("div");row.className="color-point";const valueLabel=document.createElement("label");valueLabel.textContent="Hodnota";const unitLabel=document.createElement("span");unitLabel.className="threshold-unit";const value=document.createElement("input");value.type="number";value.step="any";value.required=true;value.name=prefix+"Value"+index;valueLabel.append(unitLabel,value);const colorLabel=document.createElement("label");colorLabel.textContent="Barva";const color=document.createElement("input");color.type="color";color.name=prefix+"Color"+index;color.value=point.color;colorLabel.appendChild(color);row.append(valueLabel,colorLabel);if(index>0){const remove=document.createElement("button");remove.type="button";remove.className="color-point-remove";remove.textContent="×";remove.title="Odstranit barevný bod";remove.setAttribute("aria-label","Odstranit barevný bod");remove.addEventListener("click",()=>{const current=readColorScale(prefix);current.splice(index,1);renderColorScale(prefix,current)});row.appendChild(remove)}container.appendChild(row);renderThreshold(value,point.value,unit)});document.querySelector(`[data-color-add="${prefix}"]`).disabled=colorScales[prefix].length>=10}
document.querySelectorAll("[data-color-add]").forEach(button=>button.addEventListener("click",()=>{const prefix=button.dataset.colorAdd;const current=readColorScale(prefix);if(current.length>=10)return;current.push({value:"",color:current.at(-1)?.color||colorScaleFallback(prefix)});renderColorScale(prefix,current);$(prefix+"Scale").querySelector(".color-point:last-child input[type=number]").focus()}));
function updateWeatherIconControls(){const mode=$("weatherIconMode").value||"static-monochrome";const style=mode.endsWith("-flat")?"flat":mode.endsWith("-line")?"line":"monochrome";$("meteoconsLink").href=`https://meteocons.com/icons/?style=${style}`}
function updateSecondEffectControls(){$("secondEffectSettings").classList.toggle("hidden",$("secondEffect").value==="off")}
function updateWebPasswordControls(configured){webPasswordConfigured=!!configured;$("setWebPassword").classList.toggle("hidden",webPasswordConfigured);$("changeWebPassword").classList.toggle("hidden",!webPasswordConfigured);$("clearWebPassword").classList.toggle("hidden",!webPasswordConfigured);$("webPasswordState").textContent=webPasswordConfigured?"— chráněné heslem":"— bez hesla";$("webPasswordState").classList.toggle("token-state",webPasswordConfigured);$("webPasswordState").classList.toggle("risk-state",!webPasswordConfigured);$("webPassword").placeholder=webPasswordConfigured?"Zadejte nové heslo":"6–20 znaků"}
async function submitWebPassword(action){const password=$("webPassword").value;if(action!=="clear"&&(Array.from(password).length<6||Array.from(password).length>20)){$("webPasswordFeedback").className="hint feedback error";$("webPasswordFeedback").textContent="Heslo musí mít 6 až 20 znaků.";$("webPassword").focus();return}const buttons=[$("setWebPassword"),$("changeWebPassword"),$("clearWebPassword")];buttons.forEach(button=>button.disabled=true);$("webPasswordFeedback").className="hint";$("webPasswordFeedback").textContent=action==="clear"?"Odstraňuji ochranu…":"Ukládám heslo…";try{const result=await request("/api/web-password",{action,password});updateWebPasswordControls(result.configured);$("webPassword").value="";$("webPasswordFeedback").className="hint token-state";$("webPasswordFeedback").textContent=result.configured?"Heslo bylo bezpečně uloženo.":"Ochrana heslem byla vypnutá."}catch(error){$("webPasswordFeedback").className="hint feedback error";$("webPasswordFeedback").textContent=error.message}finally{buttons.forEach(button=>button.disabled=false)}}
function formatSunTime(timestamp,offset){if(!timestamp)return null;try{return new Intl.DateTimeFormat("cs-CZ",{hour:"2-digit",minute:"2-digit",timeZone:$("timeZone").value||"Europe/Prague"}).format(new Date((timestamp+Number(offset)*60)*1000))}catch{return null}}
function updateAutomaticDayNightControls(){const enabled=$("automaticDayNight").checked;$("automaticDayNightSettings").classList.toggle("hidden",!enabled);const sourceOpen=$("dataSource").value==="open-meteo";$("sunEntity").closest("div").classList.toggle("hidden",sourceOpen);$("dayNightLightEntity").closest("div").classList.toggle("hidden",sourceOpen);$("automaticDayNightHint").textContent=sourceOpen?"Podle východu a západu slunce pro zvolené město":"Podle vybrané entity slunce";if(!enabled)return;const sunrise=formatSunTime(sunTimes.sunrise,$("sunriseOffsetMinutes").value);const sunset=formatSunTime(sunTimes.sunset,$("sunsetOffsetMinutes").value);$("sunTransitionTimes").textContent=sunrise&&sunset?`Denní režim od ${sunrise} · Noční režim od ${sunset}`:"Časy přechodů zatím nejsou načtené."}
function updateAutomaticRadarRotationControls(){$("automaticRadarRotationSettings").classList.toggle("hidden",!$("automaticRadarRotation").checked)}
function renderAlarms(alarms){
 const list=$("alarmList");list.replaceChildren();
 const values=Array.isArray(alarms)?alarms:[];
 values.forEach(alarm=>{
  const row=document.createElement("div");row.className="alarm-row";
  row.innerHTML='<div class="alarm-row-head"><label><input class="alarm-enabled" type="checkbox"> <span>'+tr("Zapnuto")+'</span></label><input class="alarm-time" type="time" required aria-label="'+tr("Čas budíku")+'"><button type="button" class="alarm-remove">'+tr("Odstranit")+'</button></div><div class="alarm-days"></div>';
  row.querySelector('.alarm-enabled').checked=alarm.enabled!==false;
  row.querySelector('.alarm-time').value=String(Math.floor(alarm.minute/60)).padStart(2,'0')+':'+String(alarm.minute%60).padStart(2,'0');
  ["Po","Út","St","Čt","Pá","So","Ne"].forEach((day,i)=>{const label=document.createElement('label');const input=document.createElement('input');input.type='checkbox';input.dataset.day=i;input.checked=!!(alarm.days&(1<<i));label.append(input,document.createTextNode(tr(day)));row.querySelector('.alarm-days').append(label)});
  const validate=()=>{row.querySelector('.alarm-time').setCustomValidity(row.querySelector('.alarm-days input:checked')?'':tr("Vyberte alespoň jeden den."))};row.addEventListener('change',validate);validate();
  row.querySelector('.alarm-remove').onclick=()=>{row.remove();$("addAlarm").disabled=false;$("configForm").dispatchEvent(new Event('input',{bubbles:true}))};list.append(row);
 });$("addAlarm").disabled=values.length>=12;
}
function readAlarms(){return [...$("alarmList").children].map(row=>{const parts=row.querySelector('.alarm-time').value.split(':').map(Number);return {minute:parts[0]*60+parts[1],days:[...row.querySelectorAll('.alarm-days input:checked')].reduce((mask,input)=>mask|(1<<Number(input.dataset.day)),0),enabled:row.querySelector('.alarm-enabled').checked}})}
$("configForm").addEventListener("invalid",event=>{if(event.target.closest("#alarmList"))setActiveTab("alarms")},true);
$("addAlarm").onclick=()=>{for(const input of $("alarmList").querySelectorAll("input[type=time]"))if(!input.reportValidity())return;const alarms=readAlarms();if(alarms.length>=12)return;alarms.push({minute:420,days:31,enabled:true});renderAlarms(alarms);$("configForm").dispatchEvent(new Event('input',{bubbles:true}))};
let alarmToggleWork=null;
$("alarmsEnabled").addEventListener("change",()=>{
 const toggle=$("alarmsEnabled"),enabled=toggle.checked,feedback=$("alarmToggleFeedback");
 toggle.disabled=true;feedback.className="hint";feedback.textContent=tr("Ukládám…");
 alarmToggleWork=(async()=>{try{
  const result=await request("/api/alarms/enabled",{enabled:enabled?"1":"0"});
  toggle.checked=result.alarmsEnabled;$("alarmNext").textContent=result.alarmNext||"";
  feedback.className="hint feedback success";feedback.textContent=tr("Zapnutí a vypnutí se ukládá ihned.");
 }catch(error){toggle.checked=!enabled;feedback.className="hint feedback error";feedback.textContent=error.message;
 }finally{toggle.disabled=false;alarmToggleWork=null}})();
});
function applyConfig(config){if(config.weatherUnits)weatherUnits=config.weatherUnits;renderAlarms(config.alarms);$("alarmsEnabled").checked=config.alarmsEnabled!==false;$("alarmNext").textContent=config.alarmNext||"";$("retroProgressSegments").value=String(config.retroProgressSegments??10);$("retroProgressSegmentsValue").textContent=$("retroProgressSegments").value;$("retroProgressSource").value=String(config.retroProgressSource??4);$("retroLeftSource").value=String(config.retroLeftSource??2);$("retroRightSource").value=String(config.retroRightSource??3);$("retroMetricADigits").value=String(config.retroMetricADigits??3);$("retroMetricBDigits").value=String(config.retroMetricBDigits??4);$("retroBackgroundColor").value=config.activeRetroBackgroundColor||config.retroBackgroundColor||"#b7c1a5";$("retroForegroundColor").value=config.activeRetroForegroundColor||config.retroForegroundColor||"#20261c";$("animatedScreenTransitions").checked=config.animatedScreenTransitions!==false;formInputDirty=config.digitalPreviewActive===true;radarPreviewDirty=false;appearancePreviewDirty=false;setLocationTimeZone(config.timeZone);applyAppearanceState(config);$("dataSource").value=config.dataSource||"open-meteo";$("openMeteoCity").value=config.openMeteoCity||"Brno";$("openMeteoLatitude").value=String(config.openMeteoLatitude??49.1951);$("openMeteoLongitude").value=String(config.openMeteoLongitude??16.6068);$("radarMode").value=config.radarMode??"auto";$("radarPolishProduct").value=config.radarPolishProduct??"cmax";$("configForm").elements.namedItem("radarPalette").value=String(config.radarPalette??0);$("radarLegend").value=String(config.radarLegend??0);stagedRadarRadiusKm=null;savedRadarView=radarViewKey();applyRadarRangeState(config);$("radarSource").value=String(config.radarSource??0);$("radarFrameCount").value=String(config.radarFrameCount??6);$("radarPauseSeconds").value=String(config.radarPauseSeconds??5);setRange("radarMapOpacity",config.radarMapOpacity??100);$("radarHatching").checked=config.radarHatching===true;renderOpenMeteoSlots(config.openMeteoSlots);$("openMeteoFeedback").textContent=`Vybraná lokalita: ${config.openMeteoCity||"Brno"}`;$("haUrl").value=config.homeAssistantUrl||"";$("tokenState").textContent=config.tokenConfigured?"Token je uložen":"Token není součástí zálohy";$("haToken").placeholder=config.tokenConfigured?"Zadejte pouze při změně":"Zadejte token";$("weatherEntity").value=config.weatherEntityId||"";$("forecastTemperatureEntity").value=config.forecastTemperatureEntityId||"";$("sunEntity").value=config.sunEntityId||"";$("sunriseOffsetMinutes").value=String(config.sunriseOffsetMinutes??0);$("sunsetOffsetMinutes").value=String(config.sunsetOffsetMinutes??config.sunOffsetMinutes??0);$("nightVisualMode").value=config.nightVisualMode||"red";sunTimes.sunrise=Number(config.nextSunriseTimestamp)||0;sunTimes.sunset=Number(config.nextSunsetTimestamp)||0;$("weatherIconMode").value=config.animatedWeatherIcons===false?"static-monochrome":`animated-${config.weatherIconStyle||"monochrome"}`;updateWeatherIconControls();setSide("left",config.leftSide);setSide("right",config.rightSide);setMetric("metricA",config.metricA);setMetric("metricB",config.metricB);setHomeAssistantUnits(config);renderColorScale("leftValueColor",config.leftValueColorScale||[{value:0,color:config.leftSide?.color||"#4ccbec"}]);renderColorScale("rightValueColor",config.rightValueColorScale||[{value:0,color:config.rightSide?.color||"#ffb843"}]);renderColorScale("metricAColor",config.metricAColorScale);renderColorScale("metricBColor",config.metricBColorScale);setRange("dayBrightness",config.dayBrightness);setRange("nightBrightness",config.nightBrightness);$("automaticDayNight").checked=config.automaticDayNight;$("automaticRadarRotation").checked=config.automaticRadarRotation===true;$("clockDisplaySeconds").value=String(config.clockDisplaySeconds??120);$("radarDisplaySeconds").value=String(config.radarDisplaySeconds??20);$("forecastDisplaySeconds").value=String(config.forecastDisplaySeconds??20);updateAutomaticRadarRotationControls();$("automaticFirmwareUpdate").checked=config.automaticFirmwareUpdate;$("firmwareUpdateTime").value=config.firmwareUpdateTime||"04:10";updateFirmwareTimeControls();$("webMode").value=config.webMode||"always";$("timeFont").value=config.timeFont||"barlow";$("timeColor").value=config.timeColor||"#f6f6f6";$("timeColonEffect").value=config.timeColonEffect||(config.blinkingTimeColon?"fade":"steady");$("showLeadingHourZero").checked=config.showLeadingHourZero!==false;$("dateFormat").value=config.dateFormat||"weekday-day-month";$("dateColor").value=config.dateColor||"#b5b5b5";$("leftWeatherIconColor").value=config.leftWeatherIconColor||"#ffffff";$("rightWeatherIconColor").value=config.rightWeatherIconColor||"#ffffff";$("secondEffect").value=config.secondRingEnabled===false?"off":config.secondEffect||"dots";updateSecondEffectControls();$("secondRingBackgroundDotSize").value=String(config.secondRingBackgroundDotSize??3);$("secondDotSize").value=String(config.secondDotSize??3);$("secondRingBackgroundColor").value=config.secondRingBackgroundColor||"#ffffff";$("secondRingBackgroundBrightness").value=String(config.secondRingBackgroundBrightness??0);$("secondRingBackgroundBrightnessValue").textContent=String(config.secondRingBackgroundBrightness??0);$("secondDotColor").value=config.secondDotColor||"#ffffff";$("secondDotBrightness").value=String(config.secondDotBrightness??175);$("secondDotBrightnessValue").textContent=String(config.secondDotBrightness??175);const progressUnit=retroThresholdUnit();renderThreshold($("retroProgressMin"),String(config.retroProgressMin??0),progressUnit);renderThreshold($("retroProgressMax"),String(config.retroProgressMax??100),progressUnit);updateDataSource()}
function countryForConfig(config){return config.openMeteoCountry||"CZ"}
let supportedBackupSchemas=[];
function applyCompleteConfig(config){notificationApiUrl=config.controlSecret?`${location.origin}/api/control/${config.controlSecret}/notification`:"";if(Array.isArray(config.supportedBackupSchemas))supportedBackupSchemas=config.supportedBackupSchemas;const country=countryForConfig(config);$("openMeteoCountry").value=country;applyConfig(config);tmepKeyConfigured=config.tmepKeyConfigured===true;$("tmepExportUrl").value="";$("tmepKeyState").textContent=tmepKeyConfigured?"Exportní URL je uložená":"Exportní URL zatím není uložená";$("tmepExportUrl").placeholder=tmepKeyConfigured?"Vložte pouze při změně":"Vložte celý exportní odkaz z TMEP.cz";$("removeTmep").classList.toggle("hidden",!tmepKeyConfigured);if(tmepKeyConfigured&&config.dataSource!=="home-assistant")setTimeout(()=>refreshTmepCatalogForSelection(),0);updateRadarAvailability();applyDeviceLanguage(config.language||"cs");$("dayNightLightEntity").value=config.dayNightLightEntityId||"";$("controlApiBase").value=config.controlSecret?`${location.origin}/api/control/${config.controlSecret}`:"Secret se nepodařilo načíst";updateWebPasswordControls(config.webPasswordConfigured)}
async function fetchConfig(){let lastError;for(let attempt=0;attempt<4;attempt++){try{return await request("/api/config")}catch(error){lastError=error;if(error.status>=400&&error.status<500)throw error;if(attempt<3)await new Promise(resolve=>setTimeout(resolve,500*(attempt+1)))}}throw lastError}
async function loadConfig(){const config=await fetchConfig();applyCompleteConfig(config);return config}
async function reloadConfigAfterSave(id){const config=await fetchConfig();if(config.saveConfirmationId!==id)throw new Error(tr("Uložení nebylo potvrzeno. Zadané hodnoty zůstávají ve formuláři."));applyCompleteConfig(config);return config}

const formatDiagnosticBytes=value=>{const number=Number(value)||0;if(number>=1048576)return(number/1048576).toFixed(1)+" MB";if(number>=1024)return Math.round(number/1024)+" kB";return number+" B"};
async function loadDiagnosticSummary(){try{const data=await request("/api/diagnostics?summary=1");const memory=data.currentMemory||{};$("diagnosticsCpu").textContent=(data.cpuFrequencyMHz||0)+" MHz";$("diagnosticsRam").textContent=formatDiagnosticBytes(memory.internalFree);$("diagnosticsPsram").textContent=formatDiagnosticBytes(memory.psramFree)}catch(error){$("diagnosticsCpu").textContent="Nedostupné";$("diagnosticsRam").textContent="—";$("diagnosticsPsram").textContent="—"}}
function applyFirmwareStatus(status){$("currentFirmwareVersion").textContent=status.currentVersion||"—";$("serverFirmwareVersion").textContent=status.serverVersion||"Nezkontrolováno";const progress=status.totalBytes&&status.busy?` (${Math.floor(100*status.downloadedBytes/status.totalBytes)} %)` :"";$("firmwareFeedback").textContent=(status.message||"")+progress;$("firmwareFeedback").className="hint firmware-progress"+(status.state==="failed"?" feedback error":status.state==="current"||status.state==="available"?" token-state":"");const canInstall=status.updateAvailable&&status.installationSupported;$("checkFirmware").disabled=status.busy;$("installFirmware").disabled=status.busy;$("checkFirmware").classList.toggle("hidden",canInstall);$("installFirmware").classList.toggle("hidden",!canInstall)}
async function loadFirmwareStatus(){let lastError;for(let attempt=0;attempt<3;attempt++){try{const status=await request("/api/update-status");applyFirmwareStatus(status);if(status.busy)setTimeout(()=>loadFirmwareStatus().catch(()=>{}),1000);return status}catch(error){lastError=error;if(attempt<2)await new Promise(resolve=>setTimeout(resolve,250*(attempt+1)))}}throw lastError}
function connectionData(){return{haUrl:$("haUrl").value.trim(),haToken:$("haToken").value,haEntity:$("weatherEntity").value.trim()}}
$("testConnection").addEventListener("click",async()=>{const button=$("testConnection");button.disabled=true;$("haFeedback").className="hint";$("haFeedback").textContent="Ověřuji spojení…";try{await request("/api/ha/test",connectionData());$("haFeedback").className="hint token-state";$("haFeedback").textContent="Spojení s Home Assistantem je v pořádku."}catch(error){$("haFeedback").className="hint feedback error";$("haFeedback").textContent=error.message}finally{button.disabled=false}});
$("testTmep").addEventListener("click",()=>loadTmepCatalog(false));
document.querySelectorAll("[data-tab]").forEach(button=>{button.addEventListener("click",()=>setActiveTab(button.dataset.tab));button.addEventListener("keydown",event=>{if(!["ArrowLeft","ArrowRight","Home","End"].includes(event.key))return;event.preventDefault();const tabs=[...document.querySelectorAll("[data-tab]:not(.hidden)")];const current=tabs.indexOf(button);const next=event.key==="Home"?0:event.key==="End"?tabs.length-1:(current+(event.key==="ArrowRight"?1:-1)+tabs.length)%tabs.length;setActiveTab(tabs[next].dataset.tab,true)})});
$("radarMode").addEventListener("change",updateRadarAvailability);
$("radarPolishProduct").addEventListener("change",updateRadarAvailability);
document.querySelectorAll("[data-radar-radius]").forEach(button=>button.addEventListener("click",()=>previewRadarRange(Number(button.dataset.radarRadius))));
document.addEventListener("visibilitychange",()=>{if(!document.hidden&&activeTab==="radar")refreshRadarRangeState(true);scheduleRadarStatePoll()});
$("dataSource").addEventListener("change",()=>{updateDataSource();if($("dataSource").value==="open-meteo"&&tmepKeyConfigured&&!tmepSensors.length)refreshTmepCatalogForSelection()});
document.querySelectorAll("[data-device-language]").forEach(button=>button.addEventListener("click",()=>saveDeviceLanguage(button.dataset.deviceLanguage)));
$("openMeteoCity").addEventListener("input",()=>{setLocationTimeZone("");$("openMeteoLatitude").value="";$("openMeteoLongitude").value="";$("openMeteoCountry").value="";updateRadarAvailability();$("openMeteoLocationResults").replaceChildren();$("openMeteoLocationResults").classList.add("hidden");$("openMeteoFeedback").className="hint";$("openMeteoFeedback").textContent="Po změně názvu město znovu vyhledejte."});
$("openMeteoCity").addEventListener("keydown",event=>{if(event.key!=="Enter"||event.isComposing)return;event.preventDefault();if(!$("findOpenMeteoCity").disabled)$("findOpenMeteoCity").click()});
$("findOpenMeteoCity").addEventListener("click",async()=>{setLocationTimeZone("");const button=$("findOpenMeteoCity");button.disabled=true;$("openMeteoLatitude").value="";$("openMeteoLongitude").value="";$("openMeteoLocationResults").replaceChildren();$("openMeteoLocationResults").classList.add("hidden");$("openMeteoFeedback").className="hint";$("openMeteoFeedback").textContent="Vyhledávám město…";try{const query=$("openMeteoCity").value.split(/[·,]/)[0].trim();const response=await request("/api/open-meteo/location",{city:query});const locations=Array.isArray(response.data?.results)?response.data.results.filter(location=>Number.isFinite(location.latitude)&&Number.isFinite(location.longitude)&&typeof location.timezone==="string"&&location.timezone.length>0):[];if(!locations.length)throw new Error("Město nebylo nalezeno.");renderOpenMeteoLocations(locations);$("openMeteoFeedback").className="hint token-state";$("openMeteoFeedback").textContent=locations.length===1?`Vybraná lokalita: ${locationLabel(locations[0])}`:"Vyberte správnou lokalitu ze seznamu."}catch(error){$("openMeteoFeedback").className="hint feedback error";$("openMeteoFeedback").textContent=error.message}finally{button.disabled=false}});
$("weatherIconMode").addEventListener("change",updateWeatherIconControls);
$("monochromeWeatherIconColor").addEventListener("change",previewClockAppearance);
document.querySelectorAll('input[name="clockStyle"]').forEach(input=>input.addEventListener("change",()=>{updateClockStyleControls();previewClockAppearance()}));
$("retroBackgroundColor").addEventListener("change",previewClockAppearance);
$("retroForegroundColor").addEventListener("change",previewClockAppearance);
["retroLeftSource","retroRightSource"].forEach(id=>$(id).addEventListener("change",updateRetroValueControls));
$("retroProgressSegments").addEventListener("change",previewClockAppearance);
$("retroProgressSegments").addEventListener("input",()=>$("retroProgressSegmentsValue").textContent=$("retroProgressSegments").value);
$("retroWeatherRaster").addEventListener("change",previewClockAppearance);
$("retroFixedWeekday").addEventListener("change",previewClockAppearance);
$("retroDateFormat").addEventListener("change",previewClockAppearance);
$("use12HourFormat").addEventListener("change",previewClockAppearance);
$("unitProfile").addEventListener("change",()=>{refreshWeatherThresholds();queuePreview("/api/clock-appearance/preview",{compact:"1",unitProfile:$("unitProfile").value},"unit-profile")});
$("decimalSeparator").addEventListener("change",()=>{
  queuePreview("/api/clock-appearance/preview",{compact:"1",decimalSeparator:$("decimalSeparator").value},"decimal-separator");
});
$("retroProgressSource").addEventListener("change",refreshWeatherThresholds);
["haUrl",...metricFields.map(prefix=>prefix+"Entity")].forEach(id=>$(id).addEventListener("change",refreshWeatherThresholds));
function validateRetroProgress(){const low=Number($("retroProgressMin").value),high=Number($("retroProgressMax").value);$("retroProgressMax").setCustomValidity(Number.isFinite(low)&&Number.isFinite(high)&&low<high?"":"Maximum musí být větší než minimum.")}
["retroProgressMin","retroProgressMax"].forEach(id=>$(id).addEventListener("input",validateRetroProgress));
$("retroGhostOpacity").addEventListener("input",()=>setRange("retroGhostOpacity",$("retroGhostOpacity").value));
$("retroGhostOpacity").addEventListener("change",previewClockAppearance);
$("analogToneColor").addEventListener("change",previewClockAppearance);
$("analogBackgroundColor").addEventListener("change",previewClockAppearance);
$("analogHandToneColor").addEventListener("change",previewClockAppearance);
$("analogCardinalAccentColor").addEventListener("change",previewClockAppearance);
$("analogCardinalAccentsEnabled").addEventListener("change",previewClockAppearance);
$("analogTintedDialEnabled").addEventListener("change",previewClockAppearance);
$("analogTintedHandsEnabled").addEventListener("change",previewClockAppearance);
$("analogTintedDialEnabled").addEventListener("input",event=>event.stopPropagation());
$("analogTintedHandsEnabled").addEventListener("input",event=>event.stopPropagation());
$("analogOutlineHandsEnabled").addEventListener("change",previewClockAppearance);
$("analogOutlineHandsEnabled").addEventListener("input",event=>event.stopPropagation());
$("analogMonochromeValuesEnabled").addEventListener("change",previewClockAppearance);
$("analogMonochromeValuesEnabled").addEventListener("input",event=>event.stopPropagation());
$("analogValuesAboveHandsEnabled").addEventListener("change",previewAnalogValuesAboveHands);
$("analogValuesAboveHandsEnabled").addEventListener("input",event=>event.stopPropagation());
$("analogDateFormat").addEventListener("change",previewClockAppearance);
$("analogDateColor").addEventListener("change",previewClockAppearance);
$("digitalDividerColor").addEventListener("change",previewClockAppearance);
digitalPreviewFields.forEach(id=>$(id).addEventListener("input",previewDigitalAppearance));
$("secondEffect").addEventListener("change",updateSecondEffectControls);
$("automaticDayNight").addEventListener("change",updateAutomaticDayNightControls);["sunriseOffsetMinutes","sunsetOffsetMinutes"].forEach(id=>$(id).addEventListener("change",updateAutomaticDayNightControls));
function updateFirmwareTimeControls(){$("firmwareUpdateTimeControl").classList.toggle("hidden",!$("automaticFirmwareUpdate").checked);$("firmwareUpdateTime").disabled=!$("automaticFirmwareUpdate").checked}
$("automaticFirmwareUpdate").addEventListener("change",updateFirmwareTimeControls);
$("automaticRadarRotation").addEventListener("change",updateAutomaticRadarRotationControls);
document.querySelectorAll(".metric").forEach(section=>{
  const prefix=section.dataset.prefix;
  $(prefix+"Preset").addEventListener("change",()=>{
    updateMetric(prefix,true);
    refreshWeatherThresholds();
    refreshHomeAssistantThresholdUnits();
  });
  $(prefix+"Suffix").addEventListener("change",()=>{
    refreshWeatherThresholds();
    refreshHomeAssistantThresholdUnits();
  });
});
["dayBrightness","nightBrightness","radarMapOpacity"].forEach(id=>$(id).addEventListener("input",()=>$(id+"Value").textContent=$(id).value+" %"));
$("secondRingBackgroundBrightness").addEventListener("input",()=>$("secondRingBackgroundBrightnessValue").textContent=$("secondRingBackgroundBrightness").value);
$("secondDotBrightness").addEventListener("input",()=>$("secondDotBrightnessValue").textContent=$("secondDotBrightness").value);
$("setWebPassword").addEventListener("click",()=>submitWebPassword("set"));$("changeWebPassword").addEventListener("click",()=>submitWebPassword("change"));$("clearWebPassword").addEventListener("click",()=>{if(confirmTranslated("Opravdu odstranit heslo webového nastavení?"))submitWebPassword("clear")});
$("removeTmep").addEventListener("click",()=>{if(confirmTranslated("Opravdu odebrat TMEP.cz a smazat uloženou exportní URL?"))removeTmep()});
function upgradedImportedSide(side,current){if(!side)return current;if(typeof side.custom==="boolean")return side;return{...side,custom:true,preset:"custom",entityId:side.entityId||side.temperatureEntityId||"",suffix:"°C",decimals:1}}
function upgradedImportedSideScale(scale,side,fallback){return Array.isArray(scale)&&scale.length?scale:[{value:0,color:side?.color||fallback}]}
let settingsSaving=false;
let backupImporting=false,backupRunning=false,backupFileText="",backupBundle=null,backupLegacy=null,backupFileCompatible=false;
const backupPendingKey="waveshare-backup-pending";
function backupMessage(text,error=false){$("backupFeedback").textContent=tr(text);$("backupFeedback").className="backup-feedback"+(error?" feedback error":"")}
function backupPasswordValid(value){return Array.from(value).length>=8&&Array.from(value).length<=128&&new TextEncoder().encode(value).length<=256&&!/[\u0000-\u001f\u007f]/.test(value)}
function updateBackupControls(){const legacy=backupImporting&&backupLegacy;const valid=legacy||backupPasswordValid($("backupPassword").value);$("backupSubmit").disabled=backupRunning||!valid||(backupImporting?!backupFileCompatible:$("backupPassword").value!==$("backupPasswordConfirm").value);$("backupPasswordSection").classList.toggle("hidden",!!legacy);$("backupShowSection").classList.toggle("hidden",!!legacy);$("backupPassword").required=!legacy;$("backupPasswordConfirm").required=!backupImporting;$("backupConfirmSection").classList.toggle("hidden",backupImporting)}
function setBackupRunning(running){backupRunning=running;$("backupProgress").classList.toggle("hidden",!running);["backupPassword","backupPasswordConfirm","backupDrop","backupShowPassword","backupCancel"].forEach(id=>$(id).disabled=running);$("exportConfig").disabled=running;$("importConfig").disabled=running;updateBackupControls()}
function openBackupDialog(importing){if(settingsSaving||backupRunning)return;backupImporting=importing;backupFileText="";backupBundle=null;backupLegacy=null;backupFileCompatible=false;$("backupForm").reset();$("backupPassword").type="password";$("backupPasswordConfirm").type="password";$("backupFileName").textContent="";$("backupMetadata").textContent="";$("backupMetadata").classList.add("hidden");$("backupFileSection").classList.toggle("hidden",!importing);$("backupTitle").textContent=tr(importing?"Importovat zálohu":"Exportovat zálohu");$("backupSubmit").textContent=tr(importing?"Importovat":"Exportovat");$("backupSubmit").classList.remove("hidden");$("backupOpenSettings").classList.add("hidden");$("backupCancel").textContent=tr("Zrušit");backupMessage(importing?"Soubor se zkontroluje před změnou nastavení.":"Exportuje se uložené nastavení. Neuložené změny nejprve uložte.");setBackupRunning(false);$("backupDialog").showModal();(importing?$("backupDrop"):$("backupPassword")).focus()}
function compareFirmwareVersions(a,b){const parse=s=>String(s).match(/^(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?:-([0-9A-Za-z.-]+))?(?:\+[0-9A-Za-z.-]+)?$/);a=parse(a);b=parse(b);if(!a||!b)return null;const numeric=(x,y)=>x.length===y.length?(x===y?0:x>y?1:-1):x.length>y.length?1:-1;for(let i=1;i<=3;i++){const c=numeric(a[i],b[i]);if(c)return c}if(!a[4]||!b[4])return a[4]===b[4]?0:a[4]?-1:1;const x=a[4].split("."),y=b[4].split(".");for(let i=0;i<Math.max(x.length,y.length);i++){if(x[i]===undefined||y[i]===undefined)return x[i]===undefined?-1:1;if(x[i]===y[i])continue;const xn=/^\d+$/.test(x[i]),yn=/^\d+$/.test(y[i]);return xn&&yn?numeric(x[i],y[i]):xn!==yn?(xn?-1:1):x[i]>y[i]?1:-1}return 0}
let backupFileSelection=0;
async function selectBackupFile(file){if(!file||backupRunning)return;const selection=++backupFileSelection;backupFileText="";backupBundle=null;backupLegacy=null;backupFileCompatible=false;$("backupMetadata").classList.add("hidden");$("backupFileName").textContent=file.name;updateBackupControls();try{if(file.size>1048576)throw new Error(tr("Soubor zálohy je příliš velký"));let text=await file.text();if(selection!==backupFileSelection)return;if(text.startsWith('{"format":"waveshare-hodiny-bundle"')){const bundle=JSON.parse(text);const image=bundle.image;if(bundle.version!==2||typeof bundle.settings!=="string"||bundle.settings.length>=10000||!image||!/^([0-9a-f]{56})$/.test(image.header)||![0,460800].includes(image.bytes)||!Array.isArray(image.parts)||image.parts.length!==Math.max(1,Math.ceil(image.bytes/4096)))throw new Error(tr("Formát zálohy není podporovaný."));for(let i=0;i<image.parts.length;i++){const part=image.parts[i];const length=Math.min(4096,image.bytes-i*4096)+(i===image.parts.length-1?16:0);if(typeof part!=="string"||part.length!==4*Math.ceil(length/3)||!/^[A-Za-z0-9+/]*={0,2}$/.test(part)||atob(part).length!==length)throw new Error(tr("Formát zálohy není podporovaný."))}backupBundle=bundle;text=bundle.settings}const newline=text.indexOf("\n");let header;try{header=JSON.parse(newline>=0?text.slice(0,newline):text)}catch{header=JSON.parse(text)}if(header?.format==="waveshare-hodiny-settings"){const legacy=JSON.parse(text);if(legacy.version!==2||!legacy.config?.leftSide||!legacy.config?.rightSide||!legacy.config?.metricA||!legacy.config?.metricB||!Array.isArray(legacy.config.metricAColorScale)||!Array.isArray(legacy.config.metricBColorScale))throw new Error(tr("Soubor není platná záloha Waveshare Hodiny"));backupLegacy=legacy;backupFileCompatible=true;backupMessage("Starší nešifrovaná záloha: neobsahuje přístupové údaje. Po obnově může být nutné je doplnit.")}else{if(header?.format!=="waveshare-hodiny-encrypted"||header.project!=="waveshare-hodiny"||header.version!==1||header.settingsSchema!==1||text.length>=10000||newline<0)throw new Error(tr("Formát zálohy není podporovaný."));const schema=Number(header.configSchema);backupFileCompatible=Number.isInteger(schema)&&supportedBackupSchemas.includes(schema);backupFileText=text;$("backupMetadata").textContent=[tr("Firmware zálohy")+": "+String(header.firmwareVersion),tr("Aktuální firmware")+": "+$("currentFirmwareVersion").textContent,tr("Schéma konfigurace")+": "+String(schema),tr("Vytvořeno")+": "+(header.createdAt?new Date(header.createdAt*1000).toLocaleString():tr("Čas nebyl synchronizovaný"))].join("\n");$("backupMetadata").classList.remove("hidden");backupMessage(backupFileCompatible?(compareFirmwareVersions(header.firmwareVersion,$("currentFirmwareVersion").textContent)>0?"Záloha pochází z novějšího firmware. Obnova je možná pouze při podporovaném schématu.":"Hlavička je čitelná. Pravost a celý obsah ověří hodiny pomocí hesla."):"Schéma zálohy není podporované. Použijte kompatibilní firmware.",!backupFileCompatible)}}catch(error){backupMessage(error.message,true)}updateBackupControls()}
async function waitBackup(id,importing,allowUpload=false){const deadline=Date.now()+180000;while(Date.now()<deadline){await new Promise(resolve=>setTimeout(resolve,300));try{const status=await request("/api/backup/status?id="+encodeURIComponent(id));if(status.state==="ready"&&!importing)return status;if(status.state==="upload"){if(allowUpload)return status;throw Object.assign(new Error(tr("Přenos zálohy byl přerušen. Spusťte obnovu znovu.")),{status:400})}if(status.state==="committed"&&status.id===id){if(!status.restarting)return status;backupMessage("Nastavení je uložené. Čekám na restart a ověření obnovy…")}else backupMessage(importing?"Dešifruji a kontroluji zálohu…":"Šifruji zálohu…")}catch(error){if(error.status===400||error.status===403)throw error}}throw new Error(tr("Výsledek operace zatím není potvrzen. Obnovte stránku pro opětovné ověření; import neopakujte."))}
function backupCompleted(status){backupMessage(status.webMode==="disabled"?"Obnova je ověřená. Web byl podle zálohy vypnut; povolte jej na displeji hodin.":"Obnova je dokončená a ověřená po restartu. Wi-Fi zůstala beze změny.");$("backupSubmit").classList.add("hidden");$("backupOpenSettings").classList.toggle("hidden",status.webMode==="disabled");$("backupCancel").textContent=tr("Zavřít")}
async function importLegacyBackup(backup){const current=await fetchConfig();applyCompleteConfig({...backup.config,leftSide:upgradedImportedSide(backup.config.leftSide,current.leftSide),rightSide:upgradedImportedSide(backup.config.rightSide,current.rightSide),leftValueColorScale:upgradedImportedSideScale(backup.config.leftValueColorScale,backup.config.leftSide,"#4ccbec"),rightValueColorScale:upgradedImportedSideScale(backup.config.rightValueColorScale,backup.config.rightSide,"#ffb843"),clockStyle:backup.config.clockStyle??"digital",analogToneColor:backup.config.analogToneColor??"#00d6ff",analogBackgroundColor:backup.config.analogBackgroundColor??"#000a14",analogHandToneColor:backup.config.analogHandToneColor??"#00d6ff",analogCardinalAccentColor:backup.config.analogCardinalAccentColor??"#ffab00",analogDateFormat:backup.config.analogDateFormat??"weekday-day-month",analogDateColor:backup.config.analogDateColor??"#b5b5b5",analogCardinalAccentsEnabled:backup.config.analogCardinalAccentsEnabled??true,analogTintedDialEnabled:backup.config.analogTintedDialEnabled??false,analogTintedHandsEnabled:backup.config.analogTintedHandsEnabled??false,analogOutlineHandsEnabled:backup.config.analogOutlineHandsEnabled??false,analogMonochromeValuesEnabled:backup.config.analogMonochromeValuesEnabled??false,analogValuesAboveHandsEnabled:backup.config.analogValuesAboveHandsEnabled??false,monochromeWeatherIconColor:backup.config.monochromeWeatherIconColor??"#ffffff",tokenConfigured:current.tokenConfigured,tmepKeyConfigured:current.tmepKeyConfigured,webPasswordConfigured:current.webPasswordConfigured,controlSecret:current.controlSecret,webMode:backup.config.webMode??"always"});$("haToken").value="";if(!$("configForm").reportValidity())throw new Error(tr("Záloha obsahuje neplatné nastavení. Nic nebylo změněno."));await saveConfiguration();backupMessage("Starší záloha byla obnovena. Přístupové údaje případně doplňte v nastavení.");$("backupSubmit").classList.add("hidden");$("backupCancel").textContent=tr("Zavřít")}
async function transferBackupImage(id,image,importing){
  const hasImage=image.bytes>0;
  const count=Math.max(1,Math.ceil(image.bytes/4096));
  const progress=$("backupProgress");
  progress.max=100;
  if(!hasImage){
    progress.removeAttribute("value");
    backupMessage(importing?"Ověřuji zálohu…":"Dokončuji zálohu…");
  }
  for(let index=0;index<count;index++){
    if(hasImage){
      const percent=Math.round(index/count*100);
      progress.value=percent;
      const message=importing?"Obnovuji obrázek. Displej je dočasně vypnutý.":"Zálohuji obrázek…";
      backupMessage(tr(message)+" "+percent+" %");
    }
    const data={id,offset:String(index*4096)};
    if(importing)data.data=Array.from(atob(image.parts[index]),c=>c.charCodeAt(0).toString(16).padStart(2,"0")).join("");
    let result;
    try{
      result=await request("/api/backup/part",data);
    }catch(error){
      if(importing&&index===count-1&&!error.status){
        // The last block can commit the restore before its response reaches the browser.
        progress.removeAttribute("value");
        backupMessage("Ověřuji výsledek předchozí operace…");
        return;
      }
      throw error;
    }
    if(!importing)image.parts.push(btoa(result.data.match(/../g).map(byte=>String.fromCharCode(parseInt(byte,16))).join("")));
  }
  if(hasImage)progress.value=100;
}
async function cancelFailedBackup(id,error){
  if(id){
    try{
      await request("/api/backup/cancel",{id});
      sessionStorage.removeItem(backupPendingKey);
    }catch{
      // Keep the receipt ID when a cancellation cannot be confirmed.
    }
  }
  if(error.status===400||error.status===403)sessionStorage.removeItem(backupPendingKey);
}
$("exportConfig").addEventListener("click",()=>openBackupDialog(false));
$("importConfig").addEventListener("click",()=>openBackupDialog(true));
$("backupCancel").addEventListener("click",()=>$("backupDialog").close());
$("backupDialog").addEventListener("cancel",event=>{if(backupRunning)event.preventDefault()});
$("backupDialog").addEventListener("close",()=>{if($("backupDialog").open)return;$("backupPassword").value="";$("backupPasswordConfirm").value="";backupFileText="";backupBundle=null;backupLegacy=null});
$("backupOpenSettings").addEventListener("click",()=>location.assign("/"));
$("backupDrop").addEventListener("click",()=>$("importConfigFile").click());
$("importConfigFile").addEventListener("change",event=>{const file=event.target.files[0];event.target.value="";selectBackupFile(file)});
["dragenter","dragover"].forEach(type=>$("backupDrop").addEventListener(type,event=>{event.preventDefault();if(!backupRunning)$("backupDrop").classList.add("dragging")}));
["dragleave","drop"].forEach(type=>$("backupDrop").addEventListener(type,event=>{event.preventDefault();$("backupDrop").classList.remove("dragging");if(type==="drop")selectBackupFile(event.dataTransfer?.files[0])}));
["backupPassword","backupPasswordConfirm"].forEach(id=>$(id).addEventListener("input",updateBackupControls));
$("backupShowPassword").addEventListener("change",event=>["backupPassword","backupPasswordConfirm"].forEach(id=>$(id).type=event.target.checked?"text":"password"));
$("backupForm").addEventListener("submit",async event=>{event.preventDefault();if($("backupSubmit").disabled||backupRunning)return;setBackupRunning(true);let operationId="";try{if(backupLegacy){await importLegacyBackup(backupLegacy);return}operationId=createSaveConfirmationId();sessionStorage.setItem(backupPendingKey,JSON.stringify({id:operationId,importing:backupImporting}));const data={password:$("backupPassword").value,saveConfirmationId:operationId};if(backupImporting){data.backup=backupFileText;if(backupBundle){data.format="2";data.imageHeader=backupBundle.image.header;data.imageBytes=String(backupBundle.image.bytes)}}else data.format="2";$("backupPassword").value="";$("backupPasswordConfirm").value="";backupMessage(backupImporting?"Nahrávám zálohu…":"Připravuji šifrovanou zálohu…");try{await request(backupImporting?"/api/backup/import":"/api/backup/export",data)}catch(error){if(error.status){sessionStorage.removeItem(backupPendingKey);throw error}}finally{data.password=""}let status=await waitBackup(operationId,backupImporting,!!backupBundle);if(backupImporting&&backupBundle){await transferBackupImage(operationId,backupBundle.image,true);status=await waitBackup(operationId,true)}else if(!backupImporting&&status.imageHeader){const image={header:status.imageHeader,bytes:status.imageBytes,parts:[]};await transferBackupImage(operationId,image,false);status.download=JSON.stringify({format:"waveshare-hodiny-bundle",version:2,settings:status.file,image})}sessionStorage.removeItem(backupPendingKey);if(backupImporting)backupCompleted(status);else{const blob=new Blob([status.download||status.file],{type:"application/octet-stream"});const url=URL.createObjectURL(blob);const link=document.createElement("a");link.href=url;link.download="waveshare-hodiny-"+String(JSON.parse(status.file.split("\n",1)[0]).firmwareVersion).replace(/[^0-9A-Za-z.+-]/g,"_")+"-"+new Date().toISOString().slice(0,19).replaceAll(":","-")+".whbackup";document.body.append(link);link.click();link.remove();setTimeout(()=>URL.revokeObjectURL(url),1000);backupMessage("Šifrovaná záloha byla exportována. Heslo si uschovejte odděleně.");$("backupSubmit").classList.add("hidden");$("backupCancel").textContent=tr("Zavřít")}}catch(error){await cancelFailedBackup(operationId,error);backupMessage(error.message,true)}finally{$("backupProgress").removeAttribute("value");setBackupRunning(false)}});
async function resumeBackup(){let pending;try{pending=JSON.parse(sessionStorage.getItem(backupPendingKey))}catch{}if(!pending?.id||!/^[0-9a-f]{32}$/.test(pending.id))return;openBackupDialog(pending.importing);setBackupRunning(true);backupMessage("Ověřuji výsledek předchozí operace…");try{const status=await waitBackup(pending.id,pending.importing);sessionStorage.removeItem(backupPendingKey);if(pending.importing)backupCompleted(status);else{await request("/api/backup/cancel",{id:pending.id});backupMessage("Záloha je připravená. Export můžete zopakovat pro nové stažení.")}}catch(error){await cancelFailedBackup(pending.id,error);backupMessage(error.message,true)}finally{setBackupRunning(false)}}
$("configForm").addEventListener("input",event=>{if((event.target.id==="alarmsEnabled"||event.target.id==="unitProfile"||event.target.id==="decimalSeparator")||event.target.closest("#backgroundSection")||event.target.closest("#webPasswordSettings")||event.target.name==="clockStyle"||event.target.id==="analogToneColor"||event.target.id==="analogHandToneColor"||event.target.id==="analogBackgroundColor"||event.target.id==="analogCardinalAccentColor"||event.target.id==="analogCardinalAccentsEnabled"||event.target.id==="analogTintedDialEnabled"||event.target.id==="analogTintedHandsEnabled"||event.target.id==="analogOutlineHandsEnabled"||event.target.id==="analogMonochromeValuesEnabled"||event.target.id==="analogValuesAboveHandsEnabled"||event.target.id==="analogDateFormat"||event.target.id==="analogDateColor"||event.target.id==="monochromeWeatherIconColor")return;formInputDirty=true;updateDirtyFeedback()});
$("configForm").addEventListener("submit",()=>{$("analogMonochromeValuesStored").value=$("analogMonochromeValuesEnabled").checked?"1":"0";$("analogValuesAboveHandsStored").value=$("analogValuesAboveHandsEnabled").checked?"1":"0"});
async function saveConfiguration(){if(alarmToggleWork)await alarmToggleWork;if(settingsSaving||backgroundBusy)throw new Error(tr("Ukládání právě probíhá."));if($("dataSource").value==="home-assistant"&&$("automaticDayNight").checked&&!$("sunEntity").value.trim()){$("saveFeedback").className="feedback error";$("saveFeedback").textContent="Pro automatický režim DEN/NOC musí být vyplněna SUN entita.";setActiveTab("display");$("sunEntity").focus();throw new Error(tr("Pro automatický režim DEN/NOC musí být vyplněna SUN entita."))}settingsSaving=true;$("configForm").inert=true;await flushPreviews();const buttons=[$("saveButton"),$("headerSaveButton"),$("exportConfig"),$("importConfig")];buttons.forEach(button=>button.disabled=true);$("saveFeedback").className="feedback";$("saveFeedback").textContent="Ukládám…";$("analogMonochromeValuesStored").value=$("analogMonochromeValuesEnabled").checked?"1":"0";$("analogValuesAboveHandsStored").value=$("analogValuesAboveHandsEnabled").checked?"1":"0";const data=Object.fromEntries(new FormData($("configForm")).entries());if(data.unitProfile==="legacy")delete data.unitProfile;serializeWeatherThresholds(data);digitalPreviewFields.forEach(id=>{const control=$(id);data[id]=control.type==="checkbox"?(control.checked?"1":"0"):control.value});metricFields.forEach(prefix=>{const field=prefix+"Name";if($(prefix+"Preset").value!=="auto"&&data[field])data[field]=data[field].toLocaleUpperCase("cs-CZ")});openMeteoSlotTitles.forEach((_,index)=>{const field=`openMeteoSlot${index}Name`;data[field]=(data[field]||"").toLocaleUpperCase("cs-CZ")});data.alarms=JSON.stringify(readAlarms());data.alarmsEnabled=$("alarmsEnabled").checked?"1":"0";data.retroWeatherRaster=$("retroWeatherRaster").checked?"1":"0";data.retroFixedWeekday=$("retroFixedWeekday").checked?"1":"0";data.animatedScreenTransitions=$("animatedScreenTransitions").checked?"1":"0";data.automaticDayNight=$("automaticDayNight").checked?"1":"0";data.automaticRadarRotation=$("automaticRadarRotation").checked?"1":"0";data.radarHatching=$("radarHatching").checked?"1":"0";data.automaticFirmwareUpdate=$("automaticFirmwareUpdate").checked?"1":"0";data.analogCardinalAccentsEnabled=$("analogCardinalAccentsEnabled").checked?"1":"0";data.analogTintedDialEnabled=$("analogTintedDialEnabled").checked?"1":"0";data.analogTintedHandsEnabled=$("analogTintedHandsEnabled").checked?"1":"0";data.analogOutlineHandsEnabled=$("analogOutlineHandsEnabled").checked?"1":"0";const weatherIconMode=$("weatherIconMode").value||"static-monochrome";data.animatedWeatherIcons=weatherIconMode.startsWith("animated-")?"1":"0";data.weatherIconStyle=weatherIconMode.endsWith("-flat")?"flat":weatherIconMode.endsWith("-line")?"line":"monochrome";data.showLeadingHourZero=$("showLeadingHourZero").checked?"1":"0";data.saveConfirmationId=createSaveConfirmationId();try{await flushBackgroundPreview();if(backgroundLoaded){const bg=backgroundControls();data.backgroundEnabled=bg.enabled;data.backgroundOpacity=bg.opacity;data.backgroundShadow=bg.shadow;data.backgroundShadowSize=bg.shadowSize;data.backgroundShadowSpread=bg.shadowSpread;data.backgroundClockOnly=bg.clockOnly}let saveError=null;try{delete data.alarmsEnabled;await request("/api/config",data)}catch(error){saveError=error;if(error.status)throw error}if(data.webMode==="disabled"){const receipt=await request("/api/backup/status?id="+data.saveConfirmationId);if(receipt.state!=="committed"||receipt.id!==data.saveConfirmationId)throw new Error(tr("Uložení nebylo potvrzeno. Zadané hodnoty zůstávají ve formuláři."))}else{try{await reloadConfigAfterSave(data.saveConfirmationId)}catch(error){throw saveError||error}}if(backgroundLoaded)savedBackgroundControls=JSON.stringify(backgroundControls());$("haToken").value="";$("saveFeedback").className="feedback success";$("saveFeedback").textContent=tr(data.webMode==="disabled"?"Nastavení bylo uloženo a webový server byl vypnut. Znovu jej můžete povolit na displeji hodin.":"Nastavení bylo úspěšně uloženo.")}catch(error){$("saveFeedback").className="feedback error";$("saveFeedback").textContent=error.message;throw error}finally{settingsSaving=false;$("configForm").inert=false;buttons.forEach(button=>button.disabled=false);refreshHomeAssistantThresholdUnits();scheduleRadarStatePoll()}}
$("configForm").addEventListener("submit",event=>{event.preventDefault();if(!backupRunning)saveConfiguration().catch(()=>{})});
$("checkFirmware").addEventListener("click",async()=>{try{await request("/api/check-update",{});await loadFirmwareStatus()}catch(error){$("firmwareFeedback").className="hint firmware-progress feedback error";$("firmwareFeedback").textContent=error.message}});
$("installFirmware").addEventListener("click",async()=>{if(!confirmTranslated("Nainstalovat novou verzi firmware a restartovat zařízení?"))return;try{await request("/api/install-update",{});await loadFirmwareStatus()}catch(error){$("firmwareFeedback").className="hint firmware-progress feedback error";$("firmwareFeedback").textContent=error.message}});
$("restartDevice").addEventListener("click",async()=>{if(!confirmTranslated("Opravdu restartovat zařízení? Uložené nastavení zůstane zachováno."))return;const button=$("restartDevice");button.disabled=true;$("restartFeedback").className="hint token-state";$("restartFeedback").textContent="Zařízení se restartuje…";try{await request("/api/restart",{});setTimeout(()=>location.reload(),5000)}catch(error){$("restartFeedback").className="hint feedback error";$("restartFeedback").textContent=error.message;button.disabled=false}});
async function loadInitialData(){setLanguageButtonsDisabled(true);$("loadingTitle").textContent="Načítám konfiguraci…";$("loadingMessage").textContent="Čekám na aktuální nastavení zařízení.";$("retryLoading").classList.add("hidden");try{await loadConfig();await loadBackground()}catch(error){$("loadingTitle").textContent="Konfiguraci se nepodařilo načíst";$("loadingMessage").textContent=error.message;$("retryLoading").classList.remove("hidden");return}$("loadingState").classList.add("hidden");$("configForm").classList.remove("hidden");$("headerSaveButton").classList.remove("hidden");if($("backgroundSection").offsetParent!==null)loadBackgroundImage();setLanguageButtonsDisabled(false);updateDirtyFeedback();loadFirmwareStatus().catch(error=>{$("firmwareFeedback").className="hint firmware-progress feedback error";$("firmwareFeedback").textContent=error.message});loadDiagnosticSummary()}
$("retryLoading").addEventListener("click",loadInitialData);
populatePresetSelects();renderOpenMeteoSlots();loadInitialData();resumeBackup();
// Cropping stays local; released controls preview the stored image in RAM.
let backgroundSource=null,backgroundChanged=false,backgroundLoaded=false,backgroundLoading=false;
let backgroundX=0,backgroundY=0,backgroundDrag=null,backgroundBusy=false;
let savedBackgroundControls="";
let backgroundImageGeneration=0;
let backgroundImagePresent=false,backgroundImageLoaded=false,backgroundImageLoading=false;
const backgroundCanvas=$("backgroundCanvas"),backgroundContext=backgroundCanvas.getContext("2d");
function backgroundMessage(text,error=false){$("backgroundFeedback").textContent=tr(text);$("backgroundFeedback").className="hint feedback"+(error?" error":"")}
function backgroundCrop(){if(!backgroundSource)return null;const scale=Math.max(480/backgroundSource.width,480/backgroundSource.height)*Number($("backgroundZoom").value);const width=backgroundSource.width*scale,height=backgroundSource.height*scale;backgroundX=Math.max(-(width-480)/2,Math.min((width-480)/2,backgroundX));backgroundY=Math.max(-(height-480)/2,Math.min((height-480)/2,backgroundY));return{x:(480-width)/2+backgroundX,y:(480-height)/2+backgroundY,width,height}}
function drawBackground(){const ctx=backgroundContext;ctx.clearRect(0,0,480,480);ctx.save();ctx.beginPath();ctx.arc(240,240,240,0,Math.PI*2);ctx.clip();ctx.fillStyle="#000";ctx.fillRect(0,0,480,480);const crop=backgroundCrop();if(crop)ctx.drawImage(backgroundSource,crop.x,crop.y,crop.width,crop.height);ctx.restore();updateBackgroundControls()}
function updateBackgroundControls(){const awaitingImage=backgroundImagePresent&&!backgroundSource;$("backgroundImageLoading").classList.toggle("hidden",!awaitingImage);$("backgroundCanvas").classList.toggle("hidden",awaitingImage);$("backgroundDetails").classList.toggle("hidden",!backgroundLoaded||!$("backgroundEnabled").checked);$("backgroundEnabled").disabled=!backgroundLoaded;$("backgroundEnabledText").textContent=tr(!backgroundLoaded?"Načítání":$("backgroundEnabled").checked?"Zapnuto":"Vypnuto");$("backgroundOpacityValue").textContent=$("backgroundOpacity").value+" %";$("backgroundShadowValue").textContent=$("backgroundShadow").value+" %";$("backgroundShadowSizeValue").textContent=$("backgroundShadowSize").value+" px";$("backgroundShadowSpreadValue").textContent=$("backgroundShadowSpread").value+" px";$("backgroundZoom").disabled=!backgroundSource;$("backgroundRemove").disabled=!backgroundSource}
async function loadBackground(){if(backgroundLoaded||backgroundLoading)return;backgroundLoading=true;$("backgroundSection").inert=true;try{const data=await request("/api/background");$("backgroundOpacity").value=data.activeOpacity??data.opacity;$("backgroundShadow").value=data.activeShadow??data.shadow;$("backgroundShadowSize").value=data.activeShadowSize??data.shadowSize;$("backgroundShadowSpread").value=data.activeShadowSpread??data.shadowSpread;$("backgroundEnabled").checked=data.activeEnabled??data.enabled;$("backgroundClockOnly").checked=data.activeClockOnly??data.clockOnly??false;savedBackgroundControls=JSON.stringify({enabled:data.enabled?"1":"0",opacity:String(data.opacity),shadow:String(data.shadow),shadowSize:String(data.shadowSize),clockOnly:data.clockOnly?"1":"0",shadowSpread:String(data.shadowSpread),remove:"0"});backgroundImagePresent=data.present;backgroundLoaded=true;$("backgroundToggleFeedback").textContent="";$("backgroundToggleFeedback").className="hint hidden";drawBackground()}catch(error){$("backgroundToggleFeedback").textContent=error.message;$("backgroundToggleFeedback").className="hint feedback error";throw error}finally{backgroundLoading=false;$("backgroundSection").inert=false}}
async function loadBackgroundImage(){if(!backgroundLoaded||!backgroundImagePresent||backgroundImageLoaded||backgroundImageLoading||backgroundSource)return;backgroundImageLoading=true;const generation=backgroundImageGeneration;$("backgroundImageLoading").textContent=tr("Načítám obrázek…");updateBackgroundControls();try{const response=await fetch("/api/background/image",{cache:"no-store",signal:AbortSignal.timeout(15000)});if(!response.ok)throw new Error(tr("Obrázek se nepodařilo načíst."));const bytes=new Uint8Array(await response.arrayBuffer());if(bytes.length!==480*480*2)throw new Error(tr("Neplatná velikost obrázku."));const source=document.createElement("canvas");source.width=source.height=480;const context=source.getContext("2d"),image=context.createImageData(480,480);for(let i=0;i<480*480;i++){const value=bytes[i*2]|bytes[i*2+1]<<8;image.data[i*4]=Math.round(((value>>11)&31)*255/31);image.data[i*4+1]=Math.round(((value>>5)&63)*255/63);image.data[i*4+2]=Math.round((value&31)*255/31);image.data[i*4+3]=255}context.putImageData(image,0,0);if(generation!==backgroundImageGeneration)return;if(!backgroundChanged)backgroundSource=source;backgroundImageLoaded=true;drawBackground()}catch(error){$("backgroundImageLoading").textContent=error.message;$("backgroundToggleFeedback").textContent=error.message;$("backgroundToggleFeedback").className="hint feedback error"}finally{backgroundImageLoading=false;updateBackgroundControls()}}

$("backgroundFile").addEventListener("change",async()=>{const file=$("backgroundFile").files[0];if(!file)return;try{if(!["image/jpeg","image/png","image/webp"].includes(file.type)||file.size>20*1024*1024)throw new Error(tr("Vyberte JPG, PNG nebo WebP do 20 MB."));const source=await new Promise((resolve,reject)=>{const reader=new FileReader();reader.onerror=reject;reader.onload=()=>{const image=new Image();image.onload=()=>resolve(image);image.onerror=()=>reject(new Error(tr("Obrázek se nepodařilo načíst.")));image.src=reader.result};reader.readAsDataURL(file)});backgroundImageGeneration++;backgroundSource=source;backgroundImageLoaded=true;backgroundChanged=true;backgroundX=backgroundY=0;$("backgroundZoom").value=1;$("backgroundEnabled").checked=true;drawBackground();backgroundMessage("Výřez je připravený. Změny potvrďte tlačítkem Nahrát pozadí do hodin.")}catch(error){backgroundMessage(error.message,true)}finally{$("backgroundFile").value=""}});
backgroundCanvas.addEventListener("pointerdown",event=>{if(!backgroundSource||backgroundBusy)return;backgroundDrag={x:event.clientX,y:event.clientY};backgroundCanvas.setPointerCapture(event.pointerId)});
backgroundCanvas.addEventListener("pointermove",event=>{if(!backgroundDrag)return;const scale=480/backgroundCanvas.getBoundingClientRect().width;backgroundX+=(event.clientX-backgroundDrag.x)*scale;backgroundY+=(event.clientY-backgroundDrag.y)*scale;backgroundDrag={x:event.clientX,y:event.clientY};backgroundChanged=true;drawBackground()});
for(const event of ["pointerup","pointercancel","lostpointercapture"])backgroundCanvas.addEventListener(event,()=>backgroundDrag=null);
$("backgroundZoom").addEventListener("input",()=>{backgroundChanged=true;drawBackground()});
for(const id of ["backgroundOpacity","backgroundShadow","backgroundShadowSize","backgroundShadowSpread","backgroundEnabled"])$(id).addEventListener("input",updateBackgroundControls);
let pendingBackgroundPreview=null,backgroundPreviewWork=null;
async function flushBackgroundPreview(){if(backgroundPreviewWork)return backgroundPreviewWork;backgroundPreviewWork=(async()=>{while(pendingBackgroundPreview){const data=pendingBackgroundPreview;pendingBackgroundPreview=null;try{await request("/api/background/preview",data);backgroundMessage("Náhled na hodinách je dočasný a používá již nahraný obrázek. Nastavení potvrďte tlačítkem Uložit nastavení.")}catch(error){backgroundMessage(error.message,true)}}})();try{await backgroundPreviewWork}finally{backgroundPreviewWork=null}}
for(const id of ["backgroundOpacity","backgroundShadow","backgroundShadowSize","backgroundShadowSpread","backgroundClockOnly"])$(id).addEventListener("change",()=>{if(backgroundBusy||!backgroundLoaded)return;pendingBackgroundPreview={enabled:$("backgroundEnabled").checked?"1":"0",opacity:$("backgroundOpacity").value,shadow:$("backgroundShadow").value,shadowSize:$("backgroundShadowSize").value,clockOnly:$("backgroundClockOnly").checked?"1":"0",shadowSpread:$("backgroundShadowSpread").value};flushBackgroundPreview()});
function backgroundBytes(){const source=document.createElement("canvas");source.width=source.height=480;const ctx=source.getContext("2d"),crop=backgroundCrop();ctx.fillStyle="#000";ctx.fillRect(0,0,480,480);ctx.drawImage(backgroundSource,crop.x,crop.y,crop.width,crop.height);const rgba=ctx.getImageData(0,0,480,480).data,bytes=new Uint8Array(480*480*2);for(let i=0;i<480*480;i++){const value=(rgba[i*4]>>3)<<11|(rgba[i*4+1]>>2)<<5|(rgba[i*4+2]>>3);bytes[i*2]=value&255;bytes[i*2+1]=value>>8}return bytes}
function backgroundControls(){return{enabled:$("backgroundEnabled").checked?"1":"0",opacity:$("backgroundOpacity").value,shadow:$("backgroundShadow").value,shadowSize:$("backgroundShadowSize").value,clockOnly:$("backgroundClockOnly").checked?"1":"0",shadowSpread:$("backgroundShadowSpread").value,remove:"0"}}

function backgroundUploadProgress(percent,message){$("backgroundUploadProgress").value=percent;$("backgroundUploadStatus").textContent=percent+" % — "+tr(message)}
$("backgroundUploadDialog").addEventListener("cancel",event=>{if(backgroundBusy)event.preventDefault()});
$("backgroundUploadClose").addEventListener("click",()=>$("backgroundUploadDialog").close());
async function saveBackground(remove=false,optionsOnly=false){
 if(backgroundBusy)return false;if(remove&&!confirmTranslated("Odstranit uložený obrázek pozadí?"))return false;
 backgroundBusy=true;$("backgroundSection").inert=true;$("backgroundUploadClose").disabled=true;
 if(optionsOnly){$("backgroundToggleFeedback").textContent=tr("Ukládám…");$("backgroundToggleFeedback").className="hint feedback"}else{backgroundUploadProgress(0,"Připravuji nahrávání…");$("backgroundUploadDialog").showModal()}let token="",success=false,saved=false,uploaded=false;
 try{
  await flushBackgroundPreview();await flushPreviews();
  if(backgroundChanged&&backgroundSource&&!remove&&!optionsOnly){
   const bytes=backgroundBytes();({token}=await request("/api/background/start",{}));
   for(let offset=0;offset<bytes.length;offset+=8192){const data=Array.from(bytes.subarray(offset,offset+8192),value=>value.toString(16).padStart(2,"0")).join("");await request("/api/background/chunk",{token,offset,data});backgroundUploadProgress(Math.round(Math.min(offset+8192,bytes.length)/bytes.length*90),"Nahrávám obrázek…")}
   backgroundUploadProgress(92,"Ukládám obrázek do hodin…");await request("/api/background/commit",{token,...backgroundControls()});uploaded=true;backgroundChanged=false;backgroundImagePresent=true;backgroundImageLoaded=true;
  }
  if(!uploaded&&(remove||JSON.stringify(backgroundControls())!==savedBackgroundControls))await request("/api/background/options",{enabled:$("backgroundEnabled").checked?"1":"0",opacity:$("backgroundOpacity").value,shadow:$("backgroundShadow").value,shadowSize:$("backgroundShadowSize").value,clockOnly:$("backgroundClockOnly").checked?"1":"0",shadowSpread:$("backgroundShadowSpread").value,remove:remove?"1":"0"});
  savedBackgroundControls=JSON.stringify(backgroundControls());saved=true;
  if(remove){backgroundImageGeneration++;backgroundImagePresent=false;backgroundImageLoaded=false;backgroundSource=null;backgroundChanged=false;backgroundX=backgroundY=0;$("backgroundZoom").value=1}
  backgroundUploadProgress(96,"Obnovuji displej…");
  for(let attempt=0;attempt<15;attempt++){await new Promise(resolve=>setTimeout(resolve,300));const state=await request("/api/diagnostics");if(!state.displayStorageTransferActive){await new Promise(resolve=>setTimeout(resolve,1000));break}if(attempt===14)throw new Error(tr("Obnovení displeje se nepodařilo potvrdit. Zkontrolujte hodiny."))}
  drawBackground();backgroundMessage(remove?"Obrázek byl odstraněn.":"Pozadí bylo uloženo do hodin.");backgroundUploadProgress(100,"Hotovo. Displej se vrací do původního stavu.");success=true;if(optionsOnly){$("backgroundToggleFeedback").textContent="";$("backgroundToggleFeedback").className="hint hidden"}
 }catch(error){if(optionsOnly){$("backgroundToggleFeedback").textContent=error.message;$("backgroundToggleFeedback").className="hint feedback error"}success=saved;backgroundMessage(error.message,true);$("backgroundUploadStatus").textContent=error.message+" "+tr("Přenos byl ukončen. Hodiny obnoví displej automaticky.")}
 finally{if(token){try{await request("/api/background/cancel",{token})}catch{}}backgroundBusy=false;$("backgroundSection").inert=false;$("backgroundUploadClose").disabled=false}
 return success;
}
$("backgroundEnabled").addEventListener("change",async()=>{if(backgroundBusy||!backgroundLoaded)return;const enabled=$("backgroundEnabled").checked;if(enabled)loadBackgroundImage();if(!await saveBackground(false,true)){$("backgroundEnabled").checked=!enabled;updateBackgroundControls()}});

document.querySelector('[data-tab="display"]').addEventListener("click",()=>loadBackgroundImage());
$("backgroundApply").addEventListener("click",()=>saveBackground());$("backgroundRemove").addEventListener("click",()=>saveBackground(true));
drawBackground();

</script>
</body>
</html>
)HTML";

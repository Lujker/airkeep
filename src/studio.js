// Free canvas. The shadow tree stays alive across dashboard refreshes and page changes.
function createPulseStudio(host,io){
 const shadow=host.attachShadow({mode:'open'});
 shadow.innerHTML=`<div id="pulse-studio"  aria-label="Airkeep · Свободный холст">
 <section class="editor">
 <div class="tools">
  <button data-a="add" title="Библиотека компонентов · A"><i data-lucide="blocks"></i> Библиотека</button>
  <button data-guide="new" title="${io.lang?'Действия на сайте и в окне приложения':'Website and app actions'}" aria-label="${io.lang?'Сайт или приложение':'Website or app'}"><i data-lucide="webStep"></i><span>${io.lang?'Сайт или приложение':'Website or app'}</span></button>
  <button data-a="group" title="Ctrl+G · объединить выбранные блоки или создать группу"><i data-lucide="group"></i> Группа</button>
  <button data-a="undo" aria-label="Отменить" title="Отменить · Ctrl+Z" disabled><i data-lucide="undo-2"></i></button>
  <button data-a="redo" aria-label="Повторить" title="Повторить · Ctrl+Y" disabled><i data-lucide="redo-2"></i></button>
  <span class="spacer"></span>
  <button class="accent" data-a="run"><i data-lucide="play"></i> Проверить</button>
  <button data-a="stop" hidden aria-label="Остановить просмотр"><i data-lucide="square"></i></button>
  <span class="trialRail" hidden role="progressbar" aria-valuemin="0"><i></i></span>
  <button data-a="panel" aria-expanded="true" aria-controls="pulse-inspector"><i data-lucide="panel-right"></i><span>Свойства</span></button>
 </div>
 <div class="draftBar" hidden><span></span><button data-draft-recover="open"></button><button data-draft-recover="forget"></button></div>
  <div class="laneNav" hidden></div>
 <div class="work">
  <div class="space">
   <div class="view" role="group" aria-label="Холст. Перемещайте блоки за заголовок, соединяйте точки справа и слева. Стрелки сдвигают выбранный блок.">
    <div class="stage"></div>
   </div>
   <div class="atlas" role="group" tabindex="0" aria-label="Карта" hidden></div>
   <div class="routes" hidden></div>
   <div class="bar">
    <button data-a="out" aria-label="Уменьшить"><i data-lucide="minus"></i></button>
    <output>100%</output>
    <button data-a="in" aria-label="Увеличить"><i data-lucide="plus"></i></button>
    <button data-a="fit" aria-label="Показать всю доску" title="Вместить все блоки"><i data-lucide="scan"></i></button>
    <button data-a="arrange" aria-label="Выровнять блоки" title="Выровнять блоки"><i data-lucide="align-grid"></i></button>
    <button data-a="atlas" title="Карта" aria-pressed="false"><i data-lucide="map"></i></button>
    <button data-a="refs" title="Привязки" aria-pressed="true"><i data-lucide="cable"></i></button>
    <button data-a="routes" aria-expanded="false"><i data-lucide="list-ordered"></i> События</button>
    <button data-a="return" hidden><i data-lucide="arrow-left"></i> Esc</button>
    <span class="spacer"></span><span class="stats"></span>
   </div>
  </div>
  <aside id="pulse-inspector" aria-label="Параметры блока"></aside>
 </div>
 <div class="commit"><div class="changes"></div><span class="spacer"></span><button data-a="versions" hidden><i data-lucide="time"></i></button><button data-a="restore" hidden><i data-lucide="undo-2"></i></button><button data-a="revert">Откатить</button><button data-a="apply">Применить</button></div>
 <footer aria-live="polite"></footer>
 </section>
</div>
<style>
#pulse-studio{container-type:inline-size;color-scheme:inherit;background:var(--panel);color:var(--fg);border:1px solid var(--line);border-radius:10px;font:13px/1.35 "Segoe UI",system-ui,sans-serif;--mut:var(--sub);--cyan:var(--accent);--edge:var(--line);--grid:22px;--wire:2.4px}
#pulse-studio *{box-sizing:border-box;min-width:0}
#pulse-studio [hidden]{display:none!important}
#pulse-studio :is(header,.tools,button,.bar,.heading,.summary,.tag,footer,.row){display:flex;align-items:center;gap:8px}
#pulse-studio header{padding:10px 14px;flex-wrap:wrap}
#pulse-studio b,#pulse-studio h2{font-weight:600;margin:0}
#pulse-studio .divider{height:16px;width:1px;background:var(--edge);margin:0 6px}
#pulse-studio small{color:var(--mut);font-size:12px}
#pulse-studio header small{font-size:11px;border:1px solid var(--line);padding:2px 6px;border-radius:4px}
#pulse-studio :is(.tools,.bar){flex-wrap:wrap;gap:4px;background:var(--panel);padding:6px 10px;border-block:1px solid var(--edge)}
#pulse-studio .spacer{flex:1}
#pulse-studio .draftBar{display:flex;align-items:center;gap:7px;flex-wrap:wrap;font-size:12px;padding:4px 12px;background:var(--selected)}
#pulse-studio .draftBar span{flex:1 1 175px}
#pulse-studio .draftBar button:first-of-type{background:var(--panel);color:var(--cyan)}
#pulse-studio :is(button,input,select){color:inherit;font:inherit;border:1px solid transparent;background:transparent;min-height:32px;padding:5px 8px;border-radius:5px}
#pulse-studio button{cursor:pointer;justify-content:center;text-align:left}
#pulse-studio button:disabled{opacity:.34;cursor:default}
#pulse-studio button:enabled:hover{background:var(--line)}
#pulse-studio svg{flex:none}
#pulse-studio .tools button:first-child{background:var(--soft);border-color:var(--edge)}
#pulse-studio .tools .accent,#pulse-studio .tools button[aria-expanded=true]{color:var(--cyan);background:var(--selected);border-color:var(--selected)}
#pulse-studio .laneNav{display:flex;align-items:center;gap:8px;padding:4px 9px;border-bottom:1px solid var(--edge);background:var(--selected)}
#pulse-studio .laneNav .lanePath{flex:1;justify-content:start;color:var(--fg)}
#pulse-studio .lanePath span{white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
#pulse-studio .laneNav button:first-child{color:var(--cyan)}
#pulse-studio .work{display:flex;align-items:stretch}
#pulse-studio .bar button[aria-pressed=true],#pulse-studio .bar button[aria-expanded=true]{background:var(--selected);color:var(--cyan)}
#pulse-studio .space>.atlas,#pulse-studio .space>.routes{position:absolute;z-index:10;bottom:calc(var(--bar-h,42px) + 10px);left:10px;border:1px solid var(--edge);border-radius:8px;background:#28292cfa;box-shadow:0 6px 16px var(--darken);overflow:auto}
#pulse-studio .space>.atlas{left:auto;right:10px;width:min(34%,204px);height:116px;cursor:crosshair;touch-action:none;overflow:hidden}
@container (max-width:960px){#pulse-studio .space>.atlas{width:min(24%,136px);height:76px;bottom:calc(var(--bar-h,40px) + 6px);right:6px;opacity:.84}}
#pulse-studio .space>.atlas:is(:hover,:focus-visible){opacity:1}
@container(max-width:960px){#pulse-studio .space:has(.routes:not([hidden]))>.atlas{visibility:hidden}}
@container(max-width:660px){#pulse-studio .atlas{z-index:3!important}}
#pulse-studio .atlas svg{width:100%;height:100%;display:block}
#pulse-studio .routes{padding:9px;width:min(380px,96%);max-height:calc(100% - var(--bar-h,42px) - 18px);scrollbar-width:thin}
#pulse-studio .routes button{display:flex;width:100%;gap:7px;justify-content:start;padding:5px 8px;align-items:center}
#pulse-studio .routes button b{flex:1;overflow:hidden;white-space:nowrap;text-overflow:ellipsis}
#pulse-studio .routes .rTitle{padding:5px 8px;display:block;font-size:12px;color:var(--cyan);font-weight:600}
#pulse-studio .edition{padding:7px;border-top:1px solid var(--edge)}
#pulse-studio .edition summary{cursor:pointer;color:var(--cyan)}
#pulse-studio .edition small{display:block;color:var(--dim);padding:4px 0}
#pulse-studio .routes .boardCheck{padding:7px 8px;display:block;font-size:12px;border-radius:10px;background:var(--selected)}
#pulse-studio .boardCheck summary{cursor:pointer;color:var(--cyan)}
#pulse-studio .boardCheck small{display:block;white-space:normal;line-height:1.35;overflow-wrap:anywhere}
#pulse-studio .boardCheck svg{color:var(--warn)}
#pulse-studio .boardCheck button b{display:block}
#pulse-studio .routes .rInfo{border-top:1px solid var(--edge);padding:7px 8px 3px;display:block}
#pulse-studio .activityLine{font-size:11.5px;max-width:100%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
#pulse-studio .activityLine[data-active=true]{color:var(--cyan)}
#pulse-studio .activityLine[data-failed=true]{color:var(--warn)}
#pulse-studio .node.actionBlock .miniAction{display:flex;align-items:center;gap:5px;width:100%;font-size:12px}
#pulse-studio .node.actionBlock .miniAction b{font-weight:550;min-width:0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
#pulse-studio .miniAction em{margin-left:auto;background:var(--selected);color:var(--cyan);padding:1px 5px;border-radius:8px;font-size:11px;font-style:normal}
#pulse-studio .node.actionBlock>.summary small{font-size:11.5px;max-width:100%;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
#pulse-studio .node.actionBlock .miniAction svg{width:13px;height:13px;flex-shrink:0;color:var(--cyan)}
#pulse-studio .node.actionBlock .miniAction.lost svg,#pulse-studio .node.actionBlock .lost{color:var(--warn)}
#pulse-studio .actionSheet{padding:9px 14px;display:grid;grid-template-rows:24px minmax(0,1fr) 30px;gap:6px;height:calc(100% - 38px);text-align:left}
#pulse-studio .actionSheet>div{display:flex;align-items:center;gap:5px}
#pulse-studio .actionSheet .actionHeader b,#pulse-studio .actionSheet small,#pulse-studio .orderItem b{flex:1;min-width:0;text-overflow:ellipsis;overflow:hidden;white-space:nowrap;font-size:12px}
#pulse-studio .actionSheet .actionHeader b{font-size:12.5px}
#pulse-studio .actionSheet .actionHeader i{font-style:normal;border-radius:9px;padding:2px 6px;font-size:11px;background:var(--selected);color:var(--cyan)}
#pulse-studio .actionSheet small{font-size:11.5px;text-align:left;color:var(--sub)}
#pulse-studio .actionSheet ol{overflow:auto;list-style-type:none;scrollbar-width:thin;padding:1px 2px;margin:0;overscroll-behavior:contain}
#pulse-studio .actionSheet li{position:relative}
#pulse-studio .actionSheet li+li{margin-top:4px}
#pulse-studio .actionSheet li+li::before{content:'';position:absolute;top:-4px;left:15px;height:4px;width:2px;background:var(--edge)}
#pulse-studio .actionSheet .orderItem{border:1px solid var(--line);border-radius:10px;background:var(--raised);width:100%;padding:4px 7px;gap:7px;display:flex;align-items:center;height:45px;text-align:left}
#pulse-studio .actionSheet .orderItem:enabled:hover{border-color:var(--cyan);background:var(--selected)}
#pulse-studio .orderItem>span{display:grid;gap:1px;flex:1;min-width:0}
#pulse-studio .orderItem b{font-weight:550}
#pulse-studio .orderItem .verb{color:var(--cyan);width:16px;display:flex;flex:none}
#pulse-studio .orderItem .verb.input{color:var(--violet)}
#pulse-studio .actionSheet .orderItem>i{font-style:normal;font-size:11px;font-weight:600;min-width:14px;color:var(--mut)}
#pulse-studio .actionSheet .orderItem>em{font-size:11px;font-style:normal;font-variant-numeric:tabular-nums;color:var(--mut)}
#pulse-studio .actionSheet .editActions{color:var(--cyan);background:var(--selected);border-radius:9px;padding:5px 8px;gap:6px;min-height:28px;font-size:12px}
#pulse-studio .actionSheet .emptyAction{font-size:12px;line-height:1.35;color:var(--mut)}
#pulse-studio .node.executing{outline:2px solid var(--cyan);outline-offset:3px}
#pulse-studio .space{position:relative;flex:1;display:flex;flex-direction:column}
#pulse-studio .view{position:relative;overflow:hidden;isolation:isolate;flex:1;min-height:260px;touch-action:none;user-select:none;cursor:grab;background-color:var(--canvas);background-image:radial-gradient(circle,var(--line) 1px,transparent 1.15px);background-size:var(--grid) var(--grid)}
#pulse-studio .edgeLabel{position:absolute;transform:translate(-50%,-50%);z-index:8;min-height:25px;padding:3px 7px;font-size:12px;border:1px solid var(--ink);border-radius:6px;white-space:nowrap;color:var(--fg);background:var(--selected);box-shadow:0 2px 6px var(--darken)}
#pulse-studio .edgeLabel.current{color:var(--selected);background:var(--cyan);border-color:var(--cyan)}
#pulse-studio .edgeLabel.current:hover{color:var(--fg);background:var(--selected)}
#pulse-studio .edgeLabel:before{content:"";border-block:4px solid transparent;border-left:5px solid currentColor}
#pulse-studio .cables.cross{z-index:6}
#pulse-studio .heading .insert{font-size:12px;padding:4px 8px;white-space:nowrap;color:color-mix(in srgb,var(--c) 22%,var(--fg))}
#pulse-studio .heading .insert svg{width:13px}
#pulse-studio .tagline{padding:10px 0;color:var(--accent);font-size:12px;line-height:1.55;border-top:1px solid var(--edge)}
#pulse-studio aside .target{font-size:14px;display:grid;grid-template-columns:16px 1fr;gap:7px;align-items:center}
#pulse-studio .target small{grid-column:2}
#pulse-studio aside .pair{display:flex;align-items:center;gap:6px;flex-wrap:wrap}
#pulse-studio .pair button{font-size:12px;border:1px solid var(--edge);flex:1}
#pulse-studio .pair button[aria-pressed=true]{border-color:var(--accent);color:var(--cyan);background:var(--selected)}
#pulse-studio .heading .move b{font-size:13px}
#pulse-studio .node .port{z-index:9}
#pulse-studio .port:focus-visible{outline:2px solid var(--cyan)}
#pulse-studio .port.incoming:before{box-shadow:0 0 0 3px #68d6ff4a}
#pulse-studio .expanded.off>.heading{text-decoration:line-through}
#pulse-studio aside .connected{gap:0}
#pulse-studio aside .connected button{min-height:25px}
#pulse-studio aside{row-gap:11px}
#pulse-studio .stage{position:absolute;left:0;top:0;width:1px;height:1px;transform-origin:0 0}
#pulse-studio .bar{border-bottom:0;padding:4px 8px;background:var(--panel);color:var(--fg);font-size:12px}
#pulse-studio output{font-variant-numeric:tabular-nums;min-width:40px;text-align:center}
#pulse-studio .node{position:absolute;background:var(--raised);box-shadow:0 4px 12px var(--darken),inset 0 0 0 1px var(--edge);border-radius:9px;color:var(--fg);--tint:color-mix(in srgb,var(--c) 16%,var(--raised))}
#pulse-studio .node.expanded{background:var(--panel);box-shadow:inset 0 0 0 1px color-mix(in srgb,var(--c) 54%,var(--line)),0 6px 14px #0003}
#pulse-studio .node.chosen{box-shadow:0 0 0 2px var(--cyan),0 0 16px #59ccff21}
#pulse-studio .node.running{box-shadow:0 0 0 2px var(--good),0 0 20px #4fc79635}
#pulse-studio .heading{height:38px;border-radius:9px 9px 0 0;background:var(--tint);gap:0;position:relative;z-index:2}
#pulse-studio .heading button{height:100%;padding:0 9px;color:color-mix(in srgb,var(--c) 22%,var(--fg))}
#pulse-studio .heading .move{flex:1;cursor:grab;justify-content:flex-start;gap:7px;touch-action:none}
#pulse-studio .move b{white-space:nowrap;overflow:hidden;text-overflow:ellipsis;font-size:14px;color:var(--fg)}
#pulse-studio .heading .fold{padding:0 6px;width:29px}
#pulse-studio .heading .badge{margin-right:12px;font-size:12px;color:var(--c)}
#pulse-studio .summary{width:100%;height:calc(100% - 38px);padding:4px 16px;flex-direction:column;justify-content:center;align-items:flex-start;gap:3px;cursor:grab;touch-action:none}
#pulse-studio .summary span{white-space:nowrap;max-width:100%;overflow:hidden;text-overflow:ellipsis}
#pulse-studio .summary .minor{color:var(--mut);font-size:12px}
#pulse-studio .node.off>.summary{text-decoration:line-through;color:var(--mut)}
#pulse-studio .node.child .heading{height:35px}
#pulse-studio .node.child .summary{height:calc(100% - 35px);font-size:13px;padding:3px 12px}
#pulse-studio .child .move b{font-size:13px}
#pulse-studio .port{position:absolute;border-radius:50%;width:30px;height:30px;min-height:0;padding:0;z-index:5;transform:translate(-50%,-50%);cursor:crosshair;touch-action:none}
#pulse-studio .port:before{content:"";width:13px;height:13px;box-sizing:border-box;border-radius:50%;background:var(--panel);border:2px solid var(--pin);box-shadow:0 0 0 2px var(--panel)}
#pulse-studio .port.wired:before{background:var(--pin)}
#pulse-studio .port:hover:before,#pulse-studio .port.mark:before,#pulse-studio .port.snap:before{transform:scale(1.3);background:var(--fg);box-shadow:0 0 9px var(--pin)}
#pulse-studio .port.available:before{box-shadow:0 0 0 4px #72e6bb48;border-color:var(--good)}
#pulse-studio .port:enabled:hover{background:transparent}
#pulse-studio .cables{width:1px;height:1px;overflow:visible;pointer-events:none;position:absolute;top:0;left:0}
#pulse-studio .cord{stroke-width:var(--wire);fill:none}
#pulse-studio .hit{stroke:transparent;stroke-width:17;fill:none;cursor:pointer;pointer-events:stroke}
#pulse-studio .hit:hover+.cord,#pulse-studio .cord.trace{stroke:var(--fg);stroke-width:3.5px}
#pulse-studio .cord.flow{stroke-dasharray:7 7;stroke:var(--good);animation:pulsedash .55s linear 3}
#pulse-studio .cord.traced{stroke:var(--good)}
#pulse-studio .tools{position:relative}
#pulse-studio .trialRail{position:absolute;inset:auto 0 -1px;height:3px;pointer-events:none;background:var(--selected)}
#pulse-studio .trialRail i{display:block;width:100%;height:100%;background:var(--cyan);transform-origin:left center}
#pulse-studio .trialRail.paused i{background:var(--warn)}
@media(prefers-reduced-motion:no-preference){#pulse-studio .trialRail i{transition:transform 118ms var(--ease)}}
@media(forced-colors:active){#pulse-studio .trialRail i{forced-color-adjust:none;background:Highlight}}
@keyframes pulsedash{to{stroke-dashoffset:-28}}
@media(prefers-reduced-motion:reduce){#pulse-studio .cord.flow{animation:none}}
#pulse-studio .dragging,#pulse-studio .dragging *{cursor:grabbing!important}
#pulse-studio aside{flex:0 0 224px;display:flex;flex-direction:column;gap:14px;background:var(--panel);border-left:1px solid var(--edge);padding:15px;overflow-wrap:anywhere}
#pulse-studio aside h2{font-size:17px;margin-top:5px}
#pulse-studio .tag{font-size:12px;color:var(--cyan)}
#pulse-studio aside label{display:grid;gap:5px;color:var(--fg);font-size:12px}
#pulse-studio aside :is(select,input:not([type=checkbox])){width:100%;font-size:13px;background:var(--soft);border-color:var(--edge);color:var(--fg)}
#pulse-studio aside .row{justify-content:space-between;font-size:13px}
#pulse-studio input[type=checkbox]{appearance:auto;width:17px;height:17px;min-height:0;accent-color:var(--cyan)}
#pulse-studio .rule{height:1px;background:var(--edge)}
#pulse-studio .danger{color:var(--red);font-size:12px;align-self:start;padding-left:2px}
#pulse-studio .choice{justify-content:start;padding:9px;background:var(--soft);border:1px solid var(--line)}
#pulse-studio .choice svg{color:var(--cyan)}
#pulse-studio .connected{display:grid;gap:4px}
#pulse-studio .connected button{justify-content:start;text-align:left;font-size:12px;overflow-wrap:anywhere;padding-left:0}
#pulse-studio .connected button svg{color:var(--cyan)}
#pulse-studio footer{padding:10px 14px;min-height:39px;border-top:1px solid var(--edge);color:var(--mut);font-size:12px;overflow-wrap:anywhere}
#pulse-studio footer svg{color:var(--cyan)}
@container(max-width:660px){
 #pulse-studio .work{flex-direction:column}
 #pulse-studio aside{display:grid;grid-template-columns:repeat(auto-fit,minmax(min(158px,100%),1fr));align-items:start;gap:10px;flex-basis:auto;border-left:0;border-top:1px solid var(--edge)}
 #pulse-studio .rule{display:none}
 #pulse-studio .view{min-height:486px}
}
@container(max-width:490px){
 #pulse-studio .tools button span{display:none}
 #pulse-studio .tools{padding:5px;gap:1px}
 #pulse-studio .tools button{padding:5px 6px}
 #pulse-studio .stats{display:none}
 #pulse-studio .view{min-height:566px}
 #pulse-studio header{gap:5px;padding:9px}
}
@media(pointer:coarse){
 #pulse-studio :is(.tools,.bar,aside) button{min-height:44px;min-width:44px}
 #pulse-studio aside :is(select,input:not([type=checkbox])){font-size:16px}
 #pulse-studio .port{width:44px;height:44px}
}
#pulse-studio aside{flex-basis:254px;padding:14px;gap:11px}
#pulse-studio .mode{display:flex;padding:3px;background:var(--canvas);border-radius:6px;gap:3px}
#pulse-studio .mode button{flex:1;min-height:28px;padding:3px 6px;font-size:12px;white-space:nowrap}
#pulse-studio aside .mode{width:100%;flex-shrink:0}
#pulse-studio .mode [aria-pressed=true]{color:var(--cyan);background:var(--selected)}
#pulse-studio .duo{display:grid;grid-template-columns:1fr 1fr;gap:9px}
#pulse-studio .duo label{align-content:end}
#pulse-studio .proof{padding:10px 11px;background:var(--selected);border:1px solid var(--selected);display:grid;gap:5px;border-radius:7px;line-height:1.45;font-size:12px;color:var(--fg)}
#pulse-studio .proof.bad{background:var(--soft);border-color:var(--soft);color:var(--red)}
#pulse-studio .proof .tag{font-weight:600;color:inherit}
#pulse-studio .proof small{color:inherit}
#pulse-studio .palette{display:grid;grid-template-columns:1fr 1fr;gap:6px;align-content:start}
#pulse-studio .palette button{display:flex;align-items:flex-start;justify-content:center;flex-direction:column;gap:4px;padding:7px 8px;min-height:57px;background:var(--raised);border:1px solid var(--line);font-size:12px}
#pulse-studio .palette button:enabled:hover{border-color:var(--cyan)}
#pulse-studio .palette svg{color:var(--col)}
#pulse-studio .palette small{grid-column:1/-1}
#pulse-studio .choice.tint{color:var(--cyan);background:var(--selected);border-color:var(--selected);justify-content:center}
#pulse-studio .pinpoint{position:absolute;top:-6px;left:-5px;width:13px;height:13px;border:2px solid var(--panel);border-radius:50%;background:var(--red);z-index:3;pointer-events:none}
#pulse-studio .node.failed{box-shadow:0 0 0 2px var(--red)}
#pulse-studio .node.pending{box-shadow:0 0 0 2px var(--warn)}
#pulse-studio .node.passed:not(.chosen){box-shadow:0 0 0 1px var(--good)}
#pulse-studio .outcome{position:absolute;top:-9px;right:9px;color:var(--good);background:var(--selected);border:1px solid var(--soft);padding:2px 6px;border-radius:5px;font-size:11px;z-index:3;pointer-events:none}
#pulse-studio .failed>.outcome{background:var(--soft);border-color:var(--red);color:var(--red)}
#pulse-studio .mark{display:flex;align-items:center;gap:7px;color:var(--mut);font-size:12px}
#pulse-studio .mark i{height:7px;width:7px;border-radius:50%;background:var(--good)}
#pulse-studio .mark.failure i{background:var(--red)}
#pulse-studio .result{display:grid;gap:5px;border-top:1px solid var(--edge);padding-top:9px}
#pulse-studio .result:empty{display:none}
#pulse-studio .prop{align-self:start;display:grid;grid-template-columns:minmax(0,1fr);width:100%;min-width:0;gap:8px}
#pulse-studio .three{grid-template-columns:repeat(3,minmax(0,1fr));gap:5px}
#pulse-studio .three label{font-size:11px}
#pulse-studio .three input{padding:4px}
#pulse-studio aside .intro{display:flex;align-items:center;justify-content:space-between;flex-wrap:wrap;gap:4px}
#pulse-studio .intro h2{margin:0}
#pulse-studio aside .prop .proof{padding:8px 10px}
#pulse-studio .result{padding-top:0;border-top:0}
#pulse-studio .expandedMeta{position:absolute;top:38px;left:14px;right:10px;font-size:11px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap;pointer-events:none}
#pulse-studio .prop .row{font-size:12px}
#pulse-studio .actionStep{gap:4px;cursor:grab}
#pulse-studio .runSpecs .inputNote{display:grid;gap:4px;background:var(--selected);padding:9px 10px;border-radius:12px;overflow-wrap:anywhere}
#pulse-studio .inputNote .runBound{display:grid;gap:3px;flex:1;min-width:0}
#pulse-studio .inputNote input[type=number]{width:100%;min-width:0}
#pulse-studio .runSpecs .inputNote label:has(input[type=checkbox]){display:flex;align-items:center;gap:7px;cursor:pointer}
#pulse-studio .inputNote input[type=checkbox]{width:15px;height:15px;flex:none;margin:0}
#pulse-studio .actionStep select{min-width:0;flex:1}
#pulse-studio .actionStep button{padding:3px;flex-shrink:0}
#pulse-studio .actionStep>span{display:flex;color:var(--dim)}
#pulse-studio .prop .choice{padding:6px 9px}
#pulse-studio .helper{font-size:12px;line-height:1.5;color:var(--mut)}
#pulse-studio aside input[data-find]{border-color:var(--accent)}
@container(max-width:660px){
 #pulse-studio aside{flex-basis:auto;display:grid;grid-template-columns:repeat(auto-fit,minmax(min(195px,100%),1fr))}
 #pulse-studio aside .intro,#pulse-studio .mode,#pulse-studio .palette{grid-column:1/-1}
 #pulse-studio .palette{grid-template-columns:repeat(auto-fit,minmax(min(115px,100%),1fr))}
}
#pulse-studio .commit{display:flex;align-items:center;gap:7px;flex-wrap:wrap;padding:8px 12px;border-top:1px solid var(--edge);background:var(--panel)}
#pulse-studio .changes{font-size:12px;color:var(--mut)}
#pulse-studio .changes.changed{color:var(--warn)}
#pulse-studio .commit button{border:1px solid var(--line);padding-inline:14px}
#pulse-studio button[data-a=apply]{background:var(--accent);color:var(--selected);font-weight:600}
#pulse-studio button[data-a=apply]:enabled:hover{background:var(--accent)}
#pulse-studio .node.chosen{box-shadow:0 0 0 2px var(--cyan),0 0 14px #59ccff31}
#pulse-studio .node.child .fold{min-width:24px;padding:2px;width:24px}
#pulse-studio .node.child .heading .move{gap:5px;padding:0 8px}
#pulse-studio .node.child .heading .move b{font-size:13px}
#pulse-studio .node .join{position:absolute;display:flex;gap:0;align-items:center;left:50%;bottom:-17px;transform:translateX(-50%);background:var(--selected);border:1px solid var(--edge);border-radius:6px;padding:2px;box-shadow:0 3px 8px var(--darken);z-index:10}
#pulse-studio .join button{font-size:12px;padding:3px 9px;min-height:25px;color:var(--fg)}
#pulse-studio .join [aria-pressed=true],#pulse-studio .gate [aria-pressed=true]{background:var(--accent);color:var(--selected);font-weight:600}
#pulse-studio .gate{display:grid;grid-template-columns:1fr 1fr;gap:5px}
#pulse-studio .gate button{border:1px solid var(--edge);font-size:12px;padding:6px 3px}
#pulse-studio .linked{display:grid;gap:8px;border-block:1px solid var(--line);padding-block:12px}
#pulse-studio .example{font-size:12px;line-height:1.55;color:var(--fg);background:var(--selected);padding:10px;border-radius:7px}
#pulse-studio .sample{color:var(--warn);font-size:11px;letter-spacing:.3px}
#pulse-studio .toggleMap{display:flex;align-items:center;justify-content:space-between;gap:5px;background:var(--raised);padding:7px;border-radius:5px}
#pulse-studio .toggleMap button{min-height:26px;font-size:12px;border:1px solid var(--selected);background:var(--raised);padding:3px 6px}
#pulse-studio .sign{font-size:13px;display:grid;gap:8px;border-block:1px solid var(--edge);padding-block:12px}
#pulse-studio .marquee{position:absolute;background:#62caff22;border:1px solid var(--accent);pointer-events:none;z-index:18}
#pulse-studio .tools{gap:3px}
#pulse-studio .sub{color:var(--good);font-size:12px}
#pulse-studio .off .sub{color:var(--mut)}
#pulse-studio .tools button{padding-inline:7px}
#pulse-studio .node[data-node="10"] .heading{background:var(--selected)}
#pulse-studio [data-guide]{color:var(--cyan);background:var(--soft);border:1px solid var(--line)}
#pulse-studio .tools [data-guide]{background:linear-gradient(135deg,var(--selected),var(--lit));border-color:var(--edge)}
#pulse-studio .tools [data-a=group]{color:var(--violet)}
#pulse-studio .stats{white-space:pre}
#pulse-studio aside .list{display:grid;gap:6px}
#pulse-studio aside .list button{justify-content:flex-start;background:var(--soft);padding:6px 7px;font-size:12px;min-height:27px}
#pulse-studio .keys{font-size:12px;color:var(--fg);line-height:1.7}
@container(max-width:660px){#pulse-studio .linked{grid-column:1/-1;grid-template-columns:repeat(auto-fit,minmax(min(180px,100%),1fr));align-items:center}}
#pulse-studio nav{display:flex;align-items:center;gap:4px;padding:0 10px 6px;flex-wrap:wrap}
#pulse-studio nav button{gap:7px;position:relative;color:var(--sub)}
#pulse-studio nav [aria-pressed=true]{background:var(--soft);color:var(--cyan)}
#pulse-studio nav [aria-pressed=true]:after{content:"";position:absolute;bottom:0;left:25%;right:25%;height:2px;background:var(--cyan)}
#pulse-studio .directory{border-top:1px solid var(--edge);background:var(--panel);padding:14px;min-height:564px;border-radius:0 0 10px 10px}
#pulse-studio .directory header{padding:0 0 12px}
#pulse-studio .directory .topline,#pulse-studio .libtop,#pulse-studio .dirs,#pulse-studio .pages,#pulse-studio .lineup{display:flex;gap:6px;align-items:center;flex-wrap:wrap}
#pulse-studio .directory .topline{margin:8px 0 12px}
#pulse-studio .directory h2{font-size:17px}
#pulse-studio .directory .topline :is(input,select){background:var(--raised);border-color:var(--edge);flex:1}
#pulse-studio .directory header button,#pulse-studio .directory .dirAdd{color:var(--cyan);background:var(--selected)}
#pulse-studio .dirGrid{display:grid;grid-template-columns: minmax(0,2fr) minmax(0,1.3fr) minmax(0,1fr) 118px;align-items:center;gap:12px;padding:8px 10px;border-bottom:1px solid var(--line);overflow-wrap:anywhere}
#pulse-studio .dirGrid:nth-child(odd){background:var(--raised)}
#pulse-studio .dirGrid.labels{color:var(--mut);font-size:12px;background:var(--soft)}
#pulse-studio .dirGrid .lineup{flex-wrap:nowrap;gap:10px}
#pulse-studio .dirGrid .lineup svg{color:var(--accent)}
#pulse-studio .dirGrid .lineup span{display:grid;gap:2px}
#pulse-studio .dirGrid .dirAdd{font-size:12px;padding:4px}
#pulse-studio .dirGrid .dirAdd:hover{background:var(--selected)}
#pulse-studio .pages{justify-content:space-between;font-size:12px;color:var(--mut)}
#pulse-studio .pages button{min-height:28px;padding:3px 6px}
#pulse-studio .dirFoot{color:var(--mut);font-size:12px;padding:12px 0}
#pulse-studio .shortcuts{position:absolute;bottom:18px;left:19px;right:19px;display:grid;gap:8px}
#pulse-studio .shortcuts button{background:var(--soft);border:1px solid var(--edge);text-align:left;justify-content:start;padding:9px 10px;gap:10px;min-height:54px}
#pulse-studio .shortcuts button:hover{border-color:var(--cyan);background:var(--selected)}
#pulse-studio .shortcuts svg{color:var(--cyan);width:18px;height:18px}
#pulse-studio .shortcuts svg:last-child{margin-left:auto;color:var(--sub);width:15px}
#pulse-studio .shortcuts button{justify-content:flex-start}
#pulse-studio .shortcuts button span,#pulse-studio .items .copy{flex:1}
#pulse-studio .shortcuts button>svg:last-child,#pulse-studio .items button>svg:last-child{margin-left:auto}
#pulse-studio .emptyStep{position:absolute;inset:50px 13px 15px;display:grid;place-items:center}
#pulse-studio .emptyStep button{width:100%;height:100%;border:1px dashed var(--edge);color:var(--accent);font-size:12px}
#pulse-studio .smallFields{display:grid;gap:8px;margin-top:8px}
#pulse-studio .badgeRun{font-size:11px;color:var(--violet);padding-right:3px}
#pulse-studio .shortcuts span{display:grid;gap:2px}
#pulse-studio .shortcuts small{font-size:12px}
#pulse-studio .shortcuts .fixed{display:flex;gap:6px;align-items:center;color:var(--sub);font-size:11px}
#pulse-studio .shortcuts .fixed svg{margin:0;width:12px;height:12px}
#pulse-studio .facts{position:absolute;top:48px;left:24px;color:var(--sub);font-size:12px;line-height:1.55}
#pulse-studio .node .facts b{color:var(--good);font-size:12px}
#pulse-studio .node .fold{width:27px}
#pulse-studio .node.child .summary{padding-left:15px;padding-right:15px}
#pulse-studio .node .insert{padding-inline:6px}
#pulse-studio .heading .move b{font-size:14px}
#pulse-studio .node .summary .minor{font-size:12px}
#pulse-studio .tools [data-a=add][aria-pressed=true],#pulse-studio .dirs button[aria-pressed=true]{color:var(--cyan);background:var(--selected);border:1px solid var(--selected)}
#pulse-studio aside{flex-basis:272px;padding:13px;gap:10px}
#pulse-studio aside.library{display:flex;flex-direction:column;gap:9px}
#pulse-studio .libtop b{font-size:15px}
#pulse-studio .libtop button{padding:3px;min-height:27px}
#pulse-studio .dirs{gap:4px}
#pulse-studio .dirs button{font-size:12px;background:var(--soft);padding:4px 7px;min-height:27px}
#pulse-studio .items{display:grid;grid-template-columns:1fr;gap:4px}
#pulse-studio .items button{background:var(--raised);justify-content:flex-start;padding:7px 8px;gap:9px;min-height:40px;cursor:grab}
#pulse-studio .items button:hover{background:var(--selected);border-color:var(--selected)}
#pulse-studio .items .symbol{display:grid;place-items:center;flex:0 0 26px;height:26px;border-radius:6px;background:color-mix(in srgb,var(--ink) 12%,var(--panel));color:var(--ink)}
#pulse-studio .items button>svg{margin-left:auto;color:var(--sub);width:14px}
#pulse-studio .items .copy{display:grid;gap:1px;line-height:1.3}
#pulse-studio .items .copy small{font-size:11.5px}
#pulse-studio .view .node.accept{box-shadow:0 0 0 2px var(--good),0 0 22px #81ebbe33}
#pulse-studio .view.drop{box-shadow:inset 0 0 0 2px var(--good)}
#pulse-studio .dropHint{position:absolute;width:136px;padding:10px;border:1px dashed var(--good);border-radius:7px;background:var(--selected);color:var(--good);pointer-events:none;z-index:60;font-size:12px}
#pulse-studio .summary .live{color:var(--good);font-size:12px}
#pulse-studio .deploy{display:grid;gap:8px;border-block:1px solid var(--line);padding:11px 0}
#pulse-studio .groupNote{color:var(--sub);font-size:12px;line-height:1.45}
#pulse-studio .library details{font-size:12px}
#pulse-studio [data-tape-panel]:empty{display:none}
#pulse-studio .library .tapeTools{display:grid;grid-template-columns:minmax(0,1fr);gap:5px;font-size:12px}
#pulse-studio .tapeTools .tapeDot{color:var(--red)}
#pulse-studio .library details summary,#pulse-studio aside summary{color:var(--fg);cursor:pointer}
#pulse-studio .library details[open] summary,#pulse-studio aside details[open] summary{margin-bottom:7px}
#pulse-studio .library .targetLabel{font-size:12px;color:var(--fg)}
#pulse-studio .library .targetLabel button{display:inline;padding:0 4px;color:var(--cyan);font-size:12px;min-height:20px}
#pulse-studio .library .pages{border-top:1px solid var(--line);padding-top:5px}
#pulse-studio .library .endnote{font-size:11.5px;color:var(--mut)}
@container(max-width:660px){
 #pulse-studio aside{flex-basis:auto}
 #pulse-studio .items{grid-template-columns:repeat(auto-fit,minmax(min(185px,100%),1fr))}
}
@container(max-width:590px){
 #pulse-studio .dirGrid{grid-template-columns:minmax(0,1fr) minmax(85px,.65fr);gap:6px}
 #pulse-studio .dirGrid.labels{display:none}
 #pulse-studio nav button{font-size:12px;padding:4px 6px}
 #pulse-studio .directory{padding:10px}
}
:host{display:block;min-height:0;height:100%}
#pulse-studio,#pulse-studio .editor{display:flex;flex-direction:column;min-height:0;height:100%;border:0}
#pulse-studio .work{min-height:0;flex:1}
#pulse-studio aside{overflow:auto;scrollbar-width:thin;scrollbar-color:var(--edge) transparent}
#pulse-studio .space{min-height:0}
#pulse-studio .items button .copy{overflow-wrap:anywhere}
#pulse-studio .tools{padding-block:5px}
#pulse-studio footer{padding:5px 12px;min-height:28px;overflow-wrap:anywhere;max-height:68px;overflow:auto}
#pulse-studio .warning{color:var(--warn)}
#pulse-studio .commit{padding-block:5px}
#pulse-studio .bar{padding-block:3px}
#pulse-studio .node .move b{white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
#pulse-studio .items button svg{flex-shrink:0}
#pulse-studio .items button .copy small{overflow-wrap:anywhere}
@container(max-width:660px){#pulse-studio .work{position:relative}#pulse-studio aside{position:absolute;inset:0 0 0 auto;z-index:5;display:flex;width:min(280px,80%)}#pulse-studio .view{min-height:210px}}
#pulse-studio .launchList{display:grid;grid-template-columns:minmax(0,1fr);gap:4px;padding-block:6px;border-top:1px solid var(--edge)}
#pulse-studio .launchList>b{font-size:12px;color:var(--accent);margin:3px 0}
#pulse-studio .launchRow{display:flex;align-items:center;gap:3px;padding:4px 6px;border-radius:6px;background:var(--soft)}
#pulse-studio .launchRow[draggable=true]{cursor:grab}
#pulse-studio .launchRow.landing{box-shadow:inset 0 2px var(--cyan)}
#pulse-studio .launchRow.queueBoundary{background:var(--selected)}
#pulse-studio .launchRow>svg{color:var(--sub);flex:none}
#pulse-studio .launchRow button{display:grid;grid-template-columns:minmax(0,1fr);min-width:0;justify-items:start;text-align:left;gap:2px;flex:1;padding:2px;font-size:12px}
#pulse-studio .launchRow button span,#pulse-studio .launchRow button small{display:block;min-width:0;line-height:1.35;width:100%;text-overflow:ellipsis;overflow:hidden;white-space:nowrap}
#pulse-studio .launchRow select{flex:0 0 46px;min-width:0;width:46px;padding:2px;min-height:26px}
#pulse-studio .runtime{padding-block:8px;border-block:1px solid var(--edge)}
#pulse-studio .prop [data-live-run]:empty{display:none}
#pulse-studio .prop [data-live-run]{display:grid;gap:4px;overflow-wrap:anywhere}
#pulse-studio .presets{display:grid;gap:5px}
#pulse-studio .adaptive .presets,#pulse-studio .personal .presets{padding:7px 3px;grid-template-columns:minmax(0,1fr)}
#pulse-studio .adaptive label{display:grid;gap:4px;min-width:0;font-size:12px}
#pulse-studio .adaptive select{width:100%;min-width:0}
#pulse-studio .shelfItem{display:flex;gap:4px;min-width:0}
#pulse-studio .shelfItem button:first-child{min-width:0;flex:1}
#pulse-studio .shelfItem button span{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
#pulse-studio .presets button{justify-content:start;padding:5px 7px;font-size:12px}
#pulse-studio .savedCopy select{width:100%;margin:7px 0}
#pulse-studio .savedCopy button{display:flex;gap:6px;align-items:center}
#pulse-studio .component textarea{display:block;width:100%;height:160px;background:var(--canvas);border:1px solid var(--line);color:var(--fg);padding:6px;resize:vertical;font:12px Consolas,monospace}
#pulse-studio .testRoute small{white-space:pre-wrap;overflow-wrap:anywhere}
#pulse-studio .testRoute .prop{grid-template-columns:repeat(2,minmax(0,1fr));align-items:end}
#pulse-studio .testRoute .prop>button,#pulse-studio .testRoute .prop>small{grid-column:1/-1}
#pulse-studio .testRoute .prop label{min-width:0}
#pulse-studio .testRoute input,#pulse-studio .testRoute select{width:100%;min-width:0}
#pulse-studio .forecastStep strong{font-weight:400;min-width:0;white-space:nowrap;overflow:hidden;text-overflow:ellipsis;margin-right:auto}
#pulse-studio .testRoute small:empty{display:none}
#pulse-studio .testRoute [data-forecast]{display:grid;gap:4px}
#pulse-studio .forecastStep{display:flex;align-items:center;gap:6px;min-width:0;background:var(--raised);padding:5px 7px;border-radius:4px}
#pulse-studio .forecastStep :is(b,em,span){white-space:nowrap;flex:none}
#pulse-studio .forecastStep b{color:var(--fg);font-variant-numeric:tabular-nums;max-width:32%;overflow:hidden;text-overflow:ellipsis}
#pulse-studio .forecastStep em{color:var(--cyan);font-style:normal;max-width:40%;overflow:hidden;text-overflow:ellipsis}
#pulse-studio .forecastStep em.issue{color:var(--warn)}
#pulse-studio .testRoute .prop>div{grid-column:1/-1;min-width:0}
#pulse-studio .testRoute input{padding:5px 7px}
#pulse-studio .testRoute summary{color:var(--cyan)}
#pulse-studio .samplePresets,#pulse-studio .debugNav,#pulse-studio .debugRow,#pulse-studio .probeValue,#pulse-studio .probeValue>div{display:flex;align-items:center;gap:4px;min-width:0}
#pulse-studio .samplePresets{flex-wrap:wrap}
#pulse-studio .samplePresets button{font-size:11px;padding:4px 6px;flex:auto;justify-content:center;min-height:26px}
#pulse-studio .probeValue>label{overflow-wrap:anywhere;flex:1;min-width:0}
#pulse-studio .probeValue>div{width:46%}
#pulse-studio .probeValue{margin:8px 0}
#pulse-studio .probeValue button{height:28px;min-height:0}
#pulse-studio .debugNav{flex-wrap:wrap}
#pulse-studio .debugNav>span{font-size:11px;padding:2px;margin-left:auto}
#pulse-studio .debugNav button{padding:5px 7px;min-width:27px;justify-content:center}
#pulse-studio .debugNow{color:var(--fg);font-size:12px;padding:9px 10px;display:grid;gap:4px;overflow-wrap:anywhere;border-radius:11px;background:var(--selected)}
#pulse-studio .debugVars{font:11px/1.5 Consolas,monospace;max-height:84px;overflow:auto;white-space:pre-wrap;user-select:text}
#pulse-studio .debugNow .debugWarn{color:var(--warn)}
#pulse-studio .debugList{max-height:min(230px,30vh);overflow-y:auto;overscroll-behavior:contain}
#pulse-studio .debugRow{gap:2px;margin-top:3px}
#pulse-studio .debugRow button.forecastStep{font-size:11px;gap:4px;min-height:30px;flex:1;border-radius:8px}
#pulse-studio .debugRow button:focus-visible,#pulse-studio .debugRow button[aria-current=step]{border-color:var(--cyan);background:var(--selected)}
#pulse-studio .debugRow button.debugBreak{border:none;background:none;width:24px;padding:5px;flex:0 0 24px;min-height:28px;justify-content:center}
#pulse-studio .debugBreak span{width:9px;height:9px;border-radius:50%;border:1px solid currentColor}
#pulse-studio .debugBreak[aria-pressed=true] span{background:var(--warn);border-color:var(--warn)}
#pulse-studio .stage .node.routeVisited{outline:2px solid color-mix(in srgb,var(--cyan) 55%,transparent)}
#pulse-studio .stage .node.routeCurrent{outline:3px solid var(--cyan);outline-offset:3px;box-shadow:0 0 25px color-mix(in srgb,var(--cyan) 35%,transparent)}
#pulse-studio .stage .cord.routeEdge{stroke:var(--cyan);stroke-width:3px}
#pulse-studio .forecastStep span{font-variant-numeric:tabular-nums}
#pulse-studio .orderBadge{position:absolute;left:8px;top:-11px;border:1px solid var(--selected);color:var(--accent);border-radius:7px;background:var(--selected);padding:1px 5px;font-size:11px;z-index:5;pointer-events:none}
:host-context([data-resolving]) *, :host-context([data-still]) *{transition:none!important;animation:none!important}
#pulse-studio .tools button,#pulse-studio .bar button{border-radius:10px}
#pulse-studio .tools button[data-a=apply]:enabled{background:var(--azure);color:white}
#pulse-studio .node{border-radius:14px;box-shadow:var(--shade)}
#pulse-studio .tools,#pulse-studio .bar{border-color:var(--line)}
/* Keep sockets, wired endpoints and the camera fixed. Only the local
   fold, connection target and controls react to the user's action. */
#pulse-studio .node>.heading{border-radius:14px 14px 0 0;background-image:var(--mist)}
#pulse-studio .heading .move{border-start-start-radius:inherit}
#pulse-studio .node>.summary{border-radius:0 0 14px 14px}
#pulse-studio .stage .edgeLabel{border-radius:12px}
#pulse-studio .stage .node:not(.expanded,.chosen,.failed,.pending,.passed,.running){box-shadow:inset 0 0 0 1px var(--hair),var(--shade)}
#pulse-studio .shortcuts button,#pulse-studio aside :is(input:not([type=checkbox],[type=radio]),select,textarea),#pulse-studio .commit button{border-radius:10px}
#pulse-studio .tools button,#pulse-studio .bar button,#pulse-studio .commit button,#pulse-studio .shortcuts button,#pulse-studio .edgeLabel{transition:background-color var(--speed),border-color var(--speed)}
#pulse-studio .tools button:enabled:active,#pulse-studio .bar button:enabled:active{translate:0 1px}
#pulse-studio .port:before,#pulse-studio .fold svg,#pulse-studio .shortcuts button>svg:last-child{transition:transform var(--speed) var(--ease)}
#pulse-studio .fold:enabled:hover svg{transform:scale(1.12)}
#pulse-studio .shortcuts button:enabled:hover>svg:last-child{transform:translateX(2px)}
@media(prefers-reduced-motion:no-preference) and (forced-colors:none){
 :host-context(html:not([data-still],[data-resolving])) #pulse-studio .akFold>.heading .fold svg{animation:akFoldMark var(--swap) var(--ease)}
 :host-context(html:not([data-still],[data-resolving])) #pulse-studio .akFold>.shortcuts svg:first-child,
 :host-context(html:not([data-still],[data-resolving])) #pulse-studio .akFold>.node:nth-of-type(-n+8)>.heading .move svg{animation:akFoldMark var(--open) var(--ease)}
}
@keyframes akFoldMark{from{transform:scale(.81) translateY(-2px)}65%{transform:scale(1.075)}to{transform:none}}
:host-context([data-resolving]) *::before,:host-context([data-still]) *::before{transition:none!important}
#pulse-studio :focus-visible{outline:2px solid var(--accent);outline-offset:-2px}
</style>`;
const root=shadow.querySelector('#pulse-studio'),q=s=>root.querySelector(s),view=q('.view'),stage=q('.stage'),aside=q('aside');
const shapes={
 'arrow-left':'M11 5l-7 7 7 7M4 12h16','arrow-right':'M13 5l7 7-7 7M4 12h16','arrow-down':'M5 13l7 7 7-7M12 4v16',
 'corner-down-right':'M4 4v8q0 3 3 3h13m-5-5 5 5-5 5','mouse-pointer-2':'M4 3l16 9-7 1-3 8z',
 'circle-alert':'M21 12a9 9 0 1 1-18 0 9 9 0 1 1 18 0M12 7v6m0 4h.1',
 'circle-stop':'M21 12a9 9 0 1 1-18 0 9 9 0 1 1 18 0M9 9h6v6H9z',
 'battery-charging':'M8 6H2v12h6m7-12h5v12h-5m8-8v4M13 4l-5 9h6l-4 7',
 'git-branch':'M6 3v12m0 0a3 3 0 1 0 0 6 3 3 0 1 0 0-6m12-6a3 3 0 1 0 0-6 3 3 0 1 0 0 6m0 0q0 8-9 9',
 'git-fork':'M12 21v-6L4 7V3M1 6l3-3 3 3m5 9 8-8V3m-3 3 3-3 3 3',
 'log-out':'M10 4H4v16h6m5-13 5 5-5 5m5-5H9',
 'file-check':'M5 3h9l5 5v13H5zM14 3v6h5M8 14l3 3 5-6',
 'folder-open':'M3 18V5h7l3 3h7v3M3 19l3-8h16l-3 8z',
 'message-square':'M3 4h18v13H9l-6 4zM7 9h10M7 13h7',
 'shield-alert':'M12 2l9 4v6q0 5-9 10Q3 17 3 12V6zM12 7v5m0 4h.1',
 'shield-check':'M12 2l9 4v6q0 5-9 10Q3 17 3 12V6zM8 12l3 3 5-6',
 'align-grid':'M3 4h7v6H3zM14 4h7v6h-7zM3 14h7v6H3zM14 14h7v6h-7z',
 clock:'M12 3a9 9 0 1 1 0 18 9 9 0 1 1 0-18m0 4v5l4 2',
 power:'M12 2v10M6.5 5a9 9 0 1 0 11 0',
 pencil:'M4 15L17 2l5 5L9 20l-6 1zM14 5l5 5',
 radio:'M8 8a6 6 0 0 0 0 8m8-8a6 6 0 0 1 0 8M5 5a10 10 0 0 0 0 14m14-14a10 10 0 0 1 0 14M12 10a2 2 0 1 1 0 4 2 2 0 1 1 0-4',
 copy:'M8 8h13v13H8zM15 5V3H3v12h2',square:'M5 5h14v14H5z',
 wifi:'M2 8q10-8 20 0M5 12q7-6 14 0m-11 4q4-4 8 0m-4 4h.1',
 zap:'M14 2L4 14h7l-1 8 10-13h-7z',braces:'M9 3H7q-2 0-2 3v3l-2 3 2 3v3q0 3 2 3h2m6-18h2q2 0 2 3v3l2 3-2 3v3q0 3-2 3h-2',
 sun:'M17 12a5 5 0 1 1-10 0 5 5 0 1 1 10 0M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1 1m12 12 1 1m0-14-1 1M6 18l-1 1',
 repeat:'M18 2l4 4-4 4m4-4H7a4 4 0 0 0-4 4v1m3 11-4-4 4-4m-4 4h15a4 4 0 0 0 4-4v-1',
 split:'M12 21v-7q0-3-3-3H7q-2 0-2-2V3M2 6l3-3 3 3m4 8q0-3 3-3h2q2 0 2-2V3m-3 3 3-3 3 3',
 puzzle:'M4 4h5a3 3 0 1 1 6 0h5v6a3 3 0 1 0 0 6v4h-5a3 3 0 1 0-6 0H4v-5a3 3 0 1 1 0-6z',
 ungroup:'M3 4h7v7H3zM14 13h7v7h-7zM3 15v5h5M21 9V4h-5',
 unlink:'M9 4L4 9a4 4 0 0 0 0 6l2 2m9 3 5-5a4 4 0 0 0 0-6l-2-2M3 3l18 18',
 cable:'M5 8a3 3 0 1 1 3-3v14a3 3 0 1 0 3-3H5M8 12h8a3 3 0 1 0 0-6h-2', map:'M3 5l6-2 6 2 6-2v16l-6 2-6-2-6 2zM9 3v16m6-14v16',x:'M5 5l14 14M19 5L5 19',minus:'M5 12h14',scan:'M3 9V4h5m8 0h5v5M3 15v5h5m8 0h5v-5', 'undo-2':'M8 4L3 9l5 5M3 9h11a6 6 0 010 12h-2','redo-2':'M16 4l5 5-5 5M21 9H10a6 6 0 000 12h2',terminal:'M4 5l7 7-7 7m9-1h7',layers:'M2 7l10-5 10 5-10 5zM2 12l10 5 10-5M2 17l10 5 10-5',container:'M12 2l9 5v10l-9 5-9-5V7zM3 7l9 5 9-5m-9 5v10M8 5l9 5',blocks:'M3 3h7v7H3zM14 3h7v7h-7zM3 14h7v7H3zM14 14h7v7h-7z','arrow-up-right':'M5 19L19 5M6 5h13v13','log-in':'M15 4h6v16h-6m-5-3l5-5-5-5m5 5H2','grip-vertical':'M9 5h.3M15 5h.3M9 12h.3M15 12h.3M9 19h.3M15 19h.3','chevrons-down-up':'M7 3l5 5 5-5M7 21l5-5 5 5','chevrons-up-down':'M7 8l5-5 5 5M7 16l5 5 5-5'};
const ico=k=>shapes[k]?'<svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="'+(k==='grip-vertical'?3:1.75)+'" stroke-linecap="round" stroke-linejoin="round"><path d="'+shapes[k]+'"/></svg>':io.icon(k),icons=()=>root.querySelectorAll('i[data-lucide]').forEach(x=>x.outerHTML=ico(x.dataset.lucide)),esc=s=>String(s??'').replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;');
const types={
 win:['panels-top-left','#62caff','Система','Windows','Вход в систему'],
 login:['log-in','#65cbff','Событие','Вход в ОС','Профиль Airkeep'],
 ws:['settings-2','#ffcc7c','Служба','Служба Windows','Запустить'],
 auto:['app-window','#94bdff','Автозагрузка','Приложение','Автозапуск'],
 backup:['archive','#b79cff','Вручную','Копия проекта','Архив WSL'],
 wsl:['terminal','#ff9c6a','Дистрибутив','WSL','Запуск WSL'],
 queue:['list-ordered','#c4a0ff','Группа','Очередь Airkeep','После входа'],
 start:['power','#ffac80','WSL','Запуск WSL','До готовности'],
 svc:['server-cog','#ffb18a','Служба','systemd','Запустить'],
 app:['app-window','#7cccf9','Приложение','Приложение','Запустить'],
 wait:['timer','#e9c678','Таймер','Пауза','Подождать'],
 note:['bell','#6cdfb4','Уведомление','Уведомить','Всё готово'],
 cmd:['square-terminal','#b3acff','Команда','Команда','echo ready'],
 probe:['radio','#6cdfb4','Готовность','Проверка TCP','127.0.0.1:8080'],
 folder:['layers','#bd9aff','Группа','Группа','Вручную'],
 frame:['layers','#bba6ff','Группа','Группа','Раскладка'],
 docker:['container','#71beff','Дистрибутив Docker','docker-desktop','Под управлением Docker'],
 admin:['shield-check','#78d7c2','Служба Windows','Права Airkeep','Постоянный режим']
};
// IDs belong to execution nodes, never to an array slot, display name or camera position.
function opaqueId(prefix){
 return prefix+Array.from(crypto.getRandomValues(new Uint32Array(4)),x=>x.toString(16).padStart(8,'0')).join('')
}
function identifyStep(row,renew=false){
 if(renew||!row.stepId)row.stepId=opaqueId('n')
 for(const part of row.parts||[])for(const step of part.graph)identifyStep(step,renew)
 return row
}
const make=(id,t,x,y,p=0,title=types[t][3],delay=0)=>({id,t,x,y,p,title,delay,on:true,detail:types[t][4]});
const kinds={start:'При старте',success:'После успеха',fail:'При ошибке',end:'При завершении',ref:'Только привязка'};
const rule=k=>s.rules[k]||{when:'success',delay:0};
const isNative=n=>['app','auto'].includes(n.t)&&n.mode==='Windows'||n.t==='ws'&&n.mode!=='Вручную';
let drag=null,armed=null,edge=null,adding=null,run=null,history=[],future=[],zoom=1,tx=0,ty=0;
// Rebuild the lookup only when a mutation invalidates it. A paint pass is
// read-only, so all cables and cards can share parent and geometry lookups.
let nodeRows=null,lookup=new Map(),paint=null
function node(id){
 const cached=lookup.get(id)
 if(nodeRows===s.nodes&&cached!==undefined&&s.nodes[cached]?.id===id)return s.nodes[cached]
 if(nodeRows!==s.nodes||cached!==undefined||lookup.size!==s.nodes.length){
   lookup=new Map(s.nodes.map((n,i)=>[n.id,i]));nodeRows=s.nodes
 }
 const i=lookup.get(id)
 return i===undefined?undefined:s.nodes[i]
}
function indexPaint(){
 const items=new Map()
 for(const n of s.nodes){
   if(!items.has(n.p))items.set(n.p,[])
   items.get(n.p).push(n)
 }
 return {items,size:new Map()}
}
const children=p=>paint?(paint.items.get(p)||[]).slice():s.nodes.filter(n=>n.p===p),group=n=>['win','queue','wsl','folder','frame'].includes(n.t),shade=n=>stepArt(n)[1],visible=n=>!n.p||node(n.p).open&&visible(node(n.p));
const shown=n=>visible(n)?n:shown(node(n.p)),under=(n,p)=>!!n.p&&(n.p===p||under(node(n.p),p));
const same=(a,b)=>io.stable(a)===io.stable(b);
const fingerprint=a=>{
 let h=2166136261,j=31;
 for(const c of io.stable(a)){h=Math.imul(h^c.codePointAt(0),16777619);j=Math.imul(j,131)+c.codePointAt(0)|0}
 return h+'_'+j
};
const records={services:[],startup:[],linux:[]},catalogs={ws:[],auto:[]};
let base=io.read(),pending=false,stale=false,units=[],distros=[],protectedIds=new Set(),s;
const envName=p=>{for(let a=node(p);a;a=node(a.p))if(a.host)return a.host;return 'Windows'};
const statusOf=n=>{const m=io.current(n.host);return !m?'Недоступно':m.running?'Работает':'Остановлен'};
const unitName=id=>id.slice(id.indexOf('/')+1).replace(/\.service$/,'');
const listUnits=m=>records.linux.filter(r=>r[4]===m).map(r=>r[1]);
let catalogStamp='';const catalogKey=()=>[records.services.length,records.linux.length,records.startup.length].join(':');
function inventory(){
 Object.assign(records,io.catalog());
 catalogs.ws=records.services.map(r=>r[0]);catalogs.auto=records.startup.map(r=>r[0]);
 units=records.linux.map(r=>r[1]);
 distros=base.machines.filter(m=>m.managed&&!m.linked).map(m=>m.name)
}
 function loadSteps(parent,steps,graph){
 const add=(t,p,title,i)=>{const a=make(s.next++,t,22+(i%2)*237,66+Math.floor(i/2)*113,p,title);s.nodes.push(a);return a}
 const wire=(a,b,when='success')=>{s.links.push([a,b]);s.rules[a+'-'+b]={when,delay:0}}
  const ids=steps.map((x,i)=>{
   const t=({unit:'svc',service:'ws',script:'cmd',note:'note',app:'app',distro:'distro',wait:'wait'})[x.kind]||'custom';
   const n=add(t,parent,t==='svc'?unitName(x.name):t==='app'?x.name.split('\\').pop():x.name||x.kind,i);
   Object.assign(n,{step:i,on:x.on!==false,delay:x.delay||0,timeout:x.timeout,machine:x.machine,mode:t==='ws'?'Вручную':'В составе группы'});
   if(t==='svc')Object.assign(n,{unit:x.name,scope:x.name.split('/')[0]});
   if(t==='ws')n.service=x.name;
   if(t==='app')Object.assign(n,{path:x.name,args:x.args});
   if(t==='cmd'||t==='note'){n.detail=x.name;n.env=x.machine||'Windows'}
   if(t==='custom')n.legacy=true;
   if(t==='distro')n.value='Запустить';
   hydrateStep(n,x);
   return n.id
  });
  if(graph)steps.forEach((x,i)=>{
   const next=graph.v===2?x.okTo:x.on!==false&&x.finish?-1:i+1;
   const bad=x.failTo??(graph.v===1&&x.skip?i+1:-1)
   if(ids[next])wire(ids[i],ids[next],bad===next?'end':'success');
   if(ids[bad]&&bad!==next)wire(ids[i],ids[bad],'fail')
  })
 };

// Execution stays on the workflow. Ancestor frames are only its visual path.
function visualPath(item,tree=s){
 const names=[]
 for(let id=item?.p;id;){
   const f=tree===s?node(id):tree.nodes.find(a=>a.id===id)
   if(f?.t!=='frame'||f.binding)break
   names.unshift(f.title);id=f.p
 }
 return names
}
function placeWorkflow(g,r,reveal=false){
 const path=Array.isArray(r.folders)?r.folders.slice(0,4):[]
 let owner=0
 const moveInto=(item,parent)=>{
    if(item.p===parent)return
    item.p=parent;item.x=parent?22:20
    item.y=Math.max(parent?65:40,...children(parent).filter(x=>x!==item).map(x=>x.y+size(x).h+32))
 }
 const oldParent=g.p
 if(!same(visualPath(g),path)||reveal&&g.context!==r.canvasHost&&path.length){
   for(const name of path){
     let f=children(owner).find(a=>a.t==='frame'&&!a.binding&&a.title===name&&(a.folderHost||'')===(r.canvasHost||''))
     if(!f){
       f=make(s.next++,'frame',g.x,g.y,owner,name)
       f.folderHost=r.canvasHost||''
       if(owner)f.y=Math.max(65,...children(owner).map(a=>a.y+size(a).h+32))
       s.nodes.push(f)
     }
     owner=f.id
   }
   moveInto(g,owner)
   // Only empty frames synthesized by this importer are disposable.
   for(let id=oldParent;id;){
     const f=node(id)
     if(!f||f.t!=='frame'||!Object.hasOwn(f,'folderHost')||children(id).length||links(id).length)break
     id=f.p;erase([f.id])
   }
 }
 if(reveal)for(let f=node(g.p);f;f=node(f.p))f.open=true
 if(r.canvasHost)wireContext(g,r.canvasHost)
}
function wireContext(n,value){
 for(const l of s.links.filter(l=>l[1]===n.id&&rule(key(l)).context&&rule(key(l)).when==='ref')){
   s.links=s.links.filter(link=>link!==l);delete s.rules[key(l)]
 }
 const host=value&&s.nodes.find(a=>a.host===value)
 if(host&&!s.links.some(l=>l[0]===host.id&&l[1]===n.id)){
   s.links.push([host.id,n.id]);s.rules[host.id+'-'+n.id]={when:'ref',delay:0,context:true}
 }
}
function project(){
 const prior=base.layout;
 s=valid(prior)?structuredClone(prior):{v:6,page:'setup',nodes:[
  {...make(1,'win',16,17),open:true,fixed:true},
  {...make(11,'login',26,61,1),fixed:true},
  {...make(6,'queue',23,423),fixed:true}
 ],links:[],rules:{},next:20,sel:1,panel:(host.clientWidth||innerWidth)>660,cam:null};
 const add=(t,p,title,i=0)=>{const a=make(s.next++,t,22+(i%2)*237,66+Math.floor(i/2)*113,p,title);s.nodes.push(a);return a};
 const wire=(a,b,when='success',delay=0)=>{s.links.push([a,b]);s.rules[a+'-'+b]={when,delay}};
 const drop=n=>erase(s.nodes.filter(a=>a===n||under(a,n.id)).map(a=>a.id));
 const place=n=>{
  const roots=children(0).filter(a=>a!==n);
  for(let i=0;;i++){
   const x=18+386*(i%2),y=423+Math.floor(i/2)*131;
   if(roots.every(a=>a.x+size(a).w<x-8||a.x>x+300||a.y+size(a).h<y-8||a.y>y+115)){n.x=x;n.y=y;return}
  }
 };
 for(const h of s.nodes.filter(a=>a.host))if(!base.machines.some(m=>m.name===h.host))drop(h);
 let first=!s.nodes.some(n=>n.host)&&!valid(prior);
 for(const m of [...base.machines].sort((a,b)=>Number(b.managed)-Number(a.managed))){
  let h=s.nodes.find(a=>a.host===m.name);
  if(!h){
   h=add(!m.managed&&/^docker-desktop/i.test(m.name)?'docker':'wsl',0,m.name);
   h.host=m.name;h.fixed=true;
   if(first){h.x=402;h.y=17;h.open=h.t==='wsl';first=false}else place(h)
  }
  h.managed=!!m.managed&&!m.linked;
  if(h.revisionKey===fingerprint([m.start,m.keep,m.recover,m.delay,m.plan]))continue;
  h.revisionKey=fingerprint([m.start,m.keep,m.recover,m.delay,m.plan]);
  Object.assign(h,{keep:!!m.keep,recover:!!m.recover,managed:!!m.managed&&!m.linked,login:!!m.start,seconds:m.delay??15});
  for(const a of children(h.id).filter(n=>n.profile))drop(a);
  const k='1-'+h.id;
  s.links=s.links.filter(l=>key(l)!==k);delete s.rules[k];
  if(h.login)wire(1,h.id,'start',h.seconds);
  for(const optional of [false,true]){
   const list=(m.plan||[]).map((u,index)=>({...u,index})).filter(u=>!!u.optional===optional);
   if(!list.length)continue;
   const f=add('folder',h.id,optional?'Дополнительные':'Основные');
   Object.assign(f,{profile:true,fixed:true,required:!optional,x:26,y:optional?235:103});
   list.forEach((u,i)=>Object.assign(add('svc',f.id,unitName(u.id),i),{unit:u.id,scope:u.id.split('/')[0],machine:m.name,required:!optional,planIndex:u.index}))
  }
 }
 const queue=node(6);
 if(queue.hash!==fingerprint(base.steps)){
  for(const a of children(6))drop(a);
  loadSteps(6,base.steps);queue.hash=fingerprint(base.steps)
 }
 const seen=new Set();
 for(const n of s.nodes.filter(n=>n.binding)){
  const i=base.rules.findIndex((r,i)=>!seen.has(i)&&n.binding===fingerprint(r));
  if(i<0){if(group(n))drop(n);else{delete n.binding;delete n.index;n.on=false;n.unbound=true}continue}
  n.index=i;seen.add(i)
 }
 base.rules.forEach((r,i)=>{
  if(seen.has(i))return;
  const g=add('folder',0,r.name);
  Object.assign(g,{beforeQueue:!!r.beforeQueue,index:i,binding:fingerprint(r),on:r.on,trigger:triggerName(r.t),atTime:r.time,legacy:!r.graph,original:true});
  place(g);if(r.t===0)wire(1,g.id,'start');
  if(r.graph)loadSteps(g.id,r.graph,r)
  placeWorkflow(g,r)
 });
 if(!valid(prior)){
  // Reserve the first column for Windows and the Airkeep queue. Keep each distribution visible.
  const compact=base.machines.length>2||base.rules.length>1;
  const roots=children(0).filter(n=>n.id!==1&&n.id!==6);
  if(compact){
   roots.forEach((n,i)=>{n.open=false;n.x=408+Math.floor(i/4)*370;n.y=17+(i%4)*131});
  }else if(roots.length>2){roots[2].x=780;roots[2].y=17}
  if(!roots.length){node(6).x=403;node(6).y=17}
 }
 if(!node(s.sel))s.sel=1;
 for(const n of s.nodes){
   if(n.binding&&base.rules[n.index])loadMeta(n,base.rules[n.index])
   if(n.step==null)continue
   let owner=node(n.p)
   while(owner&&!owner.binding)owner=node(owner.p)
   const step=under(n,6)?base.steps[n.step]:base.rules[owner?.index]?.graph?.[n.step]
   hydrateStep(n,step)
 }
 protectedIds=new Set(s.nodes.filter(n=>n.fixed||n.binding||n.origin).map(n=>n.id));
}
function changeBase(next){
 return !same([base.rules,base.steps,base.machines.map(x=>[x.name,x.revision]),base.token],[next.rules,next.steps,next.machines.map(x=>[x.name,x.revision]),next.token])
}
function refresh(){
 syncTrial()
 if(pending||libDrag||drag)return;
 const next=io.read();
 if((base.login!==next.login||base.pulse!==next.pulse||base.pulseHint!==next.pulseHint)&&!drag){
   base.login=next.login;base.pulse=next.pulse;base.pulseHint=next.pulseHint;base.pulseLabel=next.pulseLabel;draw()
 }
 if(changeBase(next)){
  if(lanes.length||identity()!==savedKey){stale=true;changes();status('Настройки изменились. Откати черновик для загрузки новой версии.');return}
  reload(next);return
 }
 inventory();
 if(adding&&!libDrag&&q('.items')&&catalogStamp!==catalogKey()){catalogStamp=catalogKey();filterPalette(searchTerm)}
 const live=q('[data-live-run]')
 renderActivity()
 if(live){const next=liveTools();if(live._last!==next){live.innerHTML=next;live._last=next}}
 const reportNode=q('[data-report]')
 if(reportNode)reportNode.textContent=(io.live().report||[]).join(' · ')
 for(const el of stage.querySelectorAll('[data-health]'))el.textContent=statusOf(node(+el.dataset.health))
}
function reload(next){
 camReturn=null;q('[data-a=return]').hidden=true;closeRoutes()
 base=next;stale=false;reset();history=[];future=[];report={};inventory();project();
 baseline=clone();savedKey=identity();draw();center()
}
function answer(ok,why){
 pending=false;root.inert=false;
 if(ok){clearTimeout(workingTimer);hasWorking=offerWorking=false;approved=true;reload(io.read());status(why||'Изменения применены','check')}
 else{changes();status(why||'Изменения отклонены. Черновик сохранён.')}
}
function commit(apply){
 if(lanes.length)return exitLane(apply)
 if(pending)return;
 if(!apply){forgetWorking();const current=io.read();reload(current);status('Черновик отменён. Восстановлено последнее применённое состояние.','check');return}
 if(stale||changeBase(io.read())){stale=true;status('Изменения в профиле. Откати черновик и повтори.');return}
 if(savedKey===identity())return;
 try{
  stop();const payload=compileBoard();
  // A save includes both revisions for conflict detection. Keep storage
  // budgets per section instead of charging the duplicated base to layout.
  const bytes=v=>new TextEncoder().encode(JSON.stringify(v)).length
  if(bytes(payload.layout)>420000||JSON.stringify(payload).length>1350000)
    throw Error(tr2('Доска слишком большая для сохранения','Board too large to save'))
  if(!same(payload.rules,payload.base)&&bytes(payload.rules)>150000)
    throw Error(tr2('Слишком много данных сценариев. Сократите текст или число шагов.','Too much workflow data. Shorten text or reduce the number of steps.'))
  if(!same(payload.steps,payload.old)&&bytes(payload.steps)>100000)
    throw Error(tr2('Слишком много данных в очереди запуска','Too much data in the startup queue'))
  pending=true;root.inert=true;status('Проверка и сохранение…');io.apply(payload);
 }catch(e){answer(false,e.message)}
}
const triggerName=t=>['При входе','По расписанию','Остановка службы','Порог памяти','Запуск приложения','Пробуждение','Запуск WSL','Вручную','Системное событие'][t];
function size(n){
 if(!paint)return measureNode(n)
 if(!paint.size.has(n.id))paint.size.set(n.id,measureNode(n))
 return paint.size.get(n.id)
}
function measureNode(n){
 if(n.open&&sessionKind(n.raw?.kind))return {w:268,h:127+49*Math.min(5,Math.max(1,n.raw.actions?.length||0))}
 if(!n.open)return n.p?{w:(n.id===11||n.profile)?221:n.unit?196:165,h:86}:{w:(n.id===6||n.host||n.binding)?264:179,h:95};
 const x=n.id===1?150:0;
 return {w:Math.max((n.id===1||n.host)?275:205,...children(n.id).map(a=>a.x+size(a).w+25)),h:Math.max((n.id===1||n.host)?366:168,...children(n.id).map(a=>a.y+size(a).h+27+x))}
}
const at=n=>{const a=n.p?at(node(n.p)):{x:0,y:0};return {x:n.x+a.x,y:n.y+a.y}};
const port=(n,out)=>{const a=at(n),d=size(n);return {x:a.x+(out?d.w:0),y:a.y+(n.open?d.h*.54:n.p?60:68)}};
let multi=[],baseline='',approved=false;
const selected=()=>multi.length?multi:[s.sel],isSelected=id=>selected().includes(id)&&!edge&&!adding;
function identity(){
 const byCard=new Map()
 for(const b of s.nodes)if(b.shifts?.length)for(const shift of [...b.shifts].reverse()){
   if(!byCard.has(shift[0]))byCard.set(shift[0],[])
   byCard.get(shift[0]).push(shift)
 }
 const nodes=s.nodes.map(({open,shifts,...a})=>{
   for(const [,x,y,xx,yy] of byCard.get(a.id)||[])if(a.x===xx&&a.y===yy){a.x=x;a.y=y}
   return a
 })
 return JSON.stringify({nodes,links:s.links,rules:s.rules,shelf:personal()})
}
let savedKey='';
const local=(x,y)=>{const r=view.getBoundingClientRect();return {x:(x-r.left-tx)/zoom,y:(y-r.top-ty)/zoom}};
const links=id=>s.links.filter(l=>l.includes(id)),key=l=>l.join('-');
const clone=()=>JSON.stringify(s);
let offerWorking=base.boardRecovery===true,hasWorking=offerWorking,workingTimer=0
function forgetWorking(){
 clearTimeout(workingTimer)
 if(hasWorking)io.exec('studioWorking',{op:'forget',token:base.token})
 hasWorking=offerWorking=false;q('.draftBar').hidden=true
}
function workingState(dirty){
 if(typeof base.boardRecovery!=='boolean'||lanes.length||pending)return
 const banner=q('.draftBar')
 clearTimeout(workingTimer)
 banner.hidden=!offerWorking||dirty
 if(!banner.hidden){
    banner.querySelector('span').textContent=tr2('В памяти остался черновик этого сеанса. Восстановление не запускает сценарии.','There is an unsaved draft in memory for this session. Restoring it will not run workflows.')
    q('[data-draft-recover=open]').textContent=tr2('Вернуть на холст','Recover draft')
    q('[data-draft-recover=forget]').textContent=tr2('Отбросить','Discard')
    return
 }
 if(!dirty){if(hasWorking)forgetWorking();return}
 if(stale||s.proposal!=null)return
 // Coalesce typing, dragging and rapid edits. Do not retain a proposal or
 // overwrite an offered draft merely because someone started another edit.
 if(offerWorking)return
 workingTimer=setTimeout(()=>{
   if(lanes.length||pending||stale||s.proposal!=null||identity()===savedKey)return
   const data=structuredClone(s)
   delete data.proposal
   if(new TextEncoder().encode(JSON.stringify(data)).length>420000){
      forgetWorking();status(tr2('Черновик слишком большой для восстановления сеанса','Draft too large for session recovery'));return
   }
   io.exec('studioWorking',{op:'keep',token:base.token,data})
   hasWorking=true
 },700)
}
function acceptWorking(reply){
 if(reply.error){
    offerWorking=hasWorking=false;q('.draftBar').hidden=true
    return status(tr2('Копия этого сеанса недоступна. Настройки не изменены.','Session copy unavailable. Settings unchanged.'),'circle-alert')
 }
 if(!offerWorking||pending||stale||lanes.length||reply.token!==base.token||identity()!==savedKey||changeBase(io.read()))return
 const previous=clone()
 try{
    if(!valid(reply.data)||reply.data.proposal!=null)throw Error()
    remember(previous);reset();s=structuredClone(reply.data)
    offerWorking=false;closeRoutes();draw();center()
    status(tr2('Черновик возвращён. Проверьте его перед применением.','Draft recovered. Review it before applying.'),'check')
 }catch{
    s=JSON.parse(previous);offerWorking=false;draw();center()
    status(tr2('Не удалось открыть черновик сеанса','Cannot open the session draft'),'circle-alert')
 }
}
function changes(){
 const dirty=identity()!==savedKey||stale;
 const restore=q('[data-a=restore]')
 restore.hidden=lanes.length>0||!base.canRestore||dirty;restore.title=tr2('Восстановить предыдущую сохранённую доску','Restore the previous saved board')
 restore.setAttribute('aria-label',restore.title)
 const past=q('[data-a=versions]')
 past.hidden=restore.hidden;past.title=tr2('Сравнить версии доски','Compare board versions')
 past.setAttribute('aria-label',past.title)
 q('[data-a=apply]').disabled=!dirty||stale;q('[data-a=revert]').disabled=!dirty;
 q('.changes').textContent=stale?'Настройки изменены · откатите черновик':dirty?'Черновик · есть изменения':approved?'Изменения применены':'Без изменений';
 q('.changes').classList.toggle('changed',dirty)
 workingState(dirty)
}
function save(){changes()}
function valid(t){
 if(t?.v!==6||!Array.isArray(t.nodes)||!Array.isArray(t.links)||!t.rules)return false;
 const byId=new Map(t.nodes.map(n=>[n.id,n]));
 return byId.size===t.nodes.length&&byId.has(t.sel)&&byId.get(1)?.t==='win'&&byId.get(11)?.t==='login'&&byId.get(6)?.t==='queue'&&Number.isInteger(t.next)&&t.next>Math.max(...byId.keys())&&t.nodes.every(n=>{
  if(!Object.hasOwn(types,n.t)||!Number.isInteger(n.id)||typeof n.title!=='string'||!Number.isFinite(n.x)||!Number.isFinite(n.y))return false;
  for(let a=n,k=0;a.p;k++){if(k>t.nodes.length||!byId.has(a.p))return false;a=byId.get(a.p)}
  return true
 })&&t.links.every(l=>l.length===2&&l.every(i=>byId.has(i)))
}
function status(t='Ctrl + ЛКМ — несколько блоков · Ctrl+G — группа · Shift + протяжка — рамка',i='mouse-pointer-2'){q('footer').innerHTML=ico(i)+esc(t);icons()}
function steps(n){const k=children(n.id).length;return k+' '+(k%10===1&&k!==11?'шаг':k%10>=2&&k%10<=4&&(k<10||k>=20)?'шага':'шагов')}
function reset(){armed=null;edge=null;adding=null;multi=[];stop()}
let report={},pickedTest=0;
function stop(){
 if(!run)return
 clearInterval(run.timer);run=null
 stage.querySelectorAll('.pending').forEach(el=>el.classList.remove('pending'))
 q('.trialRail').hidden=true
 trialButton();wires()
}
function clearReport(){report={};pickedTest=0;badges();if(q('.result'))q('.result').innerHTML=''}
function buttons(){q('[data-a=undo]').disabled=!history.length;q('[data-a=redo]').disabled=!future.length;q('.stats').textContent='Блоки · '+s.nodes.length+'     /     Связи · '+s.links.length}
function remember(snapshot=clone()){history.push(snapshot);if(history.length>35)history.shift();future=[];stop();clearReport();buttons()}
function undo(redo){const from=redo?future:history;if(!from.length)return;(redo?history:future).push(clone());s=JSON.parse(from.pop());reset();clearReport();draw();center();save();status(redo?'Правка повторена':'Правка отменена','history')}
let showReferences=true,camReturn=null,mapFrame=0
function camera(){
 paintAtlas()
 stage.style.transform='translate('+tx+'px,'+ty+'px) scale('+zoom+')';
 view.style.backgroundSize=22*zoom+'px '+22*zoom+'px';view.style.backgroundPosition=tx+'px '+ty+'px';q('output').textContent=Math.round(zoom*100)+'%';
}
function center(){
 if(!view.clientWidth)return;
 if(s.cam){zoom=s.cam.z;tx=view.clientWidth/2-s.cam.x*zoom;ty=view.clientHeight/2-s.cam.y*zoom}
 else fit(false);
 camera();
}
function snapshot(){s.cam={x:(view.clientWidth/2-tx)/zoom,y:(view.clientHeight/2-ty)/zoom,z:zoom}}
function fit(explicit){
 const list=children(0),x=Math.min(...list.map(n=>n.x)),y=Math.min(...list.map(n=>n.y)),w=Math.max(...list.map(n=>n.x+size(n).w))-x,h=Math.max(...list.map(n=>n.y+size(n).h))-y;
 zoom=Math.max(.16,Math.min(1.3,(view.clientWidth-34)/w,(view.clientHeight-34)/h));
 tx=(view.clientWidth-w*zoom)/2-x*zoom;ty=(Math.min(575,view.clientHeight)-h*zoom)/2-y*zoom;
 if(h*zoom>541)ty=(view.clientHeight-h*zoom)/2-y*zoom;
 if(!explicit&&zoom<.70){zoom=.74;tx=14-x*zoom;ty=12-y*zoom}
 if(explicit)snapshot();camera();
}
function scale(f,x=view.clientWidth/2,y=view.clientHeight/2){const z=Math.max(.16,Math.min(2.2,zoom*f));tx=x-(x-tx)*z/zoom;ty=y-(y-ty)*z/zoom;zoom=z;camera();snapshot();save()}
const blockArt={
 channel:['bell','#6cdfb4'],http:['lan','#72c8fc'],browser:['webStep','#78d6dd'],desktop:['appWindow','#93bdfa'],
 sub:['layers','#bd9aff'],repeat:['refresh','#b7a8f0'],parallel:['fork','#b7a8f0'],branch:['fork','#f1c879'],
 log:['list','#9cabbf'],probe:['resources','#6cdfb4'],compare:['target','#efc16b'],logic:['fork','#efc16b'],builtin:['terminal','#bfaff9']
}
function stepArt(n){return n.raw?blockArt[n.raw.kind]||types[n.t]:types[n.t]}
function position(n){const {w,h}=size(n);return 'left:'+n.x+'px;top:'+n.y+'px;width:'+w+'px;height:'+h+'px;--c:'+shade(n)}
function pin(n,out){
 const side=out?'out':'in',p=port(n,out),a=at(n),label=(out?'Выход · ':'Вход · ')+n.title;
 return '<button class="port '+(s.links.some(l=>l[out?0:1]===n.id)?'wired':'')+'" aria-label="'+esc(label)+'" data-port="'+side+'" data-id="'+n.id+'" style="left:'+(p.x-a.x)+'px;top:'+(p.y-a.y)+'px;--pin:'+shade(n)+'"></button>';
}
function text(n){
 const t=n.t,summary=group(n)?steps(n):n.detail;
 const first=n.on?(t==='wait'?n.delay+' с':n.p&&n.delay?'Через '+n.delay+' с':summary):'Отключено';
 const second=t==='win'?'Вход в систему':!s.links.some(l=>l[1]===n.id&&rule(key(l)).when!=='ref'&&rule(key(l)).on!==false)&&!n.p?'Вручную':n.delay&&t!=='wait'?'Через '+n.delay+' с':group(n)?'По связи':types[t][2];
 if(n.id===11)return '<span class="sub">Автовход · '+esc(base.login||'—')+'</span><span class="minor">Airkeep · '+(esc(base.pulseLabel||'')||(base.pulse?'вкл.':'выкл.'))+'</span>';
 if(n.host)return '<span class="sub" data-health="'+n.id+'">'+statusOf(n)+'</span><small>'+(!n.managed?'Внешнее управление':n.login?'При входе':n.keep?'Удержание':'Вручную')+'</small>';
 if(n.id===6)return '<span>'+steps(n)+'</span><small class="activityLine" data-activity="6"></small>';
 if(n.t==='folder'&&!n.profile&&n.binding)return '<span>'+esc(n.on?n.trigger:'Отключено')+' · '+steps(n)+'</span><small class="activityLine" data-activity="'+n.id+'"></small>'
 if(n.t==='frame'||n.t==='folder'&&!n.profile)return '<span>'+steps(n)+'</span><small>'+esc(n.dry?'Только моделирование':!n.on?'Отключено':n.t==='frame'?'Без своего запуска':n.trigger||'Вручную')+'</small>';
 if(n.raw){
   const x=n.raw,kind=proOptions()[x.kind]||x.kind
   const target=remoteKinds.includes(x.kind)&&availableTargets(x.kind).find(t=>t.id===x.connection)
   const info=target?(x.kind==='http'?x.method+' · ':x.actions?.length?x.actions.length+' × ':'')+target.label:x.parts?kind+' · '+x.parts.reduce((count,p)=>count+(p.graph||[]).length,0):kind
   return '<span>'+esc(n.on?info:tr2('Выключено','Disabled'))+'</span><small>'+esc((x.parameters?.length?tr2('Ввод · ','Inputs · ')+x.parameters.length+'  ':'')+(x.out?'→ '+x.out:x.arg||x.machine||x.sensor||''))+'</small>'
 }
 if(n.lib)return '<span>'+esc(n.value||n.detail)+'</span><small>'+esc(!executable.has(n.t)?'Только моделирование':n.env||'Локально')+'</small>';
 if(n.demo)return '<span class="sample">Пример · входов '+inbound(n).length+'</span>';
 if(n.profile)return '<span class="minor">'+steps(n)+'</span><span>'+ (n.required===false?'По выбору':'Обязательные')+'</span>';
 if(t==='svc'&&n.unit)return '<span class="minor">'+(n.unit.endsWith('.timer')?'Таймер':'Служба')+' · '+(n.scope==='system'?'система':'пользователь')+'</span>';
 if(t==='auto'||t==='app'||t==='ws')return '<span class="minor">'+(t==='ws'?'Служба Windows':'Приложение')+'</span><span>'+esc(!n.on?'Отключено':t!=='ws'?n.mode:n.mode==='Вручную'?n.detail:n.mode)+'</span>';
 return '<span '+(first.length>17?'title="'+esc(first)+'"':'')+'>'+esc(first)+'</span>'+(n.p?'':'<span class="minor">'+esc(second)+'</span>');
}
function anchored(n){
 if(!n.open)return '';
 if(n.id===1)return '<div class="shortcuts"><span class="fixed">'+ico('lock-keyhole')+'Закреплённые разделы</span>'+
 '<button data-nav="services">'+ico('server-cog')+'<span><b>Службы</b><small>Windows и WSL</small></span>'+ico('arrow-up-right')+'</button>'+
 '<button data-nav="startup">'+ico('list-restart')+'<span><b>Автозагрузка</b><small>Приложения и задачи</small></span>'+ico('arrow-up-right')+'</button></div>';
 if(n.host)return '<div class="facts"><b data-health="'+n.id+'">'+statusOf(n)+'</b><br>'+[!n.managed?'Внешнее управление':n.keep?'Удержание':'Без удержания',n.recover?'Восстановление':''].filter(Boolean).join(' · ')+'</div>';
 if((n.id===6||n.binding)&&group(n)&&children(n.id).length)return '<small class="activityLine expandedMeta" data-activity="'+n.id+'"></small>'
 if(group(n)&&!children(n.id).length)return '<div class="emptyStep"><button data-inside="'+n.id+'">'+ico('plus')+'Добавить блок</button></div>';
 return ''
}
// Resolve the labels at paint time only. Saved layouts keep their opaque IDs.
function actionData(n){
 const x=n.raw
 if(!x||!sessionKind(x.kind))return null
 const target=availableTargets(x.kind).find(t=>t.id===x.connection)
 const list=(x.actions||[]).map(id=>target?.controls?.find(c=>c.id===id))
 const missing=tr2('Недоступно','Unavailable')
 const title=target?debugTitle(target.label):missing
 const unavailable=!target||list.some(c=>!c)
 const label=c=>c?debugTitle(c.label)||op(c):missing
 const op=c=>c?c.parameter?tr2('Ввод при запуске','At run time')+' · '+c.parameter.key:io.operation?.(x.kind,c.op)||c.op:tr2('Проверьте подключение','Check connection')
 const symbol=c=>!c?'circle-alert':({read:'resources',rows:'list',checked:'eye',click:'mouse-pointer-2',check:'check',uncheck:'x',select:'list',wait:'time',
    fill:'pencil',open:'webStep',assist:'user',file:'folder',snapshot:'display',minimize:'minus',maximize:'max',restore:'copies'})[c.op]||'list'
 const caution=c=>c&&!['read','rows','sum','minimum','maximum','checked','wait','open'].includes(c.op)
 const note=unavailable?missing:!n.on?tr2('Отключено','Disabled'):x.parameters?.length?tr2('Ввод при запуске · ','Run inputs · ')+x.parameters.length:x.out?'→ '+debugTitle(x.out):list.length?op(list.at(-1)):tr2('Нет действий','No actions')
 const description=list.map((c,i)=>(i+1)+'. '+label(c)+' · '+op(c)+(c?.delay?' · +'+c.delay+tr2(' с',' s'):'' )).join('\n')
 return {target,list,unavailable,title,note,description,label,op,symbol,caution}
}
function compactAction(v){
 const first=v.list[0],more=v.list.length-1
 const top=v.unavailable?v.title:first?v.label(first):v.title
 return '<span class="miniAction'+(v.unavailable?' lost':'')+'" data-literal title="'+esc(v.title+'\n'+v.description)+'">'+
  ico(v.symbol(first))+'<b>'+esc(top)+'</b>'+(more>0?'<em>+'+more+'</em>':'')+'</span><small data-literal>'+esc(v.note)+'</small>'
}
function actionSheet(n,v){
 const block=n.raw,sec=tr2(' с',' s')
 const title=tr2('Изменить шаг','Edit step')
 const delay=block.delay||n.delay||0
 const count=v.list.length
 return '<div class="actionSheet" data-literal><div class="actionHeader"><b class="'+(v.unavailable?'lost':'')+'" title="'+esc(v.title)+'">'+esc(v.title)+'</b>'+
  (delay?'<i>+'+delay+sec+'</i>':'')+'<i>'+count+' / 20</i></div><ol aria-label="'+tr2('Порядок действий','Action order')+'">'+
  (count?v.list.map((c,i)=>'<li><button class="orderItem'+(!c?' lost':'')+'" data-guide="edit" data-at="raw." data-action-owner="'+n.id+'" data-offset="'+i+
   '" title="'+esc(title+' '+(i+1)+' · '+v.label(c))+'"'+(v.unavailable||!io.openGuide?' disabled':'')+'>'+
   '<i>'+(i+1)+'</i><span class="verb'+(v.caution(c)?' input':'')+'">'+ico(v.symbol(c))+'</span><span><b>'+esc(v.label(c))+'</b><small>'+esc(v.op(c))+'</small></span>'+
   (c?.delay?'<em>+'+c.delay+sec+'</em>':'')+'</button></li>').join(''):
    '<li class="emptyAction">'+tr2('Добавьте действие из подключения.','Choose an action from a connection.')+'</li>')+
   '</ol><div><small title="'+esc(v.note)+'">'+esc(v.note)+'</small>'+
   (io.openGuide?'<button class="editActions" data-guide="edit" data-at="raw." data-action-owner="'+n.id+'">'+ico('pencil')+tr2('Настроить','Edit actions')+'</button>':'')+'</div></div>'
}
function card(n){
 const a=group(n),name=esc(n.title),actions=actionData(n);
 const rank=loginRanks.get(n.id);
 return '<div class="node '+(actions?'actionBlock ':'')+(n.p?'child ':'')+(n.open?'expanded ':'')+(isSelected(n.id)?'chosen ':'')+(n.on?'':'off')+'" data-node="'+n.id+'" style="'+position(n)+'">'+
 '<div class="heading"><button class="move" data-move="'+n.id+'" aria-label="'+name+'" '+(n.title.length>13?'title="'+name+'"':'')+'>'+ico(stepArt(n)[0])+'<b>'+name+'</b></button>'+
 (actions?'<button class="fold" data-fold="'+n.id+'" aria-expanded="'+!!n.open+'" aria-label="'+
   (n.open?tr2('Свернуть действия','Collapse actions'):tr2('Показать действия','Show actions'))+' · '+name+'">'+ico(n.open?'up':'down')+'</button>':
    a?(n.open&&size(n).w>245?'<button data-inside="'+n.id+'" class="insert">'+ico('plus')+'Шаг</button>':'')+'<button class="fold" data-fold="'+n.id+'" aria-expanded="'+!!n.open+'" aria-label="'+(n.open?'Свернуть ':'Раскрыть ')+name+'">'+ico(n.open?'chevrons-down-up':'chevrons-up-down')+'</button>':'')+'</div>'+
 (rank!=null&&loginRanks.size>1?'<span class="orderBadge">'+tr2('Вход','Sign-in')+' · '+(rank+1)+'</span>':'')+
 (n.open?actions?actionSheet(n,actions):layer(n.id)+anchored(n):'<button class="summary" data-move="'+n.id+'">'+(actions?compactAction(actions):text(n))+'</button>')+(n.pause?'<span class="pinpoint"></span>':'')+
 (n.t==='frame'?'':pin(n,false)+pin(n,true))+(inbound(n).length>1?gate(n,'join'):'')+'</div>';
}
function layer(id){return '<svg class="cables" data-layer="'+id+'" aria-hidden="true"></svg>'+children(id).map(card).join('')+(id?'':'<svg class="cables cross" data-layer="-1" aria-hidden="true"></svg><div class="labels"></div>')}
function curve(a,b){
 if(b.x<=a.x&&Math.abs(b.y-a.y)>=96){
  const y=(a.y+b.y)*.5+(b.y>a.y?-15:15),x=(a.x+b.x)*.5;
  return 'M'+a.x+' '+a.y+' C'+(a.x+38)+' '+a.y+' '+(a.x+38)+' '+y+' '+x+' '+y+' S'+(b.x-38)+' '+b.y+' '+b.x+' '+b.y;
 }
 const bend=Math.max(22,Math.abs(b.x-a.x)*.5);
 return 'M'+a.x+' '+a.y+' C'+(a.x+bend)+' '+a.y+' '+(b.x-bend)+' '+b.y+' '+b.x+' '+b.y;
}
let runPaint={id:null,source:null,vars:{},stamp:''}
const debugValue=(key,v)=>/pass|secret|cookie|token|key|auth|credential|bearer|otp|pin|private/i.test(key)||!['number','boolean'].includes(typeof v)?'•••':v
const debugPairs=values=>Object.entries(values||{}).map(([k,v])=>k+' = '+debugValue(k,v)).join(' · ')
const debugTitle=name=>String(name||'').replace(/(?:bearer\s+\S+|(?:pass(?:word)?|token|secret|api[-_]?key|cookie|authorization)\s*[:=]\s*.+)/ig,'•••')
function wires(){
 const layers={0:'','-1':''};s.nodes.filter(n=>n.open).forEach(n=>layers[n.id]='');
 let labels='';const slots={},taken=[];
 // Read one set of bounds per paint, not once per link. A cross-group
 // wire lives above the cards. Sibling wires share the parent's layer.
 const boxes=[],siblings=new Map()
 for(const n of s.nodes)if(visible(n)){
   const {x,y}=at(n),{w,h}=size(n)
   const box={n,x,y,right:x+w,bottom:y+h}
   if(!siblings.has(n.p))siblings.set(n.p,[])
   siblings.get(n.p).push(box)
   if(!n.open||sessionKind(n.raw?.kind))boxes.push(box)
 }
 for(const l of s.links){
  if(!showReferences&&rule(key(l)).when==='ref')continue;
  const [i,j]=l,src=node(i),dst=node(j);if(!src||!dst)continue;
  const a=shown(src),b=shown(dst);
  if(a===b)continue;
  const start=port(a,true),end=port(b,false),k=key(l),r=rule(k);
  const pair=a.id+'-'+b.id,idx=slots[pair]||0;slots[pair]=idx+1;
  const offset=idx?(idx%2?1:-1)*Math.ceil(idx/2)*50:0;
  let d=curve(start,end);
  if(offset){
   const span=Math.max(26,(end.x-start.x)*.5);
   d='M'+start.x+' '+start.y+' C'+(start.x+span)+' '+(start.y+offset*4/3)+' '+(end.x-span)+' '+(end.y+offset*4/3)+' '+end.x+' '+end.y;
  }
  const color=r.on===false?'var(--sub)':r.when==='fail'?'var(--red)':r.when==='ref'?'var(--violet)':r.when==='end'?'var(--warn)':'color-mix(in srgb,'+shade(a)+' 55%,var(--accent))';
  const lane=a.p===b.p?a.p:-1;
  const gap=end.x-start.x,dy=end.y-start.y;
  const obstacles=lane<0?boxes:siblings.get(lane)||[]
  let bypass=null
  if(gap>90&&obstacles.length){
   // The default compact board may have multiple rows of environments.
   // Find a clear corridor across all intervening columns. A straight
   // midpoint test misses the shoulders of the cubic near each port.
   const between=obstacles.filter(z=>z.n!==a&&z.n!==b&&z.x>start.x&&z.right<end.x)
   const peak=Math.min(start.y,end.y)+Math.min(offset,0),low=Math.max(start.y,end.y)+Math.max(offset,0)
   if(between.some(z=>z.y-6<low&&z.bottom+6>peak)){
    const spans=between.map(z=>[z.y-17,z.bottom+17]).sort((u,v)=>u[0]-v[0])
    let y=(start.y+end.y)/2+offset,up=y,down=y
    for(const [lo,hi] of spans)if(down>lo&&down<hi)down=hi
    for(let i=spans.length-1;i>=0;i--)if(up>spans[i][0]&&up<spans[i][1])up=spans[i][0]
    bypass=y-up<down-y?up:down
    const x1=start.x+Math.min(36,...between.map(z=>(z.x-start.x)*.65))
    const x2=end.x-Math.min(36,...between.map(z=>(end.x-z.right)*.65))
    d='M'+start.x+' '+start.y+' C'+x1+' '+start.y+' '+start.x+' '+bypass+' '+x1+' '+bypass+' L'+x2+' '+bypass+' C'+end.x+' '+bypass+' '+x2+' '+end.y+' '+end.x+' '+end.y;
   }
  }
  const liveEdge=runPaint.id===dst.id&&runPaint.source===src.p&&r.when!=='ref'
  // Leave the completed route visible, but only animate the current step.
  const fired=run?.fired.has(k)
  const traceClass=liveEdge||fired&&!run.paused&&run.live.has(dst.id)?'flow':fired?'traced':''
  const output=src.raw?.out||src.resultName
  const actual=output&&runPaint.source===src.p&&Object.hasOwn(runPaint.vars,output)?String(debugValue(output,runPaint.vars[output])):''
  layers[lane]+='<path class="hit" data-edge="'+k+'" d="'+d+'"/><path class="cord '+(edge===k?'trace ':'')+traceClass+'" stroke="'+color+'" stroke-dasharray="'+(r.when==='ref'?'4 6':r.when==='fail'?'9 4':'none')+'" d="'+d+'"/>';
  let label=({start:'Старт',success:'Успех',fail:'Ошибка',end:'Финиш',ref:'Привязка'})[r.when];
  if(r.delay&&r.when!=='ref')label=(gap>142?label+' · ':'')+'+'+r.delay+' с';
  if(actual)label=(gap>160?label+' · ':'')+actual
  if(r.on===false)label='Выкл.';
  if((actual||r.when!=='success'||r.delay||edge===k||r.on===false)&&(gap>100||Math.abs(dy)>113&&gap<1)){
   let y=bypass??((start.y+end.y)/2+offset+(!offset&&gap<=0?(dy>0?-15:15):0));
   const x=(start.x+end.x)/2;
   while(taken.some(p=>Math.abs(p.x-x)<80&&Math.abs(p.y-y)<27))y+=28;
   if(obstacles.some(z=>z.n!==a&&z.n!==b&&x>z.x-36&&x<z.right+36&&y>z.y-14&&y<z.bottom+14))continue;
   taken.push({x,y});
   labels+='<button class="edgeLabel '+(edge===k?'current':'')+'" data-line="'+k+'" style="--ink:'+color+';left:'+(start.x+end.x)/2+'px;top:'+y+'px" aria-label="'+esc(src.title+' → '+dst.title+' · '+label)+'">'+label+'</button>';
  }
 }
 const host=stage.querySelector('.labels');if(host&&host.contentKey!==labels){host.innerHTML=labels;host.contentKey=labels}
 if(armed?.point){
  const n=node(armed.id),a=port(n,armed.out),b=armed.point;
  layers[-1]+='<path class="cord" stroke="#90e4ff" stroke-dasharray="6 4" d="'+(armed.out?curve(a,b):curve(b,a))+'"/>';
 }
 stage.querySelectorAll('svg[data-layer]').forEach(svg=>{
  const id=+svg.dataset.layer,n=node(id);
  const o=n?at(n):{x:0,y:0};
  const html='<g transform="translate('+(-o.x)+' '+(-o.y)+')">'+layers[id]+'</g>';
  if(svg.contentKey!==html){svg.innerHTML=html;svg.contentKey=html}
 });
}
function sync(){
 paintAtlas()
 stage.querySelectorAll('[data-node]').forEach(el=>{
  const n=node(+el.dataset.node);el.style.cssText=position(n);
  el.classList.toggle('chosen',isSelected(n.id));
  el.classList.toggle('off',!n.on);
  el.querySelectorAll(':scope > .port').forEach(btn=>{const p=port(n,btn.dataset.port==='out'),a=at(n);btn.style.left=p.x-a.x+'px';btn.style.top=p.y-a.y+'px'});
 });
 wires();
}
function line(l){
 const left=l[0]===s.sel,other=node(l[left?1:0]);
 return '<button data-line="'+key(l)+'">'+ico(left?'arrow-right':'arrow-left')+esc(other.title)+'</button>';
}
function go(to){if(to!=='board'){stop();io.go(to)}}
function pagesHtml(page,total,attr){
 if(total<2)return '';
 return '<div class="pages"><button data-'+attr+'="-1" '+(page?'':'disabled')+' aria-label="Назад">'+ico('left')+'</button><span>'+(page+1)+' / '+total+'</span><button data-'+attr+'="1" '+(page+1>=total?'disabled':'')+' aria-label="Далее">'+ico('right')+'</button></div>'
}
function reveal(id){
 go('board');const n=node(id);if(!n)return;
 for(let a=node(n.p);a;a=node(a.p)){a.open=true;makeRoom(a)}
 s.panel=true;s.page='setup';pick(id);draw();fit(true);save();
}
function selectField(label,k,options,value,by='k'){
 return '<label>'+label+'<select data-'+by+'="'+k+'">'+Object.entries(options).map(([v,name])=>'<option value="'+esc(v)+'" '+(value===v?'selected':'')+'>'+esc(name)+'</option>').join('')+'</select></label>'
}
const choices=list=>Object.fromEntries(list.map(x=>[x,x==='Pulse'?'Airkeep':x]));
function connection(){
 const [i,j]=edge.split('-').map(Number),a=node(i),b=node(j),r=rule(edge),limited=contextOnly(i,j);
 const point=n=>'<div class="target">'+ico(types[n.t][0])+'<b>'+esc(n.title)+'</b><small>'+esc(node(n.p)?.title||types[n.t][2])+'</small></div>';
 const why=limited?(b.t==='folder'&&!b.profile&&b.trigger!=='По связи'?tr2('Запуск задаёт триггер группы. Чтобы запускать по связи, измените триггер.','This group has its own trigger. Select the connection trigger to start it from another card.'):b.host||b.profile||b.planIndex!=null?'Связь · Только привязка':isNative(b)?'Штатным запуском управляет Windows. Для запуска по связи выбери Airkeep или ручной режим службы.':[1,11].includes(j)?'Вход в Windows задаёт начало маршрута. Обратная связь служит только для привязки.':'Автозапуск по этой связи замкнул бы цикл. Сохранена только привязка.'):'Привязка показывает зависимость без запуска.';
 return '<div class="tag">'+ico('cable')+'Свойства связи</div>'+point(a)+'<div class="tag">'+ico('arrow-down')+'Куда</div>'+point(b)+'<div class="rule"></div>'+
  '<label class="row">Связь включена<input type="checkbox" data-link="on" '+(r.on===false?'':'checked')+'></label>'+
  (limited?'<b>Только привязка</b>':selectField('Когда срабатывает','when',kinds,r.when,'link'))+
  (r.when==='ref'?'<small>'+why+'</small>':'<label>Задержка, с<input type="number" min="0" max="3600" data-link="delay" value="'+r.delay+'"></label>')+
  '<label>Зачем нужна связь<input maxlength="60" data-link="note" placeholder="Например, дождаться сети" value="'+esc(r.note||'')+'"></label>'+
  '<div class="tagline">'+esc(r.on===false?'Связь выключена':r.when==='ref'?'Без запуска':kinds[r.when]+' → '+(r.delay?'через '+r.delay+' с':'сразу')+' → '+b.title)+'</div>'+
  (r.when!=='ref'?'<button class="choice" data-a="between">'+ico('plus')+'Вставить блок</button>':'')+'<button class="danger" data-a="cut">'+ico('unlink')+'Разорвать связь</button>';
}
function winSettings(n){
 const service=n.t==='ws',options=choices([...new Set([n.title,...catalogs[n.t]])]);
 return selectField(service?'Служба Windows':'Приложение','title',options,n.title)+
 (service?selectField('Тип запуска','mode',choices(['Вручную','Автоматически','Отложенный','Отключена']),n.mode):selectField('Кто запускает','mode',choices(['Pulse','Windows']),n.mode))+
 (service&&n.mode==='Вручную'?selectField('Действие Airkeep','detail',choices(['Запустить','Перезапустить','Остановить']),n.detail):'')+
 (!service?'<label>Аргументы запуска<input data-k="args" maxlength="60" placeholder="Необязательно" value="'+esc(n.args||'')+'"></label>':'')+
 (isNative(n)?'<small>Входящие связи сохраняются как привязки. Airkeep не дублирует штатный запуск.</small>':'');
}
const families=[
 ['События','#75dbb7','zap'],
 ['Действия','#77cfff','play'],
 ['Условия','#ffb77f','git-branch'],
 ['Логика','#c9a1ff','workflow'],
 ['Организация','#efcd70','layers']
];
const entries=[
 ['signin',0,'Вход в Windows','Пользователь вошёл','Сеанс','Текущий пользователь','log-in'],
 ['bootpulse',0,'Запуск Airkeep','Монитор готов','Режим','Один раз'],
 ['wslevent',0,'Состояние WSL','Старт или остановка','Событие',['Запуск','Остановка'],'terminal'],
 ['clock',0,'Расписание','Время и периодичность','Время','09:00','calendar-clock'],
 ['manual',0,'Вручную','Кнопка запуска','Подпись','Запустить','mouse-pointer-2'],
 ['procEvent',0,'Процесс','Появился или завершился','Имя процесса','Code.exe','monitor'],
 ['svcEvent',0,'Смена статуса','Служба Windows или WSL','Служба','WSLService','server-cog'],
 ['loadEvent',0,'Порог нагрузки','CPU, RAM или GPU','Метрика',['CPU','RAM','GPU'],'activity'],
 ['connected',0,'Подключение сети','Сеть стала доступна','Сеть',['Любая','Ethernet','Wi-Fi'],'wifi'],
 ['wake',0,'Пробуждение','Выход из сна','Пауза, с','3','sun'],
 ['app',1,'Приложение','Запуск или автозагрузка',null,null,'app-window'],
 ['service',1,'Служба','Windows или systemd',null,null,'server-cog'],
 ['distro',1,'Дистрибутив WSL','Запуск или остановка','Действие',['Запустить','Остановить','Перезапустить'],'terminal'],
 ['container',1,'Контейнер Docker','Действие над контейнером','Имя контейнера','web','container'],
 ['cmd',1,'Команда','PowerShell или Bash',null,null,'square-terminal'],
 ['file',1,'Файл или папка','Действие с путём','Путь','~/projects','folder-open'],
 ['backup',1,'Копия WSL','Экспорт дистрибутива','Формат',['TAR','VHDX'],'archive'],
 ['power',1,'Питание','Сон и состояние экрана','Режим',['Не засыпать','Не гасить экран','Обычный режим'],'battery-charging'],
 ['http',1,'HTTP','Вызов API',null,null,'lan'],
 ['channel',1,'Канал уведомлений','Telegram · Webhook',null,null,'bell'],
 ['browser',1,'Браузер','Приватный сеанс',null,null,'webStep'],
 ['desktop',1,'Приложение Windows','Действия в окне',null,null,'app-window'],
 ['note',1,'Уведомление','Сообщение с результатом',null,null,'bell'],
 ['state',2,'Статус','Процесс или служба','Объект','WSLService'],
 ['network',2,'Сеть доступна','Доступ к узлу','Узел','localhost','wifi'],
 ['usage',2,'Нагрузка','Сравнение с порогом','Ресурс',['CPU','RAM','GPU'],'activity'],
 ['exists',2,'Файл существует','Проверка пути','Путь','~/projects','file-check'],
 ['previous',2,'Результат шага','Код или статус','Сравнить с',['Успех','Ошибка','Тайм-аут']],
 ['compare',2,'Значение переменной','Сравнение данных','Переменная','result'],
 ['time',2,'Время и дата','Интервал часов','Период','09:00–18:00','clock'],
 ['customTest',2,'Своя проверка','Команда и код выхода','Команда','echo ready','square-terminal'],
 ['gate',3,'AND / OR','Все или любой вход',null,null,'git-merge'],
 ['ifelse',3,'IF / ELSE','Да или нет','Выражение','result == 0','git-fork'],
 ['wait',3,'Пауза','Интервал в секундах',null,null,'timer'],
 ['probe',3,'Готовность','TCP, HTTP, процесс',null,null,'radio'],
 ['sub',3,'Подграф','Вложенный граф действий',null,null,'layers'],
 ['repeat',3,'Повтор','Число итераций',null,null,'repeat'],
 ['parallel',3,'Параллельно','Запустить вместе',null,null,'split'],
 ['sequence',3,'По очереди','Выполнить по порядку','При ошибке',['Остановить','Продолжить'],'list-ordered'],
 ['catcher',3,'Обработка ошибки','Запасная ветка','Событие',['Любая ошибка','Тайм-аут','Ошибка запуска'],'shield-alert'],
 ['stopFlow',3,'Остановка','Закончить ветку','Завершить',['Ветку','Весь граф'],'circle-stop'],
 ['frame',4,'Группа','С режимом сценария',null,null,'layers'],
 ['comment',4,'Комментарий','Заметка на холсте','Текст','Комментарий','message-square'],
 ['variable',4,'Переменная','Данные для шагов','Имя','result','braces'],
 ['inputPort',4,'Вход группы','Параметр на входе','Имя входа','input','log-in'],
 ['outputPort',4,'Выход группы','Результат на выходе','Имя выхода','result','log-out'],
 ['reference',4,'Ссылка на группу','Повторное использование','Группа','Очередь Airkeep','link'],
 ['custom',4,'Свой компонент','Шаблон действия','Название','Мой компонент','puzzle']
];
const defs=Object.fromEntries(entries.map(([id,cat,title,desc,field,def,icon])=>{
 const [family,color,glyph]=families[cat];
 if(!types[id])types[id]=[icon||glyph,color,family,title,desc];
 return [id,{id,cat,title,desc,field,def,icon:icon||glyph,color}]
}));
types.task=['calendar-clock','#87caff','Задача Windows','Планировщик','По запросу'];
let category='all',pageIndex=0,searchTerm='',libDrag=null;
function tape(){
 const panel=aside.querySelector('[data-tape-panel]')
 if(panel&&!lanes.length)panel.innerHTML=io.tape?.()||''
}
// Portable local templates live in the same inert draft as the layout.
// Resolve targets explicitly on this computer; never start an app to detect it.
const personal=()=>Array.isArray(s.shelf)?s.shelf:[]
const bindingApps=()=>records.startup.filter(x=>x[4]==='app'&&/\.exe$/i.test(x[1]))
const leafOf=x=>String(x||'').split(/[\\/]/).at(-1)
const freshCopy=r=>{
 const draft=structuredClone(r)
 delete draft.flowId;delete draft.board;delete draft.index
 draft.on=false
 draft.graph=draft.graph.map(row=>identifyStep(row,true))
 return draft
}
function rememberPart(n,stepOnly=false){
 try{
   const group=stepOnly?node(n.p):n
   const compiled=compiledGroup(group)
   if(!compiled?.graph||!compiled.graph.length)throw Error()
   let draft=freshCopy(compiled)
   if(stepOnly){
      const step=draft.graph[n.step];if(!step)throw Error()
      delete step.failTo;delete step.finish;step.okTo=-1
      draft={name:step.kind==='app'?leafOf(step.name):step.name,t:7,c:0,windows:true,machine:'',unit:'',a:2,next:-1,v:2,on:false,limit:85,script:0,startAt:0,graph:[step]}
   }
   const shelf=[...personal(),draft]
   if(shelf.length>16||new TextEncoder().encode(JSON.stringify(shelf)).length>64000)return status(tr2('До 16 шаблонов и 64 КБ','Limit of 16 templates and 64 KB'))
   remember();s.shelf=shelf;save()
   status(tr2('Добавлено в «Мои шаблоны». Сохраните изменения доски.','Added to My templates. Apply board changes to save.'),'check')
 }catch{status(tr2('Сначала завершите связи сценария','Finish connecting this workflow first'))}
}
function shelfView(){
 const hostOptions=distros.map((name,i)=>'<option value="'+i+'">'+esc(name)+'</option>').join('')
 const apps=bindingApps()
 const appOptions=apps.map((x,i)=>'<option value="'+i+'">'+esc(x[0])+' · '+esc(leafOf(x[1]))+'</option>').join('')
 const use=(key,title,disabled)=>'<button data-adapt="'+key+'" '+(disabled?'disabled':'')+'>'+ico('plus')+esc(title)+'</button>'
 const prompt=tr2('Выберите источник','Choose a target')
 return '<details class="adaptive"><summary>'+tr2('На этом ПК','On this PC')+'</summary><div class="presets">'+
 '<label>WSL<select data-bind="host" aria-label="WSL"><option value="">'+(hostOptions?prompt:tr2('Нет доступных ОС','No available distributions'))+'</option>'+hostOptions+'</select></label>'+
 '<small data-binds="host"></small>'+use('wsl',tr2('Проверка при запуске WSL','Check on WSL start'),true)+
 '<label>'+tr2('Приложение','Application')+'<select data-bind="app"><option value="">'+(appOptions?prompt:tr2('Нет подходящих EXE','No matching EXE'))+'</option>'+appOptions+'</select></label>'+
 '<small data-binds="app"></small>'+use('game',tr2('Реже обновлять при запуске','Slow polling on launch'),true)+
 use('battery',tr2('Реже обновлять от батареи','Slow polling on battery'),false)+
 '<small>'+tr2('Шаблон добавляется выключенным. Просмотр не запускает процессы.','Templates start disabled. Preview does not launch anything.')+'</small>'+
 '</div></details>'+
 '<details class="personal"><summary>'+tr2('Мои шаблоны','My templates')+' · '+personal().length+'</summary><div class="presets">'+
 (personal().map((r,i)=>{
    const issues=bindingIssues(r)
    return '<div class="shelfItem"><button data-reuse="'+i+'" '+(issues.length?'disabled':'')+'>'+ico('plus')+'<span>'+esc(r.name)+'</span></button><button data-forget="'+i+'" aria-label="'+tr2('Удалить из библиотеки','Remove from library')+'">'+ico('trash-2')+'</button></div><small>'+esc(issues.length?issues.join(' · '):tr2('Шагов','Steps')+' · '+r.graph.length)+'</small>'
 }).join('')||'<small>'+tr2('Выберите сценарий или блок и нажмите «Сохранить как шаблон».','Select a workflow or step and choose Save as template.')+'</small>')+
 '</div></details>'
}
function bindingIssues(r){
 const notices=new Set(),apps=bindingApps()
 const checkHost=name=>{
    if(!name)return
    if(!distros.includes(name))notices.add(tr2('Нет дистрибутива','Missing distribution')+' · '+name)
    else if(io.current(name)?.blocked||io.current(name)?.paused)notices.add(tr2('Ручная пауза','On hold')+' · '+name)
 }
 const app=path=>{if(path&&!apps.some(x=>x[1].toLowerCase()===path.toLowerCase()))notices.add(tr2('Нет в каталоге','Not in app list')+' · '+leafOf(path))}
 const visit=(group,depth)=>{
    if(!Array.isArray(group.graph)||depth>4){notices.add(tr2('Неверный шаблон','Invalid template'));return}
    for(const row of group.graph){
       checkHost(row.machine)
       if(row.kind==='app')app(row.name)
       if(row.kind==='tune'&&row.tune==='priority')app(row.subject)
       if(row.kind==='tune'&&row.tune==='profile'&&io.profileId?.(row.level)!==row.profileName)notices.add(tr2('Прежние ограничения изменились','Earlier limits changed'))
       if(row.parts)for(const part of row.parts)visit(part,depth+1)
    }
 }
 checkHost(r.machine);if(r.t===4&&r.triggerApp?.includes('\\'))app(r.triggerApp)
 visit(r,0);return [...notices]
}
function adaptiveChoice(kind){
 const host=aside.querySelector('[data-bind=host]')?.value,app=aside.querySelector('[data-bind=app]')?.value
 const distro=host!==''&&host!=null?distros[+host]:null,entry=app!==''&&app!=null?bindingApps()[+app]:null
 const m=distro&&io.current(distro)
 const locked=m&&(m.blocked||m.paused||m.hold==='manual')
 if(kind==='host'||kind==='app'){
    const useHost=kind==='host',valid=useHost?m&&!locked:entry
    aside.querySelector('[data-adapt='+(useHost?'wsl':'game')+']').disabled=!valid
    aside.querySelector('[data-binds='+kind+']').textContent=useHost?(locked?tr2('Пауза. Сначала возобновите вручную.','On hold. Resume manually first.'):m?distro+' · '+tr2('проверка после запуска, без пробуждения','check after start, no wake-up'):tr2('Нужен дистрибутив','Choose a distribution')):(entry?leafOf(entry[1])+' · '+tr2('полный экран, 15 мин','full screen, 15 min'):tr2('Нужен EXE из списка приложений','Select an EXE from the app list'))
    return
 }
 const wsl=kind==='wsl',game=kind==='game'
 if(wsl&&(!m||locked)||game&&!entry)return
 const name=wsl?distro+' · '+tr2('Проверка','Check'):game?leafOf(entry[1])+' · '+tr2('Интервал обновления','Refresh interval'):tr2('Питание от батареи','On battery')
 const tune=game?5:10
 const row=wsl?{...newRaw('builtin'),machine:distro}:{...newRaw('tune'),tune:'pace',level:tune,minutes:15}
 const draft={name,windows:!wsl,machine:wsl?distro:'',unit:'',script:0,a:2,c:0,next:-1,limit:85,t:wsl?6:8,v:2,on:false,startAt:0,graph:[{...row,okTo:-1}]}
 if(!wsl)draft.watch={kind:game?'game':'batteryPower',value:0,subject:game?leafOf(entry[1]):''}
 importWorkflow(draft,-1)
}
function palette(){
 const groups=s.nodes.filter(group),all=Object.fromEntries([[0,'Общая доска'],...groups.map(n=>[n.id,n.title])]);
 const who=Object.fromEntries([[0,'Без связи'],...s.nodes.filter(n=>n.t!=='frame').map(n=>[n.id,(n.p?node(n.p).title+' / ':'')+n.title])]);
 aside.innerHTML='<div class="libtop"><b>Компоненты</b><small>'+entries.length+'</small><span class="spacer"></span><button data-a="back" aria-label="Закрыть библиотеку">'+ico('x')+'</button></div>'+
 '<details><summary>'+tr2('Шаблоны и скрипты','Templates and scripts')+'</summary><div class="presets">'+io.templates().map((t,i)=>'<button data-template="'+i+'">'+ico('plus')+esc(t)+'</button>').join('')+'</div></details>'+
 (lanes.length||!io.openGuide?'':'<button class="choice" data-guide="new">'+ico('webStep')+tr2('Сайт или приложение','Website or app')+'</button>')+
 (lanes.length?'':shelfView())+
  (lanes.length?'':'<div data-tape-panel>'+(io.tape?.()||'')+'</div>')+
 '<input type="search" data-find aria-label="Поиск компонентов" placeholder="Поиск по библиотеке…" value="'+esc(searchTerm)+'">'+
 '<div class="dirs">'+[['all','Все'],...families.map((a,i)=>[String(i),a[0]]),['local','Службы и запуск']].map(([k,t])=>'<button data-family="'+k+'" aria-pressed="'+(k===category)+'">'+t+'</button>').join('')+'</div>'+
 '<div class="targetLabel">Добавить в '+selectField('','p',all,String(adding.p),'place')+'</div>'+
 (adding.between?'<small>'+esc(node(adding.after).title+' → блок → '+node(adding.between).title)+'</small>':
 '<details '+(adding.after?'open':'')+'><summary>Связь · '+esc(node(adding.after)?.title||'без связи')+'</summary>'+selectField('Выход блока','after',who,String(adding.after||0),'place')+'</details>')+
 '<div class="items"></div><div class="pagination"></div><div class="endnote">Нажми или перетащи блок на холст</div>';
 if(lanes.length){aside.querySelector('details').hidden=true;q('.targetLabel').hidden=true}
 filterPalette(searchTerm)
}
function filterPalette(query){
 searchTerm=query;
 const term=query.trim().toLowerCase(),linux=envName(adding.p)!=='Windows';
 const preferred=linux?['service','cmd','probe','backup','note','distro']:adding.p===1?['app','service','signin','clock','cmd','note']:['frame','service','app','clock','probe','gate'];
 let list=Object.values(defs).filter(o=>(category==='all'||category===String(o.cat))&&(!adding.between||!['frame','comment'].includes(o.id)));
 if(category==='all')list.sort((a,b)=>(preferred.includes(a.id)?preferred.indexOf(a.id):88)-(preferred.includes(b.id)?preferred.indexOf(b.id):88));
 if(category==='local'||category==='all'&&term){
  for(const src of (linux?['linux','services','startup']:['services','startup','linux']))records[src].forEach((r,i)=>{
   list.push({id:src==='linux'?'svc':src==='services'?'ws':r[4]==='task'?'task':'auto',title:r[0],desc:src==='linux'?r[4]+' · '+r[1]:src==='services'?'Windows · '+r[1]:'Автозагрузка · '+r[1],icon:src==='startup'?'app-window':'server-cog',color:src==='linux'?'#ffb18a':'#77cfff',record:src+'-'+i})
  })
 }
 list=list.filter(o=>(o.title+' '+o.desc+' '+io.translate(o.title)+' '+o.id+' '+(o.id==='service'?'службы systemd linux wsl nginx':'')+(o.id==='cmd'?' скрипт':'')+(o.id==='app'?' автозапуск exe':'')).toLowerCase().includes(term));
 if(lanes.length)list=list.filter(o=>lanes.at(-1).n.raw.kind==='sub'?
  ['service','ws','svc','app','auto','cmd','note','distro','wait','probe','variable','network','state','usage','compare','ifelse','http','browser','desktop','channel'].includes(o.id)||lanes.length<4&&['sub','parallel','repeat'].includes(o.id):
  ['wait','note','probe','variable','network','usage','compare','ifelse'].includes(o.id))
 const pages=Math.max(1,Math.ceil(list.length/6));pageIndex=Math.min(pageIndex,pages-1);
 q('.items').innerHTML=list.slice(pageIndex*6,pageIndex*6+6).map(o=>'<button draggable="true" data-type="'+o.id+'" data-recordname="'+(o.record||'')+'" style="--ink:'+o.color+'"><span class="symbol">'+ico(o.icon)+'</span><span class="copy"><b>'+esc(o.title)+'</b><small>'+esc(o.desc)+'</small></span>'+ico('grip-vertical')+'</button>').join('')||'<small>Совпадений нет</small>';
 q('.pagination').innerHTML=pagesHtml(pageIndex,pages,'lp');icons()
}
function chooseType(t,rec){
 if(!adding)return;
 if(rec)adding.record=rec;
 if(t==='service')t=envName(adding.p)==='Windows'?'ws':'svc';
 if(t==='frame'&&adding.after)t='folder';
 if(t==='comment')adding.after=0;
 insert(t)
}
function clearDrop(){
 view.classList.remove('drop');q('.dropHint')?.remove();stage.querySelectorAll('.accept').forEach(el=>el.classList.remove('accept'));libDrag=null
}
aside.addEventListener('dragstart',e=>{
 const btn=e.target.closest('[data-type]');if(!btn)return;
 libDrag={t:btn.dataset.type,rec:btn.dataset.recordname};e.dataTransfer.effectAllowed='copy';e.dataTransfer.setData('text/plain',btn.dataset.type);view.classList.add('drop')
});
root.addEventListener('dragend',clearDrop);
view.addEventListener('dragover',e=>{
 if(!libDrag)return;e.preventDefault();e.dataTransfer.dropEffect='copy';
 const pt=local(e.clientX,e.clientY),host=e.target.closest('[data-node]'),n=node(+host?.dataset.node);
 const p=n?(group(n)?n.id:n.p):0;
 stage.querySelectorAll('.accept').forEach(el=>el.classList.remove('accept'));
 if(p)stage.querySelector('[data-node="'+p+'"]')?.classList.add('accept');
 libDrag.p=p;libDrag.pt=pt;
 let hint=q('.dropHint');if(!hint){hint=document.createElement('span');hint.className='dropHint';stage.append(hint)}
 hint.style.left=pt.x+8+'px';hint.style.top=pt.y+10+'px';hint.textContent='+ '+(node(p)?.title||'На доску')
});
view.addEventListener('drop',e=>{
 if(!libDrag||!adding)return;e.preventDefault();
 const {p,pt,t,rec}=libDrag;clearDrop();adding.p=p||0;adding.pt=pt;chooseType(t,rec)
})
const checks={running:'Служба работает',stopped:'Служба остановлена',active:'Юнит active',process:'Процесс работает',exit:'Код выхода',tcp:'Порт TCP доступен',http:'HTTP ответил 2xx',created:'Процесс создан',sent:'Принято системой',elapsed:'Пауза закончилась',online:'Дистрибутив готов',archive:'Архив проверен',event:'Получено событие',all:'Все обязательные шаги',any:'Хотя бы один шаг'};
function options(n){
 if(n.lib)return ['event'];
 if(group(n))return ['all','any'];
 if(n.detail==='Остановить'||n.mode==='Отключена')return ['stopped'];
 return ({ws:['running','tcp','http','process'],svc:['active','tcp','http','exit'],app:['process','created','tcp','http','exit'],auto:['process','created','tcp','http','exit'],probe:['tcp','http','process'],cmd:['exit','http','tcp'],login:['event'],start:['online','exit'],note:['sent'],wait:['elapsed'],backup:['archive']})[n.t]||['event']
}
const criterion=n=>options(n).includes(n.criterion)?n.criterion:options(n)[0];
const endpoint=n=>n.endpoint||({tcp:'127.0.0.1:8080',http:'http://localhost/health',process:n.t==='probe'?'server.exe':n.title,exit:'0'})[criterion(n)]||'';
const inbound=n=>s.links.filter(l=>l[1]===n.id&&rule(key(l)).on!==false&&rule(key(l)).when!=='ref');
function explain(n){
 if(n.lib)return 'В модели результат задаётся для проверки веток. Внешние операции не выполняются.';
 const c=criterion(n),v=endpoint(n);
 const lines={
 running:'Дождаться состояния Running в Windows.',stopped:'Дождаться остановки службы.',active:'Проверить состояние active через systemd.',
 process:'Найти процесс «'+v+'» и убедиться, что он работает 3 с.',created:'Достаточно подтверждения создания процесса.',exit:'Дождаться завершения с кодом '+v+'.',
 tcp:'Дождаться TCP-соединения с '+v+'.',http:'Получить ответ 200–299 от '+v+'.',sent:'Система приняла уведомление. Прочтение не проверяется.',
 elapsed:'Подождать '+n.delay+' с.',online:'Выполнить проверочную команду внутри WSL с кодом 0.',archive:'Команда завершилась с кодом 0, архив читается.',event:'Пользователь вошёл в систему.',
 all:'Дождаться всех выбранных веток. Обязательные шаги должны завершиться успешно.',any:'Завершить группу при первом успехе. Остальные шаги продолжаются.'
 };
 return lines[c]
}
function entry(name,k,v,attr='type="text" maxlength="64"'){return '<label>'+name+'<input '+attr+' data-k="'+k+'" value="'+esc(v??'')+'"></label>'}
const number=(name,k,v,max=3600,min=0)=>entry(name,k,v,'type="number" min="'+min+'" max="'+max+'" step="1"');
const toggle=(label,k,on)=>'<label class="row">'+label+'<input type="checkbox" data-k="'+k+'" '+(on?'checked':'')+'></label>';
function evidence(n){
 const r=report[n.id];if(!r)return '';
 return '<div class="proof '+(r.ok?'':'bad')+'"><div class="tag">'+ico(r.ok?'circle-check':'circle-alert')+esc(r.ok?'Успех':r.reason||'Ошибка')+' · '+r.duration+' с</div><span>'+esc(r.proof)+'</span>'+(r.tries>1?'<small>Попыток: '+r.tries+'</small>':'')+'</div>'
}
function conditions(n){
 const c=criterion(n),opts=options(n),label={exit:'Ожидаемый код',tcp:'Хост и порт',http:'Адрес проверки',process:'Имя процесса'}[c];
 const simple=['event','elapsed','all','any'].includes(c)&&!n.lib;
 return '<div class="prop"><small class="warning">Модель · без запуска команд</small>'+(opts.length>1?selectField('Критерий успеха','criterion',Object.fromEntries(opts.map(k=>[k,checks[k]])),c):'<b>'+(n.lib?'Пробный результат':checks[c])+'</b>')+
 (label?entry(label,'endpoint',endpoint(n)):'')+'<div class="helper" data-explain>'+esc(explain(n))+'</div>'+
 (!simple?'<div class="duo three">'+number('Тайм-аут, с','timeout',n.timeout??15,3600,1)+number('Повторы','retry',n.retry??0,5)+number('Пауза, с','interval',n.interval??3,300)+'</div>':'')+
 (n.p&&n.t!=='login'?toggle('Обязателен для группы','required',n.required!==false):'')+
 '</div><div class="prop"><div class="rule"></div>'+
 (!simple?selectField('Событие в модели','test',{ok:'Готово с первой попытки',second:'Готово со второй попытки',error:'Ошибка',timeout:'Нет ответа'},n.test||'ok'):'')+
 breakpoint(n)+
 '<button class="choice tint" data-a="trial">'+ico('play')+(group(n)?'Проверить группу':'Проверить блок')+'</button>'+(s.links.some(l=>l[0]===n.id)&&!group(n)?'<button data-a="branch">'+ico('workflow')+'Проверить ветку</button>':'')+'<div class="result">'+evidence(n)+'</div></div>'
}
const flexible=n=>!n.profile&&['frame','folder'].includes(n.t);
// Runtime controls are anchored to their owner. Only explicit commands run immediately.
const tr2=(ru,en)=>io.lang?ru:en
const pickList=(ru,en)=>io.lang?ru:en
const nativeButton=(key,caption)=>'<button class="choice" data-native="'+key+'">'+esc(caption)+'</button>'
const hostPlan=h=>s.nodes.filter(a=>under(a,h.id)&&a.t==='svc'&&(node(a.p)?.profile||a.p===h.id||a.planIndex!=null)&&!inbound(a).length)
 .sort((a,b)=>(a.planIndex??1e6)-(b.planIndex??1e6))
function loginNodes(){
 if(lanes.length)return []
 const subs=s.nodes.filter(n=>!n.dry&&!n.profile&&(
    n.t==='folder'&&n.trigger==='При входе'||!n.p&&n.t==='signin'||n.binding&&!group(n)&&base.rules[n.index]?.t===0))
 const rank=n=>n.loginRank??n.index??1e5
 subs.sort((a,b)=>rank(a)-rank(b))
 return [...subs.filter(n=>n.beforeQueue),node(6),...subs.filter(n=>!n.beforeQueue)]
}
function ordered(scope){
 if(scope==='login')return loginNodes()
 if(scope==='queue')return membersOf(6).filter(n=>n.t!=='comment').sort((a,b)=>(a.queueRank??a.step??1e5)-(b.queueRank??b.step??1e5))
 return hostPlan(node(+scope))
}
function sequence(scope,title){
 const rows=ordered(scope)
 const linked=scope==='queue'&&s.links.some(l=>l.every(id=>rows.some(n=>n.id===id))&&rule(key(l)).when!=='ref'&&rule(key(l)).on!==false)
 return '<section class="launchList"><b>'+title+'</b>'+
 (linked?'<small>'+tr2('Порядок определяют связи. Измените их на холсте.','Connections define the order. Edit them on the canvas.')+'</small>':'')+
 rows.map((n,i)=>'<div class="launchRow '+(n.id===6?'queueBoundary':'')+'" data-lane="'+scope+'" data-orderid="'+n.id+'" '+(linked?'':'draggable="true"')+'>'+
 (linked?'':ico('grip-vertical'))+'<button data-visit="'+n.id+'" title="'+esc(n.title)+'"><span>'+esc(n.title)+'</span><small>'+
 esc(!n.on?tr2('Отключено','Disabled'):scope==='login'?n.id===6?tr2('Очередь','Queue'):n.beforeQueue?tr2('До очереди','Before queue'):tr2('После очереди','After queue'):scope==='queue'?(n.delay||0)+' s · '+gateLabels()[n.gate||'time']:n.required===false?'Eco':tr2('Основная','Required'))+'</small></button>'+
 (rows.length<2||linked?'':'<select aria-label="'+tr2('Позиция','Position')+'" data-position="'+n.id+'">'+rows.map((_,j)=>'<option value="'+j+'" '+(i===j?'selected':'')+'>'+(j+1)+'</option>').join('')+'</select>')+'</div>').join('')+
 (!rows.length?'<small>'+tr2('Добавьте действие кнопкой + на карточке.','Use + on the card to add a step.')+'</small>':'')+'</section>'
}
function reorder(scope,id,to){
 const list=ordered(scope),from=list.findIndex(a=>a.id===id)
 if(from===to||from<0||to<0||to>=list.length)return
 remember();list.splice(to,0,list.splice(from,1)[0])
 const boundary=list.findIndex(a=>a.id===6)
 list.forEach((a,i)=>{
   if(scope==='login'){if(a.id!==6){a.loginRank=i;a.beforeQueue=i<boundary}}
   else if(scope==='queue')a.queueRank=i
   else a.planIndex=i
 })
 const top=aside.scrollTop;finish(tr2('Порядок изменён в черновике','Draft order updated'));aside.scrollTop=top
}
let laneDrag=null
aside.addEventListener('dragstart',e=>{
 const row=e.target.closest('[data-lane]')
 if(!row||!row.draggable)return
 laneDrag=[row.dataset.lane,+row.dataset.orderid];e.dataTransfer.effectAllowed='move';e.dataTransfer.setData('text/plain',row.dataset.orderid)
})
aside.addEventListener('dragover',e=>{
 const row=e.target.closest('[data-lane]')
 if(!row||laneDrag?.[0]!==row.dataset.lane)return
 e.preventDefault();row.classList.add('landing')
})
aside.addEventListener('dragleave',e=>e.target.closest('[data-lane]')?.classList.remove('landing'))
aside.addEventListener('dragend',()=>{laneDrag=null;aside.querySelectorAll('.landing').forEach(el=>el.classList.remove('landing'))})
aside.addEventListener('drop',e=>{
 const row=e.target.closest('[data-lane]')
 if(!row||laneDrag?.[0]!==row.dataset.lane)return
 e.preventDefault();const [lane,id]=laneDrag;laneDrag=null;row.classList.remove('landing')
 reorder(lane,id,ordered(lane).findIndex(a=>a.id===+row.dataset.orderid))
})
function distributionTools(n){
 const m=io.current(n.host),live=io.live()
 return sequence(n.id,tr2('Службы и таймеры','Services and timers'))+
 '<button class="choice tint" data-unitadd="'+n.id+'">'+ico('plus')+tr2('Служба или таймер','Service or timer')+'</button>'+
 '<details><summary>'+tr2('До входа в Windows','Before Windows sign-in')+'</summary><div class="prop"><small>'+tr2('Системная задача · применяется отдельно с подтверждением','System task · separate confirmation')+'</small>'+
 (m?.boot?nativeButton('unboot',tr2('Удалить задачу','Remove task')):'')+
 '<select data-boot>'+[0,15,30,60,120].map(v=>'<option value="'+v+'">'+v+' s</option>').join('')+'</select>'+
 nativeButton('boot',m?.boot?tr2('Изменить задержку','Update delay'):tr2('Включить до входа','Enable before sign-in'))+'</div></details>'+
 nativeButton('check',tr2('Проверить сохранённый план','Check saved plan'))+
 (live.hasProfile&&live.profileName===n.host?'<details><summary>'+tr2('Управление службами','Service controls')+'</summary><div class="prop">'+
 pickList(['Запуск','Eco','Перезапуск','Остановить','Состояние'],['Start','Eco','Restart','Stop','Status']).map((v,i)=>nativeButton('profile'+i,v)).join('')+
 '<small data-report>'+esc((live.report||[]).join(' · '))+'</small></div></details>':'')
}
function liveTools(){
 const f=io.live().flow,n=node(s.sel)
 const replay=n&&(n.id===6||n.binding)&&runInfo(n).last?nativeButton('replay',tr2('Последний запуск','Replay last run')):''
 return (f.running?'<b>'+esc(f.workflow||tr2('Очередь Airkeep','Airkeep queue'))+' · #'+esc(f.current||String(f.index+1))+'</b>'+
 (f.workflow?nativeButton(f.paused?'resume':'pause',f.paused?tr2('Продолжить','Resume'):tr2('Пауза','Pause'))+(f.paused?nativeButton('step',tr2('Шаг','Step')):''):'')+
 nativeButton('stop',tr2('Остановить','Stop')):'')+
 replay+(f.result?'<small>'+esc(f.result)+'</small>':'')+
 (f.workflow?'<small>'+esc(debugPairs(f.vars))+'</small>'+
 (f.trace||[]).slice(-5).reverse().map(([path,value])=>'<small>#'+esc(path)+' · '+esc(value)+'</small>').join(''):'')
}
function launchTools(n){
 const login=sequence('login',tr2('При входе в Windows','At Windows sign-in'))
 if(n.id!==6)return login
 const queue=ordered('queue')
 return sequence('queue',tr2('Шаги очереди','Queue steps'))+
 '<small>'+queue.length+' / 64 · ≥ '+queue.reduce((t,x)=>t+(x.on?x.delay||0:0),0)+' s</small>'+
 (queue.length?nativeButton('runQueue',tr2('Запустить очередь','Run queue')):'')+login
}
const gateLabels=()=>({time:tr2('Задержка','Delay'),ready:tr2('Готовность предыдущего','Previous ready'),cpu:'CPU ≤ %',ram:tr2('Свободно ≥ MiB','Free ≥ MiB'),net:tr2('Есть сеть','Network online'),port:tr2('Локальный TCP','Local TCP')})
function execution(n){
 const queue=under(n,6)
 const gate=n.gate||'time'
 return '<section class="prop runtime"><b>'+tr2('Выполнение','Execution')+'</b>'+
 (n.t==='wait'?'':number(tr2('Задержка, с','Delay, s'),'delay',n.delay||0))+
 selectField(tr2('Условие старта','Start gate'),'gate',gateLabels(),gate)+
 (['cpu','ram','port'].includes(gate)?number(gateLabels()[gate],'limit',n.limit??50,gate==='cpu'?100:65535,gate==='port'?1:0):'')+
 number(tr2('Таймаут, с','Timeout, s'),'timeout',n.timeout||90,3600,1)+
 (queue?toggle(tr2('Пропустить при ошибке','Skip on failure'),'skip',!!n.skip):'')+
 (n.t==='note'?selectField(tr2('Доставка','Delivery'),'delivery',{windows:'Windows',silent:tr2('Без звука','Silent'),tray:tr2('Трей','Tray')},n.delivery||'windows')+
 (queue?'':toggle(tr2('Подставлять переменные','Expand variables'),'format',!!n.format)):'')+
 (n.origin?'<small>'+tr2('Перенесено из автозагрузки. Восстановление — в исходной записи.','Transferred from Startup. Restore in the original entry.')+'</small>':'')+'</section>'
}
const watchOptions=()=>Object.fromEntries(['cpu','free','battery','ac','batteryPower','removable','foreground','game','fullscreen','exit','file','online'].map((k,i)=>[k,pickList(
 ['Загрузка CPU достигла порога','Доступная ОЗУ ниже порога','Заряд снизился до порога','Подключено питание','Переход на батарею','Подключён съёмный диск','Приложение на переднем плане','Игра на полном экране','Вход в полный экран','Процесс завершился','Файл создан или изменён','Сеть доступна'],
 ['CPU reaches threshold','Free RAM below threshold','Battery falls to threshold','AC connected','Switched to battery','Removable drive mounted','App gains focus','Game in full screen','Entered full screen','Process exited','File created or changed','Network available'])[i]]))
const watchNumber=kind=>['cpu','free','battery'].includes(kind),watchText=kind=>['file','foreground','game','exit'].includes(kind)
const watchDefault=kind=>kind==='free'?1024:kind==='battery'?20:80
function triggerFields(n){
 const t=[0,1,2,3,4,5,6,7,8].find(i=>triggerName(i)===n.trigger)
 const env=n.sourceHost||''
 let html=''
 if(t===6||t===2||n.legacy){
    html+=selectField(tr2('Источник','Source'),'sourceHost',Object.fromEntries([...(t===6?[]:[['','Windows']]),...[...new Set([...distros,env].filter(Boolean))].map(x=>[x,x])]),env)
 }
 if(t===8){
    const kind=n.watchType||'cpu'
    html+=selectField(tr2('Событие','Event'),'watchType',watchOptions(),kind)
    if(watchNumber(kind))html+=number(kind==='free'?tr2('Порог, МиБ','Threshold, MiB'):tr2('Порог, %','Threshold, %'),'watchValue',n.watchValue??watchDefault(kind),kind==='free'?1048576:100,1)
    if(watchText(kind))html+=entry(kind==='file'?tr2('Путь на локальном диске','Local file path'):tr2('Имя EXE','EXE name'),'watchSubject',n.watchSubject||'','maxlength="240"')
    html+='<small>'+tr2('Только при изменении после исходного замера. Проверка каждые 3 с, пауза между запусками 60 с.','Only on change after the first sample. Checked every 3 s, with a 60 s cooldown.')+'</small>'
 }
 if(t===4)html+=entry(tr2('Процесс при запуске','Process to watch'),'watchApp',n.watchApp,'maxlength="1024"')
 if(t===3||n.condition===2)html+=number(tr2('Занято ОЗУ выше, %','Memory above, %'),'pressure',n.pressure??85,100,1)
 if(t===2||n.legacy&&[n.condition===3,n.op1===1,n.op2===1].some(Boolean)){
   const labels=env?listUnits(env).map(x=>[x,x]):records.services.map(a=>[a[1],a[0]])
   html+=selectField(tr2('Служба','Service'),'watchUnit',Object.fromEntries([[n.watchUnit||'',n.watchUnit||'—'],...labels]),n.watchUnit||'')
 }
 if(!n.legacy&&[0,1,4,5].includes(t))html+=toggle(tr2('Условие по ОЗУ','Memory condition'),'memoryCondition',n.condition===2)
 return html
}
function simpleRule(n){
 const all=pickList(['Запустить WSL','Запустить службу','Уведомить','Приложение','Скрипт','Проверить','Остановить WSL'],['Start WSL','Start service','Notify','Launch app','Script','Check','Stop WSL'])
 const actions=Object.fromEntries(all.map((v,i)=>[i,v]).filter(([i])=>n.sourceHost||[1,2,3].includes(i)))
 const cond=pickList(['Всегда','WSL выключена','Порог ОЗУ','Служба выключена','WSL работает'],['Always','WSL stopped','Memory threshold','Service stopped','WSL running'])
 return '<div class="prop">'+entry(tr2('Название','Name'),'title',n.title,'maxlength="100"')+toggle('Включено','on',n.on)+
 selectField('Запуск','trigger',choices([0,1,2,3,4,5,6].map(triggerName)),n.trigger)+(n.trigger===triggerName(1)?entry('Ежедневно','atTime',n.atTime,'type="time"'):'')+
 selectField(tr2('Условие','Condition'),'condition',Object.fromEntries(cond.map((v,i)=>[i,v]).filter(([i])=>n.sourceHost||[0,2,3].includes(i))),String(n.condition))+
 triggerFields(n)+selectField(tr2('Действие','Action'),'op1',actions,String(n.op1))+
 selectField(tr2('Затем','Then'),'op2',{'-1':'—',...actions},String(n.op2))+
 ([n.op1,n.op2].includes(3)?entry('EXE','path',n.path,'maxlength="1024"')+nativeButton('browse',tr2('Выбрать EXE','Choose EXE')):'')+
 ([n.op1,n.op2].includes(4)?selectField(tr2('Скрипт','Script'),'builtin',io.templates().slice(-3),String(n.builtin)):'')+
 '<button data-condition-check="1">'+tr2('Проверить условие','Test condition')+'</button><small data-condition-result></small>'+
 removeRule(n)+'</div>'
}
function removeRule(n){
 return '<button class="danger" data-delete-rule="'+n.id+'">'+ico('trash-2')+tr2('Удалить сценарий','Delete workflow')+'</button>'
}
function loadMeta(n,r){
 if(r.watch)Object.assign(n,{watchType:r.watch.kind,watchValue:r.watch.value,watchSubject:r.watch.subject})
 if(r.canvasHost!==undefined)n.context=r.canvasHost
 Object.assign(n,{condition:r.c,pressure:r.limit,watchApp:r.triggerApp||r.app||'',watchUnit:r.unit||'',sourceHost:r.windows?'':r.machine||''})
 if(!r.graph)Object.assign(n,{op1:r.a,op2:r.next,builtin:r.script,path:r.app||''})
}
function hydrateStep(n,x){
 if(!x)return
 for(const field of ['gate','limit','skip','delivery','format','origin'])if(x[field]!==undefined)n[field]=x[field]
 if(n.t==='custom')n.raw=structuredClone(x)
}
const timingFields=['gate','limit','skip','delivery','format']
function copyTiming(n,x){
 for(const prop of timingFields)if(n[prop]!==undefined)x[prop]=n[prop]
 return x
}
const kindsAdvanced=['probe','compare','logic','branch','log','builtin','repeat','parallel','sub','http','channel','browser','desktop','tune']
const advancedNames=()=>pickList(['Датчик','Сравнение','Логика','Развилка','Запись в журнал','Встроенный скрипт','Повтор','Параллельные ветви','Подграф','HTTP','Канал уведомлений','Браузер','Приложение Windows','Временная оптимизация'],['Sensor','Comparison','Logic','Branch','Log entry','Built-in script','Repeat','Parallel branches','Subgraph','HTTP','Notification channel','Browser','Windows app','Temporary optimization'])
const proOptions=()=>Object.fromEntries(kindsAdvanced.map((k,i)=>[k,advancedNames()[i]]))
// A lane uses the same canvas, ports and compiler as its parent. Only the outer
// Apply writes configuration. Each depth has a private undo stack and camera.
const lanes=[]
const frameSupportsBreaks=()=>lanes.every(frame=>frame.n.raw.kind==='sub')
function breakpoint(n){
 return frameSupportsBreaks()?toggle('Точка останова','pause',n.pause):''
}
function enterLane(n,index){
 if(!n?.raw?.parts?.[index]||lanes.length>=4||pending)return
 const part=n.raw.parts[index]
 reset();closeRoutes();snapshot()
 lanes.push({n,index,part,s,history,future,protectedIds,baseline,savedKey,camReturn,report,pickedTest})
 const hub={...make(20,'folder',20,18,0,part.name),open:true,fixed:true,partHub:true}
 s={nodes:[hub],next:21,sel:20,page:'setup',panel:true,links:[],rules:{},cam:null}
 loadSteps(20,part.graph,{v:2})
 for(const a of children(20)){
   const loc=part.board?.positions?.[a.step]
   if(loc&&[loc.x,loc.y].every(v=>Number.isFinite(v)&&v>=0&&v<100000))Object.assign(a,{x:loc.x,y:loc.y,...(loc.pause&&frameSupportsBreaks()?{pause:true}:{})})
 }
 protectedIds=new Set([20]);history=[];future=[];baseline=clone();savedKey=identity();camReturn=null;report={};pickedTest=0
 s.sel=20;draw();fit(true);status(tr2('Подграф · вернитесь к родителю, чтобы продолжить','Subgraph · return to the parent to continue'))
}
function exitLane(apply){
 const frame=lanes.at(-1),hub=node(20)
 if(!frame||drag)return
 let next
 if(apply&&identity()!==savedKey){
   try{
    const list=children(20)
    if(list.length!==s.nodes.length-1||!list.length||!list.some(a=>a.on))throw Error(tr2('Нужны активные шаги в группе','Add an active group step'))
    const compiled=compileBoard({hub,list,part:frame.part})
    if(frame.n.raw.kind!=='sub'&&compiled.graph.some(x=>!laneKinds.has(x.kind)))throw Error(tr2('В этой ветви разрешены только проверки, ожидания и сообщения','This lane only accepts checks, waits and messages'))
    next={...frame.part,...compiled,name:hub.title,board:{positions:list.map(({x,y,pause})=>({x,y,...(pause&&frameSupportsBreaks()?{pause:true}:{})}))}}
   }catch(e){status(e.message);return}
 }
 reset();lanes.pop()
 ;({s,history,future,protectedIds,baseline,savedKey,camReturn,report,pickedTest}=frame)
 if(next){remember();frame.n.raw.parts[frame.index]=next}
 draw();center();status(next?tr2('Подграф изменён в черновике','Subgraph updated in draft'):tr2('Возврат к родителю','Back to parent'))
}
const laneKinds=new Set(['wait','note','probe','compare','logic','branch','log'])
q('.laneNav').addEventListener('click',e=>{
 if(lanes.length&&e.target.closest('[data-a=parentNode]')){pick(20);fit(true)}
})
function laneControls(){
 const active=lanes.length>0,bar=q('.laneNav')
 bar.hidden=!active
 if(active)bar.innerHTML='<button data-exit="save">'+ico('arrow-left')+tr2('В черновик','Keep edits')+'</button><button data-a="parentNode" class="lanePath">'+ico('layers')+'<span>'+lanes.map(f=>esc(f.part.name)).join('  /  ')+'</span></button><button data-exit="cancel">'+tr2('Отменить правки','Discard edits')+'</button>'
 for(const action of ['apply','revert','routes','run','group'])q('.tools [data-a="'+action+'"],.bar [data-a="'+action+'"],.commit [data-a="'+action+'"]').hidden=active
 q('[data-guide=new]').hidden=active||!io.openGuide
 q('[data-a=return]').hidden=!camReturn
}
// Copy just the actions. A saved trigger, enabled state and layout never follow
// the copy. Remove the old IDs at every depth, including nested groups.
function savedPart(rule){
 const depth=(rows,level)=>level<=4&&rows.every(r=>(r.parts||[]).every(p=>depth(p.graph,level+1)))
 if(!rule?.graph?.length||![1,2].includes(rule.v)||!depth(rule.graph,lanes.length+1))return null
 const graph=structuredClone(rule.graph)
 for(const [i,step] of graph.entries()){
   if(rule.v===1){
     const next=i+1<graph.length?i+1:-1
     step.okTo=step.on&&step.finish?-1:next
     if(step.failTo==null&&step.skip&&next>=0)step.failTo=next
     step.skip=false;delete step.finish
   }
   identifyStep(step,true)
 }
 return {name:rule.name,on:true,v:2,startAt:rule.v===1?0:rule.startAt,graph}
}
function savedCopies(n){
 if(n.legacy||lanes.length>=4||lanes.length&&lanes.at(-1).n.raw.kind!=='sub')return ''
 const choices=base.rules.map((r,i)=>{
   if(!r.graph?.length||![1,2].includes(r.v))return ''
   return '<option value="'+i+'">'+esc(r.name)+' · '+r.graph.length+(r.on?'':tr2(' · выключен',' · disabled'))+'</option>'
 }).join('')
 if(!choices)return ''
 return '<details class="savedCopy"><summary>'+tr2('Из сохранённого сценария','From a saved workflow')+'</summary><small>'+
 tr2('Копируются действия без триггера. Запуск задаёт эта группа. Исходный сценарий не изменится.','Copy actions only. This group controls when they run. The original stays unchanged.')+
 '</small><select data-copy-from aria-label="'+tr2('Сохранённый сценарий','Saved workflow')+'">'+choices+'</select><button data-insert-copy="1">'+ico('copy')+tr2('Вставить подграф','Insert subgraph')+'</button></details>'
}
function lanePanel(n){
 const parent=lanes.at(-1),pure=parent.n.raw.kind!=='sub'
 return '<div class="prop">'+entry(tr2('Ветвь','Branch'),'title',n.title,'maxlength="60"')+
 '<small>'+tr2('Уровень ','Level ')+lanes.length+' / 4 · '+children(n.id).length+' / 20</small>'+
 '<button class="choice tint" data-inside="20">'+ico('plus')+tr2('Добавить шаг','Add step')+'</button>'+
 savedCopies(n)+'<div class="presets">'+kindsAdvanced.filter(k=>pure?laneKinds.has(k):lanes.length<4||!['sub','parallel','repeat'].includes(k)).map(k=>'<button data-technical="'+k+'">'+ico('plus')+esc(proOptions()[k])+'</button>').join('')+'</div></div>'+childList(n)
}
const sessionKind=kind=>kind==='browser'||kind==='desktop'
const remoteKinds=['channel','http','browser','desktop']
function syncInputs(x,target,changed=false){
 if(!target)return
 const fields=[]
 for(const id of x.actions||[]){
   const p=target.controls.find(c=>c.id===id)?.parameter
   if(!p||fields.some(f=>f.key===p.key))continue
   const prior=changed?null:x.parameters?.find(f=>f.key===p.key&&f.type===p.type)
   fields.push(structuredClone(prior||p))
 }
 if(fields.length)x.parameters=fields
 else delete x.parameters
}
function parameterList(x,target,prefix){
 if(!x.parameters?.length)return ''
 const type=p=>({text:tr2('Текст','Text'),integer:tr2('Целое','Integer'),date:tr2('Дата','Date'),choice:tr2('Список','List')+' × '+p.choices})[p.type]
 const rows=x.parameters.map((p,i)=>{
    const item=target.controls.find(t=>t.parameter?.key===p.key)
    if(!item)return '<small>'+tr2('Обновите подключение','Check connection')+'</small>'
    const grant=item.parameter
    const path=prefix+'parameters.'+i
    const number=k=>'<label class="runBound">'+(k==='min'?tr2('От','From'):tr2('До','To'))+'<input type="number" step="1" min="'+grant.min+'" max="'+grant.max+'" data-bound="'+esc(path)+'" data-k="'+k+'" value="'+p[k]+'"></label>'
    return '<div class="inputNote" data-literal><b>'+esc(item.label)+'</b><small>'+esc(p.key+' · '+type(p)+(p.after?tr2(' · не раньше ',' · not before ')+(target.controls.find(c=>c.parameter?.key===p.after)?.label||p.after):''))+'</small>'+
      (p.type==='integer'?'<div class="row">'+number('min')+number('max')+'</div>':'')+
      (grant.required?'<small>'+tr2('Обязательно','Required')+'</small>':'<label><input type="checkbox" data-bound="'+esc(path)+'" data-k="required"'+(p.required?' checked':'')+'>'+tr2('Обязательно','Required')+'</label>')+'</div>'
 }).join('')
 return '<section class="launchList runSpecs"><b>'+tr2('Ввод перед запуском','Ask at run time')+'</b>'+rows+
   '<small>'+tr2('Вы вводите значения один раз на весь ручной запуск. Агент получает только описание открытых полей.','Answer once per manual run. Agents see only the schema of shared fields.')+'</small></section>'
}
aside.addEventListener('change',e=>{
 const el=e.target
 if(!el.dataset.bound)return
 const spec=el.dataset.bound.split('.').reduce((x,k)=>x[k],node(s.sel)),key=el.dataset.k
 if(key==='required'){remember();spec.required=el.checked}
 else{
    if(!el.validity.valid||!Number.isInteger(el.valueAsNumber)||el.valueAsNumber<(key==='max'?spec.min:+el.min)||el.valueAsNumber>(key==='min'?spec.max:+el.max)){
       el.value=spec[key];return status(tr2('Значение вне разрешённого диапазона','Value outside approved bounds'))
    }
    remember();spec[key]=el.valueAsNumber
 }
 const pos=aside.scrollTop;finish(tr2('Параметр изменён','Input updated'));aside.scrollTop=pos
})
function checkInputs(r,fail){
 const all=new Map()
 const visit=items=>{
    for(const x of items||[]){
       if(x.parts)for(const p of x.parts)visit(p.graph)
       if(!x.parameters?.length)continue
       const target=availableTargets(x.kind).find(t=>t.id===x.connection)
       for(const spec of x.parameters){
          const item=target?.controls.find(t=>t.parameter?.key===spec.key)
          const existing=all.get(spec.key)
          if(existing&&(existing.id!==item?.id||existing.connection!==x.connection||!same(existing.spec,spec)))
            return fail(tr2('Повтор имени параметра с другой привязкой','Input key has another binding')+' · '+spec.key)
          all.set(spec.key,{spec,id:item?.id,connection:x.connection})
       }
    }
 }
 visit(r.graph)
 if(!all.size)return
 if(r.t!==7)fail(tr2('С параметрами доступен только ручной запуск','Inputs require a manual trigger'))
 if(all.size>16)fail(tr2('Не более 16 полей','Up to 16 inputs'))
 for(const {spec} of all.values()){
    const start=all.get(spec.after)?.spec
    if(spec.after&&(start?.type!=='date'||spec.required&&!start.required))
      fail(tr2('Проверьте начало периода','Check the start date field')+' · '+spec.after)
 }
}
function actionList(x,field,prefix,target){
 if(!target)return ''
 const list=x.actions||[],opts=target.controls.map(c=>{
   const op=io.operation?.(target.kind,c.op)||c.op
   const wait=c.condition?(' · '+tr2({ready:'доступность',changed:'изменение',positive:'больше нуля',on:'вкл.',off:'выкл.'},{ready:'available',changed:'change',positive:'above zero',on:'checked',off:'unchecked'})[c.condition]+' ≤'+c.waitSeconds+tr2('с','s')):''
   return [c.id,(c.label.startsWith(op)?c.label:c.label+' · '+op)+wait+(c.parameter?' · '+c.parameter.key:'')]
 })
 const select=idx=>'<select aria-label="'+tr2('Операция','Action')+' '+(idx+1)+'" data-sequence="'+prefix+'actions" data-index="'+idx+'">'+opts.map(([id,text])=>'<option value="'+esc(id)+'" '+(id===list[idx]?'selected':'')+'>'+esc(text)+'</option>').join('')+'</select>'
 const edit=list.map((id,i)=>'<div class="row actionStep" draggable="true" data-order="'+i+'"><span>'+ico('grip-vertical')+'</span>'+select(i)+'<button data-remove-action="'+i+'" title="'+tr2('Убрать действие','Remove action')+'">'+ico('x')+'</button></div>').join('')
 const add=list.length<20?'<button data-add-action="'+prefix+'actions" data-first="'+esc(opts[0]?.[0]||'')+'">'+ico('plus')+tr2('Добавить действие','Add action')+'</button>':''
 return '<section class="launchList"><b>'+tr2('Порядок действий','Action order')+' · '+list.length+'/20</b>'+(list.length?'':'<small>'+tr2('Добавьте действия в нужном порядке. Для нажатий и ввода список начинается пустым.','Add actions in order. Connections with input or clicks start with an empty list.')+'</small>')+edit+add+
   '<small>'+tr2('Перетащите для сортировки · Alt + ↑ / ↓','Drag to reorder · Alt + ↑ / ↓')+'</small></section>'+
   field('out',tr2('Результат · целое число','Output · integer'))+
   '<small>'+tr2('Результат последнего чтения или 0. На весь шаг действует один таймаут.','Last integer read, or 0. The step shares one timeout.')+'</small>'
}
function alterSequence(el,fn){
 const parts=(el.dataset.sequence||el.dataset.addAction).split('.')
 let x=node(s.sel);for(const k of parts.slice(0,-1))x=x[k]
 remember()
 fn(x.actions)
 syncInputs(x,availableTargets(x.kind).find(t=>t.id===x.connection))
 const pos=aside.scrollTop;finish(tr2('Порядок изменён','Sequence changed'));aside.scrollTop=pos
}
let actionDrag=null
aside.addEventListener('dragstart',e=>{
 const item=e.target.closest('.actionStep');if(!item)return
 actionDrag=item;item.style.opacity='.5';e.dataTransfer.effectAllowed='move';e.dataTransfer.setData('text/plain','action')
})
aside.addEventListener('dragover',e=>{
 const dest=e.target.closest('.actionStep')
 if(!actionDrag||dest?.parentElement!==actionDrag.parentElement)return
 e.preventDefault();e.dataTransfer.dropEffect='move'
})
aside.addEventListener('dragend',()=>{if(actionDrag)actionDrag.style.opacity='';actionDrag=null})
aside.addEventListener('drop',e=>{
 const dest=e.target.closest('.actionStep')
 if(!actionDrag||dest?.parentElement!==actionDrag.parentElement)return
 e.preventDefault()
 const from=+actionDrag.dataset.order,to=+dest.dataset.order
 actionDrag.style.opacity='';actionDrag=null
 if(from!==to)alterSequence(dest.querySelector('select'),list=>list.splice(to,0,list.splice(from,1)[0]))
})
aside.addEventListener('keydown',e=>{
 const el=e.target
 if(!el.dataset.sequence||!e.altKey||!['ArrowDown','ArrowUp'].includes(e.key))return
 e.preventDefault();e.stopPropagation()
 const from=+el.dataset.index,to=from+(e.key==='ArrowDown'?1:-1)
 if(to<0||to>=el.closest('section').querySelectorAll('[data-sequence]').length)return
 alterSequence(el,list=>list.splice(to,0,list.splice(from,1)[0]))
 aside.querySelector('[data-sequence="'+el.dataset.sequence+'"][data-index="'+to+'"]')?.focus()
})

function availableTargets(kind){
 return (io.targets?.()||[]).filter(x=>x.enabled&&(kind==='channel'?['telegram','webhook','discord'].includes(x.kind):x.kind===kind))
}
function targetControls(x,field,prefix){
 const available=availableTargets(x.kind),target=available.find(t=>t.id===x.connection)
 const options={'':tr2('Выберите подключение','Choose a connection'),...Object.fromEntries(available.map(t=>[t.id,t.label+' · '+(t.kind==='http'?t.method:io.connectionKind?.(t.kind)||t.kind)]))}
 let html=field('connection',tr2('Подключение','Connection'),options)
 if(!target)html+='<small class="warning">'+tr2('Укажите включённое подключение.','Select an enabled connection.')+'</small>'
 html+='<button data-connections="1">'+ico('settings')+tr2('Настроить подключения','Manage connections')+'</button>'
 if(sessionKind(x.kind)){
    const guide=io.openGuide?'<button class="choice" data-guide="edit" data-at="'+esc(prefix)+'">'+ico('webStep')+tr2('Настроить действия','Set up actions')+'</button>':''
    return guide+html+actionList(x,field,prefix,target)+(target?parameterList(x,target,prefix):'')
 }
 if(x.kind==='channel'){
    html+=field('payload',tr2('Сообщение','Message'))+field('severity',tr2('Уровень','Severity'),{info:tr2('Информация','Info'),warning:tr2('Внимание','Warning'),error:tr2('Ошибка','Error'),silent:tr2('Без звука','Silent')})
    const others=available.filter(t=>t.id!==x.connection||x.channels?.includes(t.id))
    if(others.length&&target)html+='<details><summary>'+tr2('Другие каналы','Additional channels')+' · '+(x.channels?.length||0)+'/3</summary>'+others.map(t=>'<label class="row"><input type="checkbox" data-extra="'+prefix+'channels" value="'+esc(t.id)+'" '+(x.channels?.includes(t.id)?'checked':'')+'>'+esc(t.label)+'</label>').join('')+'</details>'
 }else{
    if(target)html+='<small>'+esc(x.method+' · '+target.host)+'</small>'
    if(['GET','HEAD'].includes(x.method))html+=field('retries',tr2('Повторы при сбое','Retries on failure'),{0:'0',1:'1',2:'2'})
    else html+=field('payload',tr2('Тело JSON','JSON body'))
    html+=field('expect',tr2('Ожидаемый код · 0 для 2xx','Expected status · 0 for 2xx'))+
      (x.method==='HEAD'?'':field('pointer',tr2('Путь JSON · /result/count','JSON pointer · /result/count')))+
      field('out',tr2('Переменная результата','Output variable'))+
      '<small>'+(x.method==='HEAD'?tr2('Результат HEAD — код ответа.','HEAD returns the status code.'):tr2('Без пути в JSON вернётся код ответа. По пути можно читать целое число или да/нет.','Without a pointer the output is the status code. A pointer may read an integer or a boolean.'))+'</small>'
 }
 return html+'<small>'+tr2('Не вводите секреты в сценарий. Подстановка чисел и флагов в виде {имя}. Разрешены','Keep secrets out of workflows. Use {name} for integers and flags. Allowed')+' · '+esc(target?.fields||'—')+'</small>'
}
function technical(x,path='',len=0){
 const type=x.kind,prefix=path?'raw.'+path+'.':'raw.'
 const field=(k,label,opts)=>opts?selectField(label,prefix+k,opts,String(x[k]??''),'tech'):
  '<label>'+label+'<input data-tech="'+prefix+k+'" '+(typeof x[k]==='number'?'type="number" step="1"':'type="text"')+' value="'+esc(x[k]??'')+'"></label>'
 const options=Object.fromEntries([[-1,tr2('Конец','End')],...Array.from({length:len},(_,i)=>[i,'#'+(i+1)])])
 let out=field('name',tr2('Название','Name'))
 if(path)out+=field('delay',tr2('Задержка, с','Delay, s'))+field('timeout',tr2('Таймаут','Timeout'))+field('gate',tr2('Условие','Gate'),gateLabels())+field('limit',tr2('Порог','Threshold'))+
 field('okTo',tr2('Успех','Success'),options)+field('failTo',tr2('Ошибка','Failure'),{'':'—',...Object.fromEntries(Object.entries(options).filter(([k])=>k!=='-1'))})
 if(type==='tune'){
    const variants={priority:pickList(['Низкий','Ниже обычного','Обычный'],['Idle','Below normal','Normal']),awake:pickList(['Не усыплять ПК','Не отключать экран'],['Keep awake','Keep display on']),pace:{5:'5 s',10:'10 s'}}
    out+=(x.tune==='profile'?'<b>'+esc(x.profileName)+'</b><small>'+esc(io.limitSummary?.(x.level)||tr2('Прежние ограничения','Earlier restrictions'))+'</small>':field('tune',tr2('Настройка','Setting'),{pace:tr2('Интервал мониторинга','Monitoring interval'),priority:tr2('Приоритет процесса','Process priority'),awake:tr2('Питание','Power')})+
       field('level',tr2('Значение','Value'),variants[x.tune]))+
       field('minutes',tr2('Длительность, мин','Duration, min'),{5:'5',15:'15',30:'30',60:'60'})+
       (x.tune==='priority'?field('subject',tr2('Полный путь к EXE','Full EXE path'))+'<small>'+tr2('Только один запущенный экземпляр текущего пользователя.','Exactly one running instance owned by this user.')+'</small>':'')+
       '<small>'+tr2('Временное изменение. Активную пробу не прерывает.','Temporary change. An active trial is left alone.')+'</small>'
 }
 if(remoteKinds.includes(type))out+=targetControls(x,field,prefix)
 if(type==='probe')out+=field('sensor',tr2('Датчик','Sensor'),io.sensors())+(['appUp','unitUp','serviceUp','foreground','fileExists'].includes(x.sensor)?field('subject',tr2('Объект','Subject')):'')
 if(type==='probe'&&['number','tcp','bool'].includes(x.sensor)||type==='compare')out+=field('value',['between','outside'].includes(x.op)?tr2('Нижняя граница','Lower bound'):tr2('Значение','Value'),x.sensor==='bool'?{'true':'True','false':'False'}:null)
 if(['builtin','distro','unit','script'].includes(type)||['unitUp','distroUp','wslFree','uptime'].includes(x.sensor))out+=field('machine','WSL',choices([...new Set([x.machine,...distros].filter(Boolean))]))
 if(type==='builtin')out+=field('script',tr2('Скрипт','Script'),io.templates().slice(-3))
 if(['compare','branch','logic'].includes(type))out+=field('arg',tr2('Вход','Input'))
 if(type==='compare'){
    out+=field('op',tr2('Сравнение','Comparison'),{gt:'>',ge:'≥',lt:'<',le:'≤',eq:'=',ne:'≠',between:tr2('В диапазоне','Within range'),outside:tr2('Вне диапазона','Outside range')})
    if(['between','outside'].includes(x.op))out+=field('upper',tr2('Верхняя граница','Upper bound'))+'<small>'+tr2('Обе границы входят в диапазон.','Both bounds belong to the range.')+'</small>'
 }
 if(type==='logic')out+=field('op',tr2('Логика','Logic'),{and:'AND',or:'OR',not:'NOT'})+(x.op==='not'?'':field('arg2',tr2('Второй вход','Second input')))
 if(['probe','compare','logic'].includes(type))out+=field('out',tr2('Результат','Output'))
 if(type==='repeat')out+=field('loops',tr2('Повторы','Repeats'))+field('interval',tr2('Интервал, с','Interval, s'))
 if(type==='app')out+=field('args',tr2('Аргументы','Arguments'))
 if(type==='note')out+=field('delivery',tr2('Канал','Channel'),{windows:'Windows',silent:tr2('Без звука','Silent'),tray:tr2('Трей','Tray')})
 for(const [j,g] of (x.parts||[]).entries()){
   const sub=(path?path+'.':'')+'parts.'+j
   const remove=type==='parallel'&&!path&&x.parts.length>2?'<button data-branch-remove="'+j+'" aria-label="'+tr2('Удалить ветвь','Remove branch')+'">'+ico('trash-2')+'</button>':''
   out+='<section class="launchList"><b>'+esc(g.name)+'</b>'+remove+(!path?'<button class="choice tint" data-lane-open="'+j+'">'+ico('layers')+tr2('Редактировать на холсте','Edit on canvas')+'</button>':'')+field('parts.'+j+'.startAt',tr2('Начало','Start'),Object.fromEntries(g.graph.map((_,i)=>[i,'#'+(i+1)])))+
    g.graph.map((r,i)=>'<details><summary>#'+(i+1)+' · '+esc(r.name)+'</summary>'+technical(r,sub+'.graph.'+i,g.graph.length)+'</details>').join('')+
    (g.graph.length<20?'<div class="row"><select data-kind>'+['probe','compare','logic','branch','log','note','wait'].map(k=>'<option value="'+k+'">'+esc(proOptions()[k]||k)+'</option>').join('')+'</select><button data-append="'+sub+'">'+ico('plus')+'</button></div>':'')+'</section>'
 }
 if(!path&&type==='parallel'&&x.parts.length<4)out+='<button class="choice" data-branch-add="1">'+ico('plus')+tr2('Добавить ветвь','Add branch')+'</button>'
 return '<div class="prop">'+out+'</div>'
}
function changeTechnical(el){
 const n=node(s.sel),parts=el.dataset.tech.split('.'),key=parts.pop()
 let dest=n;for(const k of parts)dest=dest[k]
 const v=el.value
 remember()
 if(key==='connection'){
   delete dest.channels
   const target=availableTargets(dest.kind).find(t=>t.id===v)
   if(sessionKind(dest.kind)){
      delete dest.parameters
     // A newly selected target is not blanket consent to click every button.
     const actions=target?.controls||[]
     dest.actions=actions.length<=20&&actions.every(c=>['wait','open','read','rows','sum','minimum','maximum','checked'].includes(c.op))?actions.map(c=>c.id):[]
   }
   if(dest.kind==='http'){
     dest.method=target?.method||'GET';dest.retries=0
     if(dest.method==='HEAD')delete dest.pointer
     if(['GET','HEAD'].includes(dest.method))dest.payload=''
   }
 }
 if(['failTo','out','pointer'].includes(key)&&v==='')delete dest[key]
 else dest[key]=['okTo','startAt','failTo','timeout','delay','script','loops','interval','limit','value','upper','expect','retries','minutes','level'].includes(key)?(key==='value'&&dest.sensor==='bool'?v==='true':Math.trunc(+v)):v
 if(key==='op'&&dest.kind==='compare'){
    if(['between','outside'].includes(v))dest.upper??=Math.max(100,dest.value)
    else delete dest.upper
 }
 if(key==='sensor'){
    const host=['unitUp','distroUp','wslFree','uptime'].includes(v)
    dest.machine=host?dest.machine||distros[0]||'':''
    if(v==='bool')dest.value=false
    if(v==='number'||v==='tcp')dest.value=v==='tcp'?8080:0
 }
 if(key==='script'&&dest.kind==='builtin'){dest.name=io.templates().slice(-3)[+v];dest.timeout=+v===1?950:90;if(dest===n.raw)n.timeout=dest.timeout}
 if(key==='machine'&&dest.kind==='distro')dest.name=v
 if(dest===n.raw)n.title=dest.name
 if(key==='tune'){dest.level=({pace:5,profile:4,priority:1,awake:0})[v];delete dest.subject;delete dest.profileName}
 if(dest.kind==='tune'&&dest.tune==='profile'&&['tune','level'].includes(key))dest.profileName=io.profileId?.(dest.level)||''
 if(['sensor','script','op','name','connection','tune'].includes(key)){
    const pos=aside.scrollTop;finish(tr2('Черновик изменён','Draft updated'));aside.scrollTop=pos
 }else{save();status(tr2('Черновик изменён','Draft updated'))}
}
function newRaw(kind){
 const row={kind,on:true,machine:'',name:proOptions()[kind]||kind,delay:0,gate:'time',limit:50,skip:false,timeout:90,args:'',origin:''}
 if(kind==='probe')Object.assign(row,{sensor:'cpu',out:'cpu'+s.next})
 if(kind==='compare')Object.assign(row,{op:'ge',arg:'load',value:80,out:'high'+s.next})
 if(kind==='logic')Object.assign(row,{op:'and',arg:'a',arg2:'b',out:'both'+s.next})
 if(kind==='branch')row.arg='high'
 if(kind==='tune')Object.assign(row,{tune:'pace',level:5,minutes:5})
 if(kind==='builtin')Object.assign(row,{script:0,machine:distros[0]||'',name:io.templates().at(-3)})
 if(kind==='log')row.format=true
 if(remoteKinds.includes(kind)){
    Object.assign(row,{connection:'',timeout:10})
    if(sessionKind(kind))Object.assign(row,{actions:[],timeout:120,out:'result'+s.next})
    if(kind==='channel')Object.assign(row,{payload:tr2('Готово','Ready'),severity:'info'})
    if(kind==='http')Object.assign(row,{method:'GET',retries:0,expect:0,out:'status'+s.next})
 }
 if(['sub','parallel','repeat'].includes(kind)){
    row.parts=Array.from({length:kind==='parallel'?2:1},(_,i)=>({name:row.name+' '+(i+1),on:true,v:2,startAt:0,graph:[{...newRaw('log'),okTo:-1}]}))
    if(kind==='repeat')Object.assign(row,{loops:2,interval:1})
 }
 return row
}
function importWorkflow(r,index,proposal){
 const previous=index>=0?s.nodes.find(a=>a.binding&&a.index===index):null
 if(index>=0&&!previous)return status(tr2('Сценарий изменился','Workflow changed'))
 if(previous&&!flexible(previous))return status(tr2('Выберите отдельный сценарий','Select a standalone workflow'))
 if(s.nodes.length+(r.graph?.length||0)+(r.folders?.length||0)>=2048)return
 remember()
 if(proposal)s.proposal=proposal
 const g=previous||make(s.next++,'folder',20,30,0,r.name)
 if(previous){
   erase(s.nodes.filter(n=>under(n,g.id)).map(n=>n.id))
   s.links=s.links.filter(l=>{if(l[1]!==g.id)return true;delete s.rules[key(l)];return false})
 }else{
   const first=children(0)
   g.y=Math.max(40,...first.map(a=>a.y+size(a).h+44));s.nodes.push(g)
 }
 Object.assign(g,{title:r.name,on:false,open:true,trigger:triggerName(r.t),atTime:r.time,beforeQueue:!!r.beforeQueue,legacy:!r.graph,template:structuredClone(r)})
 placeWorkflow(g,r,true)
 loadMeta(g,r)
 if(r.canvasHost===undefined)delete g.context
 if(r.t===0){s.links.push([1,g.id]);s.rules['1-'+g.id]={when:'start',delay:0}}
 if(r.graph)loadSteps(g.id,r.graph,r)
 s.sel=g.id;s.page='setup';s.panel=true;for(let a=g;a;a=node(a.p))makeRoom(a);finish(tr2('Добавлен выключенный черновик','Disabled draft added'));focusCard(g)
}
let atlasDrag=null
function paintAtlas(){
 if(mapFrame||q('.atlas').hidden)return
 mapFrame=requestAnimationFrame(()=>{
  mapFrame=0
  const wrapper=q('.atlas')
  if(wrapper.hidden)return
  const x=-tx/zoom,y=-ty/zoom,w=view.clientWidth/zoom,h=view.clientHeight/zoom
  if(atlasDrag){
    const viewport=wrapper.querySelector('svg rect:last-child')
    if(viewport){viewport.setAttribute('x',x);viewport.setAttribute('y',y)}
    return
  }
  const boxes=s.nodes.filter(visible).map(n=>({...at(n),...size(n),id:n.id,c:shade(n)}))
  if(!boxes.length)return
  const left=Math.min(x,...boxes.map(a=>a.x))-16,top=Math.min(y,...boxes.map(a=>a.y))-16
  const width=Math.max(x+w,...boxes.map(a=>a.x+a.w))+16-left,height=Math.max(y+h,...boxes.map(a=>a.y+a.h))+16-top
  wrapper.innerHTML='<svg viewBox="'+[left,top,width,height].join(' ')+'">'+boxes.map(a=>'<rect x="'+a.x+'" y="'+a.y+'" width="'+a.w+'" height="'+a.h+'" rx="10" fill="'+a.c+'" fill-opacity="'+(a.id===s.sel?'.82':'.27')+'"/>').join('')+
   '<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'" stroke="#8bdcff" fill="#70cfff14" vector-effect="non-scaling-stroke" stroke-width="1.25"/></svg>'
 })
}
function panAtlas(e){
 if(!atlasDrag||atlasDrag.id!==e.pointerId)return
 const pt=new DOMPoint(e.clientX,e.clientY).matrixTransform(atlasDrag.inverse)
 tx=view.clientWidth/2-pt.x*zoom;ty=view.clientHeight/2-pt.y*zoom
 snapshot();camera()
}
const miniMap=q('.atlas')
miniMap.onpointerdown=e=>{
 const matrix=q('.atlas svg')?.getScreenCTM()
 if(!matrix||e.button!==0||atlasDrag)return
 atlasDrag={id:e.pointerId,inverse:matrix.inverse()};miniMap.setPointerCapture(e.pointerId);panAtlas(e)
}
miniMap.onpointermove=panAtlas
miniMap.onlostpointercapture=()=>{atlasDrag=null;paintAtlas()}
miniMap.onkeydown=e=>{
 const delta={ArrowLeft:[1,0],ArrowRight:[-1,0],ArrowUp:[0,1],ArrowDown:[0,-1]}[e.key]
 if(!delta)return
 e.preventDefault();e.stopPropagation()
 tx+=delta[0]*view.clientWidth/5;ty+=delta[1]*view.clientHeight/5
 snapshot();camera()
}
function returnCamera(){
 if(!camReturn)return
 const old=camReturn;camReturn=null;q('[data-a=return]').hidden=true
 reset()
 for(const n of s.nodes)if((group(n)||sessionKind(n.raw?.kind))&&n.open&&!old.opened.includes(n.id)){
   for(const [id,x,y,xx,yy] of [...n.shifts||[]].reverse()){
     const shifted=node(id)
     if(shifted?.x===xx&&shifted.y===yy)Object.assign(shifted,{x,y})
   }
   delete n.shifts;n.open=false
 }
 if(node(old.sel))s.sel=old.sel
 tx=old.tx;ty=old.ty;zoom=old.zoom;snapshot();draw()
}
function machineIssue(n){
 const host=base.rules[n.index]?.windows===false?base.rules[n.index].machine:''
 const current=host?io.current(host):null
 if(host&&(!current?.managed||current.linked))return tr2('Нет WSL','Missing WSL')
 if(current?.paused||current?.blocked)return tr2('WSL на паузе','WSL held')
 function stepIssue(steps){
   for(const a of steps||[]){
     if(a.on===false)continue
     if(remoteKinds.includes(a.kind)){
       const allowed=availableTargets(a.kind)
       if([a.connection,...(a.channels||[])].some(id=>!allowed.some(t=>t.id===id)))return tr2('Нет подключения','No connection')
     }
     if(a.machine){
       const m=io.current(a.machine)
       if(!m?.managed||m.linked)return tr2('Нет WSL','Missing WSL')
       if(m.paused||m.blocked)return tr2('WSL на паузе','WSL held')
     }
     if(a.parts)for(const part of a.parts){const detail=stepIssue(part.graph);if(detail)return detail}
   }
   return ''
 }
 return stepIssue(n.id===6?base.steps:base.rules[n.index]?.graph)
}
function runInfo(n){
 const {flow:f,canvas:c}=io.live(),r=c?.rules?.[n.index],id=n.id===6?f.queueId:r?.id
 const last=id&&f.runs?.findLast(x=>x.id===id),active=!!(id&&f.running&&f.runId===id)
 const blocked=machineIssue(n),ready=!!n.on&&io.allowed(n)&&!blocked
 const recent=last?({ok:'✓',cancelled:tr2('Отмена','Cancelled'),timeout:tr2('Таймаут','Timeout'),paused:tr2('Пауза','Held'),profile:tr2('Пропуск','Skip')}[last.status]||tr2('Сбой','Failed'))+' '+String(last.time||'').slice(11,16):''
 const state=!n.on?tr2('Выкл.','Off'):!io.allowed(n)?tr2('Пропуск','Skip'):blocked||tr2('Готово','Ready')
 const label=active?(f.paused?tr2('Пауза','Paused'):tr2('Шаг ','Step ')+f.current):!ready?state:recent||state
 return {label,state,active,failed:!!(last&&!['ok','cancelled','profile','paused'].includes(last.status)&&!active),last}
}
function renderActivity(){
 const {flow:f,canvas:c}=io.live()
 for(const el of stage.querySelectorAll('[data-activity]')){
   const n=node(+el.dataset.activity)
   if(!n)continue
   const info=runInfo(n),owner=n.context||envName(n.p)
   const label=(n.open?(n.id===6?tr2('Очередь','Queue'):io.translate(n.trigger||''))+' · ':'')+owner+' · '+info.label
   if(el.textContent!==label)el.textContent=label
   el.dataset.active=info.active;el.dataset.failed=info.failed
   const detail=[owner,io.translate(n.trigger||''),info.state,info.last&&info.last.time+' · '+info.last.status+' · '+info.last.duration+' ms'].filter(Boolean).join(' · ')
   if(el.title!==detail)el.title=detail
 }
 const active=f.running?s.nodes.find(n=>n.binding&&c?.rules?.[n.index]?.id===f.runId)||(!f.workflow?node(6):null):null
 const current=active&&membersOf(active.id).find(n=>n.step+1===Number(String(f.current).split('/')[0]))
 const id=current&&visible(current)?current.id:active&&shown(active)?.id
 for(const el of stage.querySelectorAll('.executing'))if(+el.dataset.node!==id)el.classList.remove('executing')
 if(id)stage.querySelector('[data-node="'+id+'"]')?.classList.add('executing')
 const stamp=current?io.stable([current.id,f.vars,f.paused]):''
 if(stamp!==runPaint.stamp){
     runPaint={stamp,id:!f.paused?current?.id:null,source:active?.id??null,vars:current?f.vars||{}:{}}
     wires()
 }
 const pendingDraft=!!(c?.draft||io.live().agent?.draft)
 q('[data-a=routes]').classList.toggle('accent',pendingDraft)
}
function closeRoutes(){q('.routes').hidden=true;q('[data-a=routes]').setAttribute('aria-expanded','false')}
function showVersions({token,rows}){
 if(token!==base.token||pending||identity()!==savedKey||stale||lanes.length)return
 const box=q('.routes')
 const names=tr2({on:'доступность',t:'триггер',watch:'событие',time:'время',limit:'порог',unit:'служба',app:'программа',name:'название',graph:'блоки и связи',startAt:'вход',gate:'условие',delay:'пауза',kind:'тип',machine:'система',args:'аргументы'},{on:'enabled',t:'trigger',watch:'event',time:'time',limit:'limit',unit:'service',app:'application',name:'name',graph:'blocks and links',startAt:'entry',gate:'condition',delay:'delay',kind:'type',machine:'host',args:'arguments'})
 const list=(text,items)=>items.map(x=>'<small>'+esc(text)+' #'+x.n+' · '+esc(x.op==='remove'?tr2('убрать','remove'):x.op==='add'?tr2('добавить','add'):(x.fields||[]).map(k=>names[k]).filter(Boolean).join(', ')||tr2('изменить','change'))+'</small>').join('')
 const versions=rows.map(({rules,queue,revision,date},i)=>'<details class="edition" '+(!i?'open':'')+'><summary>v'+(revision-1)+' · '+esc(date)+' · '+(rules.length+queue.length)+'</summary>'+list(tr2('Сценарий','Workflow'),rules)+list(tr2('Очередь','Queue'),queue)+
    '<button data-a="edition" data-rev="'+revision+'">'+ico('undo-2')+tr2('Проверить восстановление','Review restore')+'</button></details>').join('')
 box.innerHTML='<button data-a="routes">'+ico('x')+tr2('Версии доски','Board versions')+' · '+rows.length+'</button>'+
   '<small class="rInfo">'+tr2('Текущая версия','Current version')+' v'+token+' · '+tr2('Изменения при восстановлении сценариев и очереди. Параметры дистрибутивов сохранятся.','Changes when restoring workflows and queue. Distribution settings are preserved.')+'</small>'+
   (versions||'<small class="rInfo">'+tr2('Сохранённых различий нет','No saved differences')+'</small>')
 box.hidden=false
}
// Advisory preflight. Compare target identities, never put paths, command
// arguments, channel IDs or message bodies in the report.
function boardCheck(){
 const warnings=[],used=new Map(),clocks=new Map(),seen=new Set()
 const add=(id,text)=>{
    const sig=id+':'+text
    if(!seen.has(sig)){seen.add(sig);warnings.push([id,text])}
 }
 const activeCount=base.rules.filter(r=>r.on).length
 const conflicts=tr2('Один запуск и повторяющаяся цель. Проверьте порядок.','Same trigger and target. Check the order.')
 const timeClash=tr2('Другое расписание на эту же минуту. Проверьте очередность.','Another schedule starts in the same minute. Review ordering.')
 const title=tr2('Проверка доски','Board checks')
 if(lanes.length)return ''
 if(stale)add(1,tr2('Изменилась сохранённая доска. Сначала обновите данные.','The saved board changed. Reload first.'))
 function target(owner,event,x){
    let key=''
    if(['app','unit','script','service','distro'].includes(x.kind)){
       const name=['app','service'].includes(x.kind)?String(x.name).toLowerCase():x.name
       key=JSON.stringify([event,x.kind,x.machine||'',name,x.args||''])
    }else if(x.kind==='tune')key=JSON.stringify([event,x.kind,x.tune])
    else if(x.kind==='channel'||x.kind==='http'&&x.method==='POST')key=JSON.stringify([event,x.kind,x.connection,x.payload])
    if(!key)return
    if(used.has(key)&&used.get(key)!==owner){
        add(owner,conflicts);add(used.get(key),conflicts)
    }else used.set(key,owner)
 }
 try{
    const out=compileBoard()
    for(const step of out.steps)if(step.on&&base.pulse)target(6,'login',step)
    for(const [index,r] of out.rules.entries()){
      const owner=out.layout.nodes.find(n=>n.binding&&n.index===index)
      if(!owner||!r.on||!r.graph?.length||owner.dry)continue
      const id=owner.id
      const event=r.t===0?'login':r.t===7?'manual-'+index:r.t===1?'daily-'+r.time:
        JSON.stringify([r.t,r.machine,r.unit,r.triggerApp,r.watch,r.limit])
      if(r.t===1&&r.time){
         if(clocks.has(r.time)){add(id,timeClash);add(clocks.get(r.time),timeClash)}
         else clocks.set(r.time,id)
      }
      const outputs=new Set()
      function visit(steps,depth=0){
         if(depth>4)return add(id,tr2('Вложено более четырёх уровней.','More than four nested levels.'))
         for(const x of steps){
            if(x.out){
               if(outputs.has(x.out))add(id,tr2('У двух результатов одно имя.','Two outputs have the same name.'))
               outputs.add(x.out)
            }
            if(!x.on)continue
            if(x.kind==='compare'&&['between','outside'].includes(x.op)&&(!Number.isInteger(x.upper)||x.upper<x.value))
               add(id,tr2('Проверьте границы диапазона.','Check range bounds.'))
            if(x.machine){
               const m=io.current(x.machine)
               if(!m?.managed||m.linked||m.blocked||m.paused)add(id,tr2('Проверьте доступность и паузу WSL.','Check WSL availability or hold.'))
            }
            if(remoteKinds.includes(x.kind)){
               const allowed=new Set(availableTargets(x.kind).map(t=>t.id))
               if([x.connection,...(x.channels||[])].some(c=>!allowed.has(c)))add(id,tr2('Недоступная цель подключения.','Connection target unavailable.'))
            }
            if(x.kind==='repeat'&&x.interval*(x.loops-1)>x.timeout)add(id,tr2('Интервалы повторов превышают тайм-аут.','Repeat intervals exceed timeout.'))
            if(x.kind==='http'&&x.retries>0&&!['GET','HEAD'].includes(x.method))add(id,tr2('Повтор допустим только для чтения.','Only reads support retry.'))
            target(id,event,x)
            if(x.parts)for(const branch of x.parts)visit(branch.graph,depth+1)
         }
      }
      visit(r.graph)
    }
 }catch(e){add(s.sel,tr2('Проверьте связи и параметры перед применением.','Check links and fields before applying.'))}
 const label=warnings.length?title+' · '+warnings.length:title
 return '<details class="boardCheck"'+(warnings.length?' open':'')+'><summary>'+esc(label)+'</summary>'+
   '<small>'+tr2('Подсказки по черновику. Проверка не выполняет действий.','Draft hints only. This check takes no actions.')+'</small>'+
   (warnings.length?warnings.slice(0,40).map(([id,t])=>'<button data-issue="'+id+'">'+ico('shield-alert')+'<span><b data-literal>'+esc(debugTitle(node(id)?.title))+'</b><small>'+esc(t)+'</small></span></button>').join(''):
     '<small>'+tr2('Явных совпадений не найдено. Включено в сохранённой версии · ','No obvious overlaps found. Enabled in the saved version · ')+activeCount+'</small>')+'</details>'
}
function showRoutes(){
 const box=q('.routes'),{canvas:c}=io.live(),events=new Map()
 const add=(name,n,label)=>{
   if(!events.has(name))events.set(name,[])
   events.get(name).push('<button data-visit="'+n.id+'">'+ico(types[n.t][0])+'<b data-literal>'+esc(n.title)+'</b><small>'+esc(label)+'</small></button>')
 }
 const early=tr2('До входа · Windows','Before sign-in · Windows')
 add(early,node(1),tr2('Штатные службы','Native services'))
 for(const n of s.nodes.filter(a=>a.host&&io.current(a.host)?.boot)){
   const current=io.current(n.host)
   add(early,n,current.bootError?tr2('Проверьте задачу','Check task'):current.paused?tr2('Пропуск · пауза','Skip · on hold'):tr2('Задача загрузки','Boot task'))
 }
 const login=tr2('Вход в Windows','Windows sign-in')
 const reason=n=>!base.pulse?tr2('Нет автозапуска Airkeep','Airkeep startup off'):!n.on?tr2('Выключено','Off'):!io.allowed(n)?tr2('Пропуск · профиль','Skip · profile'):
  machineIssue(n)?machineIssue(n):
  n.id===6?(!ordered('queue').some(a=>a.on)?tr2('Пусто','Empty'):!ordered('queue').some(a=>a.on&&io.allowed(a))?tr2('Пропуск · профиль','Skip · profile'):ordered('queue').some(a=>a.on&&io.allowed(a)&&(a.delay||a.gate&&a.gate!=='time'))?tr2('Ожидание','Wait'):tr2('Запуск','Run')):
  (membersOf(n.id).some(a=>a.on&&(a.delay||a.gate&&a.gate!=='time'))?tr2('Ожидание','Wait'):tr2('Запуск','Run'))
 for(const n of loginNodes())add(login,n,reason(n))
 for(const n of s.nodes.filter(a=>a.host&&a.managed)){
   const skip=!io.allowed(n)
   add(tr2('Дистрибутивы','Distributions'),n,skip?tr2('Пропуск · пауза / профиль','Skip · hold / profile'):n.login?(!base.pulse?tr2('Нет запуска Airkeep','Airkeep off'):(n.seconds||0)+' s'):tr2('Вне входа','Independent'))
 }
 for(const n of s.nodes.filter(a=>a.binding||a.t==='folder'&&!a.profile)){
   if(loginRanks.has(n.id))continue
   add(n.trigger||triggerName(base.rules[n.index]?.t)||tr2('Вручную','Manual'),n,n.dry?tr2('Модель','Model'):runInfo(n).label)
 }
 box.innerHTML=(c?.draft?'<button data-a="agentReview" class="accent">'+ico('pencil')+tr2('Предложение MCP · проверить','MCP proposal · review')+'</button>':'')+
   boardCheck()+[...events.entries()].map(([key,rows])=>'<span class="rTitle">'+esc(key)+'</span>'+rows.join('')).join('')+
   '<small class="rInfo">'+tr2('По триггерам · оценка без запуска. Выберите строку для перехода.','By trigger · preview only. Select a row to jump to it.')+'</small>'
 box.hidden=false;q('[data-a=routes]').setAttribute('aria-expanded','true')
}
function focusCard(n){
 if(!n)return
 if(!camReturn){camReturn={tx,ty,zoom,sel:s.sel,opened:s.nodes.filter(a=>a.open).map(a=>a.id)};q('[data-a=return]').hidden=false}
 closeRoutes()
 reveal(n.id)
 const pos=at(n),d=size(n)
 zoom=Math.max(.44,Math.min(1, (view.clientWidth-48)/d.w,(view.clientHeight-48)/d.h))
 tx=24-pos.x*zoom;ty=24-pos.y*zoom;snapshot();camera()
 aside.scrollTop=0
}
function focus(intent){
 if(intent?.returnToStep){draw();return}
 if(lanes.length)return status(tr2('Сначала вернитесь из подграфа','Return from the subgraph first'))
 if(!intent||pending)return
 if(intent.value)return importWorkflow(intent.value,intent.index??-1,intent.proposal)
 const n=intent.queue?node(6):intent.host?s.nodes.find(x=>x.host===intent.host):intent.index!=null?s.nodes.find(x=>x.binding&&x.index===intent.index):node(intent.id||1)
 if(intent.script&&n){adding={p:n.id};insert('cmd');const a=node(s.sel);a.env=intent.script;a.detail='';a.title=tr2('Скрипт WSL','WSL script');a.gate='ready';finish(tr2('Укажите путь','Enter a path'));return focusCard(a)}
 focusCard(n||node(1))
}
function breakLocations(n){
 const marks=[]
 function inspect(x,loc,pause,depth=0){
   if(pause)marks.push(loc)
   if(x?.kind!=='sub'||depth>=4)return
   const part=x.parts?.[0]
   part?.graph?.forEach((item,i)=>inspect(item,loc+'/'+(i+1),part.board?.positions?.[i]?.pause,depth+1))
 }
 for(const a of membersOf(n.id))if(a.step!=null)inspect(a.raw,String(a.step+1),a.pause)
 return marks
}
function runNative(k,n){
 if(k==='replay'){
   const live=io.live(),id=n.id===6?live.flow.queueId:live.canvas?.rules?.[n.index]?.id
   const at=live.flow.runs?.findLastIndex(r=>r.id===id)
   if(at>=0)return io.replay(at)
   return status(tr2('Ещё нет запусков','No recorded runs'))
 }
 const machine=n.host
 if(k==='boot'||k==='unboot')return io.exec('boot',{machine,delay:k==='unboot'?-1:Number(q('[data-boot]').value)})
 if(k==='check')return io.exec('check',{machine})
 if(k.startsWith('profile'))return io.exec('control',{index:Number(k.slice(7)),machine})
 if(['resume','pause','step','stop'].includes(k))return io.exec('flow',{op:k})
 if(k==='manual'||k==='runQueue'){
   if(identity()!==savedKey||stale||changeBase(io.read()))return status(tr2('Сначала примените изменения','Apply changes first'))
   if(io.live().flow.running)return status(tr2('Идёт выполнение','Already running'))
   if(k==='runQueue')return io.exec('flow',{op:'start',old:base.steps})
   const r=base.rules[n.index]
   if(!r?.on||r.t!==7)return status(tr2('Включите ручной сценарий','Enable manual workflow'))
   return io.exec('runManual',{index:n.index,rule:r,breaks:breakLocations(n)})
 }
 return io.action(k,n,base,answerFile)
}

function componentBox(row){
 const step=row||newRaw('note')
 if(!row)step.name=tr2('Готово','Ready')
 return '<details class="component"><summary>'+tr2('Компонент JSON','JSON component')+'</summary><small>'+
 tr2('Версия 1 · добавляется выключенный черновик','Version 1 · adds a disabled draft')+'</small>'+
 '<textarea spellcheck="false" maxlength="16000">'+esc(JSON.stringify({version:1,step},null,2))+'</textarea>'+
 '<button data-json-add="1">'+tr2('Добавить копию','Add copy')+'</button></details>'
}
function compiledGroup(n){
 const {layout,rules}=compileBoard()
 return rules[layout.nodes.find(x=>x.id===n.id)?.index]
}
function testForm(){
 const flag=(k,label)=>'<label>'+label+'<select data-sample-'+k+'><option value="">—</option><option value="1">'+tr2('Да','Yes')+'</option><option value="0">'+tr2('Нет','No')+'</option></select></label>'
 return '<details class="testRoute"><summary>'+tr2('Отладка без запуска','Dry-run debugger')+'</summary><div class="prop">'+
 '<small>'+tr2('Задайте условия. Команды, файлы и каналы не затрагиваются.','Set the inputs. No commands, file access or delivery.')+'</small>'+
 '<label>CPU %<input type="number" min="0" max="100" value="35" data-sample-cpu></label>'+
 '<label>RAM %<input type="number" min="0" max="100" value="70" data-sample-ram></label>'+
 selectField(tr2('Результат шага','Step outcome'),'event',{ok:tr2('Обычный','Normal'),fail:tr2('Сбой','Failure'),timeout:tr2('Таймаут','Timeout'),cancel:tr2('Отмена','Cancel')},'ok','sample')+
 '<label>'+tr2('Шаг или путь','Step or path')+'<input data-sample-index type="text" maxlength="48" placeholder="2/1/3" value="1"></label>'+
 '<label>'+tr2('Свободная память, МиБ','Free memory, MiB')+'<input type="number" min="0" max="1000000000" placeholder="—" data-sample-free></label>'+
 '<label>'+tr2('Системный диск, МиБ','Free disk, MiB')+'<input type="number" min="0" max="1000000000" placeholder="—" data-sample-disk></label>'+
 flag('net',tr2('Есть сеть','Online'))+flag('port',tr2('Открыт порт','Port ready'))+
 '<div class="samplePresets">'+[['normal',tr2('Обычно','Typical')],['busy',tr2('Нагрузка','Pressure')],['offline',tr2('Нет сети','Offline')]].map(([k,t])=>'<button data-conditions="'+k+'">'+t+'</button>').join('')+'</div>'+
 '<div class="probeInputs" hidden></div>'+
 '<button class="accent" data-preview-route="1">'+ico('play')+tr2('Рассчитать маршрут','Preview route')+'</button><small role="status"></small><div data-forecast></div></div></details>'
}
let forecastId=0,forecastTarget=null,forecastRule=null,previewState=null
function forecastItem(loc){
 let list=forecastRule?.graph,parts=String(loc).split('/').map(x=>+x-1),item=null
 while(parts.length&&list){
   item=list[parts.shift()]
   if(!item?.parts)break
   const index=item.kind==='sub'?0:parts.shift()
   list=item.parts[item.kind==='parallel'?index:0]?.graph
 }
 return item
}
const forecastName=loc=>debugTitle(forecastItem(loc)?.name)
const probeNumber=new Set(['cpu','memory','free','disk','hour','battery','vm','uptime','wslFree'])
function probeForm(box){
 const host=box.querySelector('.probeInputs')
 if(!host||host.childElementCount)return
 let sections=[]
 function collect(list,prefix=''){
   for(const [i,x] of (list||[]).entries()){
     const loc=prefix+(i+1)
     if(x.parts?.length)for(const [k,part] of x.parts.entries())collect(part.graph,loc+'/'+(x.kind==='sub'?'':(k+1)+'/'))
     if(x.kind!=='probe'||['number','bool'].includes(x.sensor)||!x.out)continue
     const label='<span data-literal>#'+loc+' · '+esc(x.out)+'</span>'
     const key='data-probe-input="'+esc(x.out)+'"'
     const typed=probeNumber.has(x.sensor)
     const max=x.sensor==='hour'?23:['battery','memory','cpu'].includes(x.sensor)?100:1000000000
     const fallback='<option value="">'+tr2('По модели','From model')+'</option>'
     const unavailable='<option value="?">'+tr2('Нет данных','Unavailable')+'</option>'
     const field=typed?'<input type="number" min="0" max="'+max+'" step="1" placeholder="—" '+key+'><button type="button" data-unreadable="1" aria-pressed="false" title="'+tr2('Нет данных','Unavailable')+'">?</button>':
        '<select '+key+'>'+fallback+'<option value="1">True</option><option value="0">False</option>'+unavailable+'</select>'
     sections.push('<div class="probeValue"><label>'+label+'<small>'+esc(io.sensors()[x.sensor]||x.sensor)+'</small></label><div>'+field+'</div></div>')
   }
 }
 try{collect(compiledGroup(node(s.sel))?.graph)}catch{return}
 if(!sections.length)return
 host.innerHTML='<details><summary>'+tr2('Значения датчиков','Sensor values')+' · '+sections.length+'</summary><small>'+tr2('Значения выше действуют по умолчанию. «?» имитирует отсутствие данных.','Per-sensor values override the model. Choose ? for unavailable.')+'</small>'+sections.join('')+'</details>'
 for(const el of host.querySelectorAll('[data-probe-input]'))el.setAttribute('aria-label',el.dataset.probeInput)
 host.hidden=false
}
function resetDebug(){
 if(previewState?.timer)clearInterval(previewState.timer)
 previewState=null;forecastTarget=null;forecastRule=null
 stage.querySelectorAll('.routeCurrent,.routeVisited,.routeEdge').forEach(el=>el.classList.remove('routeCurrent','routeVisited','routeEdge'))
}
function invalidateDebug(box){
 resetDebug()
 box.querySelector('[data-forecast]').replaceChildren()
 box.querySelector('small[role=status]').textContent=''
}
aside.addEventListener('toggle',e=>{
 const box=e.target
 if(!box.classList?.contains('testRoute'))return
 if(box.open)probeForm(box)
 else invalidateDebug(box)
},true)
aside.addEventListener('input',e=>{const box=e.target.closest('.testRoute');if(box)invalidateDebug(box)})
function showPreviewGraph(d){
 const rootNode=node(d.origin)
 if(!rootNode||!view.clientWidth||!view.clientHeight)return
 // Expansion and viewport are display state. Keep the inspector and form
 // mounted, and use the same reversible overlap handling as a manual fold.
 if(!rootNode.open){
    rootNode.open=true
    for(let n=rootNode;n;n=node(n.p))makeRoom(n)
    paint=indexPaint()
    try{stage.innerHTML=layer(0);wires();badges()}finally{paint=null}
    changes();renderActivity()
 }
 const pos=at(rootNode),dim=size(rootNode)
 zoom=Math.max(.56,Math.min(1.15,(view.clientWidth-48)/dim.w,(view.clientHeight-48)/dim.h))
 tx=Math.max(24,(view.clientWidth-dim.w*zoom)/2)-pos.x*zoom
 ty=Math.max(24,(view.clientHeight-dim.h*zoom)/2)-pos.y*zoom
 camera();snapshot()
}
function previewArt(state){
 const rootId=node(state.origin)?.id
 if(!rootId)return
 stage.querySelectorAll('.routeCurrent,.routeVisited,.routeEdge').forEach(el=>el.classList.remove('routeCurrent','routeVisited','routeEdge'))
 const visited=new Set()
 let current=null
 for(let j=0;j<=state.at;j++){
    const [loc]=state.result.trace[j],step=state.nodes.get(+loc.split('/')[0])
    if(!step)continue
    visited.add(step)
    if(j===state.at)current=step
    const next=state.result.frames?.[j]?.next
    if(!loc.includes('/')&&next&&!next.includes('/')){
       const id=state.nodes.get(+next)
       if(!id)continue
       const wire=stage.querySelector('[data-edge="'+step+'-'+id+'"]')?.nextElementSibling
       if(wire?.classList.contains('cord'))wire.classList.add('routeEdge')
    }
 }
 for(const id of visited){
   const n=node(id)
   if(n)stage.querySelector('[data-node="'+shown(n).id+'"]')?.classList.add('routeVisited')
 }
 const selected=shown(node(current)||node(rootId))
 stage.querySelector('[data-node="'+selected.id+'"]')?.classList.add('routeCurrent')
 if(current&&view.clientWidth&&view.clientHeight){
    const p=at(selected),dim=size(selected),x=p.x*zoom+tx,y=p.y*zoom+ty
    const dx=x<16?16-x:Math.min(0,view.clientWidth-x-dim.w*zoom-16)
    const dy=y<16?16-y:Math.min(0,view.clientHeight-y-dim.h*zoom-16)
    if(dx||dy){tx+=dx;ty+=dy;camera();snapshot()}
 }
}
function forecastPaint(follow=true){
 const d=previewState
 if(!d||!d.result||!forecastTarget?.isConnected)return resetDebug()
 const {trace,seconds,truncated,notes=[],frames=[],variables}=d.result
 const i=d.at,[loc,code,at]=trace[i],frame=frames[i],row=forecastItem(loc)
 const labels=tr2({blocked:'нет доступа',disabled:'выкл.',wait:'ожидание',missing:'нет значения',assumed:'модель',ok:'готово',yes:'да',no:'нет',failed:'сбой',timeout:'таймаут',cancelled:'отмена'},
 {blocked:'blocked',disabled:'off',wait:'wait',missing:'no value',assumed:'model',ok:'ok',yes:'yes',no:'no',failed:'failed',timeout:'timeout',cancelled:'cancelled'})
 const suffix=tr2(' с',' s'),danger=v=>['blocked','missing','failed','timeout','cancelled'].includes(v)
 const current=forecastName(loc)
 const messages={gate_assumed:tr2('Нет значения для условия. В модели вход открыт.','No gate input. Model assumes open.'),probe_assumed:tr2('Датчик заменён примером.','Using a sample reading.'),
    gate_closed:tr2('Условие не выполнено до таймаута.','Gate closed until timeout.'),retry_policy:tr2('Повторы разрешены только для чтения. Задержка сети не моделируется.','Retries only for reads. Network time is not modeled.'),
    not_visited:tr2('Заданный шаг пропущен. Сбой не смоделирован.','Target step not reached. Fault not injected.')}
 const hints=[...new Set(notes.filter(([path,kind])=>path===loc||kind==='not_visited').map(([,kind])=>messages[kind]).filter(Boolean))]
 const values=debugPairs(frame?.values||(i===trace.length-1?variables:{}))
 const state=truncated?tr2('Предел проверки','Limit reached'):d.result.cancelled?tr2('Отмена','Cancelled'):d.result.ok?tr2('Маршрут пройден','Route complete'):tr2('Маршрут прерван','Route stopped')
 const note=notes.filter(([,kind])=>kind==='probe_assumed'||kind==='gate_assumed').length
 const safe=tr2('Без исполнения','Simulation only')
 const statuses=forecastTarget.previousElementSibling
 statuses.textContent=state+' · '+seconds+suffix+' · '+safe+(note?' · '+tr2('допущений ','assumptions ')+note:'')
 const title=tr2('Шаг','Step')+' '+(i+1)+' / '+trace.length
 const ctrl=(op,icon,label,disabled=false)=>'<button data-debug="'+op+'" title="'+esc(label)+'" aria-label="'+esc(label)+'" '+(disabled?'disabled':'')+'>'+ico(icon)+'</button>'
 const bar='<div class="debugNav">'+ctrl('back','left',tr2('Назад','Back'),!i)+ctrl('play',d.timer?'pause':'play',d.timer?tr2('Пауза','Pause'):tr2('До точки останова','Continue to breakpoint'))+
   ctrl('next','right',tr2('Шаг вперёд','Step forward'),i+1===trace.length)+ctrl('home','undo-2',tr2('Сначала','Restart trace'))+'<span>'+title+'</span></div>'
 // The variable list already contains the branch input. Do not duplicate it
 // or reconstruct a masked value from the chosen branch.
 let reasons=''
 if(code==='wait'){
   const parts=[],gate=row?.gate||'time'
   if(row?.delay)parts.push(tr2('Задержка','Delay')+' '+row.delay+suffix)
   if(gate!=='time')parts.push(gate==='cpu'?'CPU ≤ '+row.limit+'%':
     gate==='ram'?tr2('Свободно ≥ ','Free ≥ ')+row.limit+' MiB':gateLabels()[gate]||tr2('Условие старта','Start gate'))
   reasons=esc(parts.join(' · '))
 }else if(row?.kind==='compare'&&code==='ok'){
   const sign=({lt:'<',le:'≤',gt:'>',ge:'≥',eq:'=',ne:'≠',between:'∈',outside:'∉'})[row.op]||''
   reasons=esc(row.arg)+' '+esc(sign)+' '+esc(String(debugValue(row.arg,row.value)))+
       (row.upper==null?'':'…'+esc(String(debugValue(row.arg,row.upper))))
 }else if(code==='assumed'&&!hints.length)reasons=tr2('Шаг заменён моделью.','Step was simulated.')
 const dest=frame?.next?' → #'+esc(frame.next):''
 const summary='<section class="debugNow" data-literal><b>#'+esc(loc)+' · '+esc(current)+'</b><small>'+esc(labels[code]||code)+' · +'+at+suffix+dest+'</small>'+
    (reasons?'<small>'+reasons+'</small>':'')+(values?'<div class="debugVars">'+esc(values)+'</div>':'')+hints.map(t=>'<small class="debugWarn">'+esc(t)+'</small>').join('')+'</section>'
 const mounted=forecastTarget.querySelector('.debugList')
 const timeline=mounted?'':trace.map(([path,result,t],j)=>{
   const label=forecastName(path),pause=tr2('Точка останова','Breakpoint')+' #'+path
   return '<div class="debugRow"><button class="debugBreak" data-break="'+esc(path)+'" aria-label="'+esc(pause)+'" title="'+esc(pause)+'" aria-pressed="'+d.breaks.has(path)+'"><span></span></button>'+
     '<button class="forecastStep" data-frame="'+j+'" data-literal aria-current="'+(j===i?'step':'false')+'"><b title="#'+esc(path)+'">#'+esc(path)+'</b><strong title="'+esc(label)+'">'+esc(label)+'</strong><em class="'+(danger(result)?'issue':'')+'">'+esc(labels[result]||result)+'</em><span>+'+t+'</span></button></div>'
 }).join('')
 const selected=shadow.activeElement?.dataset
 const restore=selected?.debug?'[data-debug="'+selected.debug+'"]':selected?.frame?'[data-frame="'+selected.frame+'"]':null
 const oldTop=forecastTarget.querySelector('.debugList')?.scrollTop||0
 if(mounted){
   forecastTarget.querySelector('.debugNav').outerHTML=bar
   forecastTarget.querySelector('.debugNow').outerHTML=summary
   mounted.querySelector('[aria-current=step]')?.setAttribute('aria-current','false')
   mounted.querySelector('[data-frame="'+i+'"]')?.setAttribute('aria-current','step')
 }else forecastTarget.innerHTML=bar+summary+'<div class="debugList">'+timeline+'</div><small>'+tr2('F10 — вперёд, Shift+F10 — назад. Кружок ставит точку останова только для просмотра. В параллельных ветвях время идёт от общей точки запуска.','F10 advances, Shift+F10 steps back. Dots pause this preview only. Parallel branches share a start time.')+'</small>'
 const list=forecastTarget.querySelector('.debugList')
 list.scrollTop=oldTop
 if(follow){
    const rowEl=list.querySelector('[aria-current=step]'),a=rowEl.getBoundingClientRect(),b=list.getBoundingClientRect()
    if(a.top<b.top||a.bottom>b.bottom)list.scrollTop+=a.top-b.top-30
 }
 if(restore)forecastTarget.querySelector(restore)?.focus({preventScroll:true})
 previewArt(d)
}
function stepPreview(action,button){
 const d=previewState
 if(!d?.result||!forecastTarget?.isConnected)return
 const trace=d.result.trace
 const stopPlay=()=>{clearInterval(d.timer);d.timer=null}
 if(action==='break'){
   const k=button.dataset.break,active=!d.breaks.has(k)
   if(active)d.breaks.add(k);else d.breaks.delete(k)
   for(const el of forecastTarget.querySelectorAll('[data-break]'))if(el.dataset.break===k)el.setAttribute('aria-pressed',String(active))
   return
 }
 if(action==='play'&&!d.timer){
   if(d.at===trace.length-1)d.at=0
   if(trace.length>1)d.timer=setInterval(()=>{
      if(d!==previewState||!forecastTarget?.isConnected||!forecastTarget.getClientRects().length||document.hidden){stopPlay();if(d===previewState)forecastPaint();return}
      const prev=trace[d.at][0]
      d.at++
      if(d.at>=trace.length-1||trace[d.at][0]!==prev&&d.breaks.has(trace[d.at][0]))stopPlay()
      forecastPaint()
   },680)
 }else{
   stopPlay()
   if(action==='home')d.at=0
   if(action==='pick')d.at=+button.dataset.frame
   if(action==='next')d.at=Math.min(trace.length-1,d.at+1)
   if(action==='back')d.at=Math.max(0,d.at-1)
 }
 forecastPaint()
}
function acceptForecast(reply){
 if(reply.id!==forecastId||!forecastTarget?.isConnected||!previewState)return
 if(!reply.valid||!reply.result?.trace?.length||reply.result.executed!==false){
   forecastTarget.previousElementSibling.textContent=''
   forecastTarget.textContent=tr2('Расчёт недоступен. Проверьте диапазоны, типы датчиков, путь, связи и доступность целей.','Cannot simulate. Check ranges, probe types, step path, links and targets.')
   return
 }
 previewState.result=reply.result
 showPreviewGraph(previewState)
 forecastPaint()
 forecastTarget.scrollIntoView({block:forecastTarget.offsetHeight>aside.clientHeight*.75?'start':'nearest',behavior:'instant'})
}
function testRoute(n,b){
 const box=b.closest('details'),out=box.querySelector('small[role=status]')
 invalidateDebug(box)
 try{
   const {layout,rules}=compileBoard(),r=rules[layout.nodes.find(x=>x.id===n.id)?.index]
   if(!r?.graph)throw Error(tr2('Добавьте шаги в исполняемый сценарий','Add steps to an executable workflow'))
   for(const el of box.querySelectorAll('input[type=number]:enabled'))if(!el.checkValidity()){el.reportValidity();return}
   const mode=box.querySelector('[data-sample=event]').value,loc=q('[data-sample-index]').value.trim(),i=Number(loc)-1
   const target=mode==='ok'?{}:loc.includes('/')?{targetPath:loc}:{target:i}
   if(mode!=='ok'&&(!/^[1-9]\d?(?:\/[1-9]\d?)*$/.test(loc)||!r.graph[+loc.split('/')[0]-1]))throw Error(tr2('Проверьте номер шага или путь','Check the step or path'))
   const sample={cpu:+q('[data-sample-cpu]').value,memory:+q('[data-sample-ram]').value}
   const free=q('[data-sample-free]').value,net=q('[data-sample-net]').value,disk=q('[data-sample-disk]').value,tcp=q('[data-sample-port]').value
   if(free!=='')sample.freeMiB=+free
   if(disk!=='')sample.diskMiB=+disk
   if(net!=='')sample.online=net==='1'
   if(tcp!=='')sample.portReady=tcp==='1'
   const inputs=Object.create(null)
   for(const el of box.querySelectorAll('[data-probe-input]')){
      if(!el.disabled&&el.value==='')continue
      inputs[el.dataset.probeInput]=el.disabled||el.value==='?'?null:el.tagName==='SELECT'?el.value==='1':+el.value
   }
   if(Object.keys(inputs).length)sample.inputs=inputs
   const members=new Set(membersOf(n.id).map(a=>a.id))
   const nodes=new Map(layout.nodes.filter(a=>members.has(a.id)&&Number.isInteger(a.step)).map(a=>[a.step+1,a.id]))
   forecastRule=r;forecastTarget=box.querySelector('[data-forecast]')
   previewState={at:0,origin:n.id,nodes,breaks:new Set(breakLocations(n)),timer:null}
   out.textContent=tr2('Расчёт маршрута…','Computing route…')
   const id=++forecastId
   io.exec('forecast',{id,rule:r,options:{...sample,outcome:mode,...target}})
   // Static, bridge-free previews can only provide a local estimate. Never
   // render messages, unmasked variables, arguments or simulated replies.
   if(previewState&&!previewState.result&&!sample.inputs&&mode==='ok'&&sample.portReady===undefined){
     try{
       const sim=io.simulate(r,{failed:new Set(),sample})
       out.textContent=tr2('Предварительно · ','Estimate · ')+sim.result.map(x=>'#'+(x.i+1)).join(' → ')+
          (Object.keys(sim.vars).length?'\n'+debugPairs(sim.vars):'')
     }catch{}
   }
 }catch(e){out.textContent=debugTitle(e.message)}
}
function modelPreset(button){
 const box=button.closest('.testRoute'),key=button.dataset.conditions,high=key==='busy'
 invalidateDebug(box)
 for(const [name,value] of Object.entries({cpu:high?96:35,ram:high?92:70,free:high?256:4096,disk:high?1024:32768,net:key==='offline'?0:1,port:key==='offline'?0:1,index:1})){
   box.querySelector('[data-sample-'+name+']').value=value
 }
 box.querySelector('[data-sample=event]').value='ok'
 for(const el of box.querySelectorAll('[data-probe-input]')){el.value='';el.disabled=false}
 for(const el of box.querySelectorAll('[data-unreadable]'))el.setAttribute('aria-pressed','false')
}
aside.addEventListener('keydown',e=>{
 if(!e.target.closest('.testRoute')||!previewState?.result||e.altKey||e.ctrlKey||e.metaKey)return
 if(e.key==='F10'){
   e.preventDefault();e.stopPropagation();stepPreview(e.shiftKey?'back':'next')
 }
})

function jsonCopy(b){
 const n=node(s.sel),parent=flexible(n)&&!n.legacy?n:node(n.p)
 try{
   const x=identifyStep(io.parseComponent(b.parentElement.querySelector('textarea').value,parent?membersOf(parent.id).length:0),true)
   if(!parent||parent.t!=='folder'||parent.profile||parent.legacy)return importWorkflow({name:x.name,t:7,a:2,c:0,next:-1,windows:true,machine:'',on:false,v:1,graph:[x]},-1)
   if(s.nodes.length>=2048)return
   remember()
   const list=membersOf(parent.id),last=list.at(-1),top=Math.max(65,...children(parent.id).map(a=>a.y+size(a).h+20))
   loadSteps(parent.id,[x])
   const a=s.nodes.at(-1);delete a.step;a.y=top;parent.on=false;parent.open=true
   if(last&&!s.links.some(l=>l[0]===last.id)){
     s.links.push([last.id,a.id]);s.rules[last.id+'-'+a.id]={when:'success',delay:0}
   }
   s.sel=a.id;makeRoom(parent);finish(tr2('Добавлена копия · сценарий отключён','Copy added · workflow disabled'));focusCard(a)
 }catch{status(tr2('Проверьте JSON компонента и число шагов','Check component JSON and step count'))}
}
function groupForm(n){
 const exec=n.t==='folder',ls=links(n.id),has=ls.length>0;
 return '<div class="prop">'+entry('Название группы','title',n.title,'maxlength="24"')+
 (exec&&!n.legacy&&!lanes.length?'<button class="choice tint" data-debug-open="1">'+ico('git-fork')+tr2('Отладка без запуска','Dry-run debugger')+'</button>':'')+
 '<div class="deploy">'+toggle('Режим сценария','scenario',exec)+(exec?toggle('Включено','on',n.on):'')+
 (n.binding&&!exec?'<small class="warning">Сценарий будет отключён. Шаги сохранятся.</small>':'')+
 (exec&&!n.binding?toggle('Только моделирование','dry',!!n.dry):'')+
 (exec?selectField('Запуск','trigger',choices([...new Set([...Array.from({length:9},(_,i)=>triggerName(i)),'По связи',n.trigger].filter(Boolean))]),n.trigger||'Вручную')+
 (!n.legacy?selectField(tr2('Контекст · без смены триггера','Context · keeps trigger'),'context',{'':'Windows',...choices([...new Set([n.context,...distros].filter(Boolean))])},n.context||''):'')+
 (n.binding&&base.rules[n.index]?.t===7&&n.trigger!==triggerName(7)?'<small class="warning">'+tr2('После применения сценарий сможет запускаться автоматически.','After Apply this workflow can start automatically.')+'</small>':'')+
 triggerFields(n)+(n.trigger==='При входе'?toggle('Перед очередью Airkeep','beforeQueue',n.beforeQueue):'')+
 (n.trigger==='По расписанию'?entry('Ежедневно','atTime',n.atTime||'09:00','type="time"'):'')+
 (n.trigger==='По связи'&&!inbound(n).length?'<small>Подключи выход другого блока к левому порту группы.</small>':'')+
 selectField('Группа готова','criterion',{all:'Все обязательные шаги',any:'Хотя бы один шаг'},criterion(n))+
 '<button class="choice tint" data-a="trial">'+ico('play')+'Проверить сценарий</button><div class="result">'+evidence(n)+'</div>':
 '<div class="groupNote">Для порядка на холсте. Включи режим сценария, чтобы задать триггер и общий результат.</div>')+
 (has&&exec?'<small>При выключении режима внешние связи группы станут привязками.</small>':'')+
 '</div><button class="choice" data-a="inside">'+ico('plus')+'Добавить в группу</button>'+
 '<button class="choice" data-fold="'+n.id+'">'+ico('layers')+(n.open?'Свернуть':'Раскрыть')+'</button>'+
 (!exec&&!n.binding?'<button class="choice" data-a="ungroup">'+ico('ungroup')+'Разгруппировать</button>':'')+
 (!children(n.id).length?'<button class="danger" data-a="remove">'+ico('trash-2')+'Удалить пустую группу</button>':'')+
 (exec?testForm()+(!lanes.length?'<button data-save-part="flow">'+ico('copies')+tr2('Сохранить как шаблон','Save as template')+'</button>':'')+savedCopies(n)+componentBox()+'<div data-live-run>'+liveTools()+'</div><details><summary>'+tr2('Действия и условия','Actions and conditions')+'</summary><div class="presets">'+kindsAdvanced.map((k,i)=>'<button data-technical="'+k+'">'+ico('plus')+advancedNames()[i]+'</button>').join('')+'</div></details>':'')+
 (n.binding||n.template?removeRule(n)+(n.binding&&n.trigger==='Вручную'?'<button data-native="manual">Выполнить</button>':''):'')+'</div>'+childList(n)+(has?'<div class="connected">'+ls.map(line).join('')+'</div>':'')
}
function extra(n){
 const t=n.t,d=defs[t],parts=[];
 const one=(label,key,array)=>selectField(label,key,choices(array),n[key]||array[0]);
 if(d?.field)parts.push(Array.isArray(d.def)?one(d.field,'value',d.def):entry(d.field,'value',n.value,String(t)==='clock'?'type="time"':'maxlength="64"'));
 if(t==='clock')parts.push(one('Повторять','period',['Каждый день','По будням','По выходным']));
 if(t==='procEvent')parts.push(one('Событие','state',['Запуск','Завершение']));
 if(t==='svcEvent')parts.push(one('Событие','state',['Работает','Остановлена','Ошибка']));
 if(t==='loadEvent')parts.push(number('Порог, %','threshold',n.threshold??80,100,1),number('Длительность, с · Модель','duration',n.duration??30));
 if(t==='usage')parts.push(n.value==='RAM'?number('Свободно, MiB ≥','free',n.free??1024,65535,1):number('Порог, % ≤','threshold',n.threshold??80,100));
 if(t==='network')parts.push('<small>Windows · Сеть доступна. Узел · Только моделирование</small>');
 if(t==='container')parts.push(one('Действие','action',['Запустить','Остановить','Перезапустить']));
 if(t==='file')parts.push(one('Действие','action',['Создать папку','Копировать','Переместить']),entry('Назначение','destination',n.destination||'~/archive'));
 if(t==='power')parts.push(number('Длительность, мин','minutes',n.minutes??30,1440));
 if(t==='http')parts.push(one('Метод','method',['GET','POST','PUT']),entry('Тело запроса','body',n.body||'{}'));
 if(t==='variable'||t==='compare')parts.push(entry('Значение','data',n.data||'0'));
 if(t==='custom')parts.push(entry('Входной параметр','param',n.param||'input'),entry('Выход','output',n.output||'result'));
 if(['wslevent','distro','backup'].includes(t))parts.push(one('Дистрибутив','machine',distros));
 if(t==='gate')parts.push(selectField('Объединение','join',{and:'AND · все входы',or:'OR · любой вход'},n.join||'and'));
 if(t==='reference')parts[0]=one('Группа','value',s.nodes.filter(group).map(a=>a.title));
 if(t==='cmd')parts.push(one('Среда','env',['Windows',...distros]),'<small class="warning">'+(n.env==='Windows'?'PowerShell · только моделирование':'WSL · /path/to/script')+'</small>');
 if(t==='task')parts.push(one('Действие','action',['Запустить','Включить','Отключить']));
 if(!executable.has(t)&&!group(n))parts.push('<small class="warning">Только моделирование · без выполнения</small>');
 return parts.join('')
}
function serviceForm(n){
 const linux=n.t==='svc',list=linux?listUnits(n.machine):catalogs.ws;
 if(linux&&(node(n.p)?.host||node(n.p)?.profile||n.planIndex!=null)){
   return '<div class="prop">'+entry(tr2('Юнит systemd','systemd unit'),'unit',n.unit,'list="planUnits" maxlength="255"')+
    '<datalist id="planUnits">'+list.map(x=>'<option value="'+esc(x)+'"></option>').join('')+'</datalist>'+
    '<small>'+tr2('Служба или таймер · system/имя.service или user/имя.timer','Service or timer · system/name.service or user/name.timer')+'</small></div>'
 }
 return '<div class="prop">'+selectField('Среда службы','serviceEnv',choices(['Windows',...distros]),linux?n.machine:'Windows')+
 (linux?selectField('Юнит systemd','unit',choices([...new Set([n.unit||units[0],...list])]),n.unit||units[0])+
 '<small>'+esc(n.unit||units[0])+' · '+(n.scope==='system'?'система':'пользователь')+'</small>'+
 selectField('Действие','detail',choices(['Запустить','Перезапустить','Остановить']),n.detail):
 winSettings(n))+'</div>'
}
function appForm(n){
 return '<div class="prop">'+entry('Приложение','title',n.title,'maxlength="36"')+
 entry('Путь к EXE','path',n.path||'','maxlength="1024"')+'<button data-native="browse">Выбрать EXE</button>'+selectField('Способ запуска','mode',choices([...(n.p?['В составе группы']:[]),'По связи','Вручную','Windows','Pulse']),n.mode||'По связи')+
 entry('Аргументы','args',n.args||'')+
 '<small>'+esc(({Windows:'Штатная автозагрузка Windows. Airkeep не запускает повторно.',Pulse:'Запуск через Airkeep при входе.',Вручную:'Отдельный запуск из редактора.','В составе группы':'Запуск в рамках родительской группы.'})[n.mode]||'Действие запускается входящим сигналом.')+'</small></div>'
}
function params(n){
 if(n.partHub)return lanePanel(n)
 if(n.id===11)return launchTools(n)+'<div class="sign"><b>Automatic sign-in · '+esc(base.login)+'</b><button data-native="login">Управление</button></div><div class="prop">'+links(n.id).map(line).join('')+'<button class="choice" data-a="next">'+ico('plus')+'Добавить действие</button></div>';
 if(n.host&&!n.managed)return '<div class="proof"><b>'+esc(n.host)+'</b>'+statusOf(n)+' · Внешнее управление</div>';
 if(n.profile)return '<div class="prop">'+childList(n)+'<button data-a="inside">Добавить блок</button></div>';
 if(n.raw)return '<div class="prop">'+toggle('Включено','on',n.on)+technical(n.raw)+execution(n)+breakpoint(n)+'<button class="danger" data-a="remove">'+ico('trash-2')+'Удалить блок</button></div>'
 if(n.legacy)return simpleRule(n)
 if(flexible(n))return groupForm(n);
 const lock=n.fixed,ls=links(n.id);
 return '<div class="prop">'+(lock?'':toggle('Включено','on',n.on))+
 (n.host?toggle('При входе','login',n.login)+toggle('Поддерживать работу','keep',n.keep)+toggle('Восстанавливать','recover',n.recover)+number('Задержка, с','seconds',n.seconds,300)+distributionTools(n):'')+
 (n.id===1?launchTools(n)+'<div class="proof"><b>Airkeep · '+(esc(base.pulseLabel||'')||(base.pulse?'вкл.':'выкл.'))+'</b>'+(base.pulseHint?'<small data-login-blocked>'+esc(base.pulseHint)+'</small>':'<button data-native="pulse">Запуск при входе</button>')+'</div>':'')+
 (n.id===6?'<div data-live-run>'+liveTools()+'</div>'+launchTools(n):'')+
 (n.profile||n.id===1?childList(n):'')+
 (['queue','folder','cmd','note','probe','backup'].includes(n.t)||n.lib?entry('Название','title',n.title,'maxlength="24"'):'')+
 (['cmd','note'].includes(n.t)?entry(n.t==='cmd'?'Команда':'Текст','detail',n.detail):'')+extra(n)+
 (n.binding&&!group(n)?removeRule(n)+(base.rules[n.index]?.t===7?'<button data-native="manual">Выполнить</button>':''):'')+
 (!group(n)&&!n.fixed&&!n.origin&&!node(n.p)?.profile&&!(n.t==='svc'&&node(n.p)?.host)&&defs[n.t]?.cat!==0||n.origin?execution(n):'')+
 (n.t==='svc'&&(node(n.p)?.profile||node(n.p)?.host)?toggle('Обязательный шаг','required',n.required!==false):'')+
 (n.t==='note'?'<button class="choice" data-a="var">'+ico('braces')+'Вставить результат</button><small>{{result}} — результат входящего шага</small>':'')+
 (['ws','svc'].includes(n.t)?serviceForm(n):['app','auto'].includes(n.t)?appForm(n):'')+(n.t==='wait'?number('Длительность, с','delay',n.delay):'')+
 (group(n)?'<button class="choice" data-a="inside">'+ico('plus')+'Добавить в группу</button>':'')+
 '</div><div class="prop"><div class="connected"><small>Связи · '+ls.length+'</small>'+ls.map(line).join('')+'</div>'+
 '<label>Добавить связь<select data-to="yes"><option value="">Выбери получателя…</option>'+s.nodes.filter(o=>!conflict(n.id,o.id)).map(o=>'<option value="'+o.id+'">'+esc((o.p?node(o.p).title+' / ':'')+o.title)+'</option>').join('')+'</select></label>'+
 '<button class="choice" data-a="next">'+ico('corner-down-right')+'Следующий шаг</button>'+
 (!lock&&!n.origin&&(!group(n)||n.t==='folder'&&!children(n.id).length)&&n.t!=='start'?'<button class="danger" data-a="remove">'+ico('trash-2')+'Удалить блок</button>':'')+'</div>'
}
function childList(n){return '<div class="list">'+children(n.id).map(a=>'<button data-visit="'+a.id+'">'+ico(types[a.t][0])+esc(a.title)+'</button>').join('')+'</div>'}
let samples={};
function gate(n,cls){
 const active=n.join==='and';
 return '<div class="'+cls+'">'+['and','or'].map((m,i)=>'<button data-gate="'+m+'" data-join="'+n.id+'" aria-pressed="'+(i?!active:active)+'" aria-label="'+(i?'OR · Любая':'AND · Все')+'">'+m.toUpperCase()+(cls==='gate'?(i?' · любая':' · все'):'')+'</button>').join('')+'</div>'
}
function gatePanel(n){
 const list=inbound(n);if(list.length<2)return '';
 const and=n.join==='and',hit=l=>samples[key(l)]??(list.indexOf(l)===0),num=list.filter(hit).length,ok=and?num===list.length:num>0;
 return '<div class="linked"><b>Входящие связи · '+list.length+'</b>'+gate(n,'gate')+
 '<small>Пример сигналов · нажми для смены</small>'+list.map(l=>'<div class="toggleMap"><span>'+esc(node(l[0]).title)+'</span><button data-sample="'+key(l)+'" class="'+(hit(l)?'sub':'')+'">'+(hit(l)?'Пришёл':'Ждём')+'</button></div>').join('')+
 '<div class="example"><b>'+(ok?'Запуск':'Ожидание')+' · '+num+' из '+list.length+'</b><br>'+(and?'Нужны все сигналы.':'Достаточно первого сигнала.')+' Блок сработает один раз за проход.</div></div>'
}
function multiple(){
 const members=multi.map(node),canGroup=members.every(n=>n.p===members[0].p);
 return '<div class="intro"><h2>Выбрано · '+members.length+'</h2></div><div class="list">'+members.map(a=>'<button data-visit="'+a.id+'">'+ico(types[a.t][0])+esc(a.title)+'</button>').join('')+'</div><div class="prop">'+
 '<button class="choice tint" data-a="group" '+(canGroup?'':'disabled')+'>'+ico('group')+'Группа · Ctrl+G</button>'+(canGroup?'':'<small>Для объединения выбери соседние блоки одного уровня.</small>')+
 '<button class="choice" data-a="duplicate">'+ico('copy')+'Дублировать</button><button class="danger" data-a="remove">'+ico('trash-2')+'Удалить выбранное</button><small class="keys">Ctrl + ЛКМ · изменить выбор<br>Esc · снять выделение</small></div>'
}
function inspector(){
 if(forecastTarget)resetDebug()
 aside.classList.toggle('library',!!adding);
 q('[data-a=add]').setAttribute('aria-pressed',!!adding);
 q('[data-a=panel] span').textContent=adding?'Панель':'Свойства';
 aside.hidden=!s.panel;q('[data-a=panel]').setAttribute('aria-expanded',s.panel);
 const n=node(s.sel),t=types[n.t];
 if(multi.length>1)aside.innerHTML=multiple();
 else if(adding)palette();
 else if(edge)aside.innerHTML=connection();
 else aside.innerHTML='<div class="intro"><div class="tag">'+ico(t[0])+esc((n.p?node(n.p).title+' / ':'')+t[2])+'</div><h2>'+esc(n.title)+'</h2></div>'+
 '<div class="mode"><button data-page="setup" aria-pressed="'+(s.page==='setup')+'">Параметры</button><button data-page="check" aria-pressed="'+(s.page==='check')+'">Готовность</button></div>'+
 gatePanel(n)+(s.page==='check'?conditions(n):params(n));
 if(!edge&&!adding&&!multi.length&&(n.t==='frame'||n.t==='docker'||n.legacy))aside.innerHTML='<h2>'+esc(n.title)+'</h2>'+params(n);
 else if(!edge&&!adding&&!multi.length&&s.page==='setup'&&n.id!==11)aside.insertAdjacentHTML('beforeend','<details><summary>Описание и данные</summary><div class="smallFields">'+entry('Описание','description',n.description||'')+entry('Входные данные','argsIn',n.argsIn||'{{result}}')+entry('Имя результата','resultName',n.resultName||'result')+'<small>Поля для будущих сценариев и MCP.</small></div></details>');
 if(!edge&&!adding&&!multi.length&&!n.fixed&&s.page==='setup'){
  if(!group(n)&&!n.binding&&!n.p&&!inbound(n).length&&(executable.has(n.t)||n.raw)&&defs[n.t]?.cat!==0){
   aside.insertAdjacentHTML('beforeend','<button class="choice" data-wrap="yes">'+ico('layers')+'Режим сценария</button>')
  }
  if(n.t==='ws'&&n.mode!=='Вручную'||n.mode==='Windows')aside.insertAdjacentHTML('beforeend','<small class="warning">Только привязка</small><button data-nav="'+(n.t==='ws'?'services':'startup')+'">'+(n.t==='ws'?'Службы':'Автозагрузка')+'</button>');
  if(!n.p&&!inbound(n).length&&!group(n)&&!n.binding&&n.mode!=='Pulse'&&defs[n.t]?.cat!==0)
   aside.insertAdjacentHTML('afterbegin','<small class="warning">Без связи · без выполнения</small>')
 }
 if(!edge&&!adding&&!multi.length&&s.page==='setup'&&n.step!=null&&!n.origin){
   const owner=node(n.p),row=under(n,6)?base.steps[n.step]:(owner?.template||base.rules[owner?.index])?.graph?.[n.step]
   if(row&&!row.parts)aside.insertAdjacentHTML('beforeend',componentBox(row)+(!lanes.length&&owner?.t==='folder'&&!under(n,6)?'<button data-save-part="step">'+ico('copies')+tr2('Сохранить блок как шаблон','Save step as template')+'</button>':''))
 }
 icons()
}
let loginRanks=new Map();
function draw(){laneControls();loginRanks=new Map(loginNodes().map((n,i)=>[n.id,i]));paint=indexPaint();try{stage.innerHTML=layer(0);inspector();buttons();wires();camera();badges()}finally{paint=null};changes();renderActivity()}
function finish(t){reset();draw();save();status(t,'check')}
function conflict(i,j){
 if(node(i).t==='frame'||node(j).t==='frame')return 'Для связи раскрой группу и выбери шаг';
 if(i===j)return 'Выбери другую карточку';
 if(s.links.some(l=>l[0]===i&&l[1]===j))return 'Эта связь уже есть';
 if(s.links.length>=4096)return 'Достигнут лимит связей';
 return '';
}
function contextOnly(i,j){
 const target=node(j);
  if(target.t==='folder'&&!target.profile&&target.trigger!=='По связи'&&!(target.trigger==='При входе'&&[1,11].includes(i)))return true;
  if([1,11].includes(j)||isNative(node(j))||node(j).host&&(!node(j).managed||i!==1)||node(j).planIndex!=null||node(j).profile)return true;
 const seen=new Set([j]),edges=new Map()
 const add=(a,b)=>{if(!edges.has(a))edges.set(a,[]);edges.get(a).push(b)}
 for(const l of s.links)if(rule(key(l)).when!=='ref'&&rule(key(l)).on!==false)add(...l)
 const first=new Set()
 for(const n of s.nodes)if(n.p&&!first.has(n.p)){
    first.add(n.p)
    const p=node(n.p);if(p&&!p.p&&group(p))add(p.id,n.id)
 }
 for(const id of seen){
   if(id===i)return true
   for(const dest of edges.get(id)||[])seen.add(dest)
 }
 return false
}
function clearPins(){armed=null;stage.querySelectorAll('.port').forEach(p=>p.classList.remove('available','snap','mark'));wires()}
const parsePin=el=>({id:+el.dataset.id,out:el.dataset.port==='out'});
function arm(btn){
 clearPins();stop();armed=parsePin(btn);btn.classList.add('mark');
 stage.querySelectorAll('.port').forEach(p=>{const a=parsePin(p);if(a.out!==armed.out&&!(a.out?conflict(a.id,armed.id):conflict(armed.id,a.id)))p.classList.add('available')});
 status(armed.out?'Выбери вход слева у любой карточки · Esc для отмены':'Выбери выход справа · Esc для отмены','cable');
}
function join(p){
 const t=parsePin(p),a=armed;if(!a)return;
 if(t.out===a.out){if(t.id===a.id){clearPins();status('Соединение отменено')}else arm(p);return}
 connect(a.out?a.id:t.id,a.out?t.id:a.id);
}
function connect(i,j){
 const why=conflict(i,j);clearPins();
 if(why){status(why,'circle-alert');return}
 remember();const l=[i,j],k=key(l),ref=contextOnly(i,j);s.links.push(l);s.sel=j;reset();edge=k;s.panel=true;s.rules[k]={when:ref?'ref':'success',delay:0};
 if(!ref&&i===1&&node(j).host){node(j).login=true;s.rules[k]={when:'start',delay:node(j).seconds||0}}
 draw();save();status(node(i).title+' → '+node(j).title+' · '+kinds[rule(k).when],'cable');
}
function target(x,y){
 let best=null,dist=30;
 stage.querySelectorAll('.port').forEach(p=>{
  if((p.dataset.port==='out')===armed.out)return;
  const b=p.getBoundingClientRect(),d=Math.hypot(x-b.left-b.width/2,y-b.top-b.height/2);
  if(d<dist){best=p;dist=d}
 });return best;
}
let userPicked=false;
function pick(id){
 clearPins();reset();s.sel=id;userPicked=true;if(node(id)?.fixed||node(id)?.t==='frame')s.page='setup';sync();inspector();save();
 const n=node(id);status(n.open?'Перемещай группу за заголовок, её шаги — за карточки.':'Двигай блок за заголовок · правый порт — выход, левый — вход.');
}
function pickEdge(k){clearPins();reset();edge=k;s.panel=true;sync();inspector();save();status('Измени условие или задержку справа · Delete разрывает связь','cable')}
function move(n,x,y){
 n.x=Math.round(n.p?Math.max(19,x):x);n.y=Math.round(n.p?Math.max(56,y):y);sync();
}
function selectSet(ids){
 const result=[...new Set(ids)].filter(i=>node(i)&&!ids.some(j=>under(node(i),j)));
 if(!result.length){multi=[];userPicked=false;sync();inspector();status('Групповое выделение снято');return}
 if(result.length===1){pick(result[0]);return}
 reset();multi=result;s.sel=result[0];userPicked=true;sync();inspector();save();status('Выбрано: '+result.length+' · перетащи вместе или нажми Ctrl+G','layers')
}
function gesture(e){
 if(drag||e.button>1||e.target.closest('[data-fold],[data-inside],[data-line],[data-gate],.shortcuts,.actionSheet'))return;
 if(aside.contains(shadow.activeElement))shadow.activeElement.blur();
 if(!shadow.activeElement)q('[data-a=panel]').focus({preventScroll:true});
 const pin=e.target.closest('.port'),m=e.target.closest('[data-move]'),line=e.target.closest('[data-edge]');
 if(line&&e.button===0){pickEdge(line.dataset.edge);return}
 const pt=local(e.clientX,e.clientY);
 const d={pointer:e.pointerId,x:e.clientX,y:e.clientY,pt,kind:'pan',tx,ty,prev:clone()};
 if(e.shiftKey&&e.button===0){
  d.kind='box';d.parent=+(e.target.closest('[data-node]')?.dataset.node||0);if(d.parent&&!node(d.parent).open)d.parent=node(d.parent).p;
  d.box=document.createElement('div');d.box.className='marquee';stage.append(d.box)
 }else if(pin&&e.button===0){
  if(armed){join(pin);return}
  arm(pin);d.kind='wire';
 }else if(m&&e.button===0){
  const n=node(+m.dataset.move);
  if(e.ctrlKey||e.metaKey){
   const ids=userPicked&&!edge&&!adding?selected():[];
   selectSet(ids.includes(n.id)?ids.filter(i=>i!==n.id):ids.concat(n.id));e.preventDefault();return
  }
  if(!multi.includes(n.id))pick(n.id);
  Object.assign(d,{kind:'node',n,members:selected().map(i=>({n:node(i),x:node(i).x,y:node(i).y}))});
  const el=stage.querySelector('[data-node="'+n.id+'"]');el.parentElement.append(el);
 }else{clearPins();userPicked=false;if(edge||adding||multi.length){reset();inspector();sync()}}
 drag=d;view.setPointerCapture(e.pointerId);e.preventDefault();
}
view.addEventListener('pointerdown',gesture);
view.addEventListener('pointermove',e=>{
 const d=drag;if(!d||e.pointerId!==d.pointer)return;
 const dx=e.clientX-d.x,dy=e.clientY-d.y;
 if(!d.moved&&Math.hypot(dx,dy)<3)return;d.moved=true;
 if(d.kind==='box'){
  const end=local(e.clientX,e.clientY);d.x1=Math.min(d.pt.x,end.x);d.x2=Math.max(d.pt.x,end.x);d.y1=Math.min(d.pt.y,end.y);d.y2=Math.max(d.pt.y,end.y);
  d.box.style.cssText='left:'+d.x1+'px;top:'+d.y1+'px;width:'+(d.x2-d.x1)+'px;height:'+(d.y2-d.y1)+'px'
 }else if(d.kind==='wire'){
  const snap=target(e.clientX,e.clientY);
  stage.querySelector('.snap')?.classList.remove('snap');snap?.classList.add('snap');
  armed.point=snap?port(node(+snap.dataset.id),snap.dataset.port==='out'):local(e.clientX,e.clientY);wires();
 }else{
  view.classList.add('dragging');
  if(d.kind==='pan'){tx=d.tx+dx;ty=d.ty+dy;camera()}
  else{for(const t of d.members){t.n.x=Math.round(Math.max(t.n.p?19:-9999,t.x+dx/zoom));t.n.y=Math.round(Math.max(t.n.p?56:-9999,t.y+dy/zoom))}sync()}
 }
});
function release(e){
 const d=drag;if(!d||d.pointer!==e.pointerId)return;drag=null;view.classList.remove('dragging');
 if(view.hasPointerCapture(d.pointer))view.releasePointerCapture(d.pointer);
 if(e.type==='pointercancel'){clearPins();s=JSON.parse(d.prev);draw();center();return}
 if(d.kind==='box'){
  d.box.remove();if(d.moved)selectSet(children(d.parent).filter(n=>{const a=at(n),z=size(n);return a.x<d.x2&&a.x+z.w>d.x1&&a.y<d.y2&&a.y+z.h>d.y1}).map(n=>n.id));return
 }
 if(!d.moved)return;
 if(d.kind==='node'){
  const end=local(e.clientX,e.clientY);
 const frame=s.nodes.find(a=>flexible(a)&&visible(a)&&d.members.every(t=>a!==t.n&&a.p===t.n.p)&&end.x>=at(a).x&&end.x<=at(a).x+size(a).w&&end.y>=at(a).y&&end.y<=at(a).y+size(a).h);
  if(frame&&d.members.every(x=>!x.n.fixed)){
   remember(d.prev);
   for(const {n} of d.members){
    n.x=22;n.y=Math.max(60,...children(frame.id).map(a=>a.y+size(a).h+34));n.p=frame.id;
   }
   s.sel=frame.id;frame.open=true;for(let a=frame;a;a=node(a.p))makeRoom(a);
   finish('Добавлено в группу «'+frame.title+'» · связи сохранены');fit(true);save();return
  }
 }
 if(d.kind==='wire'){
  const p=target(e.clientX,e.clientY);
  if(p)join(p);
  else if(armed?.out){
   const pt=local(e.clientX,e.clientY),parent=children(0).find(a=>a.open&&pt.x>=a.x&&pt.y>=a.y&&pt.x<=a.x+size(a).w&&pt.y<=a.y+size(a).h);
   library(parent?.id||0,pt,armed.id)
  }else{clearPins();status('Для нового шага потяни от правой точки в пустое место.','cable')}
 }else{if(d.kind==='node'){remember(d.prev);status('Позиция изменена · порядок определяют связи.','move')}snapshot();save()}
}
view.addEventListener('pointerup',release);view.addEventListener('pointercancel',release);
view.addEventListener('wheel',e=>{
 if(e.target.closest('.actionSheet ol'))return
 if(drag)return;e.preventDefault();const b=view.getBoundingClientRect();scale(Math.exp(-Math.sign(e.deltaY)*.11),e.clientX-b.left,e.clientY-b.top)
},{passive:false});
function library(p=0,pt,after,between){
 if(lanes.length)p=20
 clearPins();reset();category='all';pageIndex=0;searchTerm='';adding={p,pt,between,after:after??0};s.panel=true;inspector();sync();status('Выбери блок или перетащи его в группу. Enter добавляет первый результат.','blocks');
 q('[data-find]').focus({preventScroll:true})
}
view.addEventListener('contextmenu',e=>{
 e.preventDefault();const l=e.target.closest('[data-edge]'),block=e.target.closest('[data-node]');
 const t=(en,ru)=>io.lang?ru:en,pt=local(e.clientX,e.clientY)
 const items=[],add=(icon,en,ru,fn,danger=false)=>items.push([icon,t(en,ru),fn,danger])
 let title=t('Canvas','Полотно')
 if(l){
    const k=l.dataset.edge,[a,b]=k.split('-').map(Number)
    title=node(a).title+' → '+node(b).title
    add('settings','Condition and delay','Условие и задержка',()=>pickEdge(k))
    add('plus','Insert a step','Вставить шаг',()=>library(node(a).p===node(b).p?node(a).p:0,undefined,a,b))
    if(!contextOnly(a,b)&&!s.links.some(x=>x[0]===b&&x[1]===a)&&!node(b).host&&!node(a).host){
      add('refresh','Reverse direction','Сменить направление',()=>{
        remember()
        const before=rule(k)
        s.links=s.links.filter(x=>key(x)!==k);delete s.rules[k]
        const reverse=b+'-'+a
        s.rules[reverse]={...before,when:contextOnly(b,a)?'ref':before.when}
        s.links.push([b,a]);finish(t('Reversed','Направление изменено'));pickEdge(reverse)
      })
    }
    add('trash','Disconnect','Разорвать связь',()=>{edge=k;cut()},true)
 }else if(block){
    const id=+block.dataset.node,n=node(id)
    if(!isSelected(id))pick(id)
    title=n.title
    if(multi.length>1){
       title=t('Selected','Выбрано')+' · '+multi.length
       add('tree','Group selection','Объединить в группу',pack)
    }else{
       add('panel','Properties','Свойства',()=>{s.panel=true;pick(id)})
       if(sessionKind(n.raw?.kind))add('list',n.open?'Collapse actions':'Show actions',n.open?'Свернуть действия':'Показать действия',()=>fold(id))
       if(group(n)){
          add(n.open?'up':'down',n.open?'Collapse':'Expand',n.open?'Свернуть':'Развернуть',()=>fold(id))
          if(!n.host||n.managed)add('plus','Add inside','Добавить внутрь',()=>library(id,pt))
          if(children(id).length>1)add('overview','Arrange inside','Выровнять внутри',()=>arrange(id))
          if(n.t==='frame'&&!n.binding)add('tree','Ungroup','Разгруппировать',unpack)
       }else if(!n.fixed)add('plus','Add next step','Добавить следующий шаг',()=>library(n.p,undefined,id))
       add('play','Simulate from here','Проверить отсюда',()=>simulate(id))
       if(!n.fixed&&!n.host&&!n.profile&&!n.legacy&&(!flexible(n)||n.binding))add('pause',n.on?'Disable':'Enable',n.on?'Отключить':'Включить',()=>{remember();n.on=!n.on;finish(t('Changed','Изменено'))})
    }
    if(selected().some(i=>!protectedIds.has(i)&&!group(node(i))))add('copies','Duplicate','Дублировать',duplicate)
    if(selected().some(i=>!protectedIds.has(i)&&!children(i).length))add('trash','Remove','Удалить',remove,true)
 }else{
    add('plus','Component library','Библиотека компонентов',()=>library(0,pt))
    add('tree','New group','Новая группа',()=>{reset();pack()})
    add('target','Fit to view','Показать всю доску',()=>{fit(true);save()})
    add('overview','Arrange blocks','Выровнять блоки',()=>arrange(lanes.length?20:0))
    if(history.length)add('back','Undo','Отменить',()=>undo(false))
    if(future.length)add('restart','Redo','Повторить',()=>undo(true))
 }
 io.menu(e,title,items)
});
function overlap(x,y,w,h,n){const d=size(n);return x<n.x+d.w+22&&x+w+22>n.x&&y<n.y+d.h+16&&y+h+16>n.y}
// Pack one level only. Coordinates never change list order or edge semantics.
function arrange(host){
 const selectedNode=node(s.sel)
 const parent=host??(lanes.length?20:selectedNode?.open&&children(s.sel).length>1?s.sel:selectedNode?.p||0)
 const list=children(parent)
 if(list.length<2)return status(tr2('Нужно хотя бы два блока','At least two blocks are needed'))
 snapshot();remember()
 const pad=parent?22:18,top=parent?(node(parent).host?104:66):18
 const sizes=list.map(size),widest=Math.max(...sizes.map(x=>x.w))
 const columns=Math.min(list.length,Math.max(2,Math.min(6,Math.round((view.clientWidth-30)/(widest+64)))))
 let x=pad,y=top,height=0
 for(let i=0;i<list.length;i++){
   if(i&&i%columns===0){x=pad;y+=height+36;height=0}
   const item=list[i]
   delete item.shifts
   item.x=x;item.y=y;x+=sizes[i].w+74;height=Math.max(height,sizes[i].h)
 }
 if(parent)for(let a=node(parent);a;a=node(a.p)){a.open=true;makeRoom(a)}
 finish(tr2('Блоки выровнены · Ctrl+Z отменяет','Blocks arranged · Ctrl+Z to undo'));fit(true);save()
}
function laneView(n){
 fit(true)
 if(zoom<.70&&n){
   const a=at(n),b=size(n)
   // Keep the group's header reachable on a short canvas whenever both
   // it and the new child fit. Otherwise prioritize the child and leave
   // the parent accessible from the breadcrumb, independent of pan.
   const groupNode=node(20),root=at(groupNode)
   zoom=Math.min(.92,Math.max(.70,(view.clientHeight-12)/(a.y+b.h-root.y)))
   tx=view.clientWidth/2-(a.x+b.w/2)*zoom
   ty=view.clientHeight/2-(a.y+b.h/2)*zoom
   if((a.y+b.h-root.y)*zoom<=view.clientHeight-4)ty=Math.max(ty,5-root.y*zoom)
   if((a.x+b.w-root.x)*zoom<=view.clientWidth-4)tx=Math.max(tx,5-root.x*zoom)
   camera();snapshot()
 }
}
function insert(t){
 if(!adding)return;
 if(lanes.length)adding.p=20
 if(s.nodes.length>=2048){status('Достигнут лимит блоков');return}
 const p=adding.p,parent=node(p),pt=adding.pt,all=children(p),from=adding.after||0;
 if(from&&s.links.length>=4096){status('Достигнут лимит связей');return}
 if(lanes.length&&all.length>=20)return status(tr2('В ветви уже 20 шагов','This branch already has 20 steps'))
 let x=pt?.x??20,y=pt?.y??(p?60:393);
 if(p){const a=at(parent);x=pt?Math.max(20,pt.x-a.x):25;y=pt?Math.max(parent.host?103:60,pt.y-a.y-57):Math.max(parent.host?103:60,...all.map(a=>a.y+size(a).h+32))}
 else if(!pt){
  const r=view.getBoundingClientRect(),a=local(r.left+24,r.top+24),w=r.width/zoom,h=r.height/zoom;
  x=Math.round(a.x);y=Math.round(a.y);
  outer:for(let j=y;j<a.y+h+140;j+=32)for(let i=x;i<=a.x+Math.max(0,w-213);i+=36)if(!all.some(n=>overlap(i,j,169,102,n))){x=i;y=j;break outer}
 }
 if(p&&!pt&&(lanes.length||parent?.t==='folder'&&!parent.profile)){
   const cols=view.clientWidth>=510&&view.clientWidth>view.clientHeight*1.25||view.clientWidth>=860?3:2
   for(let i=0;i<120;i++){
     const left=22+(i%cols)*237,top=66+Math.floor(i/cols)*120
     if(!all.some(a=>overlap(left,top,165,86,a))){x=left;y=top;break}
   }
 }
 if(!p&&pt)y-=68;
 if(!pt&&from&&!p){const a=node(from),host=node(a.p)||a;x=host.x+size(host).w+88;y=host.y+24}
 while(all.some(a=>overlap(x,y,p?154:174,p?85:99,a)))y+=32;
 remember();for(let a=parent;a;a=node(a.p))a.open=true;
 const n=make(s.next++,t,Math.round(x),Math.round(y),p,types[t][3],t==='wait'?5:0);
 if(catalogs[t]){n.mode=t==='ws'?'Вручную':'Pulse';n.args='';n.title=catalogs[t].find(name=>!all.some(b=>b.title===name))||types[t][3]}
 if(remoteKinds.includes(t)||['sub','repeat','parallel'].includes(t)){
    const raw=newRaw(t);Object.assign(n,{t:'custom',raw,title:raw.name,legacy:true,timeout:raw.timeout})
 }
 if(t==='probe')n.criterion='tcp';
 if(t==='folder'||t==='frame'){n.title=io.translate('Группа')+' '+(1+s.nodes.filter(flexible).length);n.trigger=from?'По связи':'Вручную';n.open=true}
 if(t==='app')n.mode=from?'По связи':p?'В составе группы':'Вручную';
 if(t==='svc'){
  n.machine=envName(p)==='Windows'?distros[0]:envName(p);n.unit=listUnits(n.machine).find(u=>!s.nodes.some(a=>a.machine===n.machine&&a.unit===u))||''
  n.title=n.unit?unitName(n.unit):tr2('Выберите юнит','Choose a unit');n.scope=n.unit.split('/')[0]
 }
 if(['wslevent','distro','backup'].includes(t))n.machine=distros[0]||'';
 if(t==='svc'&&parent?.profile)n.required=parent.required!==false;
 if(t==='gate')n.join='and';
 if(t==='cmd')n.env=envName(p);
 const def=defs[t];
 if(def?.field){n.value=Array.isArray(def.def)?def.def[0]:def.def;n.lib=true}
 if(def&&['gate','sequence','stopFlow'].includes(t))n.lib=true;
 if(adding.record){
  const [src,ix]=adding.record.split('-'),row=records[src][+ix];n.title=row[0];n.record=adding.record;
  if(t==='ws')n.service=row[1];if(t==='auto'){n.path=row[1];n.args=row[5]||''}if(t==='svc'){n.machine=row[4];n.unit=row[1];n.scope=row[2]==='Система'?'system':'user'}
  if(t==='auto')n.mode=from?'По связи':p&&p!==1?'В составе группы':'Вручную';
  if(t==='task')n.lib=true
 }
 s.nodes.push(n);s.sel=n.id;s.page=t==='probe'?'check':'setup';
 if(adding.between){
  const to=adding.between,old=from+'-'+to;
  s.links=s.links.filter(l=>key(l)!==old);
  s.links.push([from,n.id],[n.id,to]);s.rules[from+'-'+n.id]={...rule(old)};delete s.rules[old];
  if(p===node(to).p&&node(to).x>node(from).x&&node(from).p===p){
   n.x=node(to).x;n.y=node(to).y;node(to).x+=p?195:245;
   while(all.some(a=>a.id!==to&&overlap(node(to).x,node(to).y,size(node(to)).w,size(node(to)).h,a)))node(to).x+=60;
  }
 }else if(from){s.links.push([from,n.id]);s.rules[from+'-'+n.id]={when:from===11?'start':'success',delay:0}}
 if(parent)for(let a=parent;a;a=node(a.p))makeRoom(a);
 finish((from?node(from).title+' → ':'')+n.title+(adding.between?' → '+node(adding.between).title:flexible(n)?' · группа создана':from?' · связь добавлена':' · без связи'));
 if(lanes.length){laneView(n);save();return}
 if(parent||from)fit(true);save();
 const a=at(n),b=size(n);if(a.x*zoom+tx<10||a.y*zoom+ty<10||(a.x+b.w)*zoom+tx>view.clientWidth-10||(a.y+b.h)*zoom+ty>view.clientHeight-10){fit(true);save()}
}
function cut(){
 if(!edge)return;remember();const dst=node(+edge.split('-')[1]);if(edge==='1-'+dst.id&&dst.t==='folder'&&dst.trigger===triggerName(0))dst.trigger=triggerName(7);if(dst.host&&edge==='1-'+dst.id)dst.login=false;delete s.rules[edge];s.links=s.links.filter(l=>key(l)!==edge);finish('Связь разорвана. Блоки на месте.');
}
function erase(ids){
 const gone=new Set(ids);for(const l of s.links)if(l.some(i=>gone.has(i)))delete s.rules[key(l)];
 s.links=s.links.filter(l=>!l.some(i=>gone.has(i)));s.nodes=s.nodes.filter(n=>!gone.has(n.id));
}
function remove(){
 const ids=selected().filter(id=>!protectedIds.has(id)&&!children(id).length);
 if(!ids.length){status('Системные карточки и непустые группы защищены. Можно удалить отдельные шаги или разгруппировать.','shield');return}
 remember();const skipped=selected().length-ids.length;
 s.sel=node(ids[0]).p||1;erase(ids);userPicked=false;finish('Удалено: '+ids.length+(skipped?' · защищено: '+skipped:'')+' · Ctrl+Z отменяет удаление')
}
function pack(){
 if(lanes.length)return status(tr2('Добавьте подграф в свойствах группы','Add a subgraph in group properties'))
 const list=multi.map(node),p=list.length?list[0].p:0;
 if(list.some(n=>n.fixed))return status('Закреплённые карточки уже входят в системную группу');
 if(list.some(n=>n.p!==p)){status('Выбери карточки одного уровня.','layers');return}
 if(s.nodes.length>=2048){status('Достигнут лимит блоков');return}
 remember();const id=s.next++,number=s.nodes.filter(n=>n.t==='frame').length+1;
 let x=list.length?Math.max(p?20:-9999,Math.min(...list.map(a=>a.x))-22):20,y=list.length?Math.max(p?55:-9999,Math.min(...list.map(a=>a.y))-58):24;
 if(!list.length){x=Math.max(...children(0).map(n=>n.x+size(n).w))+65;y=35}
 const f=make(id,'frame',x,y,p,'Группа '+(1+s.nodes.filter(flexible).length));f.open=!list.length;s.nodes.push(f);
 for(const a of list){a.x=Math.max(22,a.x-x);a.y=Math.max(58,a.y-y);a.p=id}
 s.sel=id;s.page='setup';userPicked=true;finish(list.length?'Группа свёрнута. Ctrl+Shift+G разгруппирует её.':'Пустая группа · перетащи сюда соседние блоки или добавь новые.');if(!list.length)fit(true);save()
}
function unpack(){
 const f=node(s.sel);if(f.t!=='frame'||f.binding){status('Выбери пользовательскую группу.');return}
 remember();const items=children(f.id);
 if(!f.open){f.open=true;makeRoom(f)}
 for(const a of items){a.x+=f.x;a.y+=f.y;a.p=f.p}
 erase([f.id]);s.sel=items[0]?.id||f.p||1;finish('Группа разобрана · связи сохранены');if(items.length>1)selectSet(items.map(a=>a.id));fit(true);save()
}
function duplicate(){
 const items=selected().map(node).filter(a=>!protectedIds.has(a.id)&&!group(a));
 if(!items.length||s.nodes.length+items.length>2048){status('Можно дублировать отдельные действия. Проверь выделение.');return}
 remember();const ids=new Map();
 for(const a of items){
  const b={...structuredClone(a),id:s.next++,x:a.x+36,y:a.y+110,title:a.title+' · 2'};delete b.step;delete b.planIndex;if(b.raw)identifyStep(b.raw,true);
  while(children(b.p).some(c=>overlap(b.x,b.y,size(b).w,size(b).h,c)))b.y+=35;
  ids.set(a.id,b.id);s.nodes.push(b)
 }
 for(const l of [...s.links])if(l.every(i=>ids.has(i))){const copy=l.map(i=>ids.get(i));s.links.push(copy);s.rules[key(copy)]={...rule(key(l))}}
 s.sel=ids.get(items[0].id);finish('Скопированы блоки и внутренние связи');selectSet([...ids.values()]);fit(true);save()
}
function makeRoom(n){
 const d=size(n);
 const items=children(n.p).filter(a=>a!==n&&overlap(n.x,n.y,d.w,d.h,a)).sort((a,b)=>a.y-b.y);
 for(const a of items){
  const oldX=a.x,oldY=a.y;
  if((d.h>260&&!actionData(n))||oldY>n.y+110)a.y=n.y+d.h+36;
  else a.x=n.x+d.w+55;
  while(children(n.p).some(b=>b!==a&&overlap(a.x,a.y,size(a).w,size(a).h,b)))a.y+=34;
  (n.shifts??=[]).push([a.id,oldX,oldY,a.x,a.y]);
 }
}
function fold(id){
 const retainFocus=shadow.activeElement?.dataset.fold===String(id);
 const n=node(id);clearPins();reset();n.open=!n.open;s.sel=id;
 if(n.open){for(let a=n;a;a=node(a.p))makeRoom(a)}
 else for(let parent=n;parent;parent=node(parent.p)){
  const keep=[];
  for(const item of [...parent.shifts||[]].reverse()){
   const [id,x,y,xx,yy]=item,a=node(id);
   if(!a||a.x!==xx||a.y!==yy)continue;
   if(!children(a.p).some(b=>a!==b&&overlap(x,y,size(a).w,size(a).h,b)))Object.assign(a,{x,y});
   else keep.unshift(item)
  }
  if(keep.length)parent.shifts=keep;else delete parent.shifts
 }
 draw()
 if(sessionKind(n.raw?.kind)){
    const pos=at(n),d=size(n),padding=14
    tx+=Math.max(padding-(pos.x*zoom+tx),Math.min(0,view.clientWidth-padding-((pos.x+d.w)*zoom+tx)))
    ty+=Math.max(padding-(pos.y*zoom+ty),Math.min(0,view.clientHeight-padding-((pos.y+d.h)*zoom+ty)))
    snapshot();camera()
 }else if(children(0).some(a=>(a.x+size(a).w)*zoom+tx>view.clientWidth||(a.y+size(a).h)*zoom+ty>view.clientHeight)||!n.open&&zoom<.8)fit(true);
 const current=stage.querySelector('[data-fold="'+id+'"]');
 current?.closest('.node')?.classList.add('akFold');
 if(retainFocus)current?.focus({preventScroll:true});
 if(sessionKind(n.raw?.kind))return status(n.open?tr2('Выберите действие для редактирования','Select an action to edit'):tr2('Действия свёрнуты','Actions collapsed'),'list')
 save();status(n.open?'Группа раскрыта · внутренние блоки можно двигать и соединять.':'Группа свёрнута · внутренние связи сохранены.','layers')
}
function badges(){
 stage.querySelectorAll('[data-node]').forEach(box=>{
  const id=+box.dataset.node,r=report[id];box.classList.toggle('failed',!!r&&!r.ok);box.classList.toggle('passed',!!r&&r.ok);
  box.querySelector(':scope > .outcome')?.remove();
  if(r){const mark=document.createElement('span');mark.className='outcome';mark.textContent=(r.ok?'✓ ':'× ')+r.duration+' с';box.append(mark)}
 });
 if(q('.result'))q('.result').innerHTML=evidence(node(s.sel));icons()
}
function result(n,prev){
 const c=criterion(n),v=endpoint(n),limit=n.timeout??15,retries=n.retry??0,gap=n.interval??3;
 const readyTime=c==='elapsed'?n.delay:c==='process'?3:c==='event'?0:2;
 const noReply=n.test==='timeout'||readyTime>limit&&c!=='elapsed',fails=n.test==='error',slow=n.test==='second';
 const tries=fails||noReply?retries+1:slow?Math.min(2,retries+1):1;
 const timeout=noReply||slow&&tries<2,ok=!timeout&&!fails;
 const duration=(tries-1)*((fails?1:limit)+gap)+(timeout?limit:fails?1:readyTime);
 const observed={tcp:'TCP · '+v+' доступен',http:'HTTP 200 · '+v,exit:'Код выхода '+v,active:'Состояние active',running:'Состояние Running',stopped:'Служба остановлена',process:v+' работает 3 с',sent:'Принято: '+n.detail.replaceAll('{{result}}',prev||'нет данных'),online:'Ответ WSL · код 0',created:'Процесс создан',archive:'Архив читается',elapsed:'Пауза закончилась',event:'Вход выполнен'};
 return {ok,duration,tries,reason:timeout?'Тайм-аут':'Ошибка',proof:ok?(tries>1?'Сначала тайм-аут, затем ':'')+(n.lib?'Демонстрация · '+n.title:observed[c]):timeout?'Критерий не выполнен за '+limit+' с на попытку.':'Проверка вернула ошибку.'}
}
const membersOf=id=>children(id).flatMap(n=>n.t==='frame'?membersOf(n.id):[n]);
function buildTrial(origin,solo){
 const log=[],pending=[{id:origin,time:0,kind:'begin',direct:true}],begun=new Map(),done=new Map(),arrivals=new Map(),active=new Map();
 const available=n=>n&&n.on&&n.t!=='comment'&&n.mode!=='Отключена'&&(!n.p||available(node(n.p)))&&
  (solo||origin!==1||([1,11].includes(n.id)||base.pulse)&&io.allowed(n)&&
   !(flexible(n)&&n.t==='folder'&&!['При входе','По связи'].includes(n.trigger))&&
   !(n.binding&&!group(n)&&base.rules[n.index]?.t!==0)&&
   !(n.machine&&io.current(n.machine)?.paused));
 const signIn=n=>n.on&&(!n.p||!s.nodes.some(g=>flexible(g)&&g.t==='folder'&&under(n,g.id)))&&(n.id===6&&children(6).length||flexible(n)&&n.t==='folder'&&n.trigger==='При входе'||['app','auto'].includes(n.t)&&['Windows','Pulse'].includes(n.mode)||n.t==='signin'||n.t==='bootpulse');
 if(origin===1&&!solo)for(const n of s.nodes.filter(signIn))pending.push({id:n.id,time:0,kind:'begin',direct:true});
 const waiting=new Set();
 function schedule(n,time,phase,r){
  if(solo&&!group(node(origin)))return;
  for(const l of s.links){
   if(l[0]!==n.id)continue;
   const k=key(l),cfg=rule(k),b=node(l[1]);
   if(!available(b)||cfg.on===false||cfg.when==='ref'||solo&&!under(b,origin))continue;
   if(!solo&&origin===1&&flexible(b)&&b.t==='folder'&&b.trigger!=='По связи'&&b.trigger!=='При входе')continue;
   if(cfg.when!==phase&&!(r&&cfg.when==='end'))continue;
   pending.push({id:l[1],time:time+cfg.delay,kind:'begin',via:k,prev:r?.proof||n.title})
  }
 }
 function finishGroup(g,time,forced=false){
  const members=membersOf(g.id).filter(available),completed=members.filter(n=>done.has(n.id));
  const any=criterion(g)==='any',won=completed.some(n=>done.get(n.id).ok);
  if(!(any&&won)&&!forced){
   if(members.some(n=>begun.has(n.id)&&!done.has(n.id)||waiting.has(n.id))||pending.some(e=>node(e.id)?.p===g.id))return false;
  }
  const missing=members.filter(n=>waiting.has(n.id)&&n.required!==false);
  const req=completed.filter(n=>n.required!==false),failed=req.filter(n=>!done.get(n.id).ok);
  const ok=any?won:completed.length>0&&!missing.length&&!failed.length;
  const proof=ok?(any?'Первым выполнен шаг «'+completed.find(n=>done.get(n.id).ok).title+'»':'Успешных обязательных шагов: '+req.length+'. Пропущено: '+(members.length-completed.length)):(missing.length?'Не получены все входы: '+missing.map(n=>n.title).join(', '):failed.length?'Ошибка шага: '+failed.map(n=>n.title).join(', '):'Нет успешных шагов.');
  active.delete(g.id);pending.push({id:g.id,time,kind:'end',r:{ok,proof,duration:time-begun.get(g.id),tries:1}});return true
 }
 let time=0;
 while(pending.length||active.size){
  if(!pending.length){for(const g of [...active.values()])finishGroup(g,time,true);continue}
  pending.sort((a,b)=>a.time-b.time);const e=pending.shift(),n=node(e.id);time=e.time;
  if(!available(n))continue;
  if(e.kind==='begin'){
   if(begun.has(n.id))continue;
   if(e.via){
    const set=arrivals.get(n.id)||new Set();set.add(e.via);arrivals.set(n.id,set);
    if(inbound(n).length>1)log.push({kind:'signal',id:n.id,via:e.via,time});
    if(n.join==='and'&&inbound(n).some(l=>!set.has(key(l)))){waiting.add(n.id);continue}
   }
   waiting.delete(n.id);begun.set(n.id,time);log.push({...e,viaList:[...(arrivals.get(n.id)||[])]});
   schedule(n,time,'start');
   if(group(n)){
    active.set(n.id,n);
    const members=membersOf(n.id);
    for(const a of members)if(available(a)&&!(flexible(a)&&a.trigger!=='При входе')&&!(a.mode==='Вручную'&&['app','auto'].includes(a.t))&&!(defs[a.t]?.cat===0&&!signIn(a))&&(isNative(a)||!inbound(a).length||a.id===11))pending.push({kind:'begin',id:a.id,time});
   }else{
    const r=result(n,e.prev);pending.push({id:n.id,time:time+r.duration,kind:'end',r})
   }
  }else{
   done.set(n.id,e.r);log.push(e);schedule(n,time,e.r.ok?'success':'fail',e.r)
  }
  for(const g of [...active.values()])finishGroup(g,time);
 }
 return {log,waiting}
}
// This clock only advances a local simulation. Real jobs live in the host.
function syncTrial(){
 if(!run)return
 if(run.paused||document.hidden||!root.isConnected){
   clearInterval(run.timer);run.timer=null
 }else if(run.timer===null)run.timer=setInterval(run.tick,run.period)
}
function trialButton(){
 const b=q('[data-a=run]')
 if(!run){
   b.innerHTML=ico('play')+tr2('Проверить','Simulate')
   b.title=tr2('Показать порядок шагов без запуска команд. Проверить условия можно в отладчике сценария.','Preview the steps without running commands. Use the workflow debugger to check conditions.')
 }else if(run.paused){
   b.innerHTML=ico('play')+tr2('Продолжить','Continue')
   b.title=tr2('Продолжить проверку с точки останова','Continue the simulation from this breakpoint')
 }else{
   b.innerHTML=ico('square')+tr2('Стоп','Stop')
   b.title=tr2('Остановить проверку на доске','Stop this simulation')
 }
 q('[data-a=stop]').hidden=!run?.paused
 icons()
}
function trialProgress(){
 const bar=q('.trialRail')
 bar.classList.toggle('paused',run.paused)
 bar.setAttribute('aria-valuenow',run.completed)
 bar.firstElementChild.style.transform='scaleX('+run.completed/run.total+')'
}
function resume(){
 if(!run?.paused)return
 run.paused=false;trialButton();trialProgress();run.tick(true);syncTrial()
}
function simulate(origin=1,solo=false){
 if(run){stop();status('Просмотр остановлен');return}
 clearPins();reset();clearReport();sync();
 if(solo){s.page='check';s.sel=origin}
 if(!solo)for(const l of s.links)if(inbound(node(l[1])).length>1)samples[key(l)]=false;
 inspector();
 const {log,waiting}=buildTrial(origin,solo);
 if(!log.length){status('Блок выключен. Проверка пропущена.','circle-alert');return}
 const total=log.reduce((n,e)=>n+(e.kind==='end'),0)
 run={live:new Set(),fired:new Set(),tick,paused:false,completed:0,total:Math.max(1,total),period:log.length>24?135:310,timer:null}
 const bar=q('.trialRail')
 bar.setAttribute('aria-label',tr2('Проверка без запуска','Simulation progress'))
 bar.setAttribute('aria-valuemax',run.total)
 trialProgress();bar.hidden=false
 trialButton()
 function tick(step=false){
  if(!run||run.paused)return;
  if(document.hidden||!root.isConnected){syncTrial();return}
  while(log.length&&log[0].kind==='signal'){
   const incoming=log.shift();samples[incoming.via]=true;run.fired.add(incoming.via);
   if(incoming.id===s.sel)inspector()
  }
  const e=log[0];
  if(!e){
   const total=Object.keys(report).length,failed=Object.values(report).filter(r=>!r.ok).length;
   stop();status('Модель · проверено: '+total+' · ошибок: '+failed+(waiting.size?' · ждут входов: '+waiting.size:'')+' · без запуска команд',failed?'circle-alert':'check');return
  }
  const n=node(e.id),box=stage.querySelector('[data-node="'+shown(n).id+'"]');
  if(e.kind==='begin'&&n.pause&&!step){
   run.paused=true;box?.classList.add('pending');trialButton()
   syncTrial();trialProgress();wires()
   status('Точка останова перед «'+n.title+'»','pause');return
  }
  log.shift();
  if(e.kind==='begin'){
   run.live.add(e.id);for(const k of e.viaList)run.fired.add(k);box?.classList.add('pending');
  }else{
   run.live.delete(e.id);run.completed++;trialProgress()
   report[e.id]=e.r;box?.classList.remove('pending');badges()
  }
  wires();status('Модель · +'+e.time+' с · '+n.title+' · '+(e.r?e.r.ok?'Успех':e.r.reason||'Ошибка':'Начало'),'play')
 }
 tick();syncTrial()
}
root.addEventListener('click',e=>{
 const b=e.target.closest('button');if(!b)return;
 const d=b.dataset;
 if(d.guide==='new')return io.openGuide?.()
 if(d.guide==='edit'){
    if(d.actionOwner){if(pending)return;reset();s.sel=+d.actionOwner;s.page='setup';sync();inspector()}
    const owner=node(s.sel),at=d.at.split('.').filter(Boolean)
    const current=()=>at.reduce((x,k)=>x?.[k],owner)
    const step=current()
    if(!step||!sessionKind(step.kind)||pending)return
    return io.openGuide?.({kind:step.kind,id:step.connection,out:step.out,focusStep:d.offset==null?-1:+d.offset,actions:[...(step.actions||[])],
      ready:()=>!pending&&node(s.sel)===owner&&current()===step,
      attach(value){
        if(!this.ready()||value.kind!==step.kind||!value.actions.length)return false
        const target=availableTargets(value.kind).find(t=>t.id===value.id)
        if(!target||value.actions.some(id=>!target.controls.some(c=>c.id===id)))return false
        remember()
        const swapped=step.connection!==value.id
        step.connection=value.id
        step.actions=[...value.actions]
        syncInputs(step,target,swapped)
        if(value.waitBudget||value.together){
           const budget=Math.min(3600,120+(value.waitBudget||0)+(value.delays||[]).reduce((t,d)=>t+(+d||0),0))
           if((step.timeout||0)<budget){
              step.timeout=budget
              if(step===owner.raw)owner.timeout=budget
           }
        }
        if(value.out)step.out=value.out
        else delete step.out
        const pos=aside.scrollTop
        finish(tr2('Действия добавлены в черновик','Actions added to draft'))
        aside.scrollTop=pos
        return true
      }})
 }
 if(d.tape)return io.tapeAction(d.tape,d.tapeId)
 if(d.addAction)return alterSequence(b,list=>{if(list.length<20&&d.first)list.push(d.first)})
 if(d.removeAction!=null)return alterSequence(b.closest('.actionStep').querySelector('select'),list=>list.splice(+d.removeAction,1))
 if(d.connections)return io.openConnections()
 if(d.branchAdd||d.branchRemove!=null){
    const row=node(s.sel)?.raw
    if(row?.kind!=='parallel')return
    if(d.branchAdd&&row.parts.length<4){
      const part=newRaw('parallel').parts[0]
      let i=1
      do part.name=proOptions().parallel+' '+i++;while(row.parts.some(p=>p.name===part.name))
      remember();row.parts.push(part)
    }else if(d.branchRemove!=null&&row.parts.length>2&&row.parts[+d.branchRemove]){
      remember();row.parts.splice(+d.branchRemove,1)
    }else return
    finish(tr2('Ветви изменены · Ctrl+Z для отмены','Branches updated · Ctrl+Z to undo'));return
 }
 if(d.laneOpen!=null)return enterLane(node(s.sel),+d.laneOpen)
 if(d.exit)return exitLane(d.exit==='save')
 if(d.nav)return go(d.nav);
 if(d.wrap){
  const n=node(s.sel);if(n.fixed||n.binding||group(n))return;
  remember();const g=make(s.next++,'folder',n.x,n.y,n.p,n.title);g.trigger='Вручную';g.open=true;
  s.nodes.push(g);n.p=g.id;n.x=24;n.y=60;if(n.t==='app'||n.t==='auto')n.mode='В составе группы';
  s.sel=g.id;s.page='setup';makeRoom(g);finish('Группа запускается как сценарий. Состав и положение сохранены.');fit(true);return
 }
 if(d.conditionCheck){
    const n=node(s.sel)
    q('[data-condition-result]').textContent=io.condition(n)?tr2('Условие выполнено · без запуска','Condition met · no commands run'):tr2('Условие не выполнено','Condition not met')
    return
 }
 if(d.adapt)return adaptiveChoice(d.adapt)
 if(d.savePart)return rememberPart(node(s.sel),d.savePart==='step')
 if(d.reuse!=null){
    const r=personal()[+d.reuse]
    if(r&&!bindingIssues(r).length)return importWorkflow(freshCopy(r),-1)
    return status(tr2('Проверьте привязки шаблона','Check template bindings'))
 }
 if(d.forget!=null&&personal()[+d.forget]){
    remember();s.shelf=personal().filter((_,i)=>i!==+d.forget);palette();aside.querySelector('.personal').open=true;save();return
 }
 if(d.draftRecover){
   if(d.draftRecover==='forget')forgetWorking()
   else if(offerWorking&&!pending&&!stale&&savedKey===identity()){
     if(changeBase(io.read()))return status(tr2('Доска изменилась','Board changed'))
     io.exec('studioWorking',{op:'offer',token:base.token})
   }
   return
 }
 if(d.debugOpen){
    const box=q('.testRoute')
    if(!box)return
    box.open=true;probeForm(box);box.scrollIntoView({block:'start'});box.querySelector('[data-preview-route]').focus({preventScroll:true})
    return
 }
 if(d.unreadable){
    const field=b.previousElementSibling
    field.disabled=!field.disabled;b.setAttribute('aria-pressed',String(field.disabled));invalidateDebug(b.closest('.testRoute'));return
 }
 if(d.conditions)return modelPreset(b)
 if(d.frame!=null)return stepPreview('pick',b)
 if(d.break!=null)return stepPreview('break',b)
 if(d.debug)return stepPreview(d.debug,b)
 if(d.previewRoute)return testRoute(node(s.sel),b)
 if(d.jsonAdd)return jsonCopy(b)
 if(d.native)return runNative(d.native,node(s.sel))
 if(d.template!=null)return importWorkflow(io.template(+d.template),-1)
 if(d.unitadd){
    adding={p:+d.unitadd};insert('svc');return
 }
 if(d.technical||d.insertCopy){
    const parent=node(s.sel)
    if(!flexible(parent))return
    const row=newRaw(d.insertCopy?'sub':d.technical)
    if(d.insertCopy){
      const choice=b.parentElement.querySelector('[data-copy-from]')
      const copy=choice&&savedPart(base.rules[+choice.value])
      if(!copy)return status(tr2('Эта копия превышает 4 уровня вложенности','This copy exceeds 4 levels of nesting'))
      row.parts=[copy];row.name=copy.name
    }
    const tails=membersOf(parent.id).filter(a=>!s.links.some(l=>l[0]===a.id))
    adding={p:parent.id,after:tails.length===1?tails[0].id:0};insert('custom')
    const n=node(s.sel);if(n===parent)return
    Object.assign(n,{raw:row,title:row.name,legacy:true,timeout:row.timeout})
    finish(tr2('Добавлен шаг','Step added'));return
 }
 if(d.append){
   const n=node(s.sel)
   let g=n.raw;for(const k of d.append.split('.'))g=g[k]
   if(g.graph.length>=20)return
   remember();const last=g.graph.at(-1)
   if(last.okTo===-1)last.okTo=g.graph.length
   g.graph.push({...newRaw(b.parentElement.querySelector('select').value),okTo:-1})
   finish(tr2('Добавлен шаг','Step added'));return
 }
 if(d.deleteRule){
   const n=node(+d.deleteRule)
   if(!n?.binding&&!n?.template)return
   const ids=s.nodes.filter(x=>x===n||under(x,n.id))
   if(ids.some(x=>x.fixed||x!==n&&x.binding))return status(tr2('Сначала перенесите вложенные сценарии','Move nested workflows first'))
   remember();if(n.binding)(s.deleted??=[]).push(n.index);erase(ids.map(x=>x.id));s.sel=1
   finish(tr2('Сценарий удалён из черновика · Ctrl+Z отменяет','Removed from draft · Ctrl+Z to undo'));return
 }
 if(d.reveal)return reveal(+d.reveal);
 if(d.family){category=d.family;pageIndex=0;searchTerm='';palette();return}
 if(d.lp){pageIndex+=+d.lp;filterPalette(searchTerm);return}
 if(d.gate){
  const n=node(+d.join);reset();s.sel=n.id;s.page='setup';s.panel=true;
  if(n.join!==d.gate){remember();n.join=d.gate}
  draw();save();status(n.join==='and'?'AND · после всех входящих сигналов':'OR · после первого сигнала, без повторного запуска','git-merge');return
 }
 if(d.sample){stop();clearReport();samples[d.sample]=b.textContent!==io.translate('Пришёл');inspector();status('Сигналы для примера · черновик не изменён','info');return}
 if(d.issue)return focusCard(node(+d.issue));
 if(d.visit)return focusCard(node(+d.visit));
 if(d.page){s.page=d.page;inspector();save();return}
 if(d.port&&e.detail===0){if(armed)join(b);else arm(b);return}
 if(d.move&&e.detail===0){pick(+d.move);return}
 if(d.fold)return fold(+d.fold);
 if(d.inside)return library(+d.inside);
 if(d.win){adding={p:1};return insert(d.win)}
 if(d.line)return pickEdge(d.line);
 if(d.type)return chooseType(d.type,d.recordname);
 switch(d.a){
  case 'group':pack();break;
  case 'ungroup':unpack();break;
  case 'duplicate':duplicate();break;
  case 'apply':commit(true);break;
  case 'revert':commit(false);break;
  case 'undo':undo(false);break;
  case 'redo':undo(true);break;
  case 'run':if(run?.paused)resume();else simulate();break;
  case 'stop':stop();status('Просмотр остановлен');break;
  case 'trial':simulate(s.sel,true);break;
  case 'branch':simulate(s.sel);break;
  case 'between':{const [a,b]=edge.split('-').map(Number);library(node(a).p===node(b).p?node(a).p:0,undefined,a,b);break}
  case 'next':library(node(s.sel).p,undefined,s.sel);break;
  case 'var':{const n=node(s.sel);if(!n.detail.includes('{{result}}')){remember();n.detail+=' {{result}}';draw();save()}break}
  case 'add':if(adding)pick(s.sel);else library(userPicked?(group(node(s.sel))?s.sel:node(s.sel).p):0);break;
  case 'inside':library(s.sel);break;
  case 'back':pick(s.sel);break;
  case 'cut':cut();break;
  case 'remove':remove();break;
  case 'panel':s.panel=!s.panel;adding=null;inspector();save();break;
  case 'in':scale(1.17);break;
  case 'out':scale(1/1.17);break;
  case 'fit':fit(true);save();break;
  case 'arrange':return arrange()
  case 'atlas':q('.atlas').hidden=!q('.atlas').hidden;b.setAttribute('aria-pressed',String(!q('.atlas').hidden));paintAtlas();break;
  case 'refs':showReferences=!showReferences;b.setAttribute('aria-pressed',String(showReferences));wires();break;
  case 'versions':
   if(!pending&&identity()===savedKey&&!stale)io.exec('studioHistory',{});break
  case 'edition':
   if(!base.canRestore||pending||identity()!==savedKey||stale||changeBase(io.read()))break
   pending=true;root.inert=true;io.apply({edition:+d.rev,token:base.token});break
  case 'restore':
   if(!base.canRestore||pending||identity()!==savedKey||stale||changeBase(io.read()))break
   pending=true;root.inert=true;io.apply({restore:true,token:base.token});break
  case 'return':returnCamera();break;
  case 'agentReview':closeRoutes();io.review();break;
  case 'routes':if(q('.routes').hidden)showRoutes();else closeRoutes();break;
 }
});
aside.addEventListener('input',e=>{if(e.target.hasAttribute('data-find')){pageIndex=0;filterPalette(e.target.value)}});
aside.addEventListener('change',e=>{
 if(e.target.dataset.bind)return adaptiveChoice(e.target.dataset.bind)
 if(e.target.dataset.position)return reorder(e.target.closest('[data-lane]').dataset.lane,+e.target.dataset.position,+e.target.value)
 if(e.target.dataset.sequence)return alterSequence(e.target,list=>list[+e.target.dataset.index]=e.target.value)
 if(e.target.dataset.extra){
    let x=node(s.sel);for(const k of e.target.dataset.extra.split('.').slice(0,-1))x=x[k]
    const ids=new Set(x.channels||[])
    if(e.target.checked&&ids.size>=3){e.target.checked=false;return}
    remember()
    if(e.target.checked)ids.add(e.target.value);else ids.delete(e.target.value)
    if(ids.size)x.channels=[...ids];else delete x.channels
    const details=e.target.closest('details');details.querySelector('summary').textContent=tr2('Другие каналы','Additional channels')+' · '+ids.size+'/3'
    save();status(tr2('Черновик изменён','Draft updated'));return
 }
 if(e.target.dataset.tech)return changeTechnical(e.target)
 if(e.target.dataset.place){
  const k=e.target.dataset.place;adding[k]=+e.target.value;
  if(k==='p'){adding.pt=null;pageIndex=0;filterPalette(searchTerm)}
  else if(k==='after')q('.library details:last-of-type summary').textContent='Связь · '+(node(adding.after)?.title||'без связи');
  return
 }
 if(e.target.dataset.to&&e.target.value){connect(s.sel,+e.target.value);return}
 const linkKey=e.target.dataset.link;
 if(linkKey&&edge){
  const el=e.target,r={...rule(edge)},v=linkKey==='on'?el.checked:linkKey==='delay'?Math.min(3600,Math.max(0,Math.round(el.valueAsNumber||0))):el.value;
  if(linkKey==='delay'&&el.valueAsNumber!==v)el.value=v;
  if(r[linkKey]===v)return;
  remember();r[linkKey]=v;s.rules[edge]=r;
  const dest=node(+edge.split('-')[1]);
  if(dest.t==='folder'&&edge==='1-'+dest.id&&dest.trigger===triggerName(0)&&(r.on===false||r.when==='ref')){dest.trigger=triggerName(7);r.when='ref';inspector()}
  if(dest.host&&edge==='1-'+dest.id){dest.login=r.on!==false&&r.when!=='ref';dest.seconds=r.delay||0}
  if(linkKey==='when')inspector();
  else{const tmp=document.createElement('div');tmp.innerHTML=connection();q('.tagline').textContent=tmp.querySelector('.tagline').textContent}
  const dst=node(+edge.split('-')[1]),desc=stage.querySelector('[data-node="'+dst.id+'"] > .summary');if(desc)desc.innerHTML=text(dst);
  wires();save();status('Связь обновлена · '+(r.on===false?'выключена':kinds[r.when])+(r.when!=='ref'&&r.delay?' · '+r.delay+' с':''),'cable');return
 }
 const el=e.target,k=el.dataset.k,n=node(s.sel);if(!k)return;
 let v=el.type==='checkbox'?el.checked:el.type==='number'?Math.min(+el.max,Math.max(+el.min,Math.round(el.valueAsNumber||0))):el.value.trim();
 if(['condition','op1','op2','builtin'].includes(k))v=Number(v)
 if(v===''&&!['context','sourceHost','args','description','argsIn','resultName'].includes(k)){el.value=n[k];return}
 if(el.type==='number'&&el.valueAsNumber!==v)el.value=v;
 if(v===n[k])return;
 remember();n[k]=v;
 if(k==='context'){
    wireContext(n,v)
    finish(tr2('Контекст изменён. Событие запуска сохранено.','Context changed. The trigger is unchanged.'));return
 }
 if(k==='memoryCondition'){n.condition=v?2:0;delete n.memoryCondition}
 if(k==='sourceHost'&&n.legacy&&!v){
    if(![0,2,3].includes(n.condition))n.condition=0
    if(![1,2,3].includes(n.op1))n.op1=2
    if(![1,2,3].includes(n.op2))n.op2=-1
 }
 if(k==='watchType'){n.watchValue=watchDefault(v);n.watchSubject='';finish(tr2('Событие изменено','Event changed'));return}
 if(k==='sourceHost')n.watchUnit=''
 if(k==='gate'&&v==='cpu')n.limit=Math.min(100,n.limit??50)
 if(k==='gate'&&v==='port')n.limit=n.limit||8080
 if(k==='trigger'){
    if(v===triggerName(6))n.sourceHost=n.sourceHost||distros[0]||''
    if(!n.legacy&&![2,6].map(triggerName).includes(v))n.sourceHost=''
    if(!n.legacy&&[2,6,7,8].map(triggerName).includes(v))n.condition=0
    if(v===triggerName(3)&&!n.legacy)n.condition=2
    const id='1-'+n.id
    if(v===triggerName(0)){
      if(!s.links.some(l=>key(l)===id))s.links.push([1,n.id])
      s.rules[id]={...rule(id),on:true,when:'start',delay:0}
    }
    for(const l of links(n.id).filter(l=>l[1]===n.id)){
      const k=key(l)
      if(v==='По связи'&&!rule(k).context&&!contextOnly(...l)&&rule(k).when==='ref')s.rules[k]={...rule(k),when:'success',on:true}
      else if(v!=='По связи'&&(v!==triggerName(0)||k!==id))s.rules[k]={...rule(k),when:'ref',delay:0}
    }
 }
 if(['gate','sourceHost','memoryCondition','condition','op1','op2','beforeQueue','on'].includes(k)){
    const pos=aside.scrollTop;finish(tr2('Черновик изменён','Draft updated'));aside.scrollTop=pos;return
 }
 if(n.host&&['seconds','login'].includes(k)){
  const id='1-'+n.id;s.links=s.links.filter(l=>key(l)!==id);delete s.rules[id];
  if(n.login){s.links.push([1,n.id]);s.rules[id]={when:'start',delay:n.seconds}}
  finish('Черновик изменён');return
 }
 if(k==='dry'){finish('Черновик изменён');return}
 if(k==='scenario'){
  n.t=v?'folder':'frame';n.trigger=n.trigger||'Вручную';delete n.scenario;
  for(const l of links(n.id)){
   const k=key(l),r={...rule(k)};
   if(!v&&r.when!=='ref'){r.beforeMode=r.when;r.when='ref'}
   else if(v&&r.beforeMode&&!contextOnly(...l)&&l.every(i=>node(i).t!=='frame')){r.when=r.beforeMode;delete r.beforeMode}
   s.rules[k]=r
  }
  finish(v?'Группа запускается как сценарий. Состав и положение сохранены.':'Обычная группа. Внешние связи оставлены как привязки.');return
 }
 if(k==='serviceEnv'){
  n.t=v==='Windows'?'ws':'svc';delete n.serviceEnv;delete n.record;n.detail='Запустить';n.mode='Вручную';
  if(n.t==='svc'){n.machine=v;n.unit=listUnits(v)[0]||'user/example.service';n.title=unitName(n.unit);n.scope=n.unit.split('/')[0]}else{delete n.unit;delete n.machine;n.title=catalogs.ws[0]||'Служба Windows'}
 }
 if(k==='unit'){n.title=unitName(v);n.scope=v.split('/')[0];delete n.record}
 if(k==='title'){delete n.record;if(n.t==='ws')delete n.service}
 if(['trigger','serviceEnv','unit','join','env'].includes(k)||k==='value'&&n.t==='usage'){finish('Параметры изменены в черновике');return}
 if(k==='keep'&&!v)n.recover=false;
 if(k==='recover'&&v)n.keep=true;
 if(['automatic','keep','recover'].includes(k)){draw();save();status('Изменено в черновике. Настройки компьютера не затронуты.','pencil');return}
 if(k==='criterion'){delete n.endpoint;if(n.t==='probe'){n.title='Проверка '+({tcp:'TCP',http:'HTTP',process:'процесса'})[v];n.detail=endpoint(n)}}
 if(k==='endpoint'&&n.t==='probe')n.detail=v;
 if(k==='mode'){
  for(const l of s.links.filter(l=>l[1]===n.id)){
   const h=key(l),r={...rule(h)};
   if(isNative(n)&&r.when!=='ref'){r.previous=r.when;r.when='ref'}
   else if(!isNative(n)&&r.previous&&!contextOnly(...l)){r.when=r.previous;delete r.previous}
   s.rules[h]=r;
  }
 }
 if(['criterion','mode','pause'].includes(k)||k==='title'&&catalogs[n.t]){draw();save();status('Черновик изменён','check');return}
 const box=stage.querySelector('[data-node="'+n.id+'"]');
 if(box){box.querySelector('.move b').textContent=n.title;box.querySelector('.move').setAttribute('aria-label',n.title);const desc=box.querySelector(':scope > .summary');if(desc)desc.innerHTML=text(n)}
 if(q('[data-explain]'))q('[data-explain]').textContent=explain(n);
 q('aside h2').textContent=n.title;sync();save();status('Черновик изменён','check')
});
root.addEventListener('keydown',e=>{
 if(!root.contains(e.target)&&!root.matches(':hover'))return;
 e.stopPropagation();
 if(e.key==='Escape'&&!q('.routes').hidden){closeRoutes();return}
 if(adding&&e.key==='Escape'){pick(s.sel);return}
 if(e.target.hasAttribute('data-find')&&e.key==='Enter'){e.preventDefault();q('[data-type]')?.click();return}
 if(e.target.closest('input,select,textarea'))return;
 if(e.key==='Escape'&&camReturn&&!drag&&!edge&&!armed&&!multi.length){returnCamera();return}
 if(e.code==='KeyF'&&!e.ctrlKey&&!e.metaKey&&!e.altKey){e.preventDefault();focusCard(node(s.sel));return}
 if(e.code==='KeyA'&&!e.ctrlKey&&!e.metaKey&&!e.altKey){e.preventDefault();library();return}
 if((e.ctrlKey||e.metaKey)&&!drag){
  if(e.code==='KeyG'){e.preventDefault();e.shiftKey?unpack():pack();return}
  if(e.code==='KeyD'){e.preventDefault();duplicate();return}
  if(e.code==='KeyA'){e.preventDefault();selectSet(children(node(s.sel).p).map(n=>n.id));return}
  if(e.code==='KeyS'){e.preventDefault();commit(true);return}
 }
 const k=e.key;if(k==='Escape'){if(drag)release({pointerId:drag.pointer,type:'pointercancel'});clearPins();reset();sync();inspector();status('Выбор отменён');return}
 if(drag)return;
 if(e.ctrlKey&&['KeyZ','KeyY'].includes(e.code)){e.preventDefault();undo(e.code==='KeyY'||e.shiftKey);return}
 if(k==='Delete'||k==='Backspace'){e.preventDefault();if(edge)cut();else remove();return}
 if(k.startsWith('Arrow')){
  e.preventDefault();const n=node(s.sel),step=e.shiftKey?24:6;remember();
  for(const a of selected().map(node))move(a,a.x+step*((k==='ArrowRight')-(k==='ArrowLeft')),a.y+step*((k==='ArrowDown')-(k==='ArrowUp')));save()
 }
});
// Layout and execution are separate. A no-op round trip must preserve even unknown fields.
const executable=new Set(['app','auto','ws','svc','distro','note','wait','cmd','probe','frame','manual','signin','clock','wake','procEvent','svcEvent','loadEvent','wslevent','variable','network','state','usage','compare','ifelse','stopFlow','sequence','gate','comment']);
function answerFile(id,path){
 const n=node(id);if(!n||!path||pending)return;
 remember();n.path=path;if(!n.legacy)n.title=path.split('\\').pop();finish('Черновик изменён')
}
function compileBoard(lane=null){
 const layout=structuredClone(s),copy=n=>layout.nodes.find(x=>x.id===n.id);
 const plans=[],rules=structuredClone(base.rules),before=JSON.parse(baseline);
 const old=n=>before.nodes.find(x=>x.id===n.id);
 const active=l=>rule(key(l)).on!==false&&rule(key(l)).when!=='ref';
 const error=(n,msg)=>{throw Error(n.title+' · '+msg)};
 const sorted=list=>list.sort((a,b)=>(a.planIndex??1e6)-(b.planIndex??1e6));
 for(const m of lane?[]:base.machines){
  const n=s.nodes.find(a=>a.host===m.name);if(!n?.managed)continue;
  const edge=s.links.find(l=>l[0]===1&&l[1]===n.id);
  const login=!!edge&&active(edge),delay=login?rule(key(edge)).delay:n.seconds;
  if(delay>300)error(n,'Задержка WSL до 300 с');
  if(login&&!m.start&&!base.pulse)error(n,'Сначала включите запуск Airkeep при входе');
  if(s.nodes.some(a=>under(a,n.id)&&a.planIndex!=null&&inbound(a).length))error(n,'План WSL · Только привязка');
  const units=sorted(s.nodes.filter(a=>under(a,n.id)&&a.t==='svc'&&(node(a.p)?.profile||a.p===n.id||a.planIndex!==undefined)&&a.on&&!inbound(a).length));
  const plan=units.map((a,i)=>{
   if(!a.unit||a.machine!==n.host||a.detail!=='Запустить')error(a,'План WSL поддерживает запуск служб этого дистрибутива');
   copy(a).planIndex=i;
   return {id:a.unit,optional:a.required===undefined?node(a.p)?.required===false:!a.required}
  });
  if(new Set(plan.map(x=>x.id)).size!==plan.length)error(n,'Повтор юнита в плане');
  const profile={login,delay,keep:n.keep,recover:n.recover,plan};
  if(!same(profile,{login:!!m.start,delay:m.delay??15,keep:!!m.keep,recover:!!m.recover,plan:m.plan||[]})){
   plans.push({...profile,name:m.name,revision:m.revision});copy(n).revisionKey=fingerprint([login,n.keep,n.recover,delay,plan])
  }
 }
 const leaf=(n,original,extraDelay=0)=>{
  const prior=old(n);
  if(original&&prior&&same(fields(prior),fields(n))&&!extraDelay)return structuredClone(original);
  const m=n.machine||distros[0]||'';
  const x={name:n.title,machine:'',kind:n.t,origin:'',args:'',gate:'time',limit:50,skip:false,...original,on:!!n.on,delay:(n.delay||0)+extraDelay,timeout:n.timeout||original?.timeout||90};
  if(n.raw&&remoteKinds.includes(n.raw.kind)){
   const active=availableTargets(n.raw.kind),item=active.find(t=>t.id===n.raw.connection)
   if(!item||n.raw.channels?.some(id=>!active.some(t=>t.id===id)))error(n,tr2('Укажите включённое подключение','Choose an enabled connection'))
   if(sessionKind(n.raw.kind)&&(!n.raw.actions?.length||n.raw.actions.some(id=>!item.controls.some(c=>c.id===id))))error(n,tr2('Проверьте порядок действий','Review the action order'))
   if(n.raw.kind==='channel'&&!n.raw.payload?.trim())error(n,tr2('Введите сообщение','Enter a message'))
  }
  if(n.raw)return copyTiming(n,{...structuredClone(n.raw),on:!!n.on,delay:x.delay,timeout:x.timeout});
  copyTiming(n,x);
  switch(n.t){
   case 'auto':case 'app':
    if(n.mode==='Windows')error(n,'Штатный запуск настраивается в Автозагрузке');
    if(!n.path)error(n,'Выберите EXE');
    Object.assign(x,{kind:'app',name:n.path,args:n.args||''});break;
   case 'ws':
    if(n.mode!=='Вручную'||n.detail!=='Запустить')error(n,'Измените системный режим в Службах');
    Object.assign(x,{kind:'service',name:n.service||records.services.find(a=>a[0]===n.title)?.[1]||n.title});break;
   case 'svc':
    if(n.detail!=='Запустить'||!n.unit||!m)error(n,'Выберите юнит для запуска');
    Object.assign(x,{kind:'unit',name:n.unit,machine:m});break;
   case 'cmd':
    if(!distros.includes(n.env)||!/^\/[a-zA-Z0-9_./-]+$/.test(n.detail))error(n,'Для запуска выберите WSL и абсолютный путь к скрипту');
    Object.assign(x,{kind:'script',machine:n.env,name:n.detail});break;
   case 'distro':
    if(!m||n.value!=='Запустить')error(n,'Выберите дистрибутив для запуска');
    Object.assign(x,{name:m,machine:m});break;
   case 'wait':x.name=n.title;break;
   case 'note':x.name=n.detail;break;
   case 'probe':{
    const v=endpoint(n).match(/^(?:127\.0\.0\.1|localhost):(\d+)$/);
    if(criterion(n)!=='tcp'||!v||+v[1]>65535||!+v[1])error(n,'Укажите локальный TCP-порт');
    Object.assign(x,{kind:'wait',gate:'port',limit:+v[1]});break
   }
   case 'network':Object.assign(x,{kind:'wait',gate:'net'});break;
   case 'usage':if(n.value==='GPU')error(n,'GPU · только моделирование');
    Object.assign(x,{kind:'wait',gate:n.value==='CPU'?'cpu':'ram',limit:n.value==='CPU'?(n.threshold??80):(n.free??1024)});break;
   case 'variable':Object.assign(x,{kind:'probe',out:n.value,sensor:'number',value:Number(n.data||0)});break;
   case 'compare':Object.assign(x,{kind:'compare',out:n.resultName||'test'+n.id,arg:n.value,op:'eq',value:Number(n.data||0)});break;
   case 'ifelse':Object.assign(x,{kind:'branch',arg:n.value});break;
   case 'state':Object.assign(x,{kind:'probe',out:n.resultName||'state'+n.id,sensor:'serviceUp',subject:n.value});break;
   default:error(n,'Доступно только моделирование. Вынесите блок из исполняемой ветки.')
  }
  return x
 };
 function fields({id,t,on,delay,title,unit,machine,detail,path,args,timeout,mode,env,value,endpoint,threshold,free,criterion,data,resultName,gate,limit,skip,delivery,format,raw,condition,pressure,watchApp,watchUnit,watchType,watchValue,watchSubject,sourceHost,op1,op2,builtin,service}){
  return [id,t,on,delay,title,unit,machine,detail,path,args,timeout,mode,env,value,endpoint,threshold,free,criterion,data,resultName,gate,limit,skip,delivery,format,raw,condition,pressure,watchApp,watchUnit,watchType,watchValue,watchSubject,sourceHost,op1,op2,builtin,service]
 }
 if(lane)return graph(lane.hub,lane.list,lane.part)
 const items=ordered('queue');
 // Queue steps use their own sequential engine. Explicit links can reorder a linear chain.
 const queueEdges=s.links.filter(l=>active(l)&&l.every(i=>items.some(n=>n.id===i)));
 if(queueEdges.length){
  const chain=[],remaining=new Set(items);
  while(remaining.size){
   const roots=[...remaining].filter(n=>!queueEdges.some(([a,b])=>b===n.id&&remaining.has(node(a))));
   if(roots.length!==1||queueEdges.filter(l=>l[0]===roots[0].id).length>1)error(node(6),'Соедините шаги в один маршрут');
   chain.push(roots[0]);remaining.delete(roots[0])
  }
  items.splice(0,items.length,...chain)
 }
 const steps=items.map((n,i)=>{copy(n).step=i;delete copy(n).queueRank;const x=leaf(n,base.steps[n.step]);const l=queueEdges.find(l=>l[1]===n.id);
  if(l){if(rule(key(l)).when!=='success')error(n,'Очередь поддерживает только связи по успеху');x.delay=(n.delay||0)+rule(key(l)).delay}
  return x});
 copy(node(6)).hash=fingerprint(steps);

 const bound=new Set(),owned=new Set();
 for(const n of s.nodes.filter(a=>a.binding&&a.t==='frame')){
  // Keep the original workflow disabled. Switching back reuses that slot.
  const r=rules[n.index];r.on=false;copy(n).binding=fingerprint(r);
  bound.add(n.index)
 }
 const events={signin:0,manual:7,clock:1,wake:5,procEvent:4,svcEvent:2,loadEvent:3,wslevent:6};
 const tasks=s.nodes.filter(n=>flexible(n)&&n.t==='folder'||Object.hasOwn(events,n.t)&&!n.p);
 function sourceFor(n){
  const wires=inbound(n);
  if(wires.length>1)error(n,'AND / OR · только моделирование');
  const src=node(wires[0]?.[0]);
  if(src?.host&&src.managed)return {t:6,machine:src.host};
  if(src&&[1,11].includes(src.id))return {t:0};
  return null
 }
 function graph(root,list,prior){
  const ids=list.map(n=>n.id),edges=s.links.filter(l=>active(l)&&l.every(i=>ids.includes(i)));
  if(!list.length||list.length>20)error(root,'Сценарий должен содержать от 1 до 20 действий');
  const graph=list.map((n,i)=>{
   const ins=edges.filter(l=>l[1]===n.id),outs=edges.filter(l=>l[0]===n.id);
   if(ins.length>1&&n.join==='and')error(n,'AND доступен для моделирования');
   if(ins.length>1&&new Set(ins.map(l=>rule(key(l)).delay)).size>1)error(n,'Разные задержки входов');
   const delay=ins.length?rule(key(ins[0])).delay:i===0?(inbound(n).find(l=>l[0]===root.id)?rule(root.id+'-'+n.id).delay:inbound(root).map(l=>rule(key(l)).delay)[0]||0):0;
   const source=prior?.graph?.[n.step],x=identifyStep(leaf(n,source));
   x.delay=(n.delay||0)+delay;
   if(x.delay>3600)error(n,'Задержка превышает 3600 с');
   copy(n).step=i;
   x.skip=false;delete x.finish;delete x.failTo;x.okTo=edges.length?-1:i+1<list.length?i+1:-1;
   for(const l of outs){
    const type=rule(key(l)).when,to=ids.indexOf(l[1]);
    if(type==='start')error(n,'Одновременный запуск доступен для моделирования');
    if(type!=='fail'){if(x.okTo>=0)error(n,'Несколько ветвей успеха');x.okTo=to}
    if(type!=='success'){if(x.failTo!=null)error(n,'Несколько ветвей ошибки');x.failTo=to}
   }
   return x
  });
  const starts=ids.filter(id=>!edges.some(l=>l[1]===id));
  if(edges.length&&starts.length!==1)error(root,'Соедините шаги в один маршрут');
  return {graph,startAt:edges.length?ids.indexOf(starts[0]):0,v:2}
 }
 function compile(n,list,t,event){
  const prior=n.binding?base.rules[n.index]:null;
  if(prior)bound.add(n.index);
  const ids=list.map(a=>a.id);
  const spec=(tree,root,arr)=>[fields(root),root.trigger,root.context,root.atTime,root.beforeQueue,root.state,root.period,arr.map(fields),tree.links.filter(l=>l.every(i=>ids.includes(i))||l[1]===root.id).map(l=>[l,tree.rules[key(l)]])];
  const path=visualPath(n),moved=!same(path,visualPath(old(n),before))
  if(prior&&!moved&&!n.template&&old(n)&&list.every(a=>old(a))&&same(spec(s,n,list),spec(before,old(n),list.map(old)))&&
    (!prior.graph||list.length===prior.graph.length)&&t===prior.t&&n.on===prior.on)return;
  if(t==null||t===-1)error(n,'Выберите способ запуска сценария');
  const src=n.template||prior;
  const r={a:2,c:0,next:-1,script:0,limit:85,unit:'',windows:true,machine:'',...src,
    on:!!n.on,name:n.title,t};
  if(n.legacy){
    if(list.length)error(n,tr2('Добавляйте действия в сценарий с графом','Add actions to a graph workflow'));
    Object.assign(r,{a:n.op1,next:n.op2,script:n.builtin,unit:n.watchUnit||''});
    if(n.path||r.app)r.app=n.path||''
  }else{
    // Do not rewrite an existing graph when editing its trigger or place in the login sequence.
    const wiring=tree=>tree.links.filter(l=>l.every(i=>ids.includes(i))||l[1]===n.id&&tree.rules[key(l)]?.delay).map(l=>[l,tree.rules[key(l)]]);
    if(n.template||!prior?.graph||prior.graph.length!==list.length||
       list.some((a,i)=>a.step!==i||!old(a)||!same(fields(a),fields(old(a))))||!same(wiring(s),wiring(before)))
      {
        Object.assign(r,graph(n,list,src));
        r.flowId=prior?.flowId||src?.flowId||opaqueId('f')
      }
  }
  if(r.graph)checkInputs(r,message=>error(n,message))
  if(moved||!prior&&!n.template){
    if(path.length>4||path.some(t=>!t||t!==t.trim()||t.length>48||/[\/\t\r\n]/.test(t)))error(n,tr2('До 4 групп, без / в названиях, не более 48 знаков','Use at most 4 groups. No / in names. Maximum 48 characters each.'))
    if(path.length)r.folders=path
    else delete r.folders
  }
  if(n.context!==undefined){
    if(n.context)r.canvasHost=n.context
    else delete r.canvasHost
  }
  r.c=n.condition??r.c;
  if(t===1)r.time=event?.value||n.atTime||'09:00';
  if(t===4)r.triggerApp=event?.value||n.watchApp||'';
  if(t===8){
     const kind=n.watchType||'cpu',subject=watchText(kind)?n.watchSubject||'':''
     if(watchText(kind)&&!(kind==='file'?/^[a-z]:\\[^<>:"|?*]+$/i:/^[^\\/:*?"<>|]+\.exe$/i).test(subject))error(n,tr2('Проверьте путь или имя EXE','Check file path or EXE name'))
     r.watch={kind,subject,value:watchNumber(kind)?n.watchValue??watchDefault(kind):0}
  }else delete r.watch
  if(t===2)r.unit=event?.value||n.watchUnit||'';
  if(t===3||r.c===2)r.limit=event?.threshold||n.pressure||85;
  if(t===6||t===2||n.legacy){
    r.machine=event?.machine||n.sourceHost||'';r.windows=!r.machine;
    if(t===6&&!r.machine)error(n,tr2('Выберите дистрибутив','Choose a distribution'))
  }else if(src?.t!==t){r.machine='';r.windows=true}
  if(t===0&&(n.beforeQueue||r.beforeQueue!=null))r.beforeQueue=!!n.beforeQueue;
  if(t!==0)delete r.beforeQueue;
  const i=prior?n.index:rules.length;rules[i]=r;
  Object.assign(copy(n),{index:i,binding:fingerprint(r)})
 }
 function branch(start){
  const seen=new Set(),list=[];
  function walk(id){
   if(seen.has(id))return;seen.add(id);
   for(const l of s.links.filter(l=>l[0]===id&&active(l))){
    const a=node(l[1]);if(a.fixed||a.binding||group(a)||seen.has(a.id))continue;
    if(under(a,6)||a.planIndex!=null||a.p&&tasks.some(g=>under(a,g.id)))error(a,'Шаг принадлежит нескольким маршрутам');
    if(owned.has(a.id))error(a,'Шаг принадлежит нескольким маршрутам');
    owned.add(a.id);list.push(a);walk(a.id)
   }
  }
  walk(start);return list
 }
 for(const n of tasks){
  if(n.dry&&!n.binding)continue;
  const event=Object.hasOwn(events,n.t)?n:null;
  const list=event?branch(n.id):membersOf(n.id).filter(a=>!flexible(a)&&a.t!=='comment'&&!a.binding);
  if(!event&&list.some(a=>a.planIndex!=null))error(n,'План WSL · Только привязка');
  if(!list.length&&!n.binding&&!n.legacy)continue;
  let t=event?events[n.t]:n.trigger==='По связи'?(inbound(n).some(l=>[1,11].includes(l[0]))?0:-1):[0,1,2,3,4,5,6,7,8].find(t=>triggerName(t)===n.trigger);
  if(event&&((t===3&&n.value!=='RAM')||(t===1&&n.period&&n.period!=='Каждый день')||([4,6].includes(t)&&n.state==='Завершение')||(t===6&&n.value==='Остановка')||(t===2&&n.state!=='Остановлена')))error(n,'Этот триггер доступен для моделирования');
  if(event&&list.length&&inbound(list[0]).some(l=>rule(key(l)).when==='fail'))error(n,'Этот триггер доступен для моделирования');
  if(!event&&n.trigger==='По связи'){
   const src=sourceFor(n);if(!src)error(n,'Выберите способ запуска сценария');
   compile(n,list,src.t,src)
  }else compile(n,list,t,event);
 }
 for(const n of s.nodes){
  if(n.fixed||group(n)||n.legacy||n.planIndex!=null||node(n.p)?.profile||under(n,6)||owned.has(n.id)||Object.hasOwn(events,n.t)||n.t==='comment')continue;
  if(tasks.some(a=>under(n,a.id))||s.nodes.some(a=>a.t==='frame'&&a.binding&&under(n,a.id)))continue;
  const src=sourceFor(n);
  const direct=src||(!inbound(n).length&&(n.mode==='Pulse'||n.p===1&&n.mode!=='Вручную')?{t:0}:null);
  if(!direct&&!n.binding)continue;
  if(!direct&&n.binding){const r=rules[n.index];r.on=false;copy(n).binding=fingerprint(r);copy(n).on=false;bound.add(n.index);continue}
  if(!n.on&&n.unbound)continue;
  if(!n.on&&!n.binding)continue;
  if(n.t==='svc'&&node(n.p)?.host&&!src)continue;
  if(n.t==='auto'&&n.mode==='Windows')continue;
  compile(n,[n,...branch(n.id)],direct.t,direct)
 }
 const removed=base.rules.map((_,i)=>i).filter(i=>!bound.has(i));
 if(removed.some(i=>!s.deleted?.includes(i)))throw Error('Сценарии изменены. Обновите доску');
 delete layout.deleted;
 const ids=rules.map((_,i)=>i).filter(i=>!removed.includes(i));
 if(s.nodes.some(n=>n.loginRank!=null)){
   const order=loginNodes().filter(n=>n.id!==6).map(n=>copy(n).index).filter(i=>Number.isInteger(i)&&rules[i]?.t===0);
   const slots=ids.filter(i=>order.includes(i));
   if(slots.length!==order.length)throw Error(tr2('Проверьте порядок входа','Check sign-in order'));
   let j=0;ids.forEach((v,i)=>{if(slots.includes(v))ids[i]=order[j++]})
 }
 const next=ids.map(i=>rules[i]);
 for(const n of layout.nodes){
   delete n.loginRank;delete n.template;
   if(!n.binding)continue;
   n.index=ids.indexOf(n.index);
   if(n.index<0)error(n,'Обновите доску');
   n.binding=fingerprint(next[n.index])
 }
 delete layout.proposal
 return {token:base.token,base:base.rules,rules:next,old:base.steps,steps,plans,layout,...(s.proposal?{proposal:s.proposal}:{})}
}

function mount(){
 inventory();project();baseline=clone();savedKey=identity();
 trialButton()
 if(host.clientWidth>=840)adding={p:0,after:0};
 draw();center();status('Перетащи компонент на холст · Ctrl+G объединяет выбранное · A открывает библиотеку','blocks');
 const observer=new ResizeObserver(()=>{
    q('.space').style.setProperty('--bar-h',q('.bar').offsetHeight+'px')
    if(!drag&&!atlasDrag)center()
  })
  observer.observe(view);observer.observe(q('.bar'));
 const locale=io.localize(root);
 function redrawTargets(){
  if(!s||pending||drag||libDrag)return
  // Connection responses may arrive after the initial graph. Do not disturb
  // a half-typed inspector edit, camera, or local undo history.
  for(const block of stage.querySelectorAll('.node.actionBlock')){
    const n=node(+block.dataset.node),local=n&&actionData(n)
    if(!local)continue
    const target=block.querySelector(':scope > .summary,:scope > .actionSheet')
    if(!target)continue
    const html=n.open?actionSheet(n,local):compactAction(local)
    if(n.open){
      const offset=target.querySelector('ol')?.scrollTop||0
      target.outerHTML=html;block.querySelector('ol').scrollTop=offset
    }else target.innerHTML=html
  }
  if(!aside.contains(shadow.activeElement)&&sessionKind(node(s.sel)?.raw?.kind))inspector()
 }
 return {refresh,redrawTargets,syncTrial,answer,focus,showVersions,acceptForecast,acceptWorking,tape,canImport:()=>!lanes.length&&!pending&&s.nodes.length<2046,dirty:()=>lanes.length>0||identity()!==savedKey,pending:()=>pending,destroy(){stop();resetDebug();clearTimeout(workingTimer);cancelAnimationFrame(mapFrame);observer.disconnect();locale?.disconnect()}}
}
return mount()
}

// The persisted graph uses stable keys. Translate presentation only, never command or form values.
const studioLabels=new Map([
 ["Свободно","Free"],
 ["Сценарий будет отключён","Workflow will be disabled"],
 ["Шаги сохранятся","Steps will be retained"],
 ["Свободный холст","Free canvas"],
 ["Библиотека компонентов","Component library"],
 ["Библиотека","Library"],
 ["объединить выбранные блоки или создать группу","group selection or create a group"],
 ["Группа","Group"],
 ["Отменить","Undo"],
 ["Повторить","Redo"],
 ["Проверить","Simulate"],
 ["Остановить просмотр","Stop simulation"],
 ["Свойства","Properties"],
 ["Холст","Canvas"],
 ["Перемещайте блоки за заголовок","Move blocks by their titles"],
 ["соединяйте точки справа и слева","connect the left and right sockets"],
 ["Стрелки сдвигают выбранный блок","Use arrows to move selection"],
 ["Уменьшить","Zoom out"],
 ["Увеличить","Zoom in"],
 ["Показать всю доску","Show board"],
 ["Вместить все блоки","Fit all"],
 ["Параметры блока","Block properties"],
 ["Откатить","Revert"],
 ["Применить","Apply"],
 ["Система","System"],
 ["Вход в систему","Sign-in"],
 ["Событие","Event"],
 ["Вход в ОС","Sign-in"],
 ["Профиль","Profile"],
 ["Служба","Service"],
 ["Запустить","Start"],
 ["Автозагрузка","Startup"],
 ["Приложение","Application"],
 ["Автозапуск","Startup"],
 ["Вручную","Manual"],
 ["Копия проекта","Project backup"],
 ["Архив","Archive"],
 ["Дистрибутив","Distribution"],
 ["Запуск","Start"],
 ["Очередь","Queue"],
 ["После входа","After sign-in"],
 ["До готовности","Until ready"],
 ["Таймер","Timer"],
 ["Пауза","Delay"],
 ["Подождать","Wait"],
 ["Уведомление","Notification"],
 ["Уведомить","Notify"],
 ["Всё готово","Ready"],
 ["Команда","Command"],
 ["Готовность","Readiness"],
 ["Проверка","Check"],
 ["Раскладка","Layout"],
 ["Под управлением","Managed by"],
 ["Права","Permissions"],
 ["Постоянный режим","Persistent access"],
 ["При старте","On start"],
 ["После успеха","On success"],
 ["При ошибке","On failure"],
 ["При завершении","On completion"],
 ["Только привязка","Reference only"],
 ["Недоступно","Unavailable"],
 ["Приостановлено","Paused"],
 ["Работает","Running"],
 ["Остановлен","Stopped"],
 ["Дополнительные","Optional"],
 ["Основные","Required"],
 ["В составе группы","Inside group"],
 ["Настройки изменились","Settings changed"],
 ["Откати черновик для загрузки новой версии","Revert to reload the latest version"],
 ["Изменения применены","Applied"],
 ["Изменения отклонены","Changes declined"],
 ["Черновик сохранён","Draft retained"],
 ["Черновик отменён","Draft discarded"],
 ["Восстановлено последнее применённое состояние","Restored the last saved state"],
 ["Изменения в профиле","Profile changed"],
 ["Откати черновик и повтори","Revert and try again"],
 ["Доска слишком большая для сохранения","Board too large to save"],
 ["Проверка и сохранение","Validating and saving"],
 ["При входе","At sign-in"],
 ["По расписанию","Scheduled"],
 ["Остановка службы","Service stopped"],
 ["Порог памяти","Memory pressure"],
 ["Запуск приложения","App started"],
 ["Пробуждение","Resume"],
 ["Настройки изменены","Settings changed"],
 ["откатите черновик","revert draft"],
 ["Черновик","Draft"],
 ["есть изменения","unsaved changes"],
 ["Без изменений","No changes"],
 ["ЛКМ","left click"],
 ["несколько блоков","multi-select"],
 ["группа","group"],
 ["протяжка","drag"],
 ["рамка","marquee"],
 ["шаг","step"],
 ["шага","steps"],
 ["шагов","steps"],
 ["Блоки","Blocks"],
 ["Связи","Links"],
 ["Правка повторена","Redone"],
 ["Правка отменена","Undone"],
 ["Выход","Output"],
 ["Вход","Input"],
 ["Через","After"],
 ["Отключено","Disabled"],
 ["По связи","Linked"],
 ["Автовход","Auto sign-in"],
 ["вкл","on"],
 ["выкл","off"],
 ["Внешнее управление","Externally managed"],
 ["Удержание","Keep alive"],
 ["Пользовательская очередь","Custom queue"],
 ["Без своего запуска","No trigger"],
 ["Локально","Local"],
 ["Пример","Example"],
 ["входов","inputs"],
 ["По выбору","Optional"],
 ["Обязательные","Required"],
 ["система","system"],
 ["пользователь","user"],
 ["Закреплённые разделы","Pinned sections"],
 ["Службы","Services"],
 ["Приложения и задачи","Apps and tasks"],
 ["Без удержания","No keep-alive"],
 ["Восстановление","Recovery"],
 ["Добавить блок","Add block"],
 ["Шаг","Step"],
 ["Свернуть","Collapse"],
 ["Раскрыть","Expand"],
 ["Старт","Start"],
 ["Успех","Success"],
 ["Ошибка","Failure"],
 ["Финиш","End"],
 ["Привязка","Reference"],
 ["Выкл","Off"],
 ["Назад","Back"],
 ["Далее","Next"],
 ["Штатным запуском управляет","Startup managed by"],
 ["Для запуска по связи выбери","To run on a link select"],
 ["или ручной режим службы","or manual service mode"],
 ["Вход в","Sign in to"],
 ["задаёт начало маршрута","starts the workflow"],
 ["Обратная связь служит только для привязки","Reverse links are references only"],
 ["Автозапуск по этой связи замкнул бы цикл","This would cause a cycle"],
 ["Сохранена только привязка","Saved as reference"],
 ["Привязка показывает зависимость без запуска","References do not trigger actions"],
 ["Свойства связи","Link properties"],
 ["Куда","Target"],
 ["Связь включена","Link enabled"],
 ["Когда срабатывает","Trigger"],
 ["Задержка","Delay"],
 ["Зачем нужна связь","Reason"],
 ["Например","Example"],
 ["дождаться сети","wait for network"],
 ["Связь выключена","Link disabled"],
 ["Без запуска","No trigger"],
 ["через","after"],
 ["сразу","immediately"],
 ["Вставить блок","Insert block"],
 ["Разорвать связь","Disconnect"],
 ["Тип запуска","Startup type"],
 ["Автоматически","Automatic"],
 ["Отложенный","Delayed"],
 ["Отключена","Disabled"],
 ["Кто запускает","Launch with"],
 ["Действие","Action"],
 ["Перезапустить","Restart"],
 ["Остановить","Stop"],
 ["Аргументы запуска","Arguments"],
 ["Необязательно","Optional"],
 ["Входящие связи сохраняются как привязки","Incoming links become references"],
 ["не дублирует штатный запуск","does not duplicate native startup"],
 ["События","Events"],
 ["Действия","Actions"],
 ["Условия","Conditions"],
 ["Логика","Logic"],
 ["Организация","Organize"],
 ["Пользователь вошёл","User signed in"],
 ["Сеанс","Session"],
 ["Текущий пользователь","Current user"],
 ["Монитор готов","Monitor ready"],
 ["Режим","Mode"],
 ["Один раз","Once"],
 ["Состояние","State"],
 ["Старт или остановка","Start or stop"],
 ["Остановка","Stop"],
 ["Расписание","Schedule"],
 ["Время и периодичность","Time and recurrence"],
 ["Время","Time"],
 ["Кнопка запуска","Run button"],
 ["Подпись","Label"],
 ["Процесс","Process"],
 ["Появился или завершился","Started or exited"],
 ["Имя процесса","Process name"],
 ["Смена статуса","Status change"],
 ["или","or"],
 ["Порог нагрузки","Load threshold"],
 ["Метрика","Metric"],
 ["Подключение сети","Network connection"],
 ["Сеть стала доступна","Network available"],
 ["Сеть","Network"],
 ["Любая","Any"],
 ["Выход из сна","Wake"],
 ["Запуск или автозагрузка","Launch or startup"],
 ["Запуск или остановка","Start or stop"],
 ["Контейнер","Container"],
 ["Действие над контейнером","Container action"],
 ["Имя контейнера","Container name"],
 ["Файл или папка","File or folder"],
 ["Действие с путём","Path action"],
 ["Путь","Path"],
 ["Копия","Backup"],
 ["Экспорт дистрибутива","Export distribution"],
 ["Формат","Format"],
 ["Питание","Power"],
 ["Сон и состояние экрана","Sleep and display"],
 ["Не засыпать","Keep awake"],
 ["Не гасить экран","Keep screen on"],
 ["Обычный режим","Normal"],
 ["запрос","request"],
 ["Вызов","Call"],
 ["или вебхука","or webhook"],
 ["Адрес","Address"],
 ["Сообщение с результатом","Result message"],
 ["Статус","Status"],
 ["Процесс или служба","Process or service"],
 ["Объект","Target"],
 ["Сеть доступна","Network available"],
 ["Доступ к узлу","Host connectivity"],
 ["Узел","Host"],
 ["Нагрузка","Load"],
 ["Сравнение с порогом","Threshold check"],
 ["Ресурс","Resource"],
 ["Файл существует","File exists"],
 ["Проверка пути","Check path"],
 ["Результат шага","Step result"],
 ["Код или статус","Code or status"],
 ["Сравнить с","Compare with"],
 ["Тайм-аут","Timeout"],
 ["Значение переменной","Variable value"],
 ["Сравнение данных","Compare data"],
 ["Переменная","Variable"],
 ["Время и дата","Time and date"],
 ["Интервал часов","Time range"],
 ["Период","Period"],
 ["Своя проверка","Custom test"],
 ["Команда и код выхода","Command and exit code"],
 ["Все или любой вход","All or any input"],
 ["Да или нет","Yes or no"],
 ["Выражение","Expression"],
 ["Интервал в секундах","Seconds"],
 ["процесс","process"],
 ["Повтор","Repeat"],
 ["Число итераций","Iteration count"],
 ["Подграф","Subgraph"],
 ["Вложенный граф действий","Nested action graph"],
 ["Повторений","Iterations"],
 ["Параллельно","Parallel"],
 ["Запустить вместе","Run together"],
 ["Лимит веток","Branch limit"],
 ["По очереди","Sequence"],
 ["Выполнить по порядку","Run in order"],
 ["Продолжить","Continue"],
 ["Обработка ошибки","Error handler"],
 ["Запасная ветка","Fallback branch"],
 ["Любая ошибка","Any error"],
 ["Ошибка запуска","Launch error"],
 ["Закончить ветку","End branch"],
 ["Завершить","Stop"],
 ["Ветку","Branch"],
 ["Весь граф","Entire graph"],
 ["С режимом сценария","Workflow mode available"],
 ["Комментарий","Comment"],
 ["Заметка на холсте","Canvas note"],
 ["Текст","Text"],
 ["Данные для шагов","Step data"],
 ["Имя","Name"],
 ["Вход группы","Group input"],
 ["Параметр на входе","Parameter"],
 ["Имя входа","Input name"],
 ["Выход группы","Group output"],
 ["Результат на выходе","Result"],
 ["Имя выхода","Output name"],
 ["Ссылка на группу","Group reference"],
 ["Повторное использование","Reuse"],
 ["Свой компонент","Custom block"],
 ["Шаблон действия","Action template"],
 ["Название","Title"],
 ["Мой компонент","My component"],
 ["Задача","Task"],
 ["Планировщик","Scheduler"],
 ["По запросу","On demand"],
 ["Общая доска","Main canvas"],
 ["Без связи","No link"],
 ["Компоненты","Components"],
 ["Закрыть библиотеку","Close library"],
 ["Поиск компонентов","Find components"],
 ["Поиск по библиотеке","Search library"],
 ["Все","All"],
 ["Службы и запуск","Services & startup"],
 ["Добавить в","Add to"],
 ["блок","block"],
 ["Связь","Link"],
 ["без связи","no link"],
 ["Выход блока","Source block"],
 ["Нажми или перетащи блок на холст","Click or drag a block to the canvas"],
 ["службы","services"],
 ["скрипт","script"],
 ["автозапуск","startup"],
 ["Совпадений нет","No matches"],
 ["На доску","On board"],
 ["Служба работает","Service running"],
 ["Служба остановлена","Service stopped"],
 ["Юнит","Unit"],
 ["Процесс работает","Process running"],
 ["Код выхода","Exit code"],
 ["Порт","Port"],
 ["доступен","available"],
 ["ответил","responded"],
 ["Процесс создан","Process created"],
 ["Принято системой","System accepted"],
 ["Пауза закончилась","Wait complete"],
 ["Дистрибутив готов","Distribution ready"],
 ["Архив проверен","Archive verified"],
 ["Получено событие","Event received"],
 ["Все обязательные шаги","All required steps"],
 ["Хотя бы один шаг","Any step"],
 ["В модели результат задаётся для проверки веток","Select a sample result to test branches"],
 ["Внешние операции не выполняются","No external operations"],
 ["Дождаться состояния","Wait for status"],
 ["Дождаться остановки службы","Wait until stopped"],
 ["Проверить состояние","Check state"],
 ["Найти процесс","Find process"],
 ["и убедиться","and check"],
 ["что он работает","that it runs for"],
 ["Достаточно подтверждения создания процесса","Process creation is sufficient"],
 ["Дождаться завершения с кодом","Wait for exit code"],
 ["Дождаться","Wait for"],
 ["соединения с","connection to"],
 ["Получить ответ","Get response"],
 ["от","from"],
 ["Система приняла уведомление","Notification accepted"],
 ["Прочтение не проверяется","Read receipts are unavailable"],
 ["Выполнить проверочную команду внутри","Run a test inside"],
 ["с кодом","with code"],
 ["Команда завершилась с кодом","Command returned"],
 ["архив читается","archive readable"],
 ["Пользователь вошёл в систему","User signed in"],
 ["Дождаться всех выбранных веток","Wait for selected branches"],
 ["Обязательные шаги должны завершиться успешно","Required steps must succeed"],
 ["Завершить группу при первом успехе","Complete on first success"],
 ["Остальные шаги продолжаются","Other steps continue"],
 ["Попыток","Attempts"],
 ["Ожидаемый код","Expected code"],
 ["Хост и порт","Host and port"],
 ["Адрес проверки","Probe URL"],
 ["Критерий успеха","Success criterion"],
 ["Пробный результат","Simulated result"],
 ["Повторы","Retries"],
 ["Обязателен для группы","Required in group"],
 ["Событие в модели","Simulation result"],
 ["Готово с первой попытки","First attempt succeeds"],
 ["Готово со второй попытки","Second attempt succeeds"],
 ["Нет ответа","No response"],
 ["Точка останова","Breakpoint"],
 ["Проверить группу","Test group"],
 ["Проверить блок","Test block"],
 ["Проверить ветку","Test branch"],
 ["Название группы","Group name"],
 ["Включено","Enabled"],
 ["Режим сценария","Workflow mode"],
 ["Перед очередью","Before queue"],
 ["Ежедневно","Daily"],
 ["Подключи выход другого блока к левому порту группы","Connect an output to the group input"],
 ["Группа готова","Group ready"],
 ["Проверить сценарий","Test workflow"],
 ["Для порядка на холсте","Organize the canvas"],
 ["Включи режим сценария","Enable workflow mode"],
 ["чтобы задать триггер и общий результат","to set a trigger and result"],
 ["При выключении режима внешние связи группы станут привязками","Disabling converts external links to references"],
 ["Добавить в группу","Add to group"],
 ["Разгруппировать","Ungroup"],
 ["Удалить пустую группу","Delete empty group"],
 ["Подробный редактор","Advanced editor"],
 ["Выполнить","Run"],
 ["Повторять","Repeat"],
 ["Каждый день","Every day"],
 ["По будням","Weekdays"],
 ["По выходным","Weekends"],
 ["Завершение","Exit"],
 ["Остановлена","Stopped"],
 ["Порог","Threshold"],
 ["Длительность","Duration"],
 ["Создать папку","Create folder"],
 ["Копировать","Copy"],
 ["Переместить","Move"],
 ["Назначение","Destination"],
 ["мин","min"],
 ["Метод","Method"],
 ["Тело запроса","Request body"],
 ["Значение","Value"],
 ["Входной параметр","Input"],
 ["Объединение","Join"],
 ["все входы","all inputs"],
 ["любой вход","any input"],
 ["Среда","Environment"],
 ["Включить","Enable"],
 ["Отключить","Disable"],
 ["Только моделирование","Simulation only"],
 ["без выполнения","no execution"],
 ["Среда службы","Service host"],
 ["Путь к","Path to"],
 ["Выбрать","Select"],
 ["Способ запуска","Startup mode"],
 ["Аргументы","Arguments"],
 ["Штатная автозагрузка","Native startup"],
 ["не запускает повторно","will not run twice"],
 ["Запуск через","Launch via"],
 ["при входе","at sign-in"],
 ["Отдельный запуск из редактора","Run from editor"],
 ["Запуск в рамках родительской группы","Run with parent group"],
 ["Действие запускается входящим сигналом","Triggered by incoming link"],
 ["Управление","Manage"],
 ["Добавить действие","Add action"],
 ["Показаны настройки входа и запуска","Sign-in and startup settings for"],
 ["Поддерживать работу","Keep alive"],
 ["Восстанавливать","Recover"],
 ["Дополнительно","Advanced"],
 ["Запуск при входе","Run at sign-in"],
 ["Порядок и условия запуска","Order and conditions"],
 ["Обязательный шаг","Required step"],
 ["Вставить результат","Insert result"],
 ["результат входящего шага","previous step result"],
 ["Добавить связь","Add link"],
 ["Выбери получателя","Select target"],
 ["Следующий шаг","Next step"],
 ["Удалить блок","Delete block"],
 ["любая","any"],
 ["все","all"],
 ["Входящие связи","Incoming links"],
 ["Пример сигналов","Sample signals"],
 ["нажми для смены","click to change"],
 ["Пришёл","Received"],
 ["Ждём","Waiting"],
 ["Ожидание","Waiting"],
 ["из","of"],
 ["Нужны все сигналы","All signals required"],
 ["Достаточно первого сигнала","First signal is enough"],
 ["Блок сработает один раз за проход","Runs once per pass"],
 ["Выбрано","Selected"],
 ["Для объединения выбери соседние блоки одного уровня","Select siblings to group"],
 ["Дублировать","Duplicate"],
 ["Удалить выбранное","Delete selection"],
 ["изменить выбор","change selection"],
 ["снять выделение","clear selection"],
 ["Панель","Panel"],
 ["Параметры","Settings"],
 ["Описание и данные","Description and data"],
 ["Описание","Description"],
 ["Входные данные","Input data"],
 ["Имя результата","Output name"],
 ["Поля для будущих сценариев и","For workflows and"],
 ["Для связи раскрой группу и выбери шаг","Expand group to connect a step"],
 ["Выбери другую карточку","Select a different card"],
 ["Эта связь уже есть","Already connected"],
 ["Достигнут лимит связей","Link limit reached"],
 ["Выбери вход слева у любой карточки","Select a left input"],
 ["для отмены","to cancel"],
 ["Выбери выход справа","Select a right output"],
 ["Соединение отменено","Link cancelled"],
 ["Перемещай группу за заголовок","Drag group by title"],
 ["её шаги","steps"],
 ["за карточки","by their cards"],
 ["Двигай блок за заголовок","Drag by title"],
 ["правый порт","right socket"],
 ["выход","output"],
 ["левый","left"],
 ["вход","input"],
 ["Измени условие или задержку справа","Edit condition or delay on the right"],
 ["разрывает связь","removes link"],
 ["Групповое выделение снято","Selection cleared"],
 ["перетащи вместе или нажми","drag together or press"],
 ["Добавлено в группу","Added to group"],
 ["связи сохранены","links retained"],
 ["Для нового шага потяни от правой точки в пустое место","Drag from the right socket to empty space to add a step"],
 ["Позиция изменена","Moved"],
 ["порядок определяют связи","links determine order"],
 ["Выбери блок или перетащи его в группу","Select or drag a block into a group"],
 ["добавляет первый результат","adds first result"],
 ["Достигнут лимит блоков","Block limit reached"],
 ["группа создана","group created"],
 ["связь добавлена","link added"],
 ["Связь разорвана","Disconnected"],
 ["Блоки на месте","Blocks retained"],
 ["Системные карточки и непустые группы защищены","System cards and nonempty groups are protected"],
 ["Можно удалить отдельные шаги или разгруппировать","Remove steps or ungroup"],
 ["Удалено","Removed"],
 ["защищено","protected"],
 ["отменяет удаление","undoes removal"],
 ["Закреплённые карточки уже входят в системную группу","Pinned cards belong to a system group"],
 ["Выбери карточки одного уровня","Select cards on one level"],
 ["Группа свёрнута","Group collapsed"],
 ["разгруппирует её","to ungroup"],
 ["Пустая группа","Empty group"],
 ["перетащи сюда соседние блоки или добавь новые","drag blocks here or add new ones"],
 ["Выбери пользовательскую группу","Select a custom group"],
 ["Группа разобрана","Ungrouped"],
 ["Можно дублировать отдельные действия","Only individual actions can be duplicated"],
 ["Проверь выделение","Check selection"],
 ["Скопированы блоки и внутренние связи","Blocks and links copied"],
 ["Группа раскрыта","Group expanded"],
 ["внутренние блоки можно двигать и соединять","move and connect blocks inside"],
 ["внутренние связи сохранены","internal links retained"],
 ["работает","running"],
 ["Принято","Accepted"],
 ["нет данных","no data"],
 ["Ответ","Response"],
 ["код","code"],
 ["Архив читается","Archive readable"],
 ["Вход выполнен","Signed in"],
 ["Сначала тайм-аут","First timeout"],
 ["затем","then"],
 ["Демонстрация","Demo"],
 ["Критерий не выполнен за","Criterion not met after"],
 ["с на попытку","s per attempt"],
 ["Проверка вернула ошибку","Test failed"],
 ["Первым выполнен шаг","First success"],
 ["Успешных обязательных шагов","Successful required steps"],
 ["Пропущено","Skipped"],
 ["Не получены все входы","Missing inputs"],
 ["Ошибка шага","Step failed"],
 ["Нет успешных шагов","No successes"],
 ["Стоп","Stop"],
 ["Просмотр остановлен","Simulation stopped"],
 ["Блок выключен","Block disabled"],
 ["Проверка пропущена","Test skipped"],
 ["Модель","Simulation"],
 ["проверено","checked"],
 ["ошибок","errors"],
 ["ждут входов","waiting"],
 ["без запуска команд","no commands executed"],
 ["Точка останова перед","Breakpoint before"],
 ["Начало","Start"],
 ["Сначала примените изменения","Apply changes first"],
 ["после всех входящих сигналов","after all signals"],
 ["после первого сигнала","after first signal"],
 ["без повторного запуска","only once"],
 ["Сигналы для примера","Sample signals"],
 ["черновик не изменён","draft unchanged"],
 ["Связь обновлена","Link updated"],
 ["выключена","off"],
 ["Черновик изменён","Draft changed"],
 ["Группа запускается как сценарий","Workflow mode enabled"],
 ["Состав и положение сохранены","Layout preserved"],
 ["Обычная группа","Group"],
 ["Внешние связи оставлены как привязки","External references retained"],
 ["Параметры изменены в черновике","Draft updated"],
 ["Изменено в черновике","Draft updated"],
 ["Настройки компьютера не затронуты","No system changes"],
 ["процесса","process"],
 ["Выбор отменён","Selection cleared"],
 ["до","up to"],
 ["Сначала включите запуск","First enable"],
 ["План","Plan"],
 ["поддерживает запуск служб этого дистрибутива","supports service start for this distribution"],
 ["Повтор юнита в плане","Duplicate unit"],
 ["Штатный запуск настраивается в Автозагрузке","Configure native startup in Startup"],
 ["Выберите","Choose"],
 ["Измените системный режим в Службах","Change startup type in Services"],
 ["Выберите юнит для запуска","Choose a unit to start"],
 ["Для запуска выберите","To launch choose"],
 ["и абсолютный путь к скрипту","and an absolute script path"],
 ["Выберите дистрибутив для запуска","Choose a distribution"],
 ["Укажите локальный","Enter a local"],
 ["порт","port"],
 ["только моделирование","simulation only"],
 ["Доступно только моделирование","Simulation only"],
 ["Вынесите блок из исполняемой ветки","Move this outside the executable branch"],
 ["Сценарий должен содержать от","A workflow must have"],
 ["действий","actions"],
 ["доступен для моделирования","simulation only"],
 ["Разные задержки входов","Different input delays"],
 ["Задержка превышает","Delay exceeds"],
 ["Одновременный запуск доступен для моделирования","Parallel start is simulation only"],
 ["Несколько ветвей успеха","Multiple success links"],
 ["Несколько ветвей ошибки","Multiple failure links"],
 ["Соедините шаги в один маршрут","Connect steps in a single route"],
 ["Используйте подробный редактор","Use the advanced editor"],
 ["Выберите способ запуска сценария","Choose a workflow trigger"],
 ["Шаг принадлежит нескольким маршрутам","Step shared between routes"],
 ["Этот триггер доступен для моделирования","Simulation trigger only"],
 ["Сценарии изменены","Workflows changed"],
 ["Обновите доску","Reload the board"],
 ["Перетащи компонент на холст","Drag components to the canvas"],
 ["объединяет выбранное","groups selection"],
 ["открывает библиотеку","opens library"],
 ["с","s"],
 ["а","and"],
 ["Режим службы","Service mode"],["Системное событие","System event"],
 ["Скопировать","Copy"],
 ["По умолчанию","Default"],
 ["Действия в окне","Window actions"],["Браузер","Browser"],["Приватный сеанс","Private session"],
 ["Канал уведомлений","Notification channel"],["Вызов","Call"],
 ["Выровнять блоки","Arrange blocks"],["Привязки","Context links"],["События","Events"],["Карта","Map"],["Проверка TCP","TCP check"]
])
function studioEnglish(t){
 return t.replaceAll('Очередь Airkeep','Airkeep queue').replace(/[А-Яа-яёЁ][А-Яа-яёЁ -]*/gu,part=>{
  const k=part.trimEnd()
  return (studioLabels.get(k)||k.split(' ').map(w=>studioLabels.get(w)||w).join(' '))+part.slice(k.length)
 })
}
function studioLocale(root){
 function paint(el){
  if(el.nodeType===3){
   if(el.parentElement?.closest('[data-literal]'))return
   const next=studioEnglish(el.data);if(el.data!==next)el.data=next
  }else if(el.nodeType===1){
   for(const k of ['aria-label','title','placeholder'])if(el.hasAttribute(k)){
    const old=el.getAttribute(k),next=studioEnglish(old);if(next!==old)el.setAttribute(k,next)
   }
   for(const child of el.childNodes)paint(child)
  }
 }
 paint(root)
 const observer=new MutationObserver(changes=>{for(const r of changes){if(r.type==='childList')r.addedNodes.forEach(paint);else paint(r.target)}})
 observer.observe(root,{childList:true,subtree:true,characterData:true})
 return observer
}

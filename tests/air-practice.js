// Optional, standalone tour for evaluating website, Windows and agent actions.
// Every outcome shown in the lesson comes from the isolated, synthetic MCP
// fixture. The exported page has no stdio transport, permissions or network.
'use strict'
const {execFileSync}=require('node:child_process')
const fs=require('node:fs'),path=require('node:path')
const assert=require('node:assert/strict')
const {html}=require('./air-sandbox')
const out=path.join(path.dirname(html),'Airkeep-Practice.html')
const catalog='pulse_interaction_catalog',check='pulse_check_interaction'
const workflow='pulse_check_workflow'
function fixtures(calls){
 const key='io.modelcontextprotocol/',version='2026-07-28'
 const _meta={[key+'protocolVersion']:version,[key+'clientCapabilities']:{}}
 const rpc=(method,id,params)=>({jsonrpc:'2.0',method,id,params})
 const requests=[rpc('server/discover',1,{_meta}),...calls.map(([name,args],i)=>
     rpc('tools/call',i+2,{_meta,name,arguments:args}))]
 const output=execFileSync(path.resolve(__dirname,'../build/widget.exe'),['--test-actions'],{
   input:requests.map(r=>JSON.stringify(r)+'\n').join('')+'\n',
   timeout:30000,maxBuffer:2**21,encoding:'utf8',windowsHide:true})
 assert.doesNotMatch(output,/private(?!_webview)|internaleditor|customer|send charge|not_shared|not_enabled|#option|#orders|#file|#submit/i)
 const [discovery,...results]=output.trim().split('\n').map(s=>JSON.parse(s))
 assert.ok(discovery.result.supportedVersions.includes(version))
 assert.equal(results.length,calls.length)
 return results.map(({result,id},i)=>{
   assert.equal(id,i+2)
   assert.equal(result.resultType,'complete')
   const response=JSON.parse(result.content[0].text)
   if(calls[i][0]!==workflow){
     assert.deepEqual(result.structuredContent,response)
     assert.equal(response.executed,false)
     assert.equal(response.queued,false)
     assert.equal(response.validation,'permissions_only')
   }
   return response
 })
}
function makeExamples(){
 const [site,window]=fixtures(['orders','office'].map(connection=>[catalog,{connection}]))
 const revision=site.revision
 assert(revision&&revision===window.revision)
 assert.equal(site.total,1);assert.equal(window.total,1)
 const tags=item=>item.connections[0].controls.filter(r=>r.tag).map(r=>[r.tag,r.op,r.changes])
 assert.deepEqual(tags(site),[['filter','fill',true],['count','rows',false]])
 assert.deepEqual(tags(window),[['active','checked',false]])
 const orders={connection:'orders',actions:['count'],out:'total',timeout:120}
 const office={connection:'office',actions:['active'],out:'enabled',timeout:120}
 const filter={...orders,actions:['filter','count']}
 const requests=[orders,filter,{...orders,actions:['filter','filter','count']},
   {...orders,actions:['count','publish']},office]
 const outcomes=fixtures([...requests.map(r=>[check,{revision,...r}]),[check,{...orders,revision:'out-of-date'}]])
 const [read,write,repeat,unknown,app,stale]=outcomes
 assert.equal(unknown.code,'action_unavailable');assert.equal(unknown.position,2)
 assert.equal(stale.code,'revision_changed')
 for(const v of [stale,unknown])assert(!v.valid&&!v.draft)
 for(const v of [read,write,repeat,app])assert(v.valid&&v.disabled&&v.draft.trigger==='manual')
 assert(!read.changes&&write.changes&&!write.repeatsWrite&&repeat.repeatsWrite)
 assert.equal(app.ordered[0].result,'0_or_1')
 assert.deepEqual([read,write,repeat,app].map(v=>v.lastIntegerPosition),[1,2,3,1])
 const combo=structuredClone(app.draft)
 combo.steps.push(read.draft.steps[0])
 combo.steps[0].okTo=1;combo.requestId='example-window-and-page'
 const ready=fixtures([read.draft,write.draft,repeat.draft,combo].map(draft=>[workflow,draft]))
 for(const v of ready)assert(v.valid&&v.review.disabled&&!v.forecast.executed&&!v.queued)
 // Pick individual fields. Never include a live revision, opaque ID or draft
 // that could be replayed as-is. Aliases below belong to invented fixtures.
 const example=(i,expired=false)=>{
   const response=outcomes[expired?5:i]
   const {valid,changes,repeatsWrite,disabled,lastIntegerPosition,code,position,executed,queued}=response
   return {request:{revision:expired?'<old>':'<pulse_interaction_catalog.revision>',...requests[i]},
      response:{valid,changes,repeatsWrite,disabled,lastIntegerPosition,code,position,executed,queued}}
 }
 const examples=[[example(0)],[example(1)],[example(2)],[example(3)],[example(4),example(0)],[example(0,true)]]
 assert.doesNotMatch(JSON.stringify(examples),/c[a-f0-9]{32}|https?:|requestId|selector|\.exe/i)
 return examples
}

// Same lesson in a narrow phone layout and in the local evaluation report.
function renderAgentLesson(host,data,ru){
 const root=host.shadowRoot||host.attachShadow({mode:'open'})
 const t=(en,other)=>ru?other:en
 const title=t('Which actions can an agent propose?','Что может предложить агент?')
 const scenarios=[
   [t('Read','Чтение'),t('Count rows','Посчитать строки'),t('The agent can suggest counting rows. The number will be available as total only when the owner runs the workflow.','Агент может предложить подсчёт строк. Число появится в переменной total только после запуска сценария владельцем.')],
   [t('Edit','Изменение'),t('Set a filter and count rows','Задать фильтр и посчитать строки'),t('Filling in a field changes the page. The agent sees the alias filter. The value comes from your saved connection and stays there.','Заполнение поля меняет страницу. Агент видит имя filter. Значение для ввода хранится в вашем подключении и агенту не передаётся.')],
   [t('Repeat','Повтор'),t('Fill the same field twice','Дважды заполнить одно поле'),t('The steps are allowed, but the same change appears twice. Remove the extra step and check again before requesting review.','Оба изменения разрешены, но одно и то же действие встречается дважды. Уберите повтор перед отправкой на проверку владельцу.')],
   [t('No access','Нет доступа'),t('Request an unshared action','Запросить недоступный шаг'),t('Step 2, publish, is unavailable. The whole request is declined. The agent can drop this step or ask the owner to share the required action.','Шаг 2 с именем publish недоступен. Весь запрос отклонён. Агент может убрать шаг или попросить владельца открыть доступ к нужному действию.')],
   [t('App + site','Окно и сайт'),t('Check a box state and count rows','Прочитать флажок и посчитать строки'),t('The first block reads 0 or 1 into enabled. A successful read of either value leads to the second block. Add a condition to make the count depend on the value.','Первый блок сохраняет 0 или 1 в переменной enabled. При любом из этих значений он передаст управление сайту. Чтобы продолжать только при единице, добавьте условие.')],
   [t('Out of date','Права изменились'),t('Use an old revision','Использовать старую ревизию'),t('The catalog has changed. Request it again, compare permissions and build a new draft. The old request cannot be reused.','Каталог изменился. Получите его заново, сверьте разрешения и соберите новый черновик. Старый запрос повторно использовать нельзя.')]
 ]
 const sequence=t('Steps the owner would run','Что выполнится при запуске владельцем')
 const status=t('Result of checking the request','Итог проверки запроса')
 const orders=t('Website','Сайт'),office='Windows'
 const meanings={
   'count':t('Count rows','Число строк'),
   'filter':t('Fill a field','Ввод фильтра'),
   'active':t('Read checkbox','Чтение флажка'),
   'publish':t('No access','Нет доступа')
 }
 const scope=t('Standalone example. Responses from the test server. No agent, page or application is contacted.','Учебный пример с ответами тестового сервера. Связи с агентом, сайтом и приложением нет.')
 const prompt=t('List only shared actions using pulse_interaction_catalog. Draft a manual workflow that reads the checkbox office.active, then counts rows with orders.count after a successful read. Check each block using pulse_check_interaction, link them, then use pulse_check_workflow. Tell me the sequence, outputs and any changes. Do not send for review or run anything.','Покажи только доступные действия из pulse_interaction_catalog. Подготовь ручной сценарий. Считай флажок office.active, затем после успешного чтения посчитай строки через orders.count. Проверь каждый блок с помощью pulse_check_interaction, свяжи их и проверь весь сценарий через pulse_check_workflow. Покажи порядок, ожидаемые результаты и возможные изменения. Ничего не отправляй на проверку и не запускай.')
 root.innerHTML=`<style>
 :host{display:block;color-scheme:inherit;font:14px/1.49 "Segoe UI Variable Text","Segoe UI",system-ui,sans-serif;
 --txt:#163655;--faint:#486382;--act:#075eb4;--line:#c5d9ef;--tint:#e7f2ff;--pad:#ffffffd9;
 --yes:#126143;--yes-bg:#e4faee;--warn:#7e440b;--warn-bg:#fff0d6;--no:#9b3044;--no-bg:#ffedf1;color:var(--txt);text-align:left}
 :host([data-dark]){--txt:#e8f4ff;--faint:#b4cbe0;--act:#92d2ff;--line:#35506b;--tint:#103656;--pad:#14263eee;
 --yes:#84efc4;--yes-bg:#10372e;--warn:#ffdc91;--warn-bg:#402e13;--no:#ffabb9;--no-bg:#472536}
 *{box-sizing:border-box;min-width:0;overflow-wrap:anywhere}
 h3,h4,p{margin:0}h3{font-size:clamp(17px,2.1vw,22px);font-weight:655;letter-spacing:-.03em;line-height:1.2}
 h4{font-size:16px;line-height:1.3}p{color:var(--faint)}.scope{font-size:13px;margin:6px 0 15px}
 button,summary{-webkit-tap-highlight-color:transparent;font:inherit;cursor:pointer;min-height:40px;color:var(--act);font-weight:600;outline-offset:3px}
 button{background:var(--pad);border:1px solid var(--line);border-radius:12px;padding:6px 10px;transition:background .15s,border-color .15s}
 button:hover{border-color:var(--act)}button:active{background:var(--tint)}button[aria-pressed=true]{color:white;background:#0968c7;border-color:#0968c7}
 :focus-visible{outline:2px solid var(--act);outline-offset:2px}
 .options{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:6px}
 .card{padding:15px;margin-top:12px;border:1px solid var(--line);border-radius:19px;background:var(--pad)}
 .trail{display:flex;flex-wrap:wrap;gap:8px;align-items:center;margin-top:14px}
 .step{display:flex;gap:9px;min-height:57px;align-items:center;border-radius:12px;padding:9px 11px;background:var(--tint);flex:1}
 .step>span:first-child{font-size:12px;font-weight:650;color:var(--act);align-self:flex-start;margin-top:1px}
 .step strong{font-size:14px;display:block;font-weight:640;line-height:1.31}
 .step small{font-size:12px;display:block;color:var(--faint);margin-top:3px}
 .outcome{margin:13px 0 6px;padding:5px 10px;display:inline-block;font-size:13px;font-weight:650;border-radius:9px;background:var(--yes-bg);color:var(--yes)}
 .warn{background:var(--warn-bg);color:var(--warn)}.no{background:var(--no-bg);color:var(--no)}
 .stamp{margin:10px 0 0;padding-top:10px;border-top:1px solid var(--line);font-size:12px;color:var(--faint)}
 summary{padding:11px 1px 5px}details{margin-top:5px}details>p{margin-top:6px;font-size:13px}
 pre,textarea{width:100%;margin:8px 0 0;border-radius:13px;font:12px/1.5 Consolas,monospace;white-space:pre-wrap;overflow-wrap:anywhere;
  border:1px solid var(--line);padding:11px;color:var(--txt);background:var(--pad)}
 textarea{font:inherit}code{color:var(--act);font-size:13px}
 .payload{display:grid;grid-template-columns:1fr 1fr;gap:8px;margin-top:13px}
 .prompt{font-size:13px;margin:9px 0}.alt{font-size:13px;margin-top:9px}
 @media(max-width:620px){
 .options{grid-template-columns:repeat(2,minmax(0,1fr))}.card{padding:11px}.step{flex:1 1 98px}
 .payload{display:block}.payload div{margin-bottom:10px}button{padding:5px 4px;font-size:13px;min-height:42px}
 }
 @media(max-width:450px){.trail{display:grid;gap:6px}.step{min-height:44px;padding:6px 9px}.step small{margin-top:0}.step>span:nth-child(2){flex:1}.scope{font-size:12px}.arrow{display:none}}
 @media(prefers-reduced-motion:reduce){*{transition:none!important}}
 @media(forced-colors:active){button[aria-pressed=true]{outline:2px solid Highlight}.outcome,.step{border:1px solid CanvasText}}
 </style>
 <h3>${title}</h3><p class="scope">${scope}</p>
 <div class="options" role="group" aria-label="${t('Change example','Примеры')}">${scenarios.map(([name],i)=>`<button data-case="${i}">${name}</button>`).join('')}</div>
 <div class="card">
   <h4 id="aim"></h4><div class="trail" aria-label="${sequence}" role="list"></div>
   <div role="status" aria-label="${status}"><span class="outcome"></span><p id="reason"></p></div>
   <p class="stamp">${t('Only the structure and permissions were checked. No action was performed or queued.','Проверены только структура и права. Шаги не выполнялись, предложение не отправлено.')}</p>
   <button class="alt" hidden></button>
 </div>
 <details><summary>${t('What the agent receives','Что получает агент')}</summary>
 <p>${t('Selected fields from pulse_check_interaction. A real request uses a fresh revision from pulse_interaction_catalog.','Выборка полей pulse_check_interaction. В реальном запросе нужна свежая ревизия из pulse_interaction_catalog.')}</p>
 <div id="examples"></div><p id="link"></p></details>
 <details><summary>${t('Sample prompt for an agent','Пример задания для агента')}</summary>
 <p>${t('Use aliases from your catalog. This example uses the App + site workflow.','Подставьте имена из своего каталога. В примере используется вариант «Окно и сайт».')}</p>
 <textarea readonly rows="6" aria-label="${t('Sample prompt','Текст задания')}"></textarea>
 <button class="prompt">${t('Select text','Выделить текст')}</button>
 </details>`
 const q=s=>root.querySelector(s)
 const field=q('textarea')
 field.value=prompt
 q('.prompt').onclick=()=>{field.focus();field.select()}
 const show=(i,focus=false)=>{
   const [,goal,why]=scenarios[i]
   const cases=data[i],rows=cases.flatMap(v=>v.request.actions.map(a=>[v.request.connection,a]))
   for(const b of root.querySelectorAll('[data-case]'))b.setAttribute('aria-pressed',String(+b.dataset.case===i))
   q('#aim').textContent=goal
   q('.trail').innerHTML=rows.map(([connection,alias],step)=>`<div role="listitem" class="step"><span>${step+1}</span><span>
       <strong>${meanings[alias]}</strong><small>${connection==='orders'?orders:office} · ${connection}.${alias}</small></span></div>`).join('<span class="arrow" aria-hidden="true">→</span>')
   const {valid,changes,repeatsWrite}=cases[0].response
   const result=q('.outcome')
   result.className='outcome'+(!valid?' no':changes?' warn':'')
   result.textContent=!valid?t('Blocked · no draft','Отклонено · черновика нет'):
      repeatsWrite?t('Review repeated edit','Проверьте повтор'):
      changes?t('Changes data · run disabled','Меняет данные · запуск выключен'):
      t('Read only · run disabled','Только чтение · запуск выключен')
   q('#reason').textContent=why
   q('.alt').hidden=valid&&!repeatsWrite
   q('.alt').textContent=i===2?t('Remove repeat','Убрать повтор'):i===5?t('Refresh sample catalog','Обновить учебный каталог'):t('Drop step 2','Убрать шаг 2')
   q('.alt').onclick=()=>show(i===2?1:0,true)
   const area=q('#examples')
   area.replaceChildren()
   for(const entry of cases){
     const pair=document.createElement('div')
     pair.className='payload'
     for(const key of ['request','response']){
       const el=document.createElement('div'),pre=document.createElement('pre')
       el.textContent=key==='request'?t('Arguments','Аргументы'):t('Result','Результат')
       pre.textContent=JSON.stringify(entry[key],null,2)
       el.append(pre);pair.append(el)
     }
     area.append(pair)
   }
   q('#link').textContent=i===4?
     t('Tested together with pulse_check_workflow. The first step links to the second with okTo = 1.','Оба блока вместе проверены через pulse_check_workflow. У первого шага okTo = 1 переводит выполнение ко второму.'):
     valid?t('pulse_check_workflow confirms a disabled manual draft.','pulse_check_workflow подтверждает выключенный ручной черновик.'):
     t('Nothing is passed to pulse_check_workflow.','В pulse_check_workflow ничего не передаётся.')
   if(focus)q('[data-case="'+i+'"]').focus()
 }
 for(const b of root.querySelectorAll('[data-case]'))b.onclick=()=>show(+b.dataset.case)
 show(0)
}
function markup(data,dialog){
 const toggle=dialog?`<style>
 #agent{width:auto;font-weight:650;font-size:12px;padding:0 10px;color:var(--accent)}
 #agentbox{margin:auto;box-shadow:0 12px 64px #0e234b35;color:var(--ink);background:var(--bg);
 border:1px solid var(--edge);border-radius:24px;padding:0;width:min(790px,calc(100% - 24px));max-width:100%;
 max-height:min(960px,calc(100dvh - 26px));overscroll-behavior:contain}
 #agentbox::backdrop{background:#071d3f85}
 #agentbox>div:first-child{position:sticky;top:0;padding:10px 15px;display:flex;align-items:center;justify-content:space-between;
 background:var(--bg);z-index:1}
 #agentbox>div:first-child strong{font-weight:640;color:var(--accent)}
 #agentbox>div:first-child button{width:38px;height:36px;font-size:20px}
 #agentbox #agentlesson{padding:0 18px 24px}
 @media(max-width:455px){#agent{padding:0 6px}#agentbox{width:calc(100% - 14px);border-radius:18px}#agentbox #agentlesson{padding:0 11px 16px}#agentbox>div:first-child{padding:8px 11px}#demo{display:none}}
 </style><dialog id="agentbox" aria-labelledby="sample-title">
 <div><strong id="sample-title"></strong><button id="agent-close">×</button></div><div id="agentlesson"></div></dialog>`:
  '<div id="agentlesson" style="margin-top:20px"></div>'
 return toggle+`<script>
 ;(()=>{
   const root=document.documentElement
   const target=document.getElementById('agentlesson'),box=document.getElementById('agentbox')
   const render=${renderAgentLesson.toString()}
   const data=${JSON.stringify(data).replaceAll('<','\\u003c')}
   const update=()=>target.toggleAttribute('data-dark',root.dataset.tone==='dark')
   new MutationObserver(update).observe(root,{attributes:true,attributeFilter:['data-tone']})
   update()
   if(!box){render(target,data,true);return}
   const trigger=document.getElementById('agent'),close=document.getElementById('agent-close')
   const names=()=>{
     const ru=root.lang==='ru'
     trigger.textContent=ru?'Урок':'Lesson'
     trigger.title=ru?'MCP для сохранённых действий. Для изучения интерфейса нажмите MCP в редакторе.':'MCP for saved actions. To explore controls choose MCP in the editor.'
     trigger.setAttribute('aria-label','MCP · '+trigger.title)
     close.setAttribute('aria-label',ru?'Закрыть пример':'Close the lesson')
     document.getElementById('sample-title').textContent=ru?'Airkeep · Пример MCP':'Airkeep · MCP demo'
   }
   new MutationObserver(names).observe(root,{attributes:true,attributeFilter:['lang']})
   names()
   let language
   close.onclick=()=>box.close()
   trigger.onclick=()=>{
     if(language!==root.lang){language=root.lang;render(target,data,language==='ru')}
     box.showModal();box.scrollTop=0
   }
   if(/^#(ru|en)\\/agent$/.test(location.hash))trigger.click()
 })()
 </script>`
}
function build(data=makeExamples()){
 const base=fs.readFileSync(html,'utf8')
 // Only the standalone copy opens the exercise by default. Keep the
 // full demo's original dashboard route and isolation policy intact.
 const result=base.replace('.exec(location.hash)||[]',".exec(location.hash||'#en/actions')||[]")
  .replace('<button id="lang">','<button id="agent" aria-haspopup="dialog">MCP</button><button id="lang">')
  .replace('</body>',()=>markup(data,true)+'</body>')
 assert(result.includes("location.hash||'#en/actions'")&&result.includes('id="agent"'))
 assert.equal((result.match(/id="agentlesson"/g)||[]).length,1)
 assert(!result.includes('chrome.webview'))
 assert(!result.includes('http://127.0.0.1'))
 fs.writeFileSync(out,result,'utf8')
 const panel=path.join(path.dirname(html),'Practice-panel.html')
 fs.writeFileSync(panel,markup(data,false),'utf8')
 console.log('Offline practice · six MCP examples and two validated workflow targets · '+Buffer.byteLength(result)+' bytes')
 return result
}
// Elevated build hosts must never open MCP. Use the reviewed website's
// synthetic examples and raster fixtures as data, never as executable JS.
// Rebuild both pages with the current renderer and check exact equivalence.
function bundle(verify){
 const page=fs.readFileSync(path.resolve(__dirname,'../docs/demo.html'),'utf8')
 const lesson=page.match(/^   const data=(\[\[.*\]\])$/m)
 const resource=page.match(/<script type="application\/json" id="resource">([^\n]+)<\/script>/)
 assert(lesson&&resource,'Refresh the offline demo in a non-elevated QA session')
 const data=JSON.parse(lesson[1])
 assert.equal(data.length,6)
 for(const group of data)for(const item of group){
   assert.equal(item.response.executed,false)
   assert.equal(item.response.queued,false)
 }
 if(verify)assert.deepEqual(JSON.parse(JSON.stringify(makeExamples())),data,
   'The published examples differ from the current non-elevated MCP fixture')
 const frame=JSON.parse(resource[1])
 const start=frame.lastIndexOf('{"lang":__AIRKEEP_LOCALE__,')
 const end=frame.lastIndexOf(')</script></body>')
 assert(start>0&&end>start,'Missing offline panel fixtures')
 const {tiles,pieces,bars}=JSON.parse(frame.slice(start,end).replace('__AIRKEEP_LOCALE__','null'))
 assert.equal(pieces.length,12)
 assert.equal(bars.length,144)
 require('./air-sandbox').build({tiles,pieces,samples:bars})
 assert(build(data)===page,'The website demo is out of date. Rebuild and review it before packaging.')
}
module.exports={build,out}
if(require.main===module){
 if(process.argv[2]==='--bundle')bundle(false)
 else if(process.argv[2]==='--verify')bundle(true)
 else build()
}

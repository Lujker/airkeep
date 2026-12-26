// Isolated UI experiment. This page has no bridge to Windows, MCP or Pulse.
const fs=require('node:fs'),path=require('node:path')
const {chromium}=require('playwright-core')
const {pathToFileURL}=require('node:url')
const assert=require('node:assert/strict')
const template=String.raw`<!doctype html><html lang="ru"><head><meta charset="utf-8">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; base-uri 'none'; form-action 'none'">
<meta name="viewport" content="width=device-width, initial-scale=1"><title>Pulse Lab · Уведомления Windows</title>
<style>
*{box-sizing:border-box}body{margin:0;color:#ebeff7;background:#191b20;font:14px/1.5 "Segoe UI",sans-serif;color-scheme:dark;display:grid;min-height:100vh;place-items:center}
main{width:min(980px,100%);padding:24px}header,.pair,.row,.actions{display:flex;align-items:center;gap:12px}header{justify-content:space-between;margin-bottom:22px}
header b{font-size:20px;letter-spacing:-.3px}.accent,output{color:#7ed7ff}span,p,small{color:#b6bcc7}p{margin:6px 0 15px}
.chip{display:inline-flex;font-size:12px;background:#29353e;padding:4px 11px;border-radius:20px;color:#7ed7ff}
.pair{align-items:stretch;gap:18px}.box{flex:1;background:#24262c;border:1px solid #ffffff19;border-radius:16px;min-width:0;padding:16px 21px}
h2{font-size:15px;margin:6px 0 10px}.row{justify-content:space-between;border-top:1px solid #ffffff12;padding:11px 0}
input{accent-color:#74d7fd;height:16px;width:16px}select,button{padding:7px 10px;color:#eef6fa;background:#343840;border:1px solid #ffffff20;border-radius:7px;cursor:pointer;font:inherit}
button:hover{background:#404550}button.primary{color:#102a38;background:#7ed7ff;font-weight:600}button:disabled,fieldset:disabled{opacity:.5;cursor:default}
fieldset{padding:0;border:0;margin:0}output{display:block;font-size:13px;margin:7px 0 12px}.actions{flex-wrap:wrap;gap:7px;margin:10px 0}
#frame{height:min(54vh,444px);overflow:auto;scrollbar-width:thin}article{padding:13px 10px;border-top:1px solid #ffffff14}article .row{padding:0;border:none}
article b{font-weight:600;color:#89d9ff}article p{color:#e6e9ed;margin:6px 0}article button{font-size:12px}
#empty{text-align:center;padding:80px 0;color:#a8b3c0}footer{margin-top:16px;color:#acb6c4}#clock{font-variant-numeric:tabular-nums}
@media(max-width:750px){.pair{flex-direction:column}main{padding:14px}header{flex-wrap:wrap}.row{flex-wrap:wrap}select{max-width:100%}}
</style></head>
<body><main><header><b><span class="accent">Pulse</span> &nbsp; Уведомления Windows</b><span class="chip">Макет · только вымышленные сообщения</span></header>
<div class="pair"><section class="box"><h2>Подключение</h2>
<p>Оцени работу фильтров без доступа к настоящим сообщениям. Здесь имитируется отдельный компонент для Windows.</p>
<label class="row">Установка<select id="kind"><option>Inno Setup</option><option>Portable</option><option>Подписанный компонент</option></select></label>
<label class="row">Доступ<select id="access"><option>Выключен</option><option>Разрешён</option><option>Отказ</option><option>Отозван</option></select></label>
<output id="result" aria-live="polite"></output>
<fieldset id="scope"><h2>Источники</h2>
<label class="row">Календарь<input type="checkbox" id="calendar" checked></label>
<label class="row">Почта<input type="checkbox" id="letters"></label>
<label class="row">Показывать текст в сеансе<input type="checkbox" id="text"></label>
<label class="row">Имитация блокировки экрана<input type="checkbox" id="lock"></label></fieldset>
<small>Текст недоступен агентам. Нет пересылки или хранения на диске. Отметки прочтения действуют только в этом окне.</small>
</section>
<section class="box"><div class="row" style="border:0"><b>Лента из Windows</b><span class="chip" id="count"></span></div>
<div class="actions"><button id="miss">Пропустить событие</button><button class="primary" id="sync">Сверить</button><button id="remove">Исчезло в ОС</button><button id="restart">Перезапуск</button></div>
<small id="clock"></small><div id="frame" aria-live="polite"></div></section></div>
<footer>Имитация не включает перехват системных баннеров, удаление в Windows, ответы от чужого имени или изменение разрешений.</footer></main>
<script>
const $=id=>document.getElementById(id)
let serial=3,inventory=[{id:1,app:'calendar',at:10},{id:2,app:'letters',at:11}],active=new Map(),read=new Set(),pending=false
const gate=()=>$('kind').selectedIndex===2&&$('access').selectedIndex===1&&!$('lock').checked
function reconcile(){
 const before=performance.now(),allowed=gate()
 const keep=new Map()
 if(allowed)for(const m of inventory){
   if(!$(m.app).checked||m.app==='pulse')continue
   const key=m.app+'/'+m.id+'/'+m.at
   keep.set(key,{id:m.id,app:m.app,at:m.at,key,preview:$('text').checked?(m.app==='calendar'?'Встреча команды · пятница, 15:00':'Новый комментарий к проекту'):''})
 }
 active=keep;read=new Set([...read].filter(k=>keep.has(k)))
 pending=false
 const took=performance.now()-before
 paint();return took
}
function paint(){
 const identity=$('kind').selectedIndex===2,access=$('access').selectedIndex
 $('access').disabled=!identity;$('scope').disabled=!identity||access!==1
 $('result').textContent=!identity?'В этой установке доступ к ленте Windows не подключён.':access!==1?['Доступ выключен','','Пользователь не разрешил доступ','Доступ отозван. Временная лента очищена.'][access]:$('lock').checked?'Экран заблокирован. Временные данные скрыты.':'Windows даёт доступ ко всей ленте. Pulse отбирает выбранные приложения.'
 $('count').textContent=(active.size-read.size)+' новых'
 $('clock').textContent=pending?'В макете пропущено событие. Нажмите «Сверить».':'Список сверен · '+active.size+' из '+inventory.length
 const frame=$('frame');frame.replaceChildren()
 if(!active.size){
    const empty=document.createElement('div');empty.id='empty';empty.textContent='Нет доступных сообщений';frame.append(empty);return
 }
 for(const m of [...active.values()].reverse()){
   const article=document.createElement('article')
   const info=document.createElement('div');info.className='row'
   const title=document.createElement('b');title.textContent=(read.has(m.key)?'':'● ')+(m.app==='calendar'?'Календарь':'Почта')
   const at=document.createElement('small');at.textContent=String(m.at%24).padStart(2,'0')+':00'
   const message=document.createElement('p');message.textContent=m.preview||'Текст скрыт'
   const toggle=document.createElement('button');toggle.textContent=read.has(m.key)?'Вернуть в новые':'Отметить прочитанным'
   toggle.onclick=()=>{read.has(m.key)?read.delete(m.key):read.add(m.key);paint()}
   info.append(title,at);article.append(info,message,toggle);frame.append(article)
 }
}
document.onchange=e=>{
 if(e.target.id==='kind')$('access').selectedIndex=0
 if(!gate()&&!$('lock').checked)$('text').checked=false
 reconcile()
}
$('miss').onclick=()=>{inventory.push({id:serial,app:'calendar',at:10+serial++});pending=true;paint()}
$('sync').onclick=()=>reconcile()
$('remove').onclick=()=>{inventory.pop();reconcile()}
$('restart').onclick=()=>{active.clear();read.clear();$('text').checked=false;reconcile()}
reconcile()
</script></body></html>`
;(async()=>{
 const folder=path.resolve('build/labs')
 fs.mkdirSync(folder,{recursive:true})
 const file=path.join(folder,'Windows-notifications.html')
 fs.writeFileSync(file,template)
 const browser=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
   const p=await browser.newPage({viewport:{width:1080,height:835},offline:true})
   p.setDefaultTimeout(4000)
   await p.goto(pathToFileURL(file).href)
   const select=(k,i)=>p.selectOption('#'+k,{index:i})
   const n=()=>p.locator('article').count()
   for(const kind of [0,1]){
     await select('kind',kind)
     assert.equal(await n(),0);assert.ok(await p.isDisabled('#access'))
   }
   await select('kind',2);await select('access',2);assert.equal(await n(),0)
   await select('access',1);assert.equal(await n(),1);assert.match(await p.innerText('article'),/Текст скрыт/)
   await p.click('#letters');await p.click('#text');assert.equal(await n(),2)
   await p.locator('article button').first().click();assert.match(await p.innerText('#count'),/^1 /)
   await p.click('#miss');assert.equal(await n(),2)
   await p.click('#sync');await p.click('#sync');assert.equal(await n(),3)
   await p.screenshot({path:path.join(folder,'windows-listener.png')})
   await p.click('#remove');assert.equal(await n(),2)
   await p.click('#lock');assert.equal(await n(),0)
   await p.click('#lock');await p.click('#restart')
   assert.equal(await n(),2);assert.match(await p.innerText('#count'),/^2 /)
   assert.ok(!(await p.innerText('body')).includes('Встреча'))
   const cost=await p.evaluate(()=>{
      inventory=Array.from({length:120},(_,i)=>({id:i,app:'calendar',at:i}))
      const times=Array.from({length:25},()=>reconcile()).sort((a,b)=>a-b)
      return {p95:times[23],count:active.size}
   })
   assert.equal(cost.count,120)
   await select('access',3)
   assert.equal(await n(),0)
   assert.deepEqual(await p.evaluate(()=>[active.size,read.size,localStorage.length,sessionStorage.length]),[0,0,0,0])
   console.log('Offline Windows notification model: deny, revoke, filter, repeat, sleep, re-sync and restart passed. Model-only timing (ms)',cost)
 }finally{await browser.close()}
})()

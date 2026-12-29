// Static fixture. No live Windows or Linux changes, no outbound requests.
const { chromium }=require('playwright-core')
const { pathToFileURL }=require('node:url')
const path=require('node:path')
const fs=require('node:fs')
const assert=require('node:assert/strict')
const {spawnSync}=require('node:child_process')
const screenshots=process.env.PULSE_DIAGNOSTICS
const cases=[]
let seed=411
const random=()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/4294967296}
for(let n=0;n<40;n++){
 let t=0
 const series=[]
 while(t<=900000){
   const x=random()
   series.unshift([t,x<.025?-1:Math.round(75+x*25)])
   t+=random()<.04?24000:3000
 }
 cases.push({series,threshold:70+Math.floor(random()*20),duration:[10,30,60,120][n%4],cooldown:[60,120,300,900][n%4]})
}
function nativeTests(){
 const native=spawnSync('build/widget.exe',['--test-optimization'],{input:cases.map(x=>JSON.stringify(x)+'\n').join(''),encoding:'utf8',timeout:20000})
 assert.equal(native.status,0,native.stderr)
 return native.stdout.trim().split('\n').map(line=>JSON.parse(line))
}
const truth=require.main===module?nativeTests():null
async function setup(b,lang,scale,width,height,{theme='system',version=''}={}){
 const page=await b.newPage({viewport:{width,height},deviceScaleFactor:scale,locale:lang?'ru-RU':'en-US'})
 page.setDefaultTimeout(5000)
 const errors=[]
 page.on('pageerror',e=>{errors.push(e.message);console.error(e.stack)})
 await page.addInitScript(()=>{
    window.sent=[]
    window.chrome??={}
   window.chrome.webview={postMessage:o=>sent.push(o),addEventListener:(k,cb)=>window.emit=data=>cb({data})}
 })
 await page.goto(pathToFileURL(path.resolve('src/dashboard.html')).href)
 await page.addScriptTag({path:'src/studio.js'})
 await page.addScriptTag({path:'src/toolbox.js'})
 await page.evaluate(({lang,theme,version})=>{
   window.cfg={machines:[
      {name:'Ubuntu-24.04',running:true,managed:true,keep:true,state:'Running',plan:[]},
      {name:'Debian',running:false,managed:true,hold:'manual',blocked:true,state:'Stopped',plan:[]},
      {name:'docker-desktop',running:true,managed:false,plan:[]}
    ],known:true,lang,pulse:true,widget:true,login:'On',history:[],held:[],selected:'Ubuntu-24.04',rules:[],flow:{steps:[]},logical:8}
   window.modes={active:0,previous:0,rev:7,protected:[],hotkeys:false,warn:false,autoEco:false,threshold:85,duration:60,profiles:['Original','Work','Development','Gaming','Eco','Night','Test profile with a long name'].map((name,i)=>({name,skip:[],apps:i===3,optional:i>=3,budget:i>2?2048:0,refresh:i>2?5:0,trigger:'',value:''}))}
   window.targets=[{id:'m1',kind:'machine',name:'Ubuntu-24.04',lock:true},{id:'u1',kind:'unit',parent:'m1',name:'user/demo.service',optional:true},{id:'a1',kind:'app',name:'Editor.exe'}]
   window.statusData={active:0,title:lang?'Исходный':'Original',rev:7,total:16384,free:1926,vm:3640,memory:88,cpu:24,interval:2,effective:2,regular:2,temporary:false,
    trial:{active:false,left:0,serial:8,seconds:0,profile:-1},comparison:null,
    series:Array.from({length:301},(_,i)=>{
      const ram=Math.round(65+Math.sin(i/17)*5+Math.sin(i/4)*1.6+(i>202?26:0)),cpu=Math.round(20+Math.sin(i/25)*10+Math.sin(i/3)*8+Math.pow(Math.cos(i/6),18)*28)
      return [(300-i)*3000,ram,cpu,Math.round((1-ram/100)*16384),Math.round(3010+140*Math.sin(i/15)+i*2),Math.round(302+12*Math.sin(i/17)+i*.09),71,23+Math.round(11*Math.cos(i/17)),1550+Math.round(270*Math.cos(i/10)+190*Math.sin(i/6))]
    }).filter((_,i)=>i<75||i>102),
    findings:{ram:{state:'growth',personal:true,baseline:{n:38,lo:65,hi:72},enough:true,delta:8,minutes:5,peaks:1,threshold:85},
      cpu:{state:'repeated',baseline:{n:0},peaks:3,threshold:85},vm:{state:'short',baseline:{n:11}},pulse:{state:'normal',baseline:{n:96,lo:220,hi:430},enough:true},
      system:{disk:{free:6037,total:150000},login:{wait:6800,post:3900,before:{hi:3500,n:8}}}},
    analysis:{memory:{points:273,covered:816,gaps:1,ongoing:true,sufficient:true,current:150},cpu:{ongoing:false,current:0},selfAvg:.21,selfPeak:1.75,readUs:1700,peakUs:4900,samples:273},
    details:{parts:[{count:1,ws:43,private:72,cpu:.03},{count:1,ws:26,private:41,cpu:.01},{count:6,ws:265,private:210,cpu:.19}],pulse:323,appCpu:23,commit:71,ageMs:630,service:true,installed:true,webAvailable:true,ready:true,runningKnown:true},
    top:[{name:'browser.exe',count:12,cpu:4.7,ram:3680},{name:'Editor.exe',cpu:5.7,ram:1996,count:4},{name:'Teams.exe',cpu:.3,ram:811,count:5},{name:'Explorer.exe',cpu:1.4,ram:332,count:1}],
    cpuTop:[{name:'Editor.exe',cpu:5.7,ram:1996,count:4},{name:'browser.exe',count:12,cpu:4.7,ram:3680}]}
   window.sample=(delta={})=>emit({modeStatus:{...statusData,...delta}})
   window.guest=()=>emit({linux:[{machine:'Ubuntu-24.04',procs:[{pid:300,token:'1',exe:'example',cpu:1,mem:731}],units:[]}]})
   emit({init:{theme},page:-1,config:cfg,version})
   emit({modes,targets});sample()
 },{lang,theme,version})
 const click=key=>page.locator('[data-a="'+key+'"]').first().click()
 const shot=async label=>{
   if(!screenshots)return
   fs.mkdirSync(screenshots,{recursive:true})
   await page.mouse.move(2,2)
   await page.screenshot({path:path.join(screenshots,label+(lang?'-ru':'-en')+'-'+width+'.png')})
 }
 await click('page:9')
 await page.evaluate(()=>sample())
 return {page,click,shot,errors}
}
async function verifyLayout(p){
 const issues=await p.evaluate(()=>{
   const root=document.querySelector('#main')
   const bad=[...document.querySelectorAll('.dx button,.dx .dxRow,.dx .dxStat,.dx .dxStat b,.dxGraph,.dx .dxPlan,.historyPlot')]
     .filter(x=>x.offsetWidth&&x.scrollWidth>x.clientWidth+2)
     .map(x=>[x.dataset.a||x.className,x.scrollWidth,x.clientWidth])
   if(root.scrollWidth>root.clientWidth+2)bad.push(['main',root.scrollWidth,root.clientWidth])
   if(root.innerText.match(/undefined|NaN|Infinity|−-1|null|\b-1%/))bad.push(['invalid text'])
   if(root.querySelector('path[d="undefined"]'))bad.push(['invalid icon'])
   return bad
 })
 assert.deepEqual(issues,[])
}
async function run(b,lang,scale,width,height,full){
 const {page:p,click,shot,errors}=await setup(b,lang,scale,width,height)
 const last=()=>p.evaluate(()=>sent.at(-1))
 const el=css=>p.locator(css)
 try{
  await verifyLayout(p);await shot('pc')
  assert.equal(await el('#dxScopes button').count(),3)
  assert.match(await el('#dxFindings').innerText(),/65–72%/)
  assert.match(await el('#dxFindings').innerText(),/Sustained rise|Устойчивый рост/)
  assert.match(await el('#dxFindings').innerText(),/Longer sign-in|Вход занял/)
  assert.equal(await el('#dxTable .dxRow:not(.dxCol)').count(),4)
  assert.match(await el('#dxPath path').nth(3).getAttribute('d'),/^M.+M/)
  await el('#dxGraph').focus()
  await p.keyboard.press('Home')
  const oldest=await el('#dxGraph').getAttribute('aria-valuenow')
  assert.equal(oldest,'0')
  await p.keyboard.press('ArrowRight')
  assert.equal(await el('#dxGraph').getAttribute('aria-valuenow'),'1')
  await p.keyboard.press('End')
  assert.equal(await el('#dxGraph').getAttribute('aria-valuenow'),'272')
  await p.keyboard.press('Escape')
  assert.ok(await el('#dxProbe').isHidden())
  await click('dxRange:1')
  assert.match(await el('#dxAxis').innerText(),/5/)
  await click('dxRange:2')
  await click('dxOrder:1')
  assert.equal(await el('#dxTable .dxRow:not(.dxCol)').count(),2)
  await click('dxOrder:0')
  await el('[data-a="optProcess:0"]').hover()
  await p.evaluate(()=>sample({top:statusData.top.map(x=>({...x,ram:210}))}))
  assert.match(await el('[data-a="optProcess:0"]').innerText(),/210 MiB/)
  await p.evaluate(()=>{
    window.button=document.querySelector('[data-a="optProcess:0"]')
    sample({free:3200,top:[{name:'moved.exe',cpu:12,ram:1000,count:1}]})
  })
  assert.equal(await p.evaluate(()=>button.isConnected),true)
  assert.equal(await el('[data-a="optProcess:0"]').getAttribute('data-dx-name'),'browser.exe')
  await click('optProcess:0')
  assert.equal(await el('.top input').inputValue(),'browser.exe')
  await click('page:9');await p.evaluate(()=>sample({vm:8192}))
  assert.match(await el('#dxAdvice').innerText(),/50%/)
  await verifyLayout(p);await shot('vm')
  await el('#dxAdvice [data-a="dxScope:1"]').click()
  await p.evaluate(()=>sample())
  assert.equal((await last()).diagnosticScope,1)
  await p.evaluate(()=>guest())
  await p.mouse.move(1,1);await p.evaluate(()=>sample())
  assert.match(await el('#dxTable').innerText(),/731 MiB/)
  await p.evaluate(()=>emit({linux:[{machine:'Ubuntu-24.04',brief:true,totals:{mem:764,cpu:null,count:24},uptime:860}]}))
  assert.match(await el('#dxTable').innerText(),/764 MiB/)
  assert.equal(await el('#dxTable button').first().locator(':scope > span').nth(2).innerText(),'—')
  await p.evaluate(()=>emit({linux:[{machine:'Ubuntu-24.04',brief:true,totals:{mem:891,cpu:8.2,count:24},uptime:875}]}))
  assert.match(await el('#dxTable').innerText(),/891 MiB/)
  assert.equal(await el('#dxTable button').count(),3)
  assert.equal(await el('#dxCare [data-a="jumpWSL:4:0"]').count(),1)
  assert.equal(await el('#dxCare [data-a="jumpWSL:9:2"]').count(),1)
  assert.equal(await el('#dxCare [data-a="jumpWSL:7:1"]').count(),1)
  assert.match(await el('#dxCare').innerText(),/TRIM/)
  await verifyLayout(p);await shot('wsl')
  const stops=await p.evaluate(()=>sent.filter(x=>x.cmd==='power').length)
  await p.evaluate(()=>{emit({config:{...cfg,machines:cfg.machines.map((x,i)=>i===0?{...x,blocked:true,hold:'manual'}:x)}});sample()})
  assert.match(await el('#dxAdvice').innerText(),/опрос на паузе|probes paused/)
  assert.equal(await p.evaluate(()=>sent.filter(x=>x.cmd==='power').length),stops)
  assert.equal(await el('#dxCare [data-a="jumpWSL:4:0"]').count(),0)
  await verifyLayout(p);await shot('hold')
  await p.evaluate(()=>{
    guest()
    emit({linux:[{machine:'Ubuntu-24.04',brief:true,totals:{mem:892,cpu:70,count:24},uptime:890}]})
    emit({config:cfg});sample()
  })
  assert.doesNotMatch(await el('#dxTable').innerText(),/731 MiB|89[12] MiB/)
  await p.evaluate(()=>guest())
  assert.match(await el('#dxTable').innerText(),/731 MiB/)
  await p.evaluate(()=>{sample({vm:null,details:{...statusData.details,legacy:true}})})
  assert.match(await el('#dxAdvice').innerText(),/vmmem/i)
  await p.evaluate(()=>sample())
  await click('dxScope:2')
  assert.equal((await last()).diagnosticScope,2)
  assert.match(await el('#dxTable').innerText(),/210 MiB/)
  assert.match(await el('#dxTable').innerText(),/0\.19%/)
  await verifyLayout(p);await shot('pulse')
  await click('dxRange:0')
  assert.equal(await el('#dxFacts b').last().innerText(),'21')
  await click('dxRange:2')
  assert.equal(await el('#dxFacts b').last().innerText(),'273')
  await el('#dxTiming summary').click()
  await p.evaluate(()=>sample())
  await el('#dxTiming[open]').waitFor()
  assert.match(await el('#dxTiming').innerText(),/Оптимизация|Optimizer/)
  await el('#dxTiming').scrollIntoViewIfNeeded()
  await verifyLayout(p);await shot('ui')
  if(full){
    await p.evaluate(()=>{
      const old=Date.now
      Date.now=()=>old()+301000
      try{sample();sample()}finally{Date.now=old}
    })
    assert.equal(await el('#dxTiming .dxRow:not(.dxCol)').count(),1)
  }
  await el('#dxTiming summary').click()
  await click('dxMetric:1')
  assert.match(await el('#dxAxis').innerText(),/%/)
  await click('dxMetric:2')
  assert.match(await el('#dxAxis').innerText(),/мс|ms/)
  await verifyLayout(p);await shot('cost')
  await click('dxMetric:0')
  await click('dxPlan')
  assert.ok(await el('#dxChoice').isVisible())
  await verifyLayout(p);await shot('plan')
  assert.equal(await el('#dxChoice option[value^=p]').count(),0)
  await el('#dxChoice').selectOption('s5')
  assert.match(await el('#dxPlanSummary').innerText(),/5/)
  await el('#dxMinutes').selectOption('15')
  await click('dxStart')
  assert.deepEqual(await last(),{cmd:'mode',op:'trial',active:0,rev:7,serial:8,minutes:15,index:-1,pace:5})
  assert.equal(await el('#dxRunning').isVisible(),false)
  await el('#dxChoice').selectOption('s10')
  await click('dxStart')
  assert.deepEqual(await last(),{cmd:'mode',op:'trial',active:0,rev:7,serial:8,minutes:15,index:-1,pace:10})
  await p.evaluate(()=>{
    window.trial={active:true,seconds:10,left:840,profile:-1,serial:9}
    window.comparison={elapsed:45,start:{cpu:30,free:2000,vm:821,pulse:320,appCpu:42},checks:[{actual:31,seconds:30,point:{cpu:27,free:2425,vm:730,pulse:301,appCpu:25}},{seconds:120,point:null}]}
    sample({trial,effective:10,comparison})
  })
  assert.match(await el('#dxCompare').innerText(),/\+425 MiB/)
  assert.match(await el('#dxCompare').innerText(),/−19 MiB/)
  assert.match(await el('#dxCompare').innerText(),/−0\.17/)
  assert.match(await el('#dxRunning').innerText(),/1[34]:[0-5]\d/)
  assert.ok(await el('#dxPlan').isHidden())
  await el('#dxTestAnchor,.dxTest').first().scrollIntoViewIfNeeded()
  await verifyLayout(p);await shot('trial')
  await click('pause')
  const memory=await el('[data-a="dxScope:0"] strong').innerText()
  await click('dxKeep');assert.equal((await last()).op,'keepTrial')
  await click('dxUndo')
  assert.equal((await last()).serial,9)
  assert.equal((await last()).op,'undoTrial')
  await p.evaluate(()=>{comparison.checks[1].missed=true;sample({comparison,memory:44})})
  assert.equal(await el('[data-a="dxScope:0"] strong').innerText(),memory)
  assert.equal(await el('[data-a="dxUndo"]').count(),0)
  await click('pause')
  assert.match(await el('#dxCompare').innerText(),/Пропуск|Missed/)
  assert.ok(await el('#dxRunning').isHidden())
  await click('baseline')
  assert.equal((await last()).op,'compare')
  await click('dxClear');assert.equal((await last()).op,'clearComparison')
  await p.evaluate(()=>sample())
  await click('dxScope:0')
  await click('dxRules')
  assert.ok(await el('#dxPolicy').evaluate(x=>x.open))
  await el('#cooldown').fill('240')
  await p.evaluate(()=>sample({free:1792}))
  assert.equal(await el('#cooldown').inputValue(),'240')
  assert.ok(await el('#cooldown').evaluate(x=>x===document.activeElement))
  await verifyLayout(p);await shot('policy')
  await click('modePolicy');assert.equal((await last()).data.cooldown,240)
  await click('dxReset');assert.equal(await el('#cooldown').inputValue(),'900')
  if(full)await crossCheck(p)
  await p.evaluate(()=>sample({memory:70,cpu:-1,analysis:{}}))
  assert.match(await el('#dxAdvice').innerText(),/Ожидаем данные CPU|Waiting for CPU/)
  await p.evaluate(()=>sample({memory:70,cpu:91,analysis:{cpu:{current:35}},cpuTop:[{name:'<img src=x>'+('W'.repeat(80)),cpu:76}]}))
  assert.match(await el('#dxAdvice').innerText(),/76%/)
  assert.equal(await el('#dxAdvice img').count(),0)
  await verifyLayout(p)
  await p.evaluate(()=>sample({free:null,cpu:-1,memory:-1,vm:null,details:{ready:false,partial:true,webAvailable:false,parts:[],ageMs:null},top:[],cpuTop:[],series:[],analysis:{}}))
  assert.ok(await el('[data-a="baseline"]').isDisabled())
  await click('dxScope:2');await verifyLayout(p)
  await p.evaluate(()=>sample({details:{...statusData.details,sessions:1,pulse:588,parts:[
    ...statusData.details.parts,{count:5,private:265,ws:240,cpu:1.75}]}}))
  assert.match(await el('#dxTable').innerText(),/Automation browser|Браузер сценариев/)
  assert.match(await el('#dxTable').innerText(),/265/)
  await verifyLayout(p)
  await p.evaluate(()=>sample())
  assert.doesNotMatch(await el('#dxTable').innerText(),/Automation browser|Браузер сценариев/)
  await click('insight:1')
  await p.evaluate(()=>{
   window.historyData={enabled:true,now:1200,samples:[[1085,23,97,731,2050,'Work','Editor.exe',1030,'Sync.exe',21],[1086,93,78,830,76,'Work','Editor.exe',840,'Sync.exe',68],[1090,2,54,null,null,'Work','Editor.exe',611,'Sync.exe',0]]}
   emit({timeline:historyData})
  })
  await click('insightRange:1')
  assert.match(await el('.peakDetail').innerText(),/97%/)
  await click('insightMetric:1')
  assert.match(await el('.peakDetail').innerText(),/93%/)
  await click('insightMetric:2')
  assert.match(await el('.peakDetail').innerText(),/830 MiB/)
  await click('insightMetric:3')
  assert.match(await el('.peakDetail').innerText(),/2 MiB\/s/)
  await el('.historyPlot g').first().focus();await p.keyboard.press('Enter')
  assert.equal(await el('.historyPlot g[aria-pressed=true]').count(),1)
  await verifyLayout(p)
  await p.evaluate(()=>emit({timeline:{...historyData,samples:Array.from({length:60},(_,i)=>[1141+i,i+5,Math.round(71+13*Math.cos(i/6)),1500+i*5,1000+i*25,'Work','Editor.exe',1030,'Sync.exe',i])}}))
  await click('insightRange:0');await click('insightMetric:0')
  assert.equal(await el('.historyPlot g').count(),60)
  await shot('history');await verifyLayout(p)
  await p.evaluate(()=>emit({timeline:{...historyData,samples:[[1195,12,70,null,null,'Work','Editor.exe',611,'Sync.exe',0]]}}))
  await click('insightMetric:3')
  assert.ok(await el('.historyPlot .dxEmpty').isVisible())
  assert.deepEqual(errors,[])
 }finally{await p.close()}
}
async function scenarioDraft(b,lang){
 const {page:p,click,shot,errors}=await setup(b,lang,1,1180,800)
 try{
   await click('dxPlan')
   await p.selectOption('#dxChoice',lang?'s10':'s5')
   await p.selectOption('#dxMinutes','15')
   await click('dxDraft')
   await p.evaluate(()=>emit({studio:{token:5},canRestore:true}))
   const root=p.locator('#pulse-studio'),act=a=>root.locator('[data-a="'+a+'"]').click()
   await root.locator('.testRoute summary').click()
   await root.locator('[data-sample-ram]').fill('89')
   await root.locator('[data-preview-route]').click()
   const proposal=await p.evaluate(()=>sent.findLast(j=>j.cmd==='forecast'))
   assert.ok(proposal?.rule?.graph?.length===5,JSON.stringify(proposal))
   const graph=proposal.rule.graph
   assert.equal(proposal.rule.on,false)
   assert.equal(graph[3].kind,'tune')
   assert.equal(graph[3].tune,'pace');assert.equal(graph[3].level,lang?10:5)
   assert.equal(graph[3].minutes,15)
   assert.equal(graph[2].failTo,4)
   assert.ok(!await p.evaluate(()=>sent.some(j=>['runManual','studio','mode','power'].includes(j.cmd))))
   assert.equal(proposal.options.memory,89)
   const deliver=(id,result)=>p.evaluate(({id,result})=>emit({forecast:{id,valid:true,result}}),{id,result})
   // A reply without the non-execution guarantee must not populate the inspector.
   await deliver(proposal.id,{trace:[['1','ok',0]],variables:{used:89}})
   assert.equal(await root.locator('.debugNow').count(),0)
   assert.match(await root.locator('[data-forecast]').innerText(),/Расчёт недоступен|Cannot simulate/)
   await root.locator('[data-preview-route]').click()
   const fresh=await p.evaluate(()=>sent.findLast(j=>j.cmd==='forecast'))
   assert.notEqual(fresh.id,proposal.id)
   const simulated=process.env.PULSE_VALIDATE
      ?require('./air-forecast').forecast(fresh.rule,fresh.options,true)
      :{executed:false,ok:true,trace:[['1','ok',0],['2','ok',1],['3','yes',1],['4','assumed',1]],seconds:1,
        frames:[{values:{used:89}},{values:{used:89}},{values:{used:89}},{values:{used:89}}]}
   assert.equal(simulated.frames[0].values.used,89)
   assert.equal(simulated.trace.at(-1)[0],'4')
   simulated.frames[0].values.apiSecret=34567
   await deliver(fresh.id,simulated)
   const result=await root.locator('.testRoute').innerText()
   assert.match(result,/used = 89/)
   assert.ok(!result.includes('34567'))
   assert.ok(parseInt(await root.locator('output').first().textContent())>70)
   await shot('scenario-draft')
   await root.locator('[data-k=trigger]').selectOption({value:'Системное событие'})
   await root.locator('[data-k=watchType]').selectOption('free')
   await root.locator('[data-k=watchValue]').fill('900')
   await root.locator('[data-k=watchValue]').blur()
   await act('apply')
   const saved=await p.evaluate(()=>sent.findLast(j=>j.cmd==='studio'))
   assert.equal(saved.rules.at(-1).on,false)
   assert.deepEqual(saved.rules.at(-1).watch,{kind:'free',subject:'',value:900})
   if(process.env.PULSE_VALIDATE){
      for(const rule of [proposal.rule,saved.rules.at(-1)]){
         const proc=spawnSync(process.env.PULSE_WIDGET||'build/widget.exe',['--validate-workflow'],{input:JSON.stringify(rule)+'\n',windowsHide:true})
         assert.equal(proc.status,0,JSON.stringify(rule))
      }
   }
   await p.evaluate(()=>emit({studioResult:false}));await act('revert')
   await act('versions')
   assert.ok(await p.evaluate(()=>sent.some(x=>x.cmd==='studioHistory')))
   await p.evaluate(()=>emit({studioHistory:{token:5,rows:[{revision:3,date:'Sample',queue:[],rules:[{op:'change',n:1,fields:['t','graph']}]}]}}))
   assert.match(await root.locator('.edition').innerText(),/Sample/)
   await act('edition')
   assert.equal(await p.evaluate(()=>sent.at(-1).edition),3)
   assert.deepEqual(errors,[])
 }finally{await p.close()}
}
async function crossCheck(p){
 const preview=await p.evaluate(cases=>{
    const f=id=>document.getElementById(id)
    return cases.map(({threshold,duration,cooldown,series})=>{
      f('threshold').value=threshold;f('duration').value=duration;f('cooldown').value=cooldown
      sample({series})
      const {episodes,eligible,gaps,longest}=document.querySelector('#policyPreview [data-episodes]').dataset
      return [+episodes,+eligible,+gaps,+longest]
    })
 },cases)
 assert.deepEqual(preview,truth.map(r=>[r.episodes,r.eligible,r.gaps,r.longest]))
}
module.exports={setup,verifyLayout}
if(require.main===module)(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
   for(const language of [1,0])await scenarioDraft(b,language)
   for(const [lang,scale,width,height,full] of [[1,1,1080,818,true],[0,1.5,790,680,false],[1,1.25,860,700,false],[0,1,1600,930,false]])await run(b,lang,scale,width,height,full)
   console.log('Diagnostics RU/EN 100–150%, stable focus, four metrics, 40 native forecasts, trials, gaps and missing data passed')
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})

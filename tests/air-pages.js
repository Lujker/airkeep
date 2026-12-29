// Rebuild the screenshots from the actual UI and fictional inputs only.
// Captures stay in build until reviewed. No local inventory or installer calls.
const fs=require('node:fs')
const path=require('node:path')
const assert=require('node:assert/strict')
const {open,load}=require('./air-fixture')
const out=path.resolve('build/site-assets')
fs.mkdirSync(out,{recursive:true})
const contrastSamples={},accessSamples={}
const version=fs.readFileSync('src/version.h','utf8').match(/PULSE_VERSION "(.*?)"/)[1]
function populate({version,lang,reading}){
 const note=name=>({kind:'note',name,origin:'',args:'',on:true,skip:false,machine:'',delay:0,limit:50,gate:'time',timeout:90})
 const graph=(name,t,time)=>({name,t,a:2,c:0,script:0,windows:true,machine:'',unit:'',limit:85,time,on:true,next:-1,v:1,graph:[note(name)]})
 const units=['web','nginx','ssh','cron','postgresql','dbus','systemd-resolved','timesyncd','logrotate'].map((u,i)=>({
    id:(i?'system/':'user/')+u+'.service',state:'active',start:'enabled'}))
 const guest=cfg.machines[0]
 Object.assign(guest,{disk:{location:'D:\\Linux\\Ubuntu',vhdMB:38212,freeMB:280120},delay:15,recover:true,revision:'demo',holding:true,
    plan:[units[0],units[1],units[4]].map(({id})=>({id,optional:false}))})
 cfg.machines[1].disk={vhdMB:6139}
 cfg.machines[1].start=false
 cfg.machines[2].disk={vhdMB:11600}
 cfg.rules=[graph(lang?'Отчёт за день':'Daily report',1,'18:30'),graph(lang?'Сборка':'Build',0,'09:00')]
 emit({config:cfg,version,center:{items:[],feeds:[]}})
 // Render fictional application thumbnails, never copy thumbnails from
 // the test computer. Keep the documented compatibility filename for Airkeep.
 const samples=[['Browser','browser','B','#b74066'],['Code Editor','edit','E','#1455ac'],['Studio','studio','S','#5e548f'],
   ['File Explorer','explorer','F','#bc7111'],['Terminal','terminal','>_','#1c3141'],['Airkeep','WslPulse','A','#0869d2'],
   ['Player','player','P','#008571'],['Photos','photos','P','#9761cb'],['Notes','notes','N','#99701f'],['Mail','mail','M','#006acb']]
 const canvas=document.createElement('canvas')
 canvas.width=canvas.height=48
 const ctx=canvas.getContext('2d')
 const icons={}
 metrics.rows.forEach((r,i)=>{
   if(!i||i>samples.length)return
   const [name,exe,mark,color]=samples[i-1]
   r.name=name;r.exe=exe+'.exe';r.path='C:\\Programs\\'+r.exe
   r.disk=i%3?i*.03:null;r.net=i===1?0.39:null
   ctx.clearRect(0,0,48,48)
   if(name==='Airkeep'){
     ctx.lineWidth=9;ctx.lineCap='round'
     for(const [x,tone] of [[40,'#0668ed'],[8,'#00adff']]){
       ctx.strokeStyle=tone;ctx.beginPath();ctx.moveTo(x,38);ctx.lineTo(24,10);ctx.stroke()
     }
   }else{
     ctx.fillStyle=color;ctx.beginPath();ctx.roundRect(0,0,48,48,13);ctx.fill()
     ctx.fillStyle='white';ctx.font='bold 29px Segoe UI';ctx.textAlign='center';ctx.fillText(mark,24,34)
   }
   icons[r.path]=canvas.toDataURL('image/png').split(',')[1]
 })
 let atSample=new Date(2026,11,18,14,25).getTime()
 window.Date=class FixtureDate extends Date{
   constructor(...args){super(...(args.length?args:[atSample]))}
   static now(){return atSample}
 }
 Object.assign(metrics,{icons,logical:12,vmGB:2.58,leaders:[{key:'mem',count:3,exe:'browser.exe',value:1840},{key:'cpu',count:5,exe:'edit.exe',value:8.3}]})
 if(reading)Object.assign(metrics,reading(0))
 for(let j=0;j<61;j++){
  atSample+=5000
  const bump=(k,d)=>Math.exp(-((j-k)**2/d))
  const mix=(k,d=1)=>d*(.55+Math.sin(j*k)*.28+Math.cos(j*.41+k)*.14)
  emit({metrics:{...metrics,vmGB:2.33+j/240,cpu:12+mix(.91,10)+31*bump(20,28)+53*bump(46,78)+mix(2.2,8),
        memory:9.1+mix(.4,.42)+.55*bump(21,118)+.42*bump(52,62),
        disk:mix(1.8,3)+15*bump(7,7)+22*bump(34,11)+14*bump(48,18),
        down:1.8+mix(1.8,1.3)+5.8*bump(19,11)+6.1*bump(44,12),
        gpu:9+mix(.9,8)+35*bump(36,70)+18*bump(10,15),...reading?.((60-j)*5)}})
 }
 for(let j=0;j<32;j++){
  const cpu=+(4+3.5*Math.sin(j*.33)+j/6).toFixed(1)
  emit({linux:[{machine:guest.name,kernel:['6.6.87'],ip:['192.0.2.10'],uptime:15220+j,bytes:1400*j+(j%3)*250,
       usedMB:28950,totalMB:1048576,units,procs:[{pid:44,ppid:1,user:'demo',exe:'node',token:'A',cpu,mem:690+j*12},
       {pid:80,ppid:1,user:'demo',exe:'postgres',token:'B',cpu:1.1,mem:355},{pid:91,ppid:44,user:'demo',exe:'nginx',token:'C',mem:123,cpu:.35}]}]})
 }
 emit({metrics})
 window.advanceSeconds=n=>atSample+=n*1000
 const at=Date.now()
 const rows=[
   {id:1,e:[at-60000,8,7,'','',1],by:'Studio',title:lang?'Показать отчёт?':'Show the report?',text:lang?'Проверка завершена. Какой период сравнить?':'Checks complete. Which time range should we compare?',question:true,read:false},
   {id:2,e:[at-180000,8,7,'','',1],by:'Build',title:lang?'Сборка приложения':'Building the app',text:lang?'Проверяем интерфейс':'Checking the interface',read:false,progress:73},
   {id:3,e:[at-260000,3,2,'nginx','Ubuntu-24.04',3],back:at,read:false},
   {id:4,e:[at-320000,5,6,'','',1],read:true},
 ].map(x=>({first:x.e[0],later:0,pin:false,...x}))
 for(const [i,n] of rows.slice(0,2).entries()){
   const project=['Canvas','Build'][i]
   Object.assign(n,{project,thread:'Checks',client:'user'+i,by:n.by+' / '+project+' · Checks',cursor:n.id,urgent:i===0})
 }
 window.feed={revision:1,open:false,unread:3,waiting:1,rows,prefs:{quiet:false,scheduled:false,private:false,keep:7,start:1320,end:420,routes:[1,1,1,1,2,2,2,1,1]}}
 emit({mail:feed})
}
// Additional help illustrations use the language of the native sample.
async function guideCapture(b,lang,theme,shot,width,height){
 const {p,errors,click,emit}=await load(b,{lang,width,height,theme,version})
 try{
  await p.evaluate(populate,{version,lang})
  await click('page:1')
  await p.evaluate(()=>{
    emit({metrics})
    const update=rows=>emit({metrics:{...metrics,rows}})
    const sample=metrics.rows.slice()
    advanceSeconds(2)
    update(sample.slice(0,7))
    advanceSeconds(3)
    update(sample.slice(0,10))
    advanceSeconds(6)
    emit({processActivity:{op:'priority',stage:'accepted',items:[{id:'p101-0',pid:101,machine:''}]}})
    advanceSeconds(9)
    update(sample.slice(0,9))
    advanceSeconds(3)
    update(sample.slice(0,10))
    advanceSeconds(2)
    update(sample.slice(0,8))
    advanceSeconds(9)
    emit({processActivity:{op:'priority',stage:'accepted',items:[{id:'p103-0',pid:103,machine:''}]}})
    advanceSeconds(6)
    update(sample.slice(0,9))
  })
  await click('peOpen')
  assert.ok(await p.locator('#peRows [data-event]').count()>=6)
  await shot(p,'events')
  await p.keyboard.press('Escape')
  await click('page:2')
  await click('sub:4')
  await p.evaluate(()=>{
    const machine=cfg.machines[0].name
    window.workspaceSample=(op,data)=>emit({workspace:{op,machine,data}})
    workspaceSample('disk',{folder:'/',directories:[
       ['/',28950,'root','drwxr-xr-x'],['/home',18120,'root','drwxr-xr-x'],['/usr',6730,'root','drwxr-xr-x'],
       ['/var',2700,'root','drwxr-xr-x'],['/opt',1400,'root','drwxr-xr-x'],['/home/demo',18120,'demo','drwxr-x---'],
       ['/home/demo/projects',14720,'demo','drwxr-xr-x'],['/home/demo/archive',3400,'demo','drwxr-x---'],
       ['/home/demo/projects/client',8850,'demo','drwxr-xr-x'],['/home/demo/projects/server',5870,'demo','drwxr-xr-x']]})
  })
  for(const [sub,next] of [[1,'/home/demo'],[5,'/home/demo/projects'],[6,'/home/demo/projects/client']])
    if(!await p.locator('[data-folder="'+next+'"]').count())await click('labFolder:'+sub)
  await p.locator('[data-folder="/home/demo/projects/client"]').waitFor()
  await shot(p,'explorer')
  await click('page:4')
  await click('category:3')
  const {execFileSync}=require('node:child_process')
  const native=JSON.parse(execFileSync(process.env.PULSE_WIDGET||'build/widget.exe',['--test-bar'],{maxBuffer:8<<20,windowsHide:true}))
  const tiles=native.tiles[lang]
  const bar={order:[0,1,2],screens:[{width:1920,height:1040,primary:true}],density:1,upper:false,screen:0,apps:true,enabled:true,conflict:false,shortcut:true}
  await p.evaluate(bar=>emit({config:{...cfg,layout:{bar,mask:63,preview:true,tiles:['CPU','Memory','Disk','Network','GPU','WSL'].map(name=>({name,enabled:true}))}}}),bar)
  await emit({tileImages:tiles})
  await p.locator('#sampleStrip img').evaluate(el=>el.decode())
  await p.locator('#akIsleSample').scrollIntoViewIfNeeded()
  await p.locator('#akIsleSample img').evaluateAll(a=>Promise.all(a.map(el=>el.decode())))
  await shot(p,'quickbar')
  await click('category:1')
  await p.locator('[data-switch="idleView"]').click()
  assert.equal(await p.locator('[data-field=idleMinutes]').inputValue(),'1')
  await emit({cadenceCosts:[null,null,null,null,{cpu:.07,private:104,working:65,n:14},{cpu:.42,private:350,working:391,n:24},null,null]})
  await shot(p,'monitor')
  assert.deepEqual(errors,[])
 }finally{await p.close()}
}
async function capture(b,lang,theme){
 const width=1260,height=842
 const suffix='-'+theme+(lang?'-ru':'')
 const shot=async(p,name)=>{
   await p.mouse.move(1,1)
   await p.waitForTimeout(180)
   const issues=await p.evaluate(()=>{
     const el=document.querySelector('#main')
     return {overflow:el.scrollWidth>el.clientWidth+2,error:document.body.innerText.match(/\b(?:undefined|NaN|Infinity)\b/)?.[0]||''}
   })
   assert.deepEqual(issues,{overflow:false,error:''},name+JSON.stringify(issues))
   await p.screenshot({path:path.join(out,'airkeep-'+name+suffix+'.png'),animations:'disabled'})
   if(process.argv.includes('--accessibility')){
     const a=await require('./air-access').access(p)
     accessSamples[name+suffix]=a
     console.log(name+suffix,a.count,'controls, unnamed',a.missing.length)
     assert.equal(a.language,lang?'ru':'en')
   }
   if(process.argv.includes('--contrast')){
     const sample=await require('./air-contrast').measure(p)
     contrastSamples[name+suffix]=sample
     console.log(name+suffix,sample.count,'readings, minimum',sample.min.toFixed(2),'under 4.5',sample.bad.length)
   }
 }
 if((theme==='dark')===!!lang)await guideCapture(b,lang,theme,shot,width,height)
 if(process.argv.includes('--guides'))return
 const {p,errors,click,emit}=await load(b,{lang,width,height,theme,version})
 try{
  await p.evaluate(populate,{version,lang})
  const comparison=await p.locator('[data-widget="delta"]').innerText()
  assert.match(comparison,/WSL 2[\s\S]*\+256 MB/,comparison)
  await shot(p,'overview')
  await click('page:2')
  await shot(p,'wsl')
  await click('page:1')
  await p.evaluate(()=>emit({metrics}))
  await shot(p,'resources')
  await click('page:3')
  await emit({studio:{}})
  const board=p.locator('#pulse-studio')
  // Sibling links can cross an entire column of environments. Their
  // path must stay clear when the compact layout has multiple rows.
  const collisions=await board.evaluate(node=>{
   const root=node.shadowRoot||node
   const cards=Array.from(root.querySelectorAll('[data-node]')).filter(n=>['Ubuntu-24.04','docker-desktop','Debian'].some(x=>n.querySelector('[data-move]')?.textContent.includes(x)))
   const strokes=Array.from(root.querySelectorAll('path[data-edge]')).filter(n=>n.dataset.edge!=='1-20')
   let hits=0
   for(const edge of strokes){
     const matrix=edge.getScreenCTM(),len=edge.getTotalLength()
     for(let n=0;n<=120;n++){
       const pt=edge.getPointAtLength(len*n/120).matrixTransform(matrix)
       if(cards.some(el=>{const r=el.getBoundingClientRect()
         return pt.x>r.left+1&&pt.x<r.right-1&&pt.y>r.top+1&&pt.y<r.bottom-1}))hits++
     }
   }
   return {hits,strokes:strokes.length,cards:cards.length}
  })
  assert.deepEqual(collisions,{hits:0,strokes:1,cards:3})
  await board.locator('[data-line="1-20"]').first().click()
  await board.locator('[data-link=delay]').waitFor()
  await shot(p,'board')
  // Only training content goes into public screenshots. Never open a site,
  // query a real window or read a connection from a local profile.
  await p.evaluate(()=>{window.airGuideSample=true})
  await p.addScriptTag({path:'src/director.js'})
  await board.locator('.tools [data-guide="new"]').click()
  const guide=p.locator('#actionGuide')
  const go=name=>guide.locator('[data-g="'+name+'"]').first().click()
  if(theme==='dark')await go('mode:desktop')
  await go('demo')
  await go('preset')
  await go('check')
  await guide.locator('.proof').waitFor()
  await p.evaluate(()=>document.activeElement?.shadowRoot?.activeElement?.blur())
  await shot(p,'actions')
  await go('close')
  assert.equal(await guide.count(),0)
  assert.equal(await p.evaluate(()=>sent.some(s=>s.cmd==='guide')),false)
  await click('page:9')
  await click('insight:3')
  await click('disk:scan')
  await emit({housekeeping:{op:'scan',count:238,ignored:3,root:'C:\\Data\\Temp',token:'A1',rows:[
    [1,'update-cache.tmp',121020416],[2,'render-12.tmp',8423168],[3,'setup-previous.log',85012],[4,'install.log',4092]
   ].map(([id,name,bytes])=>({id,name,bytes,kind:name.split('.').at(-1),modified:Date.UTC(2026,1,id+10)}))}})
  await click('disk:select')
  await click('disk:pick:2')
  await shot(p,'cleanup')
  await click('page:0')
  await p.evaluate(()=>emit({mail:{...feed,open:true}}))
  await p.locator('#wpMail #term').waitFor()
  await shot(p,'inbox')
  assert.deepEqual(errors,[])
 }finally{await p.close()}
 const {setup}=require('./diagnostics')
 const {page:q,errors:faults}=await setup(b,lang,1,width,height,{theme,version})
 try{
   await shot(q,'diagnostics')
   assert.deepEqual(faults,[])
 }finally{await q.close()}
 console.log('Clean gallery',theme,lang)
}
module.exports={populate}
if(require.main===module)(async()=>{
 const b=await open()
 try{
   for(let lang of [1,0])for(const theme of ['dark','light'])await capture(b,lang,theme)
 }finally{
   await b.close()
   const controls=Object.values(accessSamples)
   if(controls.length)fs.writeFileSync(path.join(out,'controls.json'),JSON.stringify(accessSamples))
   const measurements=Object.values(contrastSamples)
   if(measurements.length){
     fs.writeFileSync(path.join(out,'contrast.json'),JSON.stringify(contrastSamples))
     assert.ok(measurements.every(g=>!g.bad.length),'Review build/site-assets/contrast.json')
   }
   assert.ok(controls.every(g=>!g.missing.length),'Review build/site-assets/controls.json')
 }
})().catch(e=>{console.error(e);process.exitCode=1})

// Relative lab measurements. Heap is JS plus backing stores, not private process memory.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const fs=require('node:fs')
const {execFileSync}=require('node:child_process')
const root=path.join(__dirname,'..'),dir=path.join(root,'build/desktop-lab')
execFileSync(process.execPath,[path.join(root,'tools/desktop-lab.js')])
function quantile(a,p){return +a.slice().sort((x,y)=>x-y)[Math.ceil(a.length*p)-1].toFixed(3)}
async function sample(b,layout,round){
 const p=await b.newPage({offline:true,viewport:{width:1440,height:900}})
 const errors=[]
 p.on('pageerror',err=>errors.push(err.message))
 const session=await p.context().newCDPSession(p)
 const result={layout,round}
 async function heap(){
  await session.send('HeapProfiler.collectGarbage')
  const h=await session.send('Runtime.getHeapUsage')
  return Math.round((h.usedSize+h.backingStorageSize)/1024)
 }
 try{
  await p.goto(pathToFileURL(path.join(dir,'Pulse-Desktop-RU.html')).href)
  const openCount=20
  result.setup=await p.evaluate(target=>{
   S.cfg.layout=target;S.cfg.crowd=true
   drawUI()
   void document.body.offsetHeight
   return performance.getEntriesByType('navigation')[0].domContentLoadedEventEnd
  },layout)
  result.first=await p.evaluate(()=>{
   const t=performance.now()
   popup('visits',$('#middle button'));void el('floater').offsetHeight
   const elapsed=performance.now()-t
   dismiss()
   return elapsed
  })
  result.times=[]
  for(let batch=0;batch<6;batch++){
   const tick=await p.evaluate(async count=>{
    S.group='editor'
    const times=[]
    for(let i=0;i<count;i++){
     if(!(i%5))await new Promise(r=>requestAnimationFrame(r))
     const k=['visits','settings','launch','windows','guests'][i%5]
     const a=$(['#middle button','.sysBtn','.startBtn','.app[data-app=editor]','.guestStat'][i%5])
     const t=performance.now()
     popup(k,a)
     void el('floater').offsetHeight
     times.push(performance.now()-t)
     dismiss()
    }
    return times
   },openCount)
   if(batch===0)result.warm=await heap()
   else result.times.push(...tick)
  }
  result.after=await heap()
  result.idle=await p.evaluate(async()=>{
    await new Promise(r=>setTimeout(r,220))
    let changed=0
    const m=new MutationObserver(records=>changed+=records.length)
    m.observe(document.body,{attributes:true,childList:true,subtree:true,characterData:true})
    await new Promise(r=>setTimeout(r,500))
    m.disconnect()
    return [changed,document.getAnimations().length,el('floater').childElementCount]
  })
  assert.deepEqual(result.idle,[0,0,0])
  assert.deepEqual(errors,[])
  return result
 }finally{await p.close()}
}
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 const out=[],summary={}
 const types=['Islands','Classic','Minimal']
 try{
  for(let i=0;i<5;i++)for(let j=0;j<3;j++)out.push(await sample(b,types[(i+j)%3],i))
  for(const name of types){
   const rows=out.filter(r=>r.layout===name)
   const median=k=>quantile(rows.map(r=>r[k]),.5)
   const times=rows.flatMap(r=>r.times)
   summary[name]={runs:rows.length,popups:times.length,domReadyMs:median('setup'),firstPopupMs:median('first'),p50Ms:quantile(times,.5),p95Ms:quantile(times,.95),warmKiB:median('warm'),afterKiB:median('after')}
  }
  fs.writeFileSync(path.join(dir,'Desktop-benchmark.json'),JSON.stringify({environment:'Offline Edge, 1440 × 900. JavaScript and layout only. No shell process or native probes.',summary,out},null,2))
  console.table(summary)
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})

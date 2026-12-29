// Opt-in Windows benchmark. Use disposable Edge processes only. No shell helper is started.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const fs=require('node:fs')
const {execFileSync,spawn}=require('node:child_process')
const os=require('node:os')
const {createInterface}=require('node:readline')
const {once}=require('node:events')
const root=path.join(__dirname,'..'),dir=path.join(root,'build/desktop-lab')
execFileSync(process.execPath,[path.join(root,'tools/desktop-lab.js')])
const reference=path.join(root,'build/bench145/baseline.html')
const current=path.join(dir,'Airkeep-Desktop-RU.html')
const meter=path.join(root,'build/lab-meter.exe')
assert.ok(fs.existsSync(meter),'Compile tests/lab-meter.cpp as build/lab-meter.exe')
const paired=process.argv.includes('--paired'),quick=process.argv.includes('--quick')
if(paired)assert.ok(fs.existsSync(reference),'Missing local lab reference in build/bench145')
const elapsed=ms=>new Promise(r=>setTimeout(r,ms))
const pct=(items,k=.5)=>items.length?+items.slice().sort((a,b)=>a-b)[Math.ceil(k*items.length)-1].toFixed(3):null
const round=n=>+n.toFixed(3)
const names=['warmup','idle','motion','search','second','returned']
async function run(candidate,index,processMeter){
 const errors=[]
 const before=performance.now()
 const b=await chromium.launch({channel:'msedge',headless:true})
 const session=await b.newBrowserCDPSession()
 const source=pathToFileURL(candidate?current:reference).href
 const record={lab:candidate?'current':'first',round:index,launch:round(performance.now()-before)}
 async function open(w,h){
  const p=await b.newPage({offline:true,viewport:{width:w,height:h}})
  p.on('pageerror',err=>errors.push(err.message))
  p.on('request',req=>{if(!req.url().startsWith('file://'))errors.push('unexpected request')})
  await p.goto(source)
  await p.waitForSelector('#dock')
  return p
 }
 async function collect(){
  const {processInfo}=await session.send('SystemInfo.getProcessInfo')
  const ids=processInfo.filter(t=>t.id>0).map(t=>t.id).sort((a,b)=>a-b)
  const cpu=processInfo.reduce((sum,t)=>sum+t.cpuTime,0)
  const ts=performance.now()
  const [count,bytes,working,gpu]=await processMeter(ids)
  assert.ok(count>=2)
  return {ts,cpu,count,bytes,working,gpu,ids:ids.join(','),partial:count!==ids.length}
 }
 async function cost(name,fn){
  const a=await collect()
  await fn()
  const z=await collect()
  const partial=a.ids!==z.ids||a.cpu>z.cpu
  record[name]={processes:z.count,partialMemory:z.partial,seconds:round((z.ts-a.ts)/1000),partial,
   cpuPct:partial?null:round((z.cpu-a.cpu)*100000/os.cpus().length/(z.ts-a.ts)),
   privateMiB:round(z.bytes/1048576),workingMiB:round(z.working/1048576),engine:z.gpu<0?null:z.gpu}
 }
 try{
  const p=await open(1440,900)
  record.setup=await p.evaluate(()=>performance.getEntriesByType('navigation')[0].domContentLoadedEventEnd)
  record.first=await p.evaluate(()=>{
   const t=performance.now()
   popup('visits',$('#middle button'));void el('floater').offsetHeight
   const elapsed=performance.now()-t
   dismiss()
   return elapsed
  })
  // Edge has finite-lived startup utilities. Include their first interval
  // separately and measure steady idle after they have left the process set.
  await elapsed(800)
  await cost('warmup',()=>elapsed(quick?500:2700))
  await elapsed(quick?120:8500)
  await cost('idle',()=>elapsed(quick?550:2900))
  await cost('motion',async()=>{
   record.motionMs=await p.evaluate(async count=>{
    const values=[]
    for(let i=0;i<count;i++){
     const source=i%2?$('.sysBtn'):$('#middle button')
     const t=performance.now()
     popup(i%2?'settings':'visits',source)
     void el('floater').offsetHeight
     values.push(performance.now()-t)
     await new Promise(r=>setTimeout(r,180))
     dismiss()
    }
    return values
   },quick?6:20)
  })
  await p.keyboard.press('Control+k')
  await cost('search',async()=>{
   record.lookups=await p.evaluate(async count=>{
    const result=[],n=el('query')
    for(let i=0;i<count;i++){
     const queries=['WSL','Ubuntu','Debian','CPU','nginx','Память','Agent','Airkeep']
     const t=performance.now()
     n.value=queries[i%queries.length]
     n.dispatchEvent(new Event('input',{bubbles:true}))
     void el('hits').offsetHeight
     result.push(performance.now()-t)
     await new Promise(r=>setTimeout(r,40))
    }
    return result
   },quick?12:60)
  })
  await p.keyboard.press('Escape')
  const secondary=await open(1024,640)
  await elapsed(420)
  await cost('second',()=>elapsed(quick?250:2300))
  await secondary.close()
  await elapsed(420)
  await cost('returned',()=>elapsed(quick?250:1750))
  assert.deepEqual(errors,[])
  return record
 }finally{await b.close()}
}
async function main(){
 const m=spawn(meter,[],{windowsHide:true,stdio:['pipe','pipe','inherit']})
 const buf=createInterface({input:m.stdout})
 const read=async ids=>{
  const response=once(buf,'line',{signal:AbortSignal.timeout(10000)})
  m.stdin.write(ids.join(' ')+'\n')
  return (await response)[0].split(' ').map(Number)
 }
 const out=[],summary=[]
 try{
  for(let i=0;i<(quick?1:5);i++){
   for(const candidate of paired?(i%2?[true,false]:[false,true]):[true]){
    const record=await run(candidate,i,read)
    out.push(record)
    console.log(record.lab,i+1,record.idle.cpuPct,record.idle.privateMiB,record.motion.engine)
   }
  }
 }finally{
  buf.close()
  const exit=once(m,'exit')
  m.stdin.end()
  await exit
 }
 for(const lab of new Set(out.map(t=>t.lab))){
  const rows=out.filter(t=>t.lab===lab)
  for(const name of names){
   const get=(k,q=.5)=>pct(rows.filter(t=>!t[name].partialMemory).map(t=>t[name][k]).filter(x=>x!=null),q)
   const cpuSamples=rows.filter(t=>!t[name].partial).length
   const memorySamples=rows.filter(t=>!t[name].partialMemory).length
   const latencies=name==='motion'?rows.flatMap(t=>t.motionMs):name==='search'?rows.flatMap(t=>t.lookups):[]
   summary.push({lab,name,n:rows.length,cpuSamples,memorySamples,cpuPct:pct(rows.filter(t=>!t[name].partial).map(t=>t[name].cpuPct)),privateMiB:get('privateMiB'),workingMiB:get('workingMiB'),gpuPct:get('engine'),median:pct(latencies),p95:pct(latencies,.95)})
  }
 }
 const result={version:1,scope:'Browser-scoped CPU / logical processors, summed Win32 private and working sets, busiest GPU engine attributed to the test Edge PIDs. No live Pulse, taskbar helper, service or Windows desktop included.',summary,out}
 fs.writeFileSync(path.join(dir,quick?'Edge-quick.json':'Edge-pairs.json'),JSON.stringify(result,null,2))
 console.table(summary)
}
main().catch(e=>{console.error(e);process.exitCode=1})

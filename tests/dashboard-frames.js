// Optional, synthetic page workload. Measure JS + layout independently of native sampling.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const {pathToFileURL}=require('node:url')
const fs=require('node:fs')
const root=path.join(__dirname,'..')
const baseline=process.env.PULSE_FRAME_BASE
const profile=process.argv.includes('--profile')
const real=path.join(root,'src')
const samples=process.argv.includes('--quick')?30:80
const pct=(items,k=.5)=>+(items.slice().sort((a,b)=>a-b)[Math.ceil(k*items.length)-1]).toFixed(3)
const names=['receiveProcesses','rebuild','observeProcesses','recordSamples','homeSample','visible','processTotals','details','drawSelection','refreshProcesses','metric','repaint','applyUpdate']
async function exercise(b,dir,lang,round){
 const p=await b.newPage({viewport:{width:1080,height:800}})
 const errors=[]
 p.on('pageerror',err=>errors.push(err.message))
 const url=pathToFileURL(path.join(dir,'dashboard.html')).href
 const doc=fs.readFileSync(path.join(dir,'dashboard.html'),'utf8'),key="post('ready')"
 assert.equal(doc.split(key).length,2)
 const hook=profile?names.map(n=>n+'=capture("'+n+'",'+n+')').join(';\n'):''
 const body=doc.replace(key,hook+'\n'+key)
 await p.route('**/*',r=>r.request().url()===url?r.fulfill({contentType:'text/html',body}):r.abort())
 const session=await p.context().newCDPSession(p)
 const retained=async()=>{
  await session.send('HeapProfiler.collectGarbage')
  const h=await session.send('Runtime.getHeapUsage')
  return Math.round((h.usedSize+h.backingStorageSize)/1024)
 }
 try{
  await p.addInitScript(()=>{
   window.chrome.webview={postMessage:()=>{},addEventListener:(k,cb)=>window.emit=data=>cb({data})}
   window.marks={}
   window.capture=(name,fn)=>function(...args){
    const t=performance.now()
    const value=fn.apply(this,args)
    marks[name]=(marks[name]||0)+performance.now()-t
    return value
   }
  })
  await p.goto(url)
  await p.addScriptTag({path:path.join(dir,'studio.js')})
  await p.evaluate(lang=>{
   emit({init:{},page:1,config:{machines:[],known:true,lang,pulse:true,widget:true,login:'On',history:[],held:[],rules:[],flow:{steps:[]},logical:8}})
   const select=key=>document.querySelector('[data-a="'+key+'"]').click()
   const canvas=document.createElement('canvas'),ctx=canvas.getContext('2d')
   canvas.width=canvas.height=32
   const pngs=Array.from({length:160},(_,i)=>{
    ctx.fillStyle='hsl('+i+' 45% 45%)'
    ctx.fillRect(0,0,32,32)
    ctx.fillStyle='#fff'
    ctx.fillText('S'+i,3,16)
    return canvas.toDataURL().split(',')[1]
   })
   window.toPage=select
   window.frame=(seq,variant)=>{
    const thin=variant==='groups',long=variant==='volume'
    const icons={},rows=Array.from({length:long?2400:400},(_,n)=>{
     const j=thin?n%100:n
     const name='Worker'+j,exe=name+'.exe',path='C:\\Demo\\'+exe
     if(!thin&&seq===0)icons[path]=pngs[j%160]
     const change=variant==='steady'?0:seq
     return {name,exe,path,pid:n+100,ppid:1,id:'p'+(100+n)+'-'+(n<8?change+1:1),cpu:(n+change)%8,mem:900+(n+change)%130}
    })
    const metrics={view:1,total:16,memory:11,cpu:25,up:.1,down:3,disk:0,gpu:0,rows,icons,iconDelta:seq!==0}
    window.marks={}
    const t=performance.now()
    emit({metrics})
    const after=performance.now()
    void document.body.offsetHeight
    const end=performance.now()
    return {js:after-t,layout:end-after,frame:end-t,nodes:document.querySelectorAll('[data-row]').length,...marks}
   }
   window.runFrames=(start,n,variant)=>{
    const result=[]
    for(let i=0;i<n;++i)result.push(frame(i+start,variant))
    return result
   }
  },lang)
  const data=[]
  for(const name of ['groups','steady','churn','volume','tree']){
   await p.evaluate(name=>{
    if(!document.querySelector('.list'))toPage('page:1')
    if(name==='tree'){toPage('px:tools');toPage('px:group:1')}
    runFrames(0,15,name)
   },name)
   const start=await retained()
   const ms=await p.evaluate(([n,k])=>runFrames(15,n,k),[samples,name])
   const end=await retained()
   assert.ok(ms.every(x=>x.nodes>0&&x.nodes<70))
   await p.evaluate(()=>toPage('page:7'))
   const after=await retained()
   data.push({lab:dir===real?'current':'base',name,lang,round,start,end,after,ms})
  }
  assert.deepEqual(errors,[])
  return data
 }finally{await p.close()}
}
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 const out=[],summary=[]
 try{
  for(let turn=0;turn<(baseline&&!profile?3:1);turn++)for(const lang of [0,1]){
   const dirs=baseline?[path.resolve(baseline),real]:[real]
   if((turn+lang)%2)dirs.reverse()
   for(const dir of dirs)out.push(...await exercise(b,dir,lang,turn))
  }
 }finally{await b.close()}
 for(const lab of new Set(out.map(t=>t.lab)))for(const name of new Set(out.map(t=>t.name))){
  const rows=out.filter(r=>r.lab===lab&&r.name===name)
  const flat=rows.flatMap(r=>r.ms)
  const row={lab,name,n:flat.length,activeKiB:pct(rows.map(x=>x.end)),awayKiB:pct(rows.map(x=>x.after)),frame95:pct(flat.map(x=>x.frame),.95)}
  for(const key of Object.keys(flat[0]))row[key]=+(flat.reduce((total,x)=>total+(x[key]||0),0)/flat.length).toFixed(3)
  summary.push(row)
 }
 const dst=path.join(root,'build',profile?'frames-profile.json':'frames-measured.json')
 fs.writeFileSync(dst,JSON.stringify({summary,out}))
 console.table(summary)
})().catch(err=>{console.error(err);process.exitCode=1})

// Optional long-run regression. The only clock and counters we change live
// in a synthetic page. Count retained entries instead of asserting a byte
// threshold that would vary by Edge build, GC and font cache.
const {chromium}=require('playwright-core')
const path=require('node:path')
const fs=require('node:fs')
const assert=require('node:assert/strict')
const {pathToFileURL}=require('node:url')

async function exercise(page){
 const url=pathToFileURL(path.resolve('src/dashboard.html')).href
 const source=fs.readFileSync('src/dashboard.html','utf8')
 // Observe private collections without adding a test hook to the application.
 const ready="post('ready')"
 assert.equal(source.split(ready).length,2)
 const body=source.replace('dropTree(){links.clear()}', 'inspectLinks:()=>Array.from(links.values()).reduce((n,a)=>n+a.length,0),dropTree(){links.clear()}')
   .replace(ready,"window.inspectCounts=()=>({page:s.page,charts:series.size,rows:winRows.length,icons:liveIcons.size,events:processEvents.length,starts:fresh.size,hosts:observed.size,samples:samples.length,tree:px.inspectLinks()});"+ready)
 await page.route('**/*',r=>r.request().url()===url?r.fulfill({contentType:'text/html',body}):r.abort())
 await page.addInitScript(()=>{
   window.chrome.webview={postMessage:()=>{},addEventListener:(k,cb)=>window.emit=data=>cb({data})}
 })
 await page.goto(url)
 await page.addScriptTag({path:'src/studio.js'})
 await page.evaluate(()=>{
   const select=key=>document.querySelector('[data-a="'+key+'"]').click()
   let clock=Date.now(),frame=0
   Date.now=()=>clock
   emit({init:{},page:-1,config:{machines:[],known:true,lang:0,pulse:true,widget:true,login:'On',history:[],held:[],rules:[],flow:{steps:[]},logical:8}})
   select('page:0')
   const c=document.createElement('canvas'),ctx=c.getContext('2d')
   c.width=c.height=32
   const images=Array.from({length:160},(_,i)=>{
     ctx.fillStyle='rgb(55,'+i+',180)'
     ctx.fillRect(0,0,32,32)
     ctx.fillStyle='white'
     ctx.fillText(String(i),0,16)
     return c.toDataURL('image/png').split(',')[1]
   })
   window.cycle=tree=>{
     select('page:1')
     select('px:tools');select('px:group:'+(tree?1:0))
     for(let i=0;i<80;i++){
       frame++;clock+=1000
       const icons={}
       const rows=Array.from({length:400},(_,j)=>{
         // Reuse 24 PIDs each second with new identities and image paths.
         const slot=j<24?j:24+(j-24)%136
         const name='Demo'+slot+(j<24?'-'+frame:''),exe=name+'.exe',file='C:\\Example\\'+exe
         if(!i||j<24)icons[file]=images[slot]
         return {path:file,exe,name,pid:j+100,id:'p'+(j+100)+'-'+(j<24?frame:1),cpu:(frame+j)%6,mem:1000+(frame+j)%90}
       })
       emit({metrics:{total:16,memory:11,cpu:25,up:0.1,down:3,disk:0,gpu:0,rows,icons,iconDelta:i>0}})
       void document.body.offsetHeight
     }
     const active=inspectCounts()
     select('page:7')
     return {active,after:inspectCounts()}
   }
 })
 const session=await page.context().newCDPSession(page)
 const sizes=[]
 try{
   for(let n=1;n<=16;n++){
     const {active,after}=await page.evaluate(i=>cycle(i%2),n)
     assert.equal(active.page,1)
     assert.ok(active.charts>=400&&active.charts<700)
     assert.equal(active.rows,400)
     assert.equal(active.tree,n%2?400:0)
     assert.equal(active.icons,160)
     assert.equal(active.events,1000)
     assert.ok(active.starts>0&&active.starts<=48)
     assert.deepEqual(after,{page:7,charts:0,rows:0,icons:0,events:1000,starts:0,hosts:0,tree:0,samples:Math.min(901,80*n)})
     await session.send('HeapProfiler.collectGarbage')
     const h=await session.send('Runtime.getHeapUsage')
     sizes.push(Math.round((h.usedSize+h.backingStorageSize)/1024))
   }
 }finally{await session.detach()}
 console.log('1280 process updates, 16 tab returns, JS plus backing stores after each return (KiB)',JSON.stringify(sizes))
}

;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
   const page=await b.newPage({viewport:{width:1080,height:800}}),errors=[]
   page.on('pageerror',e=>errors.push(String(e)))
   await exercise(page)
   assert.deepEqual(errors,[])
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})

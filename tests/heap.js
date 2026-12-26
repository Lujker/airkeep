// Isolated Edge, one local document. Read heap sizes only, never produce
// a heap dump. Values include backing stores so typed arrays are not free.
const path=require('node:path')
const { pathToFileURL }=require('node:url')
const assert=require('node:assert/strict')
const { chromium }=require('playwright-core')
async function measure(browser,file,legacy){
 const p=await browser.newPage({viewport:{width:1080,height:800}})
 const errors=[]
 p.on('pageerror',e=>errors.push(String(e)))
 const session=await p.context().newCDPSession(p)
 const result={}
 const read=async key=>{
   await session.send('HeapProfiler.collectGarbage')
   const h=await session.send('Runtime.getHeapUsage')
   result[key]=Math.round((h.usedSize+h.backingStorageSize)/1024)
 }
 try{
   await p.addInitScript(()=>{window.chrome.webview={postMessage:()=>{},addEventListener:(k,cb)=>window.emit=data=>cb({data})}})
   await p.goto(pathToFileURL(path.resolve(file)).href)
   await p.addScriptTag({path:'src/studio.js'})
   await p.evaluate(legacy=>{
     const select=key=>document.querySelector('[data-a="'+key+'"]').click()
     const config={machines:[],known:true,lang:0,pulse:true,widget:true,login:'On',history:[],held:[],rules:[],flow:{steps:[]},logical:8}
     emit({init:{},page:-1,config})
     select('page:0')
     window.openProcesses=()=>select('page:1')
     window.endStudy=()=>select('page:7')
     let counter=0
     const canvas=document.createElement('canvas'),ctx=canvas.getContext('2d')
     const png=index=>{
       canvas.width=canvas.height=64
       const fill=ctx.createLinearGradient(0,0,42,64)
       fill.addColorStop(0,'rgb('+(index*37%256)+',181,243)')
       fill.addColorStop(1,'rgb(90,87,'+(index*7%256)+')')
       ctx.fillStyle=fill;ctx.beginPath();ctx.roundRect(2,2,60,60,10);ctx.fill()
       ctx.fillStyle='white';ctx.textAlign='center';ctx.font='bold 20px sans-serif';ctx.fillText(String(index),32,39)
       return canvas.toDataURL('image/png').split(',')[1]
     }
     const icons=Object.fromEntries(Array.from({length:160},(_,i)=>['C:\\Example\\Demo'+i+'.exe',png(i)]))
     window.measureServices=()=>{
       select('page:5')
       const paths=Object.keys(icons)
       const windows=Array.from({length:400},(_,id)=>({id:'svc'+id,name:'Service '+id,mode:2,state:4,stop:true,pid:id+100,description:'Service description '+id,image:paths[id%160]}))
       emit({windows,serviceIcons:icons});void document.body.offsetHeight
       const times=[]
       for(let tick=0;tick<22;tick++){
          windows[5]={...windows[5],pid:4200+tick}
          windows[9]={...windows[9],state:tick%2?4:1}
          const msg=JSON.stringify(legacy?{windows,serviceIcons:icons}:{windowsDelta:[[5,windows[5]],[9,windows[9]]],serviceCount:windows.length})
          const start=performance.now()
          emit(JSON.parse(msg));void document.body.offsetHeight
          if(tick>1)times.push(performance.now()-start)
       }
       return {rendered:document.querySelectorAll('[data-svcindex]').length,median:+times.sort((a,b)=>a-b)[9].toFixed(2)}
     }
     window.addFrames=(count=1)=>{
       const times=[]
       for(let turn=0;turn<count;turn++){
         const rows=Array.from({length:400},(_,i)=>({name:'Demo '+(i%160),exe:'Demo'+(i%160)+'.exe',path:'C:\\Example\\Demo'+(i%160)+'.exe',
          id:'p'+(100+i)+'-9',pid:100+i,cpu:(i+counter)%5,mem:5000-i+counter}))
         const msg=JSON.stringify({metrics:{total:16,memory:11,cpu:34,down:0.2,up:0.5,gpu:24,disk:0,rows,
           ...(legacy||!counter?{icons}:{iconDelta:true})}})
         const start=performance.now()
         if(legacy)emit({config})
         emit(JSON.parse(msg));void document.body.offsetHeight
         times.push(performance.now()-start)
         counter++
       }
       return times
     }
   },legacy)
   await read('start')
   await p.evaluate(()=>{openProcesses();addFrames(4)})
   await read('warm')
   const frames=await p.evaluate(()=>addFrames(80))
   await read('rolling')
   const count=await p.locator('[data-row]').count()
   assert.ok(count>0&&count<100)
   await p.evaluate(()=>endStudy())
   await read('away')
   const services=await p.evaluate(()=>measureServices())
   result.servicesMs=services.median;result.serviceRows=services.rendered
   assert.ok(legacy?services.rendered===400:services.rendered>10&&services.rendered<80)
   await read('services')
   assert.deepEqual(errors,[])
   const sorted=frames.sort((a,b)=>a-b)
   result.median=Number(sorted[39].toFixed(2))
   result.p95=Number(sorted[75].toFixed(2))
   return result
 }finally{await session.detach();await p.close()}
}
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 try{
   if(process.argv[2])console.log('Reference KiB, JS + layout ms',JSON.stringify(await measure(b,process.argv[2],true)))
   const r=await measure(b,'src/dashboard.html',false)
   console.log('Current KiB, JS + layout ms',JSON.stringify(r))
   assert.ok(r.away<r.rolling)
 }finally{await b.close()}
})().catch(err=>{console.error(err);process.exitCode=1})

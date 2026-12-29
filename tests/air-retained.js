// Isolate renderer allocations. An optional local, trusted preview.7 or preview.8 source is
// used solely for audit comparisons. Collect sizes after GC, never heap dumps.
const assert=require('node:assert/strict')
const {open,load}=require('./air-fixture')
// The preview.8 fixture also loads the graph editor lazily. Use the same
// module set for both sides in that comparison.
const sameModules=process.argv.includes('--deferred-baseline')
async function measure(browser,n,old){
 const {p,errors,click}=await load(browser,{root:old||'src',deferBoard:!old||sameModules,width:1080,height:800})
 try{
   const session=await p.context().newCDPSession(p)
   const result={version:old?'previous':'current',n}
   async function take(k){
     await session.send('HeapProfiler.collectGarbage')
     const h=await session.send('Runtime.getHeapUsage')
     result[k]=Math.round((h.usedSize+h.backingStorageSize)/1024)
     result[k+'Buffers']=Math.round(h.backingStorageSize/1024)
   }
   await take('overview')
   await click('page:1')
   let frame=0
   for(const [to,k] of [[4,'early'],[16,'sample'],[70,'rolling']]){
     const count=await p.evaluate(({from,to,n,text})=>{
       const programs=Array.from({length:Math.min(n,180)},(_,i)=>['Tool'+i+'.exe','Tool '+i,'C:\\Test\\Tool'+i+'.exe'])
       for(let turn=from;turn<to;turn++){
         const rows=Array.from({length:n},(_,i)=>['p'+(100+i)+'-9',100+i,i%programs.length,
           8000-i+turn,((i+turn)%9)*.01,i%2?null:i%3,null,0,i+6])
         const packet=JSON.stringify({metrics:{...metrics,view:1,processFormat:1,programs,rows}})
         emit(text?packet:JSON.parse(packet))
         void document.body.offsetHeight
       }
       return document.querySelectorAll('[data-row]').length
     },{n,from:frame,to,text:!old})
     assert(count>0&&count<100)
     frame=to
     await take(k)
   }
   await click('page:0')
   await take('away')
   assert.deepEqual(errors,[])
   if(!old){
     // After a complete 61-sample rotation, leaving Resources must release
     // the history. Allow some tolerance for unrelated browser storage.
     assert(result.rollingBuffers-result.earlyBuffers>n*0.36,JSON.stringify(result))
     assert(result.awayBuffers<result.overviewBuffers+128,JSON.stringify(result))
     assert(result.earlyBuffers<result.overviewBuffers+256+n*.13,JSON.stringify(result))
     assert(result.rolling<result.overview+8192+n*2.15,JSON.stringify(result))
   }
   console.log(JSON.stringify(result))
   return result
 }finally{await p.close()}
}
;(async()=>{
 const b=await open()
 try{
   for(const n of [400,6000]){
     const baseline=process.argv.slice(2).find(a=>a!=='--deferred-baseline')
     if(sameModules)assert.ok(baseline,'Missing baseline directory')
     const before=baseline&&await measure(b,n,baseline)
     const now=await measure(b,n)
     if(before){
       if(sameModules){
         for(const point of ['overview','early','sample','away'])assert(now[point]<before[point]+256,JSON.stringify({before,now,point}))
       }else assert(now.early<before.early&&now.sample<before.sample,JSON.stringify({before,now}))
       assert(now.rolling<before.rolling+512,JSON.stringify({before,now}))
     }
   }
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})

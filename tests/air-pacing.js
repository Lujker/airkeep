// Compare in-place and complete delivery on identical, inert process samples.
const {open,load}=require('./air-fixture')
const assert=require('node:assert/strict')
async function run(b,lang){
 const {p,errors,click}=await load(b,{lang,page:1,prefs:{tree:true,overview:{order:['graphs','traffic']}}})
 try{
    const result=await p.evaluate(()=>{
      const body=()=>[...document.querySelectorAll('[data-row]')].map(e=>[e.dataset.row,...Array.from(e.querySelectorAll('[data-sample]'),x=>x.textContent)])
      const sample=(n,change=false,reverse=false)=>{
        const programs=[['Run.exe','Run & QA','C:\\A\\Run.exe'],['Watch.exe','Watch','C:\\A\\Watch.exe'],['vmmemWSL','','']]
        const rows=[
           ['p21-777',21,0,20+n,0],['p22-'+(change?'222':'111'),22,0,10+n,1,.002,null,21,3+n],
           ['p40-444',40,1,1+n,null],['p66-666',66,2,500+n,4,null,null,0,10,true]
        ]
        if(reverse)rows.reverse()
        emit({metrics:{...metrics,processFormat:1,programs,rows}})
      }
      sample(0)
      const group=document.querySelector('[data-row^=g]')
      group.querySelector('.twist').click()
      for(let i=1;i<=200;i++)sample(i)
      const fast=body()
      emit({metrics:{...metrics,processScanFailed:true}})
      sample(200)
      const full=body()
      sample(201,true,true)
      const next=body()
      sample(201,true)
      return {fast,full,next}
    })
    assert.deepEqual(result.fast,result.full)
    assert.equal(result.fast.find(x=>x[0][0]==='g')[2],'430 MB')
    assert.equal(result.fast.find(x=>x[0]==='vm')[2],'700 MB')
    assert.ok(result.next.some(x=>x[0]==='p22-222'))
    assert.ok(result.next.every(x=>x[0]!=='p22-111'))
    await click('page:0')
    const mask=()=>p.evaluate(()=>sent.findLast(j=>j.cmd==='view').overviewSensors)
    assert.equal(await mask(),6)
    await click('widgetEdit')
    assert.equal(await mask(),3)
    await click('widgetCancel')
    assert.equal(await mask(),6)
    await p.evaluate(()=>{
      const add=window.setInterval,remove=window.clearInterval
      window.periods=new Map()
      window.setInterval=(cb,ms,...a)=>{const key=add(cb,ms,...a);periods.set(key,ms);return key}
      window.clearInterval=key=>{periods.delete(key);remove(key)}
    })
    const rates=()=>p.evaluate(()=>[...periods.values()])
    await click('page:4')
    await click('category:6')
    assert.deepEqual(await rates(),[])
    await p.evaluate(()=>emit({awake:{rules:[{mode:1,minutes:10,until:Math.ceil(Date.now()/1000)+600},{mode:0,minutes:10,until:0}],unlocked:true}}))
    assert.deepEqual(await rates(),[1000])
    await p.evaluate(()=>{
      Object.defineProperty(document,'hidden',{configurable:true,value:true})
      document.dispatchEvent(new Event('visibilitychange'))
    })
    assert.deepEqual(await rates(),[])
    await p.evaluate(()=>{delete document.hidden;document.dispatchEvent(new Event('visibilitychange'))})
    assert.deepEqual(await rates(),[1000])
    await click('page:0')
    assert.deepEqual(await rates(),[])
    await click('metric:4');await click('close')
    assert.equal(await p.evaluate(()=>sent.some(j=>j.extendedCounters)),false)
    await click('metric:'+(lang?0:1))
    const extra=await p.evaluate(()=>sent.filter(j=>j.extendedCounters))
    assert.equal(extra.length,1)
    assert.equal(extra[0].cmd,'view')
    assert.equal(extra[0].prefs,undefined)
    await click('close');await click('page:1')
    assert.equal(await p.evaluate(()=>sent.findLast(j=>j.cmd==='view').extendedCounters),true)
    assert.equal(await p.evaluate(()=>sent.some(j=>j.prefs&&'extendedCounters' in j.prefs)),false)
    assert.deepEqual(errors,[])
 }finally{await p.close()}
}
;(async()=>{
 const b=await open()
 try{for(const lang of [0,1])await run(b,lang)}finally{await b.close()}
 console.log('PASS stable topology, failed snapshot, PID change, WSL demand and page timer lifetime')
})().catch(e=>{console.error(e);process.exitCode=1})

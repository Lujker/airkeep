// The same busy day rendered in both hosts. Require visible spikes, no joins over data gaps.
const assert=require('node:assert/strict')
const {open,load}=require('./air-fixture')
const base=process.argv.includes('--base')
async function run(b,lang){
 const {p,errors,click}=await load(b,{root:base?'build/airkeep/ref':'src',lang,theme:lang?'dark':'light',page:1})
 await p.evaluate(()=>{emit({metrics:{...metrics,rows:metrics.rows.slice(1,10)}});emit({metrics})})
 await click('metric:0')
 await click('perfRange:86400')
 const result=await p.evaluate(()=>{
  const t=Date.now(),rows=[]
  for(let i=0;i<17250;i++){
   if(i>=7000&&i<7220)continue
   const c=i===79?99:i===300?0:15+(i*47)%58
   rows.push([t-86400000+i*5000,c,6,2,1,1,3,c*.65,c*.35,16,5,1,1,3,null])
  }
  emit({graphCache:{enabled:true,boot:true,range:86400,rows}})
  const durations=[]
  for(let i=0;i<27;i++){
    const start=performance.now()
    emit({metrics:{...metrics,cpu:i%50}})
    document.querySelector('#perf').getBoundingClientRect()
    durations.push(performance.now()-start)
  }
  const path=document.querySelector('.heroGraph path+path').getAttribute('d')
  durations.splice(0,2);durations.sort((a,b)=>a-b)
  return {p50:durations[12],p95:durations[23],length:path.length,segments:path.split('M').length-1}
 })
 console.log(JSON.stringify({base,lang,...result}))
 assert.ok(result.segments>=2)
 assert.match(await p.locator('.perfStats').innerText(),/99%/)
 if(!base){
  assert.ok(result.length<=41200)
  await p.locator('.heroGraph svg').click({position:{x:18,y:15}})
  assert.equal(await p.locator('#perf[data-pick]').count(),1)
  await click('peekTime:peak')
  assert.match(await p.locator('#perfRead').innerText(),/99%/)
  const identity=await p.locator('#perfRead').elementHandle()
  await p.evaluate(()=>emit({metrics}))
  assert.equal(await identity.evaluate(el=>el.isConnected),true)
  await click('peekTime:live')
  await click('perfRange:60')
  await click('peekTime:now')
  await click('peekTime:events')
  assert.ok(await p.locator('[data-event]').count()>0)
  await click('pePause')
  const count=await p.locator('[data-event]').count()
  await p.evaluate(()=>emit({metrics:{...metrics,rows:metrics.rows.slice(1,9)}}))
  assert.equal(await p.locator('[data-event]').count(),count)
  await click('pePause')
  assert.ok(await p.locator('[data-event]').count()>count)
  await click('peUnscope')
  assert.equal(await p.locator('.peAt').count(),0)
  await click('close')
  if(!await p.locator('.perfStats').count())await click('metric:0')
  await click('perfRange:60')
  if(await p.locator('#perf[data-pick]').count())await click('peekTime:live')
  await p.evaluate(()=>{
    // A wall-clock correction must not leave the previous future peak in view.
    const real=Date.now,now=real()
    try {
      Date.now=()=>now+120000
      emit({metrics:{...metrics,cpu:96}})
      Date.now=()=>now+75000
      emit({metrics:{...metrics,cpu:36}})
    } finally {Date.now=real}
  })
  const corrected=await p.locator('.perfStats').innerText()
  assert.match(corrected,/36%/)
  assert.doesNotMatch(corrected,/96%|NaN|Infinity/)
  assert.deepEqual(errors,[])
 }
 await p.close()
}
;(async()=>{const b=await open()
 try{for(const lang of [0,1])await run(b,lang)}finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})

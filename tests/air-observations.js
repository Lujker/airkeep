// Compare truthful coverage against synthetic 30-day history. No OS queries.
const {open,load}=require('./air-fixture')
const assert=require('node:assert/strict')
async function run(b,lang){
 const {p,click,errors}=await load(b,{lang,width:1120,page:9,theme:lang?'dark':'light'})
 try{
   await p.evaluate(()=>{
      const now=Math.floor(Date.now()/60000)
      window.clock=now
      window.cfg.machines[0].disk={vhdMB:1200,identity:'A',location:'Example'}
      const original=Date.now
      Date.now=()=>original()-90000;emit({config:cfg});Date.now=original
      emit({diskSamples:[{machine:cfg.machines[0].name,vhdMB:1800}]})
      window.eventClock=new Date(Date.now()-120000).toISOString()
      const mode={active:0,previous:0,rev:1,protected:[],threshold:85,duration:60,profiles:[{name:'Original',skip:[]}]}
      const report={active:0,title:'Original',rev:1,memory:87,cpu:20,free:2200,total:16384,vm:2400,interval:2,
        top:[],cpuTop:[],series:[],details:{ready:true,parts:[],legacy:false},analysis:{},
        findings:{system:{hangs:{items:[{app:'Browser.exe',time:eventClock},{app:'Browser.exe',time:eventClock}]},
           delays:{items:[{app:'Viewer.exe',time:eventClock,total:8000,extra:2000}]}},
           applications:{at:now,tracked:157,limited:4,items:[
           {pid:29,app:'Foo & <App>.exe',kind:'rise',from:250,peak:550,to:1070,n:60},
           {pid:90,app:'Burst.exe',kind:'bursts',from:3,peak:220,n:12},
           {pid:98,app:'Workers.exe',kind:'away',from:7,to:68,n:8}]}}}
      emit({modes:mode,targets:[],modeStatus:report})
      const start=Math.floor(now/30)*30-1439*30
      const events=[]
      for(let i=0;i<3;i++){
         const at=now*60000-1000*(900-i*160)
         events.push([at,3,1,'demo.service','',1],[at+50000,3,0,'demo.service','',1])
      }
      window.historyPacket={enabled:true,retention:2,now,events,
        samples:Array.from({length:60},(_,i)=>[now-59+i,i<30?11:21,50,null,0,'Test','A.exe',1,'B.exe',1]),
        buckets:Array.from({length:1440},(_,i)=>{
           const t=start+i*30,n=Math.min(30,now-t+1),cpu=i<720?10:29
           return [t,t+n-1,n,cpu*n,35*n,0,9*n,0,n,cpu,65,0,12]
        })}
   })
   const notes=p.locator('#dxObservations')
   await click('dxScope:1')
   assert.match(await notes.innerText(),/Ubuntu-24.04/)
   assert.match(await notes.innerText(),/600/)
   await click('dxScope:0')
   assert.equal(await notes.locator('.dxFinding').count(),5)
   assert.match(await notes.innerText(),/Foo & <App>.exe/)
   assert.match(await notes.innerText(),/1002 × 2/)
   assert.match(await notes.innerText(),/8\.0/)
   assert.equal(await notes.locator('app').count(),0)
   await notes.scrollIntoViewIfNeeded()
   await p.screenshot({path:'build/airkeep/series/findings-'+lang+'.png'})
   await notes.locator('[data-a=dxLensTime]').first().click()
   assert.equal(await p.evaluate(()=>sent.findLast(j=>j.cmd==='view').timelineVisible),true)
   await p.evaluate(()=>emit({timeline:historyPacket}))
   const table=p.locator('.lensCompare')
   const delta=table.locator('.lensValues').nth(1).locator('span').nth(3)
   assert.match(await delta.innerText(),/\+10/)
   assert.equal(await table.locator('.lensValues').nth(3).locator('span').nth(3).innerText(),'—')
   assert.equal(await p.locator('.lensServices .dxFinding').count(),1)
   for(let i=1;i<=3;i++)await click('insightRange:'+i)
   assert.match(await delta.innerText(),/\+19/)
   for(const width of [1120,700,390]){
     await p.setViewportSize({width,height:820})
     assert.equal(await table.evaluate(el=>[el,...el.querySelectorAll('span')].every(x=>x.scrollWidth<=x.clientWidth+1)),true)
   }
   await p.setViewportSize({width:1120,height:840})
   await table.scrollIntoViewIfNeeded()
   await p.screenshot({path:'build/airkeep/series/compare-'+lang+'.png'})
   await click('insightRange:0')
   await p.evaluate(()=>emit({timeline:{...historyPacket,samples:historyPacket.samples.slice(16)}}))
   assert.equal(await delta.innerText(),'—')
   await click('dxLensSvc')
   assert.ok(await p.locator('[data-nav="5"][aria-current]').count())
   await click('page:9');await click('insight:0')
   await click('dxLensApp')
   assert.ok(await p.locator('[data-nav="1"][aria-current]').count())
   assert.ok(!await p.evaluate(()=>sent.some(x=>x.cmd==='kill'||x.cmd==='processAction')))
   assert.deepEqual(errors,[])
 }finally{await p.close()}
}
;(async()=>{
 const b=await open()
 try{for(const lang of [0,1])await run(b,lang)}finally{await b.close()}
 console.log('PASS observed windows and gaps, 30 days, services, app incidents, bilingual filters')
})().catch(err=>{console.error(err);process.exitCode=1})

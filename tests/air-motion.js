// Exercise actual CSS/WAAPI effects in the isolated dashboard. Timings stop at
// the browser animation timeline, not when the monitor displays a frame.
const {load,open}=require('./air-fixture')
const assert=require('node:assert/strict')
const afterPaint=process.argv.includes('--after-paint')
const measureMode=process.argv.includes('--measure')||afterPaint,samples=[]
async function run(browser,lang,pass){
 const {p,emit,click,errors}=await load(browser,{page:4,motion:'no-preference',lang,theme:lang?'light':'dark'})
 const animations=()=>p.evaluate(()=>document.getAnimations().map(a=>[a.animationName||a.transitionProperty||'script',a.effect.getComputedTiming().duration]))
 const settled=()=>p.waitForFunction(()=>!document.getAnimations().some(a=>a.playState==='running'||a.pending))
 const control=k=>p.locator('[data-a="akStyle:'+k+'"]')
 const preview=p.locator('.meterChoices button').first()
 try{
   await settled()
   assert.deepEqual(await animations(),[])
   // Immediate script dispatch can precede the very first paint of the
   // page. Repeat as a separate sample after Edge observes visible content
   // and the dashboard has had a rendering opportunity. Do not mix the two.
   if(afterPaint){
     await p.waitForFunction(()=>performance.getEntriesByType('paint').some(e=>e.name==='first-contentful-paint'))
     await p.evaluate(()=>new Promise(resolve=>requestAnimationFrame(()=>requestAnimationFrame(()=>resolve(true)))))
   }
   const times=[]
   for(let n=0;n<(measureMode?5:1);n++){
     const readings=await p.evaluate(async()=>{
       const measure=async(f,sel)=>{
         const paint=performance.getEntriesByType('paint').find(e=>e.name==='first-contentful-paint')
         const t=performance.now()
         f()
         const dispatch=performance.now()-t
         const tracks=document.querySelector(sel).getAnimations()
         const duration=tracks.map(a=>a.effect.getComputedTiming().duration)
         const layout=performance.now()-t
         // Keep the main button time comparable with previous trials. Track
         // the final icon separately. rAF is a scheduling sample, not proof
         // of presentation on a physical screen.
         const companions=sel==='.rail .current' ? Array.from(document.querySelectorAll(
           '.nav .pageHeading,.rail .current .akCursor,.metrics>.metric .akMedal'
         )).flatMap(node=>node.getAnimations().filter(a=>!a.transitionProperty&&!a.animationName)) : []
         const ticks=[]
         let pending=true
         const frame=new Promise(resolve=>{
            const sample=()=>{
              const when=performance.now()-t
              if(!ticks.length)resolve(when)
              if(pending){ticks.push(when);requestAnimationFrame(sample)}
            }
            requestAnimationFrame(sample)
         })
         const end=Promise.allSettled(companions.map(a=>a.finished))
         await Promise.allSettled(tracks.map(a=>a.finished))
         const elapsed=Math.round(performance.now()-t)
         await end
         pending=false
         const allElapsed=Math.round(performance.now()-t)
         const gaps=ticks.slice(1).map((value,index)=>value-ticks[index])
         return {duration,dispatch,layout,elapsed,allElapsed,effects:companions.length+tracks.length,gaps,frame:await frame,
                  start:t,contentPaintBeforeInput:paint?.startTime??null}
       }
       return [
         await measure(()=>document.querySelector('[data-a="akStyle:glass"]').click(),'[data-a="akStyle:glass"]'),
         await measure(()=>{
            document.querySelector('[data-a="page:0"]').click()
            if(document.querySelector('#main').getAnimations().some(a=>!a.animationName&&!a.transitionProperty))
               throw Error('A full-page compositor layer returned')
            if(!document.querySelector('.nav .pageHeading').getAnimations().some(a=>a.effect.getTiming().duration===160))
               throw Error('Missing heading transition')
         },'.rail .current'),
         await measure(()=>emit({prompt:'Review',serial:1,diskReview:{op:'export',machine:'Debian',backup:'D:\\Test\\sample.tar'}}),'.dialog')
       ]
     })
     for(const [i,d] of [110,160,200].entries()){
        const r=readings[i]
        assert.ok(r.duration.some(value=>Math.abs(value-d)<.1),JSON.stringify(readings))
        assert.ok(r.elapsed>0&&r.allElapsed>=r.elapsed,JSON.stringify(readings))
        if(d===160)assert.ok(r.effects>=3,JSON.stringify(r))
        if(afterPaint)assert.ok(r.contentPaintBeforeInput!==null&&r.contentPaintBeforeInput<=r.start)
        if(measureMode)samples.push({session:pass,firstPage:lang===pass%2,afterPaint,lang,index:n,effect:d,...r})
     }
     times.push(readings.map(r=>r.elapsed))
     await p.keyboard.press('Escape')
     await click('page:4');await settled()
   }
   await preview.hover()
   assert.deepEqual((await animations()).filter(a=>a[0].startsWith('pulse')), [['pulseSweep',1600]])
   await settled()
   assert.equal((await animations()).length,0)
   await p.mouse.move(3,3)
   await preview.focus()
   await p.keyboard.press('Tab')
   assert.ok((await animations()).some(a=>a[0]==='pulseWave'))
   await emit({airTone:{motion:false,glass:false,osMotion:false,osGlass:false,systemDark:true}})
   await p.waitForSelector('html[data-still][data-flat]')
   await settled()
   assert.deepEqual(await animations(),[])
   const details=k=>control(k).evaluate(el=>el.closest('.line').querySelector('.grow small').textContent)
   assert.match(await details('animate'),/Windows/)
   assert.match(await details('glass'),/Windows/)
   await click('akStyle:animate')
   await emit({airTone:{motion:false,glass:false,osMotion:true,osGlass:true,systemDark:false}})
   assert.equal(await control('animate').getAttribute('aria-pressed'),'false')
   assert.doesNotMatch(await details('animate'),/Windows/)
   await preview.hover()
   await click('page:0')
   await emit({prompt:'Review',serial:2,diskReview:{op:'export',machine:'Test',backup:'dummy.tar'}})
   assert.deepEqual(await animations(),[])
   assert.deepEqual(errors,[])
   console.log('Motion',lang,'CSS/WAAPI elapsed ms',times[0],'idle loops 0, one-shot hover/keyboard previews, host and manual limits passed')
 }finally{await p.close()}
}
;(async()=>{
 for(let pass=0;pass<(measureMode?4:1);pass++){
   const b=await open()
   try{for(const lang of (pass%2?[1,0]:[0,1]))await run(b,lang,pass)}
   finally{await b.close()}
 }
 if(!measureMode)return
 const file=afterPaint?'motion-painted.json':'motion.json'
 require('node:fs').writeFileSync('build/airkeep/'+file,JSON.stringify(samples))
 const first=samples.filter(r=>r.firstPage&&r.index===0&&r.effect===110)
 assert.equal(first.length,4)
 console.log('First page, FCP reported at input and elapsed ms',JSON.stringify(first.map(x=>[x.contentPaintBeforeInput!==null,x.elapsed])))
 console.log('Browser timings in ms. Dispatch, layout, next rAF, end p50 and p95')
 for(const d of [110,160,200])for(const warm of [false,true]){
    const group=samples.filter(x=>x.effect===d&&Boolean(x.index)===warm)
    const pct=(key,p=.5)=>+group.map(x=>x[key]).sort((a,b)=>a-b)[Math.ceil(group.length*p)-1].toFixed(1)
    console.log(d,warm?'warm':'first',group.length,...['dispatch','layout','frame','elapsed'].map(x=>pct(x)),pct('elapsed',.95),
       'including companions',pct('allElapsed'),pct('allElapsed',.95))
 }
})().catch(e=>{console.error(e);process.exitCode=1})

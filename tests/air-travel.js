// Real renderer navigation, live graph stability, focus and widget rearrangement.
// Only an offline sample document is used. It has no native command handlers.
const assert=require('node:assert/strict')
const {load,open}=require('./air-fixture')
async function run(b,lang,width,theme){
 const {p,errors}=await load(b,{lang,width,height:650,motion:'no-preference',theme})
 const quiet=()=>p.waitForFunction(()=>!document.getAnimations().some(a=>a.playState==='running'||a.pending))
 try{
   await quiet()
   const trip=await p.evaluate(()=>{
      const button=n=>document.querySelector('[data-nav="'+n+'"]')
      const by=el=>el.getAnimations().map(a=>a.effect.getKeyframes()[0].transform)
      const times=[]
      for(const id of [1,2,4,0,9,1,0]){
        button(id).click()
        const finger=document.querySelector('.rail .current .akCursor')
        const [transform]=by(finger)
        const main=document.querySelector('#main')
        if(main.getAnimations().length)throw Error('Whole viewport animation')
        const active=document.querySelector('.rail button[aria-current]')
        times.push([Number(active.dataset.nav),transform])
      }
      return times
   })
   assert.deepEqual(trip.map(x=>x[0]),[1,2,4,0,9,1,0])
   for(const [,transform] of trip)assert.match(transform,width<556?/scaleX/:/scaleY/,JSON.stringify(trip))
   await quiet()
   // Freeze halfway through the trip and reverse direction. Both the tip
   // centre and its length must start at the last on-screen position.
   const continuity=await p.evaluate(()=>{
      const indicator=()=>document.querySelector('.rail .current .akCursor')
      const at=(el,t)=>{
         const a=el.getAnimations()[0]
         a.pause();a.currentTime=t
         const {x,y,width,height}=el.getBoundingClientRect()
         return [x+width/2,y+height/2,width,height]
      }
      document.querySelector('[data-nav="4"]').click()
      const a=at(indicator(),47)
      document.querySelector('[data-nav="1"]').click()
      const b=at(indicator(),0)
      indicator().getAnimations()[0].play()
      const paintOnly=Array.from(document.querySelectorAll('.pageHeading,.metrics .akMedal'))
         .every(node=>node.getAnimations().every(track=>track.effect.getKeyframes().every(k=>!k.transform)))
      return {delta:a.map((x,i)=>Math.abs(x-b[i])),paintOnly}
   })
   assert.ok(continuity.paintOnly&&continuity.delta.every(x=>x<1.5),JSON.stringify(continuity))
   await quiet()
   await p.evaluate(()=>document.querySelector('[data-nav="0"]').click())
   await quiet()
   const check=await p.evaluate(()=>{
     const target=document.querySelector('[data-a="metric:2"]')
     const live=target.querySelector('.spark')
     target.focus()
     for(let i=0;i<40;i++)emit({metrics:{...metrics,disk:i+1}})
     return [target===document.activeElement,target.isConnected&&live===target.querySelector('.spark'),
         document.getAnimations().filter(a=>!a.transitionProperty).length]
   })
   assert.deepEqual(check,[true,true,0])
   const more=p.locator('.widgetMore:visible').first()
   await more.focus()
   const transition=await more.evaluate(el=>{
     const root=document.querySelector('#main'),before=root.scrollTop
     const panel=el.closest('[data-widget]'),tile=document.querySelector('.metric')
     const label=el.getAttribute('aria-label')
     el.click()
     const changed=el.getAttribute('aria-label')!==label
     const motion=panel.getAnimations({subtree:true}).some(a=>a.effect.target.matches('.widgetLine'))
     el.click();el.click()
     emit({metrics})
     return [el===document.activeElement,tile.isConnected,panel.isConnected,changed,motion,
       el.getAttribute('aria-expanded'),Math.abs(root.scrollTop-before)<3]
   })
   assert.deepEqual(transition,[true,true,true,true,true,'true',true])
   await quiet()
   await p.evaluate(()=>document.querySelector('[data-a="widgetEdit"]').click())
   const order=()=>p.locator('[data-widget]').evaluateAll(items=>items.map(x=>x.dataset.widget))
   const before=await order()
   const drag=p.locator('[data-widget="equipment"] .wGrip')
   await drag.focus()
   const handle=await drag.elementHandle()
   await p.keyboard.press('Alt+ArrowUp')
   assert.equal(await handle.evaluate(el=>el.isConnected&&el===document.activeElement),true)
   const reordered=await order()
   assert.deepEqual(reordered,[before[1],before[0],...before.slice(2)])
   await p.keyboard.press('Alt+ArrowDown')
   assert.deepEqual(await order(),before)
   await p.evaluate(()=>document.querySelector('[data-a="widgetCancel"]').click())
   await quiet()
   await p.evaluate(()=>{
     document.querySelector('[data-nav="3"]').click()
     emit({studio:{},windows:[]})
   })
   const fold=p.locator('#pulse-studio .node .fold').first()
   await fold.waitFor({state:'attached'})
   const result=await fold.evaluate(button=>{
      const root=button.getRootNode()
      const id=button.dataset.fold
      button.focus()
      const open=button.getAttribute('aria-expanded')
      button.click()
      const next=root.querySelector('[data-fold="'+id+'"]')
      return [root.activeElement===next,next.getAttribute('aria-expanded')!==open,
         next.querySelector('svg').getAnimations().some(a=>a.animationName==='akFoldMark')]
   })
   assert.deepEqual(result,[true,true,true])
   const themeTest=await p.evaluate(()=>{
     document.querySelector('[data-nav="4"]').click()
     const choices=document.querySelectorAll('.akScheme')
     const before=document.getAnimations().length
     emit({airTone:{osMotion:false,motion:false,osGlass:false,glass:false,systemDark:false}})
     document.querySelector('[data-nav="0"]').click()
     return [choices.length,before>0,document.getAnimations().length,document.documentElement.matches('[data-still][data-flat]')]
   })
   assert.deepEqual(themeTest,[3,true,0,true])
   await p.emulateMedia({forcedColors:'active'})
   await p.evaluate(()=>{
      emit({airTone:{osMotion:true,motion:true,osGlass:true,glass:true,systemDark:true}})
      document.querySelector('[data-nav="2"]').click()
   })
   await p.waitForSelector('html[data-still][data-flat]')
   assert.equal(await p.evaluate(()=>document.getAnimations().length),0)
   assert.deepEqual(errors,[])
   console.log('Navigation, interruption, steady metrics, in-place expansion, keyboard reorder, forced colors',lang,theme,width)
 }finally{await p.close()}
}
// Run the same visual check with a manual clock. A breakpoint must leave
// no timer running. Hiding the WebView and going to a different tab should
// suspend the rehearsal, without pausing any actual automation.
async function trial(b,lang){
 const {p,errors}=await load(b,{lang,width:1170,height:840,motion:'no-preference',theme:lang?'dark':'light'})
 try{
   await p.evaluate(()=>{
      const step={kind:'log',name:'Checkpoint',on:true,delay:0,limit:50,timeout:90,gate:'time',origin:'',args:'',machine:'',skip:false,okTo:-1}
      const rules=[{name:'On login',t:0,graph:[step],on:true,windows:true,limit:85,v:2,startAt:0,unit:'',a:2,next:-1,script:0,machine:'',c:0,time:'11:00'}]
      emit({config:{...cfg,rules}})
      document.querySelector('[data-nav="3"]').click()
      emit({studio:{},windows:[]})
   })
   const r=p.locator('#pulse-studio')
   const fold=r.locator('[data-node]:has(> .heading [aria-label="On login"]) > .heading .fold')
   if(await fold.getAttribute('aria-expanded')!=='true')await fold.click()
   await r.locator('button[data-move][aria-label="Checkpoint"]').first().click()
   await r.locator('[data-k=pause]').check()
   const readings=await r.locator('.tools [data-a=run]').evaluate(button=>{
     const root=button.getRootNode(),rail=root.querySelector('.trialRail')
     const active=new Map(),nativeSet=window.setInterval,nativeClear=window.clearInterval
     window.setInterval=(cb,ms,...a)=>{
       const id=nativeSet(cb,ms,...a)
       if([135,310].includes(ms))active.set(id,cb)
       return id
     }
     window.clearInterval=id=>{active.delete(id);nativeClear(id)}
     const counts=[],history=[],pauses=[],moving=[],completed=[]
     const sample=()=>{
       counts.push(active.size)
       history.push(+rail.getAttribute('aria-valuenow'))
       pauses.push(rail.classList.contains('paused'))
       moving.push(root.querySelectorAll('.flow').length)
       completed.push(root.querySelectorAll('.traced').length)
     }
     const step=()=>{Array.from(active.values())[0]();sample()}
     const away=flag=>{
       if(flag)Object.defineProperty(document,'hidden',{configurable:true,value:true})
       else delete document.hidden
       document.dispatchEvent(new Event('visibilitychange'));sample()
     }
     const go=id=>{document.querySelector('[data-nav="'+id+'"]').click();sample()}
     try{
       const start=sent.length
       button.click();sample()
       const visible=!rail.hidden
       away(true);away(false);go(0);go(3)
       for(let i=0;i<80&&active.size;i++)step()
       const pauseAt=counts.length-1
       away(true);away(false)
       button.click();sample()
       const duplicateStop=!root.querySelector('[data-a=stop]').hidden
       for(let i=0;i<80&&active.size;i++)step()
       return {history,counts,pauses,pauseAt,moving,completed,visible,done:rail.hidden,
         max:+rail.getAttribute('aria-valuemax'),name:rail.getAttribute('aria-label'),duplicateStop,
         executed:sent.slice(start).some(v=>['runManual','flow','studio','rules'].includes(v.cmd))}
     }finally{
       delete document.hidden
       window.setInterval=nativeSet;window.clearInterval=nativeClear
     }
   })
   const {counts,history,pauses,pauseAt,moving,completed}=readings
   assert.deepEqual(counts.slice(0,5),[1,0,1,0,1])
   assert.ok(pauses[pauseAt]&&readings.visible&&readings.done&&!readings.duplicateStop,JSON.stringify(readings))
   assert.deepEqual(counts.slice(pauseAt,pauseAt+4),[0,0,0,1])
   assert.equal(moving[pauseAt],0)
   assert.ok(moving.some(Boolean)&&completed.some(Boolean))
   assert.equal(counts.at(-1),0)
   assert.ok(readings.max>1&&history.at(-1)===readings.max)
   assert.deepEqual(history,history.slice().sort((x,y)=>x-y))
   assert.equal(readings.executed,false)
   assert.equal(readings.name,lang?'Проверка без запуска':'Simulation progress')
   assert.deepEqual(errors,[])
   console.log('Board trial, breakpoints, timer release, resume, progress, no host execution',lang)
 }finally{await p.close()}
}
async function rail(b){
 const {p,errors}=await load(b,{lang:1,width:320,height:680,theme:'dark',page:4})
 try{
    const assertVisible=async(label,focused=false)=>{
       const r=await p.evaluate(focused=>{
          const el=focused?document.activeElement:document.querySelector('.rail .current')
          const rail=el.closest('.rail'),out=rail.getBoundingClientRect(),at=el.getBoundingClientRect()
          return {id:el.dataset.nav,overflow:getComputedStyle(rail).overflow,sz:[innerWidth,innerHeight],
             within:at.top>=out.top-1&&at.left>=out.left-1&&at.bottom<=out.bottom+1&&at.right<=out.right+1,
             overflowBy:[rail.scrollWidth-rail.clientWidth,rail.scrollHeight-rail.clientHeight],
             gap:[at.left-out.left,at.top-out.top,out.right-at.right,out.bottom-at.bottom]}
       },focused)
       assert(r.within,label+' '+JSON.stringify(r))
       if(r.sz[0]>=556&&r.sz[1]>=580){
          assert.equal(r.overflow,'visible')
          assert(r.overflowBy.every(v=>v<=1),JSON.stringify(r))
       }else assert.equal(r.overflow,'auto')
    }
    const select=async i=>p.evaluate(i=>document.querySelectorAll('.rail button[data-nav]')[i].click(),i)
    const settled=()=>p.evaluate(()=>new Promise(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r()))))
    await assertVisible('restore')
    for(const [width,height] of [[320,680],[1080,350],[556,580],[555,580],[830,579],[1001,580],[1180,818],[960,380],[320,640]]){
       await p.setViewportSize({width,height})
       await settled();await assertVisible('resized')
       for(const i of [8,0,4,8]){
          await select(i);await assertVisible('navigation')
       }
       const item=p.locator('.rail button[data-nav]').last()
       await item.focus()
       const id=await item.getAttribute('data-nav')
       await p.keyboard.press('Alt+ArrowLeft')
       assert.equal(await p.evaluate(()=>document.activeElement.dataset.nav),id)
       await assertVisible('moved left',true)
       await p.keyboard.press('Alt+ArrowRight')
       await assertVisible('moved right',true)
    }
    assert.deepEqual(errors,[])
    console.log('Rail first view, keyboard and page changes after nine resizes including short and narrow windows passed')
 }finally{await p.close()}
}
;(async()=>{
 const b=await open()
 try{await rail(b);if(process.argv.includes('--rail'))return
     for(const t of [[1,1180,'dark'],[0,860,'light'],[1,538,'light']])await run(b,...t);for(const l of [1,0])await trial(b,l)}
 finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})

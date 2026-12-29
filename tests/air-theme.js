// Real renderer with an inert bridge, no access to the user's settings.
const {load,open}=require('./air-fixture')
const assert=require('node:assert/strict')
const fs=require('node:fs')
const icon=fs.readFileSync('build/pulse.ico')
assert.equal(icon.readUInt16LE(4),9)
for(const [i,n] of [16,20,24,32,40,48,64,128,256].entries()){
 const at=6+i*16,offset=icon.readUInt32LE(at+12)
 assert.equal(icon.readUInt8(at),n%256)
 assert.equal(icon.readUInt32LE(offset+1)&0xffffff,0x474e50)
 assert.equal(icon.readUInt32BE(offset+16),n)
}
async function run(b,lang){
 const {p,emit,errors,click}=await load(b,{lang,motion:'no-preference',page:4})
 try{
  const tone=key=>p.waitForFunction(t=>document.documentElement.dataset.tone===t,key)
  const scheme=async s=>{await p.emulateMedia({colorScheme:s});await p.waitForFunction(t=>matchMedia('(prefers-color-scheme: dark)').matches===(t==='dark'),s)}
  await tone('light')
  await scheme('dark');await tone('dark')
  await click('akTheme:light');await tone('light')
  await scheme('light');await scheme('dark');await tone('light')
  await click('akStyle:glass');await click('akStyle:animate')
  const saved=await p.evaluate(()=>sent.findLast(j=>j.prefs).prefs)
  assert.equal(saved.theme,'light');assert.equal(saved.glass,false);assert.equal(saved.animate,false)
  assert.equal(await p.locator('html[data-flat][data-still]').count(),1)
  await click('akTheme:dark');await tone('dark')
  await scheme('light');await tone('dark')
  await p.locator('[data-a="akTheme:system"]').press('Enter');await tone('light')
  await click('akStyle:glass');await click('akStyle:animate')
  assert.equal(await p.locator('html[data-flat],html[data-still]').count(),0)
  await p.emulateMedia({reducedMotion:'reduce'})
  await p.waitForSelector('html[data-still]')
  await p.emulateMedia({forcedColors:'active'})
  await p.waitForSelector('html[data-flat]')
  await p.emulateMedia({forcedColors:'none',reducedMotion:'no-preference',colorScheme:'light'})
  await click('page:1')
  await p.evaluate(()=>emit({metrics}))
  const search=p.locator('.search input').first()
  await search.fill('code')
  await p.evaluate(()=>window.checkInput=document.activeElement)
  await scheme('dark');await tone('dark')
  assert.equal(await search.inputValue(),'code')
  assert.ok(await p.evaluate(()=>checkInput===document.activeElement))
  await click('page:3');await emit({studio:{},windows:[]})
  const graph=p.locator('#pulse-studio .stage')
  await graph.waitFor({state:'attached'})
  const pose=await graph.evaluate(el=>{window.stageRef=el;return el.style.transform})
  await scheme('light');await tone('light')
  assert.ok(await graph.evaluate(el=>el===stageRef))
  assert.equal(await graph.evaluate(el=>el.style.transform),pose)
  await click('page:0')
  for(const [w,h] of [[1440,940],[1140,760],[870,680],[720,520],[650,630],[390,810]]){
   await p.setViewportSize({width:w,height:h})
   for(const palette of ['dark','light']){
    await scheme(palette);await tone(palette)
    const result=await p.evaluate(()=>{
     const root=document.querySelector('#wpulse')
     const lum=color=>{
       const rgb=color.match(/\d+/g).slice(0,3).map(n=>n/255).map(v=>v<=.04045?v/12.92:Math.pow((v+.055)/1.055,2.4))
       return .2126*rgb[0]+.7152*rgb[1]+.0722*rgb[2]
     }
     const metrics=document.querySelector('.metric')
     const bg=lum(getComputedStyle(metrics).backgroundColor)
     const ratios=['--fg','--sub','--accent','--good','--warn','--red','--pink','--violet'].map(key=>{
       let span=document.createElement('span');span.style.color='var('+key+')';root.append(span)
       const fg=lum(getComputedStyle(span).color);span.remove()
       return [key,(Math.max(bg,fg)+.05)/(Math.min(bg,fg)+.05)]
     })
     const overflow=[...document.querySelectorAll('.top,.nav,#main,.widgetGrid,.widgetBtn,.deviceGrid,.metric,.status')].filter(e=>e.scrollWidth-e.clientWidth>2)
     return {ratios,bad:overflow.map(e=>[e.className,e.scrollWidth-e.clientWidth])}
    })
    for(const [k,v] of result.ratios)assert.ok(v>=4.5,[palette,k,v].join(' '))
    assert.deepEqual(result.bad,[],JSON.stringify({w,lang,palette,bad:result.bad}))
   }
  }
  await p.setViewportSize({width:980,height:745})
  await emit({init:saved,page:4})
  await tone('light')
  assert.equal(await p.locator('html[data-flat][data-still]').count(),1)
  assert.deepEqual(errors,[])
 }finally{await p.close()}
}
;(async()=>{
 const b=await open()
 try{for(const lang of [0,1])await run(b,lang)}
 finally{await b.close()}
 console.log('Airkeep • EN/RU manual and automatic themes, focus, camera, reduced motion, forced colors, 9 ICO sizes, contrast and six widths passed')
})().catch(err=>{console.error(err);process.exitCode=1})

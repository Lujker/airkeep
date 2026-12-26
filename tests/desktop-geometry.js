// The rectangles are fixtures. No HWND is repositioned and no AppBar is registered.
const assert=require('node:assert/strict')
const plan=require('../labs/pulse-desktop/display-plan')
const screen=(id,x,y,w,h,dpi,primary=false)=>({id,primary,bounds:{x,y,w,h},work:{x,y,w,h:h-41},dpi})
const main=screen('a',0,0,1920,1080,120,true)
const left=screen('b',-1920,-520,1920,1080,192)
const above=screen('c',0,-1440,2560,1440,144)
const mirror={...main,id:'clone'}
const small=screen('d',-800,0,800,600,192)
const scenario=Object.freeze([main,left,above,mirror,small])
const state=JSON.stringify(scenario)
const fit=(r,s)=>assert.deepEqual(plan.overlap(r,s),r)
assert.equal(plan.arrange(scenario).filter(s=>s.bar).length,1)
assert.equal(plan.arrange(scenario,{primary:'b'}).find(s=>s.bar).id,'b')
assert.equal(plan.arrange(scenario,{all:true,fullscreen:'c'}).filter(s=>s.bar).length,2)
assert.equal(plan.arrange(scenario,{all:true}).find(s=>s.id==='d').reason,'small')
const argus={x:1700,y:1008,w:110,h:41}
assert.equal(plan.arrange(scenario,{exclusions:[argus]})[0].reason,'busy')
assert.ok(plan.arrange(scenario,{exclusions:[argus],edges:{a:'top'}})[0].bar)
for(const mode of [{locked:true},{disabled:true},{asleep:true},{explorer:false}]){
 assert.equal(plan.arrange(scenario,{all:true,...mode}).some(s=>s.bar),false)
}
assert.equal(plan.move([],{x:10,y:11,w:22,h:34}),null)
assert.equal(plan.fit({x:1,y:0,w:0,h:1},main.bounds),null)
assert.equal(plan.screens([null,{},main,main,mirror]).length,1)
const inputs=[main,left,above]
let n=0
for(const edge of ['bottom','top'])for(const primary of ['a','b','c'])for(const scale of [96,120,144,192])for(const mask of [1,2,3,4,5,6,7]){
 const monitors=inputs.map((s,i)=>i===1?{...s,dpi:scale}:s).filter((s,i)=>mask&(1<<i))
 const opts={primary,all:true,edges:{a:edge,b:edge,c:edge}}
 const placement=plan.arrange(monitors,opts)
 assert.deepEqual(plan.arrange(monitors,opts),placement)
 assert.equal(placement.length,monitors.length)
 for(const m of placement){
  assert.equal(m.reserved,0)
  assert.ok(m.bar);fit(m.bar,m.work);fit(m.space,m.work)
  assert.equal(plan.overlap(m.bar,m.space),null)
  assert.equal(m.space.h+m.bar.h,m.work.h)
 }
 for(const src of inputs){
  for(const [x,y,w,h] of [[src.bounds.x,src.bounds.y,1200,680],[-1380,-70,655,815],[-4400,-3020,5460,2100],[3400,2000,22,10]]){
   const dest=plan.move(placement,{x,y,w,h},src.dpi,src.id)
   const area=placement.find(s=>s.id===dest.screen)
   fit(dest.box,area.space)
   assert.deepEqual(plan.move(placement,dest.box,dest.dpi,dest.screen),dest)
   assert.equal(plan.overlap(dest.box,area.bar),null)
   if(monitors.includes(main)&&src.id==='a')assert.equal(dest.screen,'a')
   n++
  }
 }
}
assert.equal(JSON.stringify(scenario),state)
console.log(n+' moves · mixed DPI, hot unplug, mirror, negative coordinates, sleep, Explorer loss, presentation, overlapping panel, primary switch, no reservation')

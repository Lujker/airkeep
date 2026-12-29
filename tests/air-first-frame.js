// Optional isolated comparison. Start a fresh browser for each view and
// alternate the two builds. rAF samples describe the renderer, not hardware FPS.
const assert=require('node:assert/strict')
const fs=require('node:fs')
const path=require('node:path')
const {load,open}=require('./air-fixture')

const cases=[
   {from:0,to:2,lang:0,glass:true},
   {from:0,to:1,lang:1,glass:true},
   {from:4,to:0,lang:1,glass:false},
   {from:1,to:0,lang:0,glass:true},
   {from:0,to:4,lang:0,glass:false}
]
async function measure(root,{from,to,lang,glass}){
 const browser=await open()
 try{
   const {p,errors}=await load(browser,{
      root,width:1080,height:850,page:from,lang,prefs:{glass},
      motion:'no-preference',theme:lang?'light':'dark',deferBoard:true
   })
   await p.waitForFunction(()=>performance.getEntriesByName('first-contentful-paint').length)
   const result=await p.evaluate(async target=>{
      const frame=()=>new Promise(r=>requestAnimationFrame(()=>r()))
      const settle=async()=>{
         await Promise.allSettled(document.getAnimations().map(a=>a.finished))
         await frame()
      }
      await settle();await frame()
      const current=()=>document.querySelector('.rail .current')
      const start=current().dataset.nav
      const t=performance.now(),since=()=>performance.now()-t
      document.querySelector('[data-nav="'+target+'"]').click()
      const dispatch=since()
      const timing=current().getAnimations().map(a=>a.effect.getComputedTiming().duration)
      const layout=since()
      const times=[]
      let active=true
      const watch=(async()=>{while(active){await frame();times.push(since())}})()
      await settle()
      const elapsed=since()
      active=false;await watch
      const largest=Math.max(...times.map((n,i)=>n-(times[i-1]||0)))
      return {from:+start,to:+current().dataset.nav,glass:!document.documentElement.hasAttribute('data-flat'),
          dispatch,layout,timing,elapsed,largest,times}
   },to)
   assert.equal(result.from,from)
   assert.equal(result.to,to)
   assert.equal(result.glass,glass)
   assert(result.timing.includes(160))
   assert(result.times.length>1&&result.elapsed>0)
   assert.deepEqual(errors,[])
   return result
 }finally{await browser.close()}
}
const median=values=>values.slice().sort((a,b)=>a-b)[Math.ceil(values.length/2)-1]
;(async()=>{
 const previous=process.argv[2]
 assert(previous,'Pass a trusted earlier src directory')
 for(const name of ['dashboard.html','inbox.js','lookup.js'])assert(fs.statSync(path.join(previous,name)).isFile())
 const columns=['dispatch','layout','elapsed','largest']
 const rows=[]
 for(let pair=0;pair<4;pair++)for(const [i,t] of cases.entries()){
    const data={pair,...t}
    const order=(pair+i)%2?['current','previous']:['previous','current']
    for(const k of order)data[k]=await measure(k==='previous'?previous:'src',t)
    rows.push(data)
    console.log(pair,t.from,t.to,order[0],Math.round(data.previous.elapsed),Math.round(data.current.elapsed))
 }
 const report={}
 for(const t of [...cases,{from:'all'}]){
    const group=rows.filter(r=>t.from==='all'||r.from===t.from&&r.to===t.to)
    const result={}
    for(const key of columns){
       const mid=k=>+median(group.map(r=>r[k][key])).toFixed(1)
       result[key]=[mid('previous'),mid('current'),group.filter(r=>r.current[key]<r.previous[key]).length]
    }
    const label=t.from==='all'?'all':t.from+' to '+t.to
    console.log(label,JSON.stringify(result))
    report[label]=result
 }
 fs.mkdirSync('build/airkeep',{recursive:true})
 fs.writeFileSync('build/airkeep/first-navigation.json',JSON.stringify({rows,report},null,2))
})().catch(err=>{console.error(err);process.exitCode=1})

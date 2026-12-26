// Compare the cost of a combined feed in an isolated browser. An optional
// previous file is a local reference, never a downloaded script.
const {chromium}=require('playwright-core')
const assert=require('node:assert/strict')
const path=require('node:path')
const fs=require('node:fs')
const reference=process.env.PULSE_PRIOR_INBOX
const repeats=reference?3:1
async function measure(browser,version,source){
  const p=await browser.newPage({offline:true,viewport:{width:520,height:730}})
  try{
    await p.setContent('<style>body{background:#242527}#queue{width:412px;height:680px}</style><div id="queue"></div>')
    await p.addScriptTag({path:path.resolve(source)})
    const output=await p.evaluate(async()=>{
      const host=document.getElementById('queue'),at=Date.now()-400
      const feed=globalThis.PulseInbox({host,ru:true,send(){},close(){},visit(){}})
      const root=host.shadowRoot,body=root.getElementById('body')
      const rows=Array.from({length:240},(_,i)=>({
        id:i>=80?i:4000000000133+i,e:[at-60000*i,i>=80?3:8,i>=80?2:7,'task-'+i,'Lab',i+1],
        read:i>100,later:0,back:0,pin:false,first:at,by:i<80?'IDE / project · job':'',
        title:i<80?'Сборка проекта #'+i:'',text:i<80?'Проверка обновлений. '.repeat(5):'',progress:i<80?i:undefined
      }))
      const data={revision:1,rows,unread:101,waiting:0,prefs:{routes:[1,1,1,1,2,2,2,1,1],keep:7,start:1260,end:450,private:false}}
      const percentile=(xs,n)=>+xs.slice().sort((a,b)=>a-b)[Math.ceil(n*xs.length)-1].toFixed(3)
      function update(){
        const packet=structuredClone(data),t=performance.now()
        feed.update(packet)
        void body.scrollHeight
        return performance.now()-t
      }
      const open=update(),initial=body.querySelectorAll('article').length
      const single=async steps=>{
        const times=[]
        for(let i=0;i<steps+6;i++){
          data.revision++
          rows[0].progress=(i*2)%100
          const elapsed=update()
          if(i>=6)times.push(elapsed)
          if(!(i%10))await new Promise(r=>requestAnimationFrame(r))
        }
        return {p50:percentile(times,.5),p95:percentile(times,.95)}
      }
      const first=await single(40)
      let loops=0
      while(body.querySelector('[data-do="more"]')&&loops++<10)body.querySelector('[data-do="more"]').click()
      const complete=body.querySelectorAll('article').length
      body.scrollTop=body.scrollHeight-780
      const anchor=body.scrollTop
      const expanded=await single(40)
      return {open:+open.toFixed(2),initial,first,complete,expanded,stable:Math.abs(body.scrollTop-anchor)<2}
    })
    if(version==='candidate'){
      assert.ok(output.initial<=40&&output.initial>1)
      assert.equal(output.complete,240)
      assert.ok(output.stable)
    }
    const record={version,...output}
    console.log(JSON.stringify(record))
    return record
  }finally{await p.close()}
}
;(async()=>{
 const b=await chromium.launch({channel:process.env.PULSE_BROWSER||'msedge'})
 let out=[]
 try{
   for(let i=0;i<repeats;i++){
     if(reference&&!(i%2))out.push(await measure(b,'prior',reference))
     out.push(await measure(b,'candidate','src/inbox.js'))
     if(reference&&i%2)out.push(await measure(b,'prior',reference))
   }
 }finally{await b.close()}
 if(process.env.PULSE_REPORT)fs.writeFileSync(path.join(process.env.PULSE_REPORT,'inbox-load.json'),JSON.stringify(out,null,2))
})().catch(err=>{console.error(err);process.exitCode=1})

// Independent Windows and WSL snapshots, real frame scheduling, synthetic data only.
const assert=require('node:assert/strict')
const {open,load}=require('./air-fixture')
async function exercise(b,lang){
 const {p,errors}=await load(b,{page:1,prefs:{tree:true},lang})
 try{
   const group=p.locator('[data-row^=g]')
   await p.evaluate(()=>{
     window.arrivals=(reverse=false)=>{
       const rows=[1,2,3,4].map(i=>Object.freeze({
         id:'p'+(i+100)+'-99',pid:i+100,name:i<=2?'Workers & QA':'Others',
         exe:i<=2?'Group.exe':'Second.exe',path:'C:\\Tools\\'+(i<=2?'a_':'b@')+'.exe',
         mem:i*100,cpu:i*2
       }))
       // Different paths with the same original 31-based hash.
       emit({metrics:{...metrics,rows:reverse?rows.reverse():rows}})
     }
     window.refreshGuest=i=>emit({linux:[{machine:cfg.machines[0].name,procs:[
       {pid:233,exe:'sh',token:'a',cpu:0,mem:25},{pid:234,exe:'task',token:'b',cpu:i%4,mem:5}
     ]}]})
     arrivals()
   })
   assert.equal(await group.count(),2)
   const workers=group.filter({hasText:'Workers & QA'})
   const id=await workers.getAttribute('data-row')
   assert.notEqual(id,await group.filter({hasText:'Others'}).getAttribute('data-row'))
   await workers.locator('.twist').click()
   const child=p.locator('[data-row="p101-99"]')
   await child.locator('.val').first().click({modifiers:['Control']})
   await p.evaluate(()=>{for(let i=0;i<22;i++){refreshGuest(i);if(i%3===2)arrivals(i%2===0)}})
   assert.equal(await group.count(),2)
   assert.equal(await workers.getAttribute('data-row'),id)
   assert.equal(await workers.locator('[data-sample=mem]').innerText(),'300 MB')
   assert.equal(await child.getAttribute('aria-selected'),'true')
   assert.equal(await p.locator('[data-row="p102-99"]').count(),1)
   const counts=await p.evaluate(()=>Array.from(document.querySelectorAll('[data-row]'),el=>el.dataset.row))
   assert.equal(new Set(counts).size,counts.length)
   // A changing name and same PID with a new birth token must clear selection.
   await p.evaluate(()=>emit({metrics:{...metrics,rows:[
     {pid:101,id:'p101-100',exe:'Next.exe',name:'<Next>',mem:322}
   ]}}))
   assert.equal(await group.count(),0)
   assert.equal(await child.count(),0)
   assert.equal(await p.locator('[data-row="p101-100"]').getAttribute('aria-selected'),'false')
   assert.equal(await p.locator('[data-row="p101-100"] b').first().innerText(),'<Next>')
   assert.deepEqual(errors,[])
 }finally{await p.close()}
}
async function serial(b,lang){
 const {p,errors,click}=await load(b,{lang,page:1,prefs:{tree:false}})
 try{
   const before=await p.evaluate(()=>{
     // Escaped Unicode, supplementary characters, process identity and icon
     // changes must survive both representations. No live data or commands.
     const path='C:\\Demo\\Отчёт 例.exe'
     const programs=[['test.exe','Проверка 例 & <test> 🟢',path]]
     const rows=[['p501-1945',501,0,500,8,.25,0,0,1]]
     const frame={metrics:{...metrics,processFormat:1,view:1,rows,programs}}
     const text=()=>document.querySelector('[data-row="p501-1945"]')?.innerText
     emit(frame)
     const raw=text()
     emit(JSON.stringify(frame))
     const encoded=text()
     const poison={...frame.metrics,rows:[]}
     for(const v of ['{','[','null','"other"','{"page":0}','{"metrics":null}',
         '{"metrics":{"view":1}}',JSON.stringify({metrics:poison,page:0}),
         JSON.stringify({metrics:{...poison,programs:null}}),
         JSON.stringify({metrics:{...poison,view:2}})])emit(v)
     const stable=text()
     rows[0][4]=17
     window.sampleProcess=JSON.stringify(frame)
     emit(sampleProcess)
     const after=text()
     emit(JSON.stringify({metrics:{...metrics,view:1,processScanFailed:true}}))
     return {raw,encoded,stable,after,failed:text()}
   })
   assert.match(before.raw,/Проверка 例 & <test> 🟢/)
   assert.equal(before.encoded,before.raw)
   assert.equal(before.stable,before.raw)
   assert.match(before.after,/17%/)
   assert.equal(before.failed,before.after)
   await click('page:0')
   await p.evaluate(()=>emit(sampleProcess))
   assert.equal(await p.locator('[data-row]').count(),0)
   assert.deepEqual(errors,[])
   console.log('Text metrics: object parity, Unicode, updates, failed scan, late and invalid frames',lang)
 }finally{await p.close()}
}
async function formats(b,lang){
 const {p,click,errors}=await load(b,{lang,page:1,prefs:{tree:true}})
 try{
   const result=await p.evaluate(()=>{
     const birth='148555444300022211'
     const canvas=document.createElement('canvas')
     canvas.width=canvas.height=2
     const png=canvas.toDataURL().split(',')[1]
     const path='C:\\Apps\\Test & tool.exe'
     const programs=[['Test.exe','Test & <Tool>',path],['Test.exe','Other','D:\\Apps\\Test.exe'],['vmmemWSL','','']]
     const compact=[
        ['p100-'+birth,100,0,240,null,.125,null,18,5],['p101-22',101,0,33,0,0,0,100,1],
        ['p102-0',102,1,44,9,null,.25],['p103-99',103,2,1335,8,null,null,0,2,true]
     ]
     const raw=compact.map(([id,pid,i,mem,cpu,disk,net,ppid,threads,vm])=>({
       id,pid,exe:programs[i][0],name:programs[i][1],path:programs[i][2],mem,cpu,disk,net,ppid,threads,vm
     }))
     const send=x=>emit({metrics:{...metrics,...x}})
     const view=()=>[...document.querySelectorAll('[data-row]')].map(el=>[el.dataset.row,el.innerText,el.querySelector('img')?.getAttribute('src')])
     send({rows:raw,icons:{[path]:png}})
     const before=view()
     send({rows:compact,programs,processFormat:1,iconDelta:true})
     const after=view()
     const open=document.querySelector('[data-row^=g] button.twist')
     open.click()
     const expanded=view()
     // A reordered program table, a skipped update and an emptied icon map
     // must not pin an earlier path or an icon to a different program slot.
     send({processScanFailed:true})
     send({rows:compact.map(r=>r.map((x,i)=>i===2?2-x:x)),programs:programs.slice().reverse(),processFormat:1,icons:{}})
     const remapped=view()
     return {before,after,expanded,remapped}
   })
   assert.deepEqual(result.after,result.before)
   assert.ok(result.before.some(row=>row[2]?.startsWith('data:image/png')))
   assert.ok(result.expanded.some(row=>row[0]==='p100-148555444300022211'&&row[1].includes('Test & <Tool>')))
   assert.ok(result.expanded.some(row=>row[0]==='p101-22'&&row[1].includes('0%')))
   assert.ok(result.remapped.every(row=>!row[2]))
   assert.deepEqual(result.expanded.map(row=>row.slice(0,2)),result.remapped.map(row=>row.slice(0,2)))
   await click('page:0')
   await p.evaluate(()=>emit({metrics:{view:1,rows:[],programs:[],processFormat:1}}))
   await click('page:1')
   await p.evaluate(()=>emit({metrics:{...metrics,view:1,processFormat:1,programs:[['Again.exe','','']],rows:[['p100-2',100,0,10,3,null,null]]}}))
   assert.equal(await p.locator('[data-row="p100-2"] b').first().innerText(),'Again')
   assert.equal(await p.locator('[data-row="p100-148555444300022211"]').count(),0)
   assert.deepEqual(errors,[])
 }finally{await p.close()}
}
async function scroll(b,root,size,lang=0){
 const {p,errors}=await load(b,{root,page:1,width:1280,height:860,lang,prefs:{tree:false}})
 try{
   const run=await p.evaluate(async n=>{
     const rows=Array.from({length:n},(_,i)=>({pid:100+i,id:'p'+i+'-1',exe:'Task'+i+'.exe',cpu:i%8,mem:n-i}))
     emit({metrics:{...metrics,rows}})
     const list=document.querySelector('.list')
     const step=list.querySelector('[data-row]').offsetHeight
     const frames=[],counts=[],misses=[]
     const next=()=>new Promise(resolve=>requestAnimationFrame(resolve))
     await next()
     for(let i=0;i<26;i++){
       const start=performance.now()
       list.scrollTop=step*(i<13?14+i*3:Math.floor((n-65)*(i*17%100)/100))
       list.dispatchEvent(new Event('scroll'))
       await next()
       // Include the virtual row replacement and forced layout, not just the scroll dispatch.
       const nodes=[...list.querySelectorAll('[data-row]')]
       const first=nodes[0].getBoundingClientRect(),last=nodes.at(-1).getBoundingClientRect()
       const box=list.getBoundingClientRect()
       if(first.top>box.top+65||last.bottom<box.bottom-1||!nodes.length)misses.push(i)
       counts.push(nodes.length)
       frames.push(performance.now()-start)
     }
     return {misses,nodes:Math.max(...counts),p95:frames.slice(2).sort((a,b)=>a-b)[22]}
   },size)
   assert.deepEqual(run.misses,[])
   assert.ok(run.nodes<80)
   assert.deepEqual(errors,[])
   console.log('Scroll through layout',root,lang,size,'rows',run.nodes,'mounted, p95',run.p95.toFixed(1),'ms')
 }finally{await p.close()}
}
;(async()=>{
 const b=await open()
 try{
   for(const lang of [0,1]){
     await exercise(b,lang)
     await formats(b,lang)
     await serial(b,lang)
     for(const n of [400,6000]){
       if(process.env.AIR_SCROLL_BASE)await scroll(b,process.env.AIR_SCROLL_BASE,n,lang)
       await scroll(b,'src',n,lang)
     }
   }
   console.log('Windows groups survive Linux refresh, PID reuse, row virtualization, RU and EN')
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})

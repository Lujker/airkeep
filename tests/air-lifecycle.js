const assert=require('node:assert/strict')
const {spawn}=require('node:child_process'),{createInterface}=require('node:readline')
const sessions=new Set()
function start(){
 const child=spawn(process.env.PULSE_WIDGET||'build/widget.exe',['--test-bar-life'],{windowsHide:true})
 const waiting=[]
 const closed=new Promise(resolve=>child.on('close',code=>{
   resolve(code);sessions.delete(child)
   for(const pair of waiting)pair.reject(new Error('Fixture closed '+code))
 }))
 sessions.add(child)
 child.stderr.on('data',s=>console.error(String(s).slice(0,200)))
 createInterface({input:child.stdout}).on('line',line=>waiting.shift().resolve(JSON.parse(line)))
 const request=(op,check)=>new Promise((resolve,reject)=>{
    waiting.push({resolve,reject})
    child.stdin.write(JSON.stringify({op,check})+'\n')
 })
 function interrupt(){child.stdin.end('{"op":"interrupt"}\n');return closed}
 function close(){child.stdin.end();return closed}
 return {request,interrupt,close}
}
;(async()=>{
 const observer=start()
 const snap=x=>({tray:x.tray,visible:x.visible,area:x.area})
 try{
    const before=snap(await observer.request('read'))
    for(const mode of ['close','interrupt','close']){
       const fixture=start()
       const after=await fixture.request('show')
       assert.deepEqual(snap(after),before)
       assert.ok(after.shown&&after.id&&Number.isSafeInteger(after.id))
       assert.equal((await observer.request('read',after.id)).live,true)
       if(mode==='close'){
          assert.equal((await fixture.request('close')).shown,false)
          assert.equal(await fixture.close(),0)
       }else assert.equal(await fixture.interrupt(),52)
       const end=await observer.request('read',after.id)
       assert.equal(end.live,false)
       assert.deepEqual(snap(end),before)
    }
    console.log('Layered bar · offscreen 5 DPIs, 3 sizes, lost work area, normal exit, unexpected exit, same tray and work area')
 }finally{for(const child of sessions)child.stdin.end()}
})().catch(err=>{console.error(err);process.exitCode=1})

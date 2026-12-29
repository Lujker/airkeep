// Separate stdio connections, one volatile registry test hive, no monitor until requested.
const {spawn}=require('node:child_process'),{createInterface}=require('node:readline')
const {randomBytes}=require('node:crypto'),assert=require('node:assert/strict')
const scope='c'+randomBytes(16).toString('hex')
const sessions=new Set()
function start(hub=false,token='',study=false){
 const command=process.env.PULSE_WIDGET||'build/widget.exe'
 const mode=study?'study':'mail',env={...process.env}
 delete env.AIRKEEP_ACTION_KEY;delete env.WSL_PULSE_MAIL_KEY
 if(!hub)env[study?'AIRKEEP_ACTION_KEY':'WSL_PULSE_MAIL_KEY']=token
 const child=spawn(command,['--test-'+mode+(hub?'-hub':'-client'),scope],{windowsHide:true,env})
 const queue=[],lines=createInterface({input:child.stdout})
 const closed=new Promise(resolve=>child.on('close',code=>{resolve(code);sessions.delete(api);while(queue.length)queue.shift()(null)}))
 child.stderr.on('data',x=>console.error(String(x)))
 lines.on('line',line=>{const f=queue.shift();assert(f);f(JSON.parse(line))})
 const ask=o=>new Promise(resolve=>{queue.push(resolve);child.stdin.write(JSON.stringify(o)+'\n')})
 let id=0
 const rpc=(method,params={})=>ask({jsonrpc:'2.0',id:++id,method,params})
 const api={ask,rpc,async init(){
    const result=await rpc('initialize',{protocolVersion:'2025-11-25',capabilities:{},clientInfo:{name:'Same name on both',version:'1'}})
    assert.ok(result?.result)
    api.instructions=result.result.instructions
    child.stdin.write(JSON.stringify({jsonrpc:'2.0',method:'notifications/initialized'})+'\n')
    return (await rpc('tools/list')).result.tools.map(x=>x.name)
 },async invoke(name,args={}){
    const r=await rpc('tools/call',{name:study?name:'pulse_mail_'+name,arguments:args})
    if(r?.result?.isError||r?.error)return false
    return JSON.parse(r.result.content[0].text)
 },close(){child.stdin.end();return closed},closed}
 sessions.add(api);return api
}
module.exports={start,sessions}

// Isolated native model. No live probes, network, jobs or draft writes.
const {spawnSync}=require('node:child_process')
const assert=require('node:assert/strict')
const row=(kind,extra={})=>({kind,name:kind+' sample',machine:'',origin:'',args:'',on:true,skip:false,
  gate:'time',delay:0,limit:55,timeout:90,okTo:-1,...extra})
const part=(graph,name='part')=>({name,graph,on:true,v:2,startAt:0})
const flow=graph=>({...part(graph,'test graph'),windows:true,t:7,a:2,c:0,next:-1,unit:'',script:0,limit:60,machine:''})
function forecast(rule,options={},local=false,reject=false){
 const proc=spawnSync(process.env.PULSE_WIDGET||'build/widget.exe',['--test-forecast'+(local?'-local':'')],{
  input:JSON.stringify({rule,options})+'\n',encoding:'utf8',timeout:15000,windowsHide:true})
 assert.equal(proc.status,reject?3:0,proc.stderr||JSON.stringify(options)+' · '+proc.error)
 if(reject)return
 const result=JSON.parse(proc.stdout.trim().split('\n').at(-1))
 assert.equal(result.executed,false)
 if(!local){
   for(const k of ['variables','frames','args','subject','name'])assert(!Object.hasOwn(result,k))
   assert.doesNotMatch(JSON.stringify(result),/tokenCode|sample|hidden|clipboard|user-name/i)
 }else assert.equal(result.trace.length,result.frames.length)
 return result
}
function exercise(){
 const check=flow([
  row('probe',{sensor:'cpu',out:'usage',okTo:1}),
  row('compare',{arg:'usage',op:'between',value:25,upper:80,out:'acceptable',okTo:2}),
  row('branch',{arg:'acceptable',okTo:3,failTo:4}),
  row('log',{name:'OK'}),row('log',{name:'outside'})])
 for(const op of ['between','outside']){
  check.graph[1].op=op
  for(const cpu of [24,25,79,80,81]){
   const r=forecast(check,{cpu},true),inside=cpu>=25&&cpu<=80
   assert.equal(r.trace.at(-1)[0],inside===(op==='between')?'4':'5')
   assert.equal(r.frames[0].values.usage,cpu)
   assert.equal(r.frames[2].next,r.trace.at(-1)[0])
   assert.deepEqual(r.trace,forecast(check,{cpu}).trace)
  }
 }
 check.graph[1].upper=1
 forecast(check,{},false,true)
 const repeated=flow([row('repeat',{loops:3,interval:2,parts:[part([
  row('probe',{sensor:'cpu',out:'tokenCode',okTo:1}),row('wait',{delay:3})])]})])
 let r=forecast(repeated,{cpu:38},true)
 assert.equal(r.seconds,13)
 assert.equal(r.variables.tokenCode,'•••')
 assert.ok(r.frames.every(f=>!Object.hasOwn(f.values,'tokenCode')||f.values.tokenCode==='•••'))
 assert(!JSON.stringify(r.frames).includes('38'))
 r=forecast(repeated,{targetPath:'1/2/1',outcome:'fail'},true)
 assert.equal(r.ok,false)
 assert.deepEqual(r.variables,{})
 assert.equal(r.seconds,5)
 assert(!r.trace.some(([k])=>k.startsWith('1/3/')))
 const p=flow([row('parallel',{parts:[
  part([row('probe',{sensor:'disk',out:'diskAvailable',delay:5})],'Storage'),
  part([row('probe',{sensor:'online',out:'reachable',delay:2})],'Network')]})])
 const inputs={diskAvailable:2048,reachable:false}
 r=forecast(p,{inputs},true)
 assert.deepEqual(r.variables,inputs)
 assert.equal(r.seconds,5)
 assert.equal(r.frames[3].values.diskAvailable,undefined)
 assert.deepEqual(r.trace,forecast(p,{inputs}).trace)
 for(const targetPath of ['1/3/1','2/1','1/0','01/1','1//1','1/','1/1/1/1','1/1','abc','0','1/-1','1/100/1','/1']){
  forecast(p,{targetPath,outcome:'fail'},false,true)
 }
 forecast(p,{targetPath:'1/1/1',target:0,outcome:'fail'},false,true)
 for(const wrong of [{unknown:2},{reachable:1},{diskAvailable:true},{diskAvailable:-1},{diskAvailable:1.5},{reachable:'secret'}])
  forecast(p,{inputs:wrong},false,true)
 const watch=flow([row('probe',{sensor:'online',out:'network',failTo:2,okTo:1}),
     row('log'),row('log',{name:'Fallback'})])
 r=forecast(watch,{inputs:{network:null}},true)
 assert.deepEqual(r.trace.map(v=>v[1]),['missing','ok'])
 assert(r.ok)
 const guarded=flow([row('wait',{gate:'port',limit:8765,timeout:15,delay:5})])
 assert.equal(forecast(guarded,{}).notes[0][1],'gate_assumed')
 assert.equal(forecast(guarded,{portReady:false}).seconds,20)
 assert.equal(forecast(guarded,{portReady:true}).seconds,5)
 const child=flow([row('sub',{parts:[part([row('wait',{delay:2})])]})])
 assert.equal(forecast(child,{outcome:'timeout',targetPath:'1/1'}).ok,false)
 assert.equal(forecast(child,{outcome:'cancel',targetPath:'1/1'}).cancelled,true)
 assert(forecast(watch,{target:2,outcome:'fail',online:true}).notes.some(n=>n[1]==='not_visited'))
 console.log('PASS dry-run ranges, compile validation, local/MCP parity, nested faults, typed probes, isolated repeats, parallel values and gates')
}
module.exports={forecast,row,flow,part}
if(require.main===module)exercise()

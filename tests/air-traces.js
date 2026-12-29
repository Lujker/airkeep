// Compare the packaged process trace against a simple keyed history. No
// machine data is read. Exercise wraps, missing ticks, swaps and shrinking.
const assert=require('node:assert/strict')
const fs=require('node:fs')
const s=fs.readFileSync('src/dashboard.html','utf8')
const source=s.slice(s.indexOf('function processTraces(){'),s.indexOf('function recordSamples(){'))
assert.match(source,/function processTraces/)
const traces=Function(source+'\nreturn processTraces()')()
let seed=75439,id=0,revision=0
const rand=n=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)%n)
let tick=0
const readings=new Map()
function step(rows,failed=false,rebind=true){
  ++tick
  if(rebind)revision++
  const index=new Map(rows.map(r=>[r.id,r]))
  traces.push(rows,index,revision,tick,failed)
  if(!failed){
    for(const k of readings.keys())if(!index.has(k))readings.delete(k)
    for(const row of rows){
      if(!readings.has(row.id))readings.set(row.id,new Map())
      readings.get(row.id).set(tick,[row.cpu,row.mem])
    }
  }
  assert.equal(traces.size,readings.size)
  for(const [key,trace] of readings)for(let t=Math.max(0,tick-60);t<=tick;t++){
     const v=trace.get(t)
     for(let i=0;i<2;i++){
        const expected=Number.isFinite(v?.[i])?Math.fround(v[i]):null
        assert.equal(traces.at(key,t,i===1),expected)
     }
  }
}
function make(pid){return {id:'p'+pid+'-'+(++id),cpu:rand(999)/100,mem:rand(65536)*.12345}}
let rows=Array.from({length:300},(_,i)=>make(i))
step(rows)
for(let i=1;i<=274;i++){
   const changed=!(i%4)
   if(changed){
      const size=i%32?rand(220)+1:4
      while(rows.length>size)rows.splice(rand(rows.length),1)
      while(rows.length<size)rows.splice(rand(rows.length+1),0,make(rand(50)))
      rows.reverse()
   }
   for(const r of rows){r.mem=rand(17)?rand(5000)/3:null;r.cpu=rand(259)?rand(85):NaN}
   step(rows,i%17===2,changed)
}
step([])
const newer=make(42)
step([newer])
for(let n=0;n<68;n++)step([newer],n%13===4,false)
step([{...newer,id:'p42-999'}])
assert.equal(traces.at('p42-999',tick-1,false),null)
traces.clear()
assert.equal(traces.size,0)
assert.equal(traces.at('p42-999',tick,true),null)
console.log(tick,'history ticks · full 61 samples, stable identities, reused PIDs, failures, shrinkage and release passed')
// An unavailable WSL counter (e.g. after reset) must split both segments.
const guest=s.slice(s.indexOf('function guestSpark('),s.indexOf('function graphD('))
const spark=Function('const round=x=>Number(x.toFixed(1)),num=Number.isFinite;\n'+guest+'\nreturn guestSpark')()
for(const readings of [[1,2,null,5,7],[1,1,undefined,3,2],[0,2,NaN,3,0]]){
  const paths=Array.from(spark(readings).matchAll(/ d="([^"]*)"/g),v=>v[1])
  assert.equal(paths.length,2)
  assert.ok(paths.every(x=>x.split('M').length===3&&!/NaN|undefined|Infinity/.test(x)))
}
assert.doesNotMatch(spark([null,undefined]),/d="M/)
console.log('WSL readings keep holes in line and fill after a missing network observation')

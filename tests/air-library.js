'use strict'
const assert = require('node:assert/strict')
const {evaluate,fingerprint} = require('../labs/airkeep-platform/library')
const watch = {kind:'system-space',schema:1,belowMiB:12288,time:'19:30'}
const bytes = Buffer.from(JSON.stringify(watch))
const id = 'demo/space'
const trusted = {verified:true, online:true, catalog:'local', publishers:['demo'], lastChecked:650,
  lastSequence:30, installed:{}, approved:{}, revoked:[]}
const ref = {catalog:'local',publisher:'demo',id:'space',sequence:30,revision:1,expires:1000,bytes:bytes.length,sha:fingerprint(bytes)}
const decide = (access={},patch={},file=bytes,now=670) =>
  evaluate({...trusted,...access},{...ref,...patch},file,now)
assert.deepEqual(decide(),{state:'review',id,needs:['free-space','local-notification']})
const approved = {approved:{[id]:ref.sha}}
assert.deepEqual(decide(approved),{state:'draft',id,enabled:false,belowMiB:12288,time:'19:30'})
const reject = (reason,...inputs)=>assert.deepEqual(decide(...inputs),{state:'blocked',reason})
reject('origin',{verified:false})
reject('origin',{}, {publisher:'unknown'})
reject('origin',{}, {catalog:'another'})
reject('origin',{}, {id:'../command'})
reject('offline',{...approved,online:false})
reject('older',{}, {sequence:29})
reject('older',{installed:{[id]:{revision:2,sha:ref.sha}}})
reject('older',{installed:{[id]:{revision:1,sha:'a'.repeat(64)}}})
reject('expired',{}, {expires:670})
reject('expired',{lastChecked:690})
for(const revoked of [ref.sha,id,'demo'])reject('revoked',{...approved,revoked:[revoked]})
reject('integrity',approved,{bytes:1})
reject('integrity',approved,{},Buffer.alloc(bytes.length))
const file = obj=>Buffer.from(JSON.stringify(obj))
for(const data of [file({...watch,execute:'anything'}),file({...watch,time:'24:00'}),file({...watch,belowMiB:0}),
  file({...watch,enabled:true}),file({...watch,kind:'script'}),file([]),Buffer.from([255]),Buffer.from('{')])
    reject('schema',approved,{sha:fingerprint(data),bytes:data.length},data)
const next = file({...watch,time:'10:00'})
assert.equal(decide(approved,{revision:2,sha:fingerprint(next)},next).state,'review')
assert.equal(Object.keys(trusted.installed).length,0)
console.log('Offline policy simulation passed. Source, expiry, version, revocation, altered bytes, permissions and draft only.')

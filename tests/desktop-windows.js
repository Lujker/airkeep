// Window targeting is tested with mutable fixture data. No native process access.
const assert=require('node:assert/strict')
const index=require('../labs/pulse-desktop/objects.js')
const records=[
 {id:'a',pid:21,app:'editor',title:'View',born:'133918442120000010',desktop:0,monitor:0,serial:25},
 {id:'b',pid:21,app:'editor',title:'View',born:'133918442120000010',desktop:0,monitor:1,serial:27},
 {id:'c',pid:26,app:'editor',title:'View',born:'133918442120000011',desktop:1,monitor:1},
 {id:'d',pid:38,app:'console',title:'View',born:4813,desktop:0,blocked:true},
 {id:'e',pid:42,app:'packaged',title:'View',born:4833,desktop:0,packaged:true,preview:false},
 {id:'f',pid:101,app:'hover',title:'Private number',born:1,desktop:0,private:true},
 {id:'g',pid:34,app:'unknown',title:'Unknown',born:0,desktop:0},
 {id:'h',pid:35,app:'cloaked',title:'Invisible',born:123,desktop:0,cloaked:true}
]
const w=index.windowsIndex(records,0)
assert.equal(w.groups.get('editor').length,2)
assert.equal(w.processes.get(index.processKey(records[0])).windows.length,2)
assert.equal(index.windowsIndex(records).groups.get('editor').length,3)
assert.equal(w.byWindow.get('h'),undefined)
const ticket=index.intent(records[0],'close')
const change=x=>[{...records[0],...x}]
assert.equal(index.check(records,ticket).window.id,'a')
for(const x of [{pid:41},{born:'133918442120000011'},{id:'r'},{serial:26},{closed:true},{app:'fake'},{cloaked:true}])
 assert.equal(index.check(change(x),ticket).reason,'gone')
assert.equal(index.check(records.slice(1),ticket).reason,'gone')
assert.equal(index.check(change({blocked:true}),ticket).reason,'restricted')
assert.equal(index.check([...records,records[0]],ticket).reason,'gone')
assert.equal(index.check(change({title:'Different'}),ticket).window.id,'a')
assert.equal(index.intent(records[6],'move').reason,'unknown')
assert.equal(index.intent(records[4],'terminate').reason,'broker')
assert.ok(index.check(records,index.intent(records[4],'close')).window)
assert.equal(index.intent(records[4],'thumbnail').reason,'preview')
assert.equal(index.intent(records[5],'thumbnail').reason,'preview')
assert.equal(index.intent(records[3],'top').reason,'restricted')
assert.equal(index.intent({...records[3],blocked:false,self:true},'terminate').reason,'self')
assert.equal(index.processKey({...records[0],born:133918442120000010}),'')
assert.equal(index.processKey({...records[0],pid:-1}),'')
const names=['editor','console','hover']
const payload=index.save(['editor','editor','hidden','console','__proto__','bad!','constructor'],[...names,'__proto__','constructor'])
assert.ok(!/133918|Private|View|21|title/.test(payload))
assert.deepEqual(index.read(payload,names),['editor','console'])
assert.deepEqual(index.read('invalid',names,['hover']),['hover'])
assert.deepEqual(index.read('{"schema":12,"pins":["console"]}',names,['editor']),['editor'])
assert.deepEqual(index.read('{"schema":1,"pins":["unknown","hover"]}',names),['hover'])
assert.deepEqual(index.read('x'.repeat(17000),names),[])
assert.deepEqual(index.read(index.save([],names),names,['editor']),[])
console.log('Window census · same title, multi-window PID, UWP/elevation fixtures, duplicate handle, serial and 64-bit birth stamp changes, display, pins and unknown identities passed.')

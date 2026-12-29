// Optional local walkthrough of the same renderer used by WebView2. Build from
// the allowlisted UI and invented fixtures only. No inventory or host adapter.
const fs=require('node:fs')
const path=require('node:path')
const {showFixture}=require('./air-fixture')
const {populate}=require('./air-pages')
const {sample}=require('./air-clean')
const root=path.resolve(__dirname,'..')
const source=file=>fs.readFileSync(path.join(root,'src',file),'utf8').replaceAll('\r\n','\n')
const version=source('version.h').match(/PULSE_VERSION "([^"]+)"/)[1]
const html=path.join(root,'build/airkeep/Airkeep-Try.html')

function bridge(){
 window.airGuideSample=true
 window.airPreview={
   addEventListener:(key,handler)=>{
     if(key==='message')window.emit=data=>handler({data:structuredClone(data)})
   },
   postMessage:msg=>queueMicrotask(()=>window.simulate?.(msg))
 }
 // No links, browser navigation or Windows drag-and-drop in this sample.
 addEventListener('click',e=>{
   if(e.composedPath().some(el=>el.tagName==='A')){
     e.preventDefault();e.stopImmediatePropagation();window.localWarning?.()
   }
 },true)
 for(const name of ['drop','dragover'])addEventListener(name,e=>{
    if(e.dataTransfer?.types.includes('Files')){
       e.preventDefault();e.stopImmediatePropagation()
       if(name==='drop')window.localWarning?.()
    }
 },true)
}
function start(data){
 const lang=data.lang,T=(en,ru)=>lang?ru:en
 const prefs={}
 showFixture({lang,page:0,theme:data.theme,version:data.version,prefs})
 // The 5 s chart and the 3 s diagnostic history sample one curve. The
 // memory warning began 150 seconds ago and the CPU has three brief peaks.
 const reading=age=>{
    const ram=age<=150?88+1.9*Math.sin(age/18):65+Math.sin(age/43)*4+Math.sin(age/9)*1.6
    const peak=Math.max(...[120,420,810].map(k=>Math.exp(-(((age-k)/10)**2))))
    const cpu=28+10*Math.sin(age/18)+4*Math.sin(age/5)
    return {memory:16*ram/100,cpu:cpu+(94-cpu)*peak,vmGB:2.58-Math.min(age,600)/1200}
 }
 populate({lang,version:data.version,reading})
 // Keep the invented calendar but distinguish two real moments in the walkthrough.
 const atFixed=performance.now(),calStart=Date.now(),clock=()=>calStart+Math.floor(performance.now()-atFixed)
 window.Date=class DemoDate extends Date{
    constructor(...args){super(...(args.length?args:[clock()]))}
    static now(){return clock()}
 }
 const now=Math.floor(Date.now()/60000)
 const recent=new Date((now-3)*60000).toISOString()
 const samples=Array.from({length:60},(_,i)=>{
   const q=reading((59-i)*60)
   return [now-59+i,Math.round(q.cpu),Math.round(100*q.memory/16),null,0,'Windows','browser.exe',1,'edit.exe',1]
 })
 const timeline={enabled:true,retention:2,now,samples,events:[],buckets:Array.from({length:1440},(_,i)=>{
   const t=Math.floor(now/30)*30-(1439-i)*30,n=Math.min(30,now-t+1)
   const cpu=15+(i>=720?12:0)+Math.round(8*Math.sin(i/23)),ram=i>=720?65:52
   return [t,t+n-1,n,cpu*n,ram*n,2100*n,7*n,n,n,cpu+26,ram+10,3200,14]
 })}
 emit({timeline})
 feed.rows.push({...feed.rows[0],id:5,cursor:5,read:true,urgent:false,question:false,
    e:[Date.now()-400000,8,7,'','',1],title:T('Analysis started','Анализ начат'),text:T('Reviewing the last hour','Проверяем последний час')})
 feed.failed=false
 emit({mail:feed})
 emit({admin:{active:false,installed:false},recovery:{result:0,available:false}})
 emit({agent:{level:0,path:'WslPulse.exe',actionClients:{targets:[],clients:[],audit:[],revision:'',locked:true}}})
 const channelId='c'+'6'.repeat(32)
 const channels=[{id:channelId,enabled:true,agent:false,kind:'discord',label:T('Build notices','Уведомления о сборке'),host:'discord.com',method:'POST',fields:''}]
 const model=data.rehearsal[lang]
 cfg.rules.push(model.rule)
 emit({connectionTargets:channels})
 const note=label=>parent.postMessage({kind:'air-note',label},'*')
 const unsupported=window.localWarning=()=>note('offline')
 const sourceRows=['Calendar','Browser','Notes','Player','Mail','Drive','Screen','Studio'].map((name,i)=>({
   name,source:i%2?'HKCU · Run':'Startup',publisher:'Demo',on:!(i%3),editable:false,canToggle:false,target:'C:\\Programs\\'+name+'.exe'
 }))
 const services=['Search','Bluetooth','Clock','Camera','Printing','Audio','Network','Display','Storage','Power','Sync','Update'].map((name,i)=>({
   id:'Demo'+name,name:T(name+' service','Служба '+name),description:T('Example service','Тестовая служба'),pid:i%4?400+i:0,
   state:i%4?4:1,mode:i%3?2:3,stop:false,delayed:i===4
 }))
 const sources={apps:[],external:sourceRows,tasks:[
    {name:T('Calendar at sign-in','Календарь при входе'),image:sourceRows[0].target,on:true,delay:'PT5S',editable:false}
 ]}
 const plans=[{name:T('Balanced','Сбалансированная'),kind:'balanced'},{name:T('Power saver','Экономия энергии'),kind:'save'}]
 let plan=0,powerRevision=1
 const steps=['CPU',T('Memory','Память'),T('Disk','Диск'),T('Network','Сеть'),'GPU','WSL']
 const bar={order:[0,1,2],screens:[{width:1920,height:1040,primary:true}],density:1,upper:false,screen:0,apps:true,enabled:true,conflict:false,shortcut:true}
 cfg.layout={bar,mask:63,inbox:true,preview:true,order:[0,1,2,3,4,5],tiles:steps.map(name=>({name,group:0,expanded:true,enabled:true,blocks:[],buttons:[]}))}
 // The walkthrough represents one machine. Every view consumes the same
 // reading, including the disk counter after a simulated cleanup.
 const diskC={drive:'C:',free:5100,total:121024}
 let freeBytes=diskC.free*1048576
 const used=metrics.memory
 metrics.volumes=[diskC]
 Object.assign(metrics.rows[1],{mem:3680,cpu:4.7})
 Object.assign(metrics.rows[2],{mem:1996,cpu:5.7})
 cfg.startup=[]
 const modes={active:0,previous:0,rev:7,protected:[],hotkeys:false,warn:false,autoEco:false,threshold:85,duration:60,profiles:['Original','Work','Development','Gaming','Eco','Night'].map(name=>({name,skip:[],apps:false,optional:false,budget:0,refresh:0,trigger:'',value:''}))}
 const body={active:0,rev:7,interval:2,effective:2,regular:2,temporary:false,
  trial:{active:false,left:0,serial:8,seconds:0,profile:-1},comparison:null,
  series:Array.from({length:301},(_,i)=>{
    const age=(300-i)*3,{memory,cpu,vmGB}=reading(age)
    return [age*1000,Math.round(memory/16*100),Math.round(cpu),Math.round((16-memory)*1024),Math.round(vmGB*1024),Math.round(302+12*Math.sin(i/17)+i*.09),71,23,1550]
  }).filter((_,i)=>i<75||i>102),
  findings:{ram:{state:'growth',personal:true,baseline:{n:38,lo:65,hi:72},enough:true,delta:23,minutes:5,peaks:1,threshold:85},
   cpu:{state:'repeated',baseline:{n:0},peaks:3,threshold:85},vm:{state:'short',baseline:{n:11}},pulse:{state:'normal',baseline:{n:96,lo:220,hi:430},enough:true},
   system:{disk:diskC,login:{wait:6800,post:3900,before:{hi:3500,n:8}}}},
  analysis:{memory:{points:273,covered:813,gaps:1,ongoing:true,sufficient:true,current:150},cpu:{ongoing:false,current:0},selfAvg:.21,selfPeak:1.75,readUs:1700,peakUs:4900,samples:273},
  details:{parts:[{count:1,ws:43,private:72,cpu:.03},{count:1,ws:26,private:41,cpu:.01},{count:6,ws:265,private:210,cpu:.19}],pulse:323,appCpu:23,commit:71,ageMs:630,service:false,installed:false,webAvailable:true,ready:true,runningKnown:true},
 }
 const publish=snapshot=>{
    // Freeze a matching diagnostic snapshot until the next sample.
    const groups=new Map()
    for(const r of snapshot.rows){
       if(r.vm)continue
       const key=r.exe.toLowerCase()
       const item=groups.get(key)||{name:r.exe,count:0,ram:0,cpu:0}
       item.count++;item.cpu+=r.cpu;item.ram+=r.mem
       groups.set(key,item)
    }
    const leaders=field=>[...groups.values()].sort((a,b)=>b[field]-a[field]).slice(0,4)
    body.top=leaders('ram');body.cpuTop=leaders('cpu')
    const {total,memory,cpu,vmGB}=snapshot
    Object.assign(body,{total:total*1024,free:Math.round((total-memory)*1024),vm:Math.round(vmGB*1024),memory:Math.round(100*memory/total),cpu})
    body.series[body.series.length-1]=[0,body.memory,cpu,body.free,body.vm,body.details.pulse,71,23,1550]
    snapshot.leaders=[{key:'mem',count:body.top[0].count,exe:body.top[0].name,value:body.top[0].ram},
                      {key:'cpu',count:body.cpuTop[0].count,exe:body.cpuTop[0].name,value:body.cpuTop[0].cpu}]
    emit({metrics:snapshot})
 }
 body.findings.applications={at:now,tracked:metrics.rows.length,items:[
   {app:metrics.rows[1].exe,pid:metrics.rows[1].pid,kind:'rise',from:1890,peak:3830,to:3680,n:60},
   {app:metrics.rows[2].exe,pid:metrics.rows[2].pid,kind:'bursts',from:3,peak:81,n:12}]}
 body.findings.system.delays={items:[{app:'Studio.exe',time:recent,total:8200,extra:2300}]}
 publish(metrics)
 emit({config:cfg})
 emit({modes,targets:[]})
 emit({modeStatus:body})
 emit({windows:services})
 emit({sources})
 let page=0,freeze=false,tick=0,board={},scan=null,files=[...data.cleanup.rows,
   ...[['nested','Reports\\session.log'],['trace','launch.etl'],['crash','sample.exe.122.dmp']].map(([kind,name],i)=>({id:5+i,kind,name,bytes:(14+i)*1048576,modified:Date.now()-55*86400000}))
 ].map(r=>({...r,packable:r.bytes>=65536,allocated:r.bytes,compressed:false}))
 const read=()=>emit({mail:feed})
 function inbox(m){
   const item=feed.rows.find(r=>r.id===m.id)
   if(['read','pin'].includes(m.op)&&item)item[m.op]=!!m.on
   if(m.op==='remove')feed.rows=feed.rows.filter(r=>r!==item)
   if(m.op==='later'&&item)item.later=m.mins?Date.now()+m.mins*60000:0
   if(m.op==='settings')feed.prefs=m.prefs
   if(m.op==='clear')feed.rows=[]
   if(m.op==='seen')for(const x of feed.rows){
      if(!x.later&&(!m.entries||m.entries[x.id]===(x.cursor||Math.max(x.e[0],x.back||0))))x.read=true
   }
   if(m.op==='reply'&&item){
      Object.assign(item,{sent:true,reply:false,question:false,read:true})
      note('reply')
   }
   if(m.op==='open'||m.op==='close')feed.open=m.op==='open'
   if(m.op==='test')note('offline')
   feed.revision++
   feed.unread=feed.rows.filter(x=>!x.read&&!x.later).length
   feed.waiting=feed.rows.filter(x=>x.question&&!x.later).length
   read()
   if(page===4)renderBar()
 }
 function disk(m){
    const send=out=>emit({housekeeping:out})
    if(m.op==='cancel'){
      clearInterval(scan);scan=null
      send({op:'scan',cancelled:true,count:39});return
    }
    if(m.op==='folder'||m.op==='compare'){
       const MiB=1048576,root='D:\\Media'
       const dirs=[['Projects',430],['Video clips',200],['Cache',130],['Icons',60],['Textures',55],['Assets',40],['Notes',12]]
       const rows=dirs.map(([name,mb],i)=>({id:i+1,name,bytes:mb*MiB,kind:'folders',parent:0,path:root+'\\'+name,files:i+7}))
       const old={id:20000,name:'demo.tar',bytes:400*MiB,parent:1,kind:'large',path:root+'\\Projects\\demo.tar',modified:Date.now()-320*86400000}
       const copy={id:20001,name:'cover.png',bytes:72*MiB,parent:0,kind:'large',path:root+'\\cover.png'}
       rows.push(old,{...old,id:21000,kind:'older'},copy)
       const compared=m.op==='compare'
       if(compared)rows.push({...copy,id:30001,kind:'dup',group:1},{...copy,id:30002,parent:3,kind:'dup',group:1,path:root+'\\Cache\\cover.png'})
       return send({op:m.op,token:'demo',root,bytes:1000*MiB,older:1,olderBytes:old.bytes,count:78,files:71,rows,compared})
    }
    if(m.op==='apps')return send({op:'apps',rows:sourceRows.map((x,i)=>({kind:'apps',id:i+1,scope:i%2?'user':'system',
       name:x.name,reportedDate:'2025-03-19',bytes:(520-i*50)*1048576}))})
    if(m.op==='scan'){
       clearInterval(scan)
       let count=0
       scan=setInterval(()=>{
         count=Math.min(count+34,data.cleanup.count)
         send({op:'scan',progress:true,count})
         if(count===data.cleanup.count){
           clearInterval(scan);scan=null
           send({...data.cleanup,dumps:'C:\\Data\\CrashDumps',rows:files.filter(r=>(m.groups||['tmp','log']).includes(r.kind))})
         }
       },150)
       return
    }
    if(['prepare','remove','expand','compress'].includes(m.op)){
       const chosen=files.filter(r=>m.ids.includes(r.id))
       const sum=list=>list.reduce((v,r)=>v+r.bytes,0)
       if(m.op==='prepare')return send({op:'prepare',mode:m.mode||'delete',proof:'local',total:sum(chosen),count:chosen.length})
       if(m.op!=='remove'){
          const total=()=>chosen.reduce((n,r)=>n+r.allocated,0),allocatedBefore=total(),availableBefore=freeBytes
          for(const row of chosen){row.compressed=m.op==='compress';row.allocated=row.compressed?Math.ceil(row.bytes*.5):row.bytes}
          const allocatedAfter=total()
          freeBytes+=allocatedBefore-allocatedAfter
          diskC.free=Math.floor(freeBytes/1048576)
          emit({modeStatus:body})
          return send({op:m.op,report:{mode:m.op,availableBefore,availableAfter:freeBytes,allocatedBefore,allocatedAfter,planned:sum(chosen),bytes:sum(chosen),changed:chosen.length,removed:0,skipped:0,issues:[]}})
       }
       const skipped=chosen.filter(r=>r.id===3)
       const bytes=sum(chosen)-sum(skipped)
       files=files.filter(r=>!chosen.includes(r)||skipped.includes(r))
       const availableBefore=freeBytes
       const occupied=chosen.reduce((n,r)=>n+(skipped.includes(r)?0:r.allocated),0)
       freeBytes+=Math.floor(occupied/4096)*4096
       diskC.free=Math.floor(freeBytes/1048576)
       emit({modeStatus:body})
       send({op:'remove',report:{availableBefore,availableAfter:freeBytes,planned:sum(chosen),bytes,removed:chosen.length-skipped.length,skipped:skipped.length,issues:skipped.map(r=>({name:r.name,reason:'changed'}))}})
       note('local');return
    }
    unsupported()
    send({op:m.op,cancelled:true})
 }
 const directory=[['/',28950,'root','drwxr-xr-x'],['/home',18120,'root','drwxr-xr-x'],['/usr',6730,'root','drwxr-xr-x'],
   ['/var',2700,'root','drwxr-xr-x'],['/opt',1400,'root','drwxr-xr-x'],['/home/demo',18120,'demo','drwxr-x---'],
   ['/home/demo/projects',14720,'demo','drwxr-x---'],['/home/demo/archive',3400,'demo','drwxr-x---'],
   ['/home/demo/projects/client',8850,'demo','drwxr-x---'],['/home/demo/projects/server',5870,'demo','drwxr-x---']]
 const work={
    disk:{folder:'/',directories:directory},io:{io:{44:['node',20971520,1048576]}},
    net:{flags:3,localHttp:true,dns:['192.0.2.1'],routes:['default via 192.0.2.1'],devices:[['eth0',12345678,43210120,0,0]],sockets:[['tcp','LISTEN','127.0.0.1:8080','node']]},
    packages:{packages:[['tar','1.35',439],['git','2.45',28400],['curl','8.6',773]],total:3,manager:'deb'},
    journal:{events:[[Date.now()*1000,3,'web.service','Connection timed out'],[(Date.now()-40000)*1000,4,'cron.service','Sample job finished']]},
    cache:{items:[{key:'apt',path:'/var/cache/apt/archives',size:145},{key:'journal',path:'/var/log/journal',size:411}]},
    copies:{availableMB:82500,homes:[{name:'Ubuntu-24.04~20261216-090000.tar.gz',size:2690}],copies:[]},
    host:{revision:'b'.repeat(64),values:{memory:'8gb'},wslVersion:'2.5.0',reclaim:true},
    config:{revision:'a'.repeat(64),values:{'boot.systemd':'true'}}
 }
 const filesInfo=[['/home/demo/notes.txt','# Airkeep\nA small offline example.\n'],['/home/demo/projects/README.md','# Demo workspace\n'],['/var/sample.log','10:15 Sample job completed\n']]
 const catalog={feeds:[],items:[['Ubuntu-24.04','Ubuntu 24.04 LTS'],['Debian','Debian GNU/Linux'],['FedoraLinux','Fedora Linux'],['kali-linux','Kali Linux Rolling']].map(([id,title])=>({id,title,source:'WSL'}))}
 const getDir=path=>path.slice(0,path.lastIndexOf('/'))||'/'
 const directoryContents=dir=>[
   ...directory.filter(([p])=>p!=='/'&&getDir(p)===dir).map(([p,,owner,mode])=>[p,null,owner,mode,false,'']),
   ...filesInfo.filter(([p])=>getDir(p)===dir).map(([p,value])=>[p,value.length,'demo','-rw-r--r--',false,''])
 ]
 function workspace(m){
   const {machine,op}=m
   const send=data=>emit({workspace:{machine,op,data}})
   const path=m.folder||'/'
   if(op==='browse')return send({folder:path,entries:directoryContents(path),more:0})
   if(op==='preview')return send({path,text:filesInfo.find(x=>x[0]===path)?.[1]})
   if(op==='detail'){
     const entry=directory.find(([key])=>key===path)
     const owner=entry?.[2]||'demo',id=owner==='demo'?1000:0
     const children=directoryContents(path),dirs=children.filter(x=>x[1]===null).length
     return send({path,mode:entry?.[3]||'-rw-r--r--',owner,group:owner,uid:id,gid:id,inode:59103,
       links:entry?2:1,permissions:entry?(entry[3]==='drwxr-x---'?'0o750':'0o755'):'0o644',modified:1795002600,metadata:1795002400,accessed:1795012900,
       ...(entry?{dirs,files:children.length-dirs,symlinks:0}:{})})
   }
   if(op==='disk')return send({folder:path,directories:directory.filter(([p])=>path==='/'||p===path||p.startsWith(path+'/'))})
   if(Object.hasOwn(work,op)&&!m.action&&!m.verify)return send(work[op])
   unsupported();send({error:'unavailable'})
 }
 const refresh=()=>{
   if(freeze||document.hidden||![0,1].includes(page))return
   tick++
   advanceSeconds(2)
   const change=metrics.rows.map((r,i)=>({...r,cpu:+Math.max(.1,r.cpu+Math.sin((i+tick)*.63)*.25).toFixed(2)}))
   if(tick%8===1||tick%8===2)change.pop()
   publish({...metrics,rows:change,view:page,cpu:28+Math.sin(tick/4)*9,memory:used+Math.cos(tick/5)*.06,
      gpu:24+Math.sin(tick*.67)*5,down:2.08+Math.sin(tick*.37),disk:2+Math.cos(tick/6)})
 }
 const favorites=new Map()
 let tile=0
 let ticket=0,lastPaint=null
 // Compose each row once from the native test renderer. The individual
 // pieces keep every order and size usable without hundreds of full rows.
 async function renderBar(){
    const sample=data.tiles[lang]||{}
    const dark=document.documentElement.dataset.tone==='dark'
    const chosen=data.bars.find(v=>v.apps===bar.apps&&v.ru===!!lang&&v.dark===dark&&v.size===bar.density&&v.order.join('')===bar.order.join(''))
    const art=data.pieces.find(v=>v.ru===!!lang&&v.dark===dark&&v.size===bar.density)
    if(!chosen||!art)return
    const action=feed.waiting?1:feed.rows.some(x=>x.progress===73&&!x.later)?2:0
    const activity='mail'+feed.unread+'-'+action
    const key=[+dark,chosen.size,chosen.order.join(''),+chosen.apps,activity].join('_')
    const selected=++ticket
    if(lastPaint?.key!==key){
       const parts=[chosen.apps?'apps':'home',activity,'stats']
       const pieces=await Promise.all(chosen.order.map(async i=>{
          const el=new Image()
          el.src='data:image/png;base64,'+art[parts[i]]
          await el.decode()
          return el
       }))
       if(selected!==ticket)return
       const row=document.createElement('canvas'),scale=pieces[0].naturalHeight/chosen.height
       row.width=Math.round(chosen.width*scale);row.height=pieces[0].naturalHeight
       const pen=row.getContext('2d')
       pieces.forEach((v,i)=>pen.drawImage(v,Math.round(chosen.groups[i][0]*scale),0))
       lastPaint={key,image:row.toDataURL('image/png').split(',')[1]}
    }
    const preview={...chosen,image:lastPaint.image}
    emit({tileImages:{...sample,tile,bar:preview,card:sample.tile===tile?sample.card:null}})
    const result=document.getElementById('akIsleSample')
    if(result)result.dataset.painted=key
 }
 window.simulate=m=>{
   switch(m.cmd){
    case 'agent':
      if(m.op!=='read')return unsupported()
      return
    case 'view':
      freeze=m.freeze
      if(m.page!==page){
        page=m.page
        if(page===1||page===0)refresh()
        if(page===9)emit({modeStatus:body})
      }
      if(page===4&&m.tile!=null){tile=m.tile;renderBar()}
      return
    case 'listWindows':case 'refreshServices':return emit({windows:services})
    case 'sources':return emit({sources})
    case 'catalog':return emit({catalog:{apps:sourceRows.map(r=>({name:r.name,path:r.target}))}})
    case 'studioLoad':return emit({studio:board})
    case 'studio':{
       if(m.layout?.nodes){
          board=structuredClone(m.layout)
          if(Array.isArray(m.rules))cfg.rules=m.rules
          if(Array.isArray(m.steps))cfg.flow.steps=m.steps
          for(const plan of m.plans||[]){
            const host=cfg.machines.find(h=>h.name===plan.name)
            if(host)Object.assign(host,{start:plan.login,delay:plan.delay,keep:plan.keep,recover:plan.recover,plan:plan.plan})
          }
          emit({config:cfg,studio:board,studioResult:true});note('local')
       }else{emit({studioResult:false});unsupported()}
       return
    }
    case 'mail':return inbox(m)
    case 'forecast':{
       // Replay native traces only for the unmodified example and inputs.
       const sample=m.options||{},ref=model.rule
       const signature=rule=>JSON.stringify(rule.graph.map(step=>Object.keys(step).sort().map(k=>[k,step[k]])))
       const isExample=m.rule?.name===ref.name&&m.rule?.graph?.length===ref.graph.length&&
         signature(m.rule)===signature(ref)&&(m.rule.startAt||0)===0&&sample.outcome==='ok'
       const state=sample.inputs&&Object.hasOwn(sample.inputs,'connected')?sample.inputs.connected:sample.online
       const result=isExample&&model.traces[state===false?'offline':state===true?'online':state===null?'missing':'unknown']
       if(!result)note('model')
       return emit({forecast:{id:m.id,valid:!!result,result:result||null}})
    }
    case 'connections':
       if(m.op==='preview'&&m.id===channelId)return emit({connectionTargets:channels,connectionPreview:{
         id:channelId,method:'POST',fields:['allowed_mentions','content'],kind:'discord',confirmation:'id'}})
       if(m.op==='read')return emit({connectionTargets:channels})
       return unsupported()
    case 'timeline':
       if(m.op==='read')return emit({timeline})
       return unsupported()
    case 'localPower':{
      if(m.op!=='read'){
        if(m.revision!==powerRevision||!(m.op==='choose'&&plans[m.index]||m.op==='restore'))return unsupported()
        plan=m.op==='restore'?0:m.index
        powerRevision++
        note('local')
      }
      return emit({localPower:{selected:plan,revision:powerRevision,ac:true,rows:plans,restore:plan?plans[0].name:''}})
    }
    case 'housekeeping':return disk(m)
    case 'favorites':
       if(Array.isArray(m.paths))favorites.set(m.machine,m.paths)
       return emit({machine:m.machine,places:favorites.get(m.machine)||[]})
    case 'workspace':return workspace(m)
    case 'inspector':
      if(m.op==='containers')return emit({inspection:{request:0,containers:[]}})
      if(m.op==='read'){
        const row=metrics.rows.find(x=>x.id===m.id)
        return emit({inspection:{id:m.id,request:m.request,owner:'demo',path:row?.path||'',threads:[{id:11,base:8}],level:2,cpus:[0,1,2],tcp:[]}})
      }
      if(m.op==='list')return
      return unsupported()
    case 'terminalModule':emit({terminalAvailable:false});return unsupported()
    case 'lang':parent.postMessage({kind:'air-locale',lang:1-lang},'*');return
    case 'mode':if(!['read','load','compare','status','config','refresh'].includes(m.op))unsupported();return
    case 'layout':{
       const key={barEnabled:'enabled',barShortcut:'shortcut',barApps:'apps',barEdge:'upper',barDisplay:'screen',barSize:'density'}[m.field]
       if(m.field==='barMove'){
          const [item]=bar.order.splice(m.index,1)
          bar.order.splice(m.value,0,item)
       }else if(key)bar[key]=['apps','enabled','shortcut'].includes(key)?!bar[key]:m.value
       else return unsupported()
       emit({config:cfg});renderBar();note('local')
       return
    }
    case 'center':
      if(m.op==='list')return emit({center:catalog})
      if(!['read','inspect','state'].includes(m.op))unsupported()
      return
    case 'firstRun':if(!['check','versions'].includes(m.op))unsupported();return
    case 'permissions':if(m.op!=='refresh')unsupported();return
    case 'ready':case 'engaged':case 'rendererAlive':case 'idleState':
    case 'serviceEvents':case 'mailClients':case 'graphCache':
    case 'check':case 'signInTiming':case 'frame':case 'library':
    case 'targetCheck':case 'retryInventory':return
    default:unsupported()
   }
 }
 // The host may request one of these navigation actions only. No user text,
 // display state or simulated command is ever relayed back to the wrapper.
 const routes={home:0,env:2,processes:1,services:5,apps:6,board:3,tools:9,settings:4,files:2,storage:9,space:9,panels:4,channels:4,status:7,history:9,rehearse:3,actions:3,parameters:3,toolbox:9}
 const click=key=>document.querySelector('[data-a="'+key+'"]')?.click()
 let inside=false
 addEventListener('pointerover',()=>{
    if(!inside){inside=true;parent.postMessage({kind:'air-pointer'},'*')}
 },true)
 window.addEventListener('message',e=>{
    if(e.source!==parent)return
    const action=e.data?.action
    if(!action)return
    if(action==='leave'){inside=false;document.getElementById('wpulse')?.dispatchEvent(new Event('pointerleave'));return}
    if(action!=='tone'&&(document.querySelector('#overlay')?.childElementCount||document.getElementById('actionGuide')))return note('close')
    if(action==='mail'){if(!document.getElementById('wpMail'))click('inbox');return}
    if(action==='tone'){
       const theme=document.documentElement.dataset.tone==='dark'?'light':'dark'
       window.tryTone(theme)
       return
    }
    if(!Object.hasOwn(routes,action))return
    if(document.getElementById('wpMail'))click('inbox')
    click('page:'+routes[action])
    if(action==='tools')click('insight:0')
    if(action==='toolbox')click('insight:5')
    if(action==='parameters')requestAnimationFrame(()=>window.tryInputs())
    if(action==='storage')click('insight:3')
    if(action==='history')click('insight:1')
    if(action==='space'){click('insight:4');click('disk:folder')}
    if(action==='channels'){click('category:8');click('cx:preview:'+channelId)}
    if(action==='status')click('openHealth')
    if(action==='settings'&&e.data.sample==='skill'){
       click('category:5')
       click('grantSkill')
    }
    if(action==='actions')requestAnimationFrame(()=>{
       const board=document.querySelector('#studioMount > div')?.shadowRoot
       board?.querySelector('.tools [data-guide="new"]')?.click()
       const editor=document.querySelector('#actionGuide')?.shadowRoot
       if(e.data?.sample==='choose')return
       const sample=e.data?.sample
       if(sample==='windows'||sample==='inspectapp'||sample==='tabs')editor?.querySelector('[data-g="mode:desktop"]')?.click()
       editor?.querySelector('[data-g="demo"]')?.click()
       if(['inspect','inspectapp','tour','tabs'].includes(sample)){
          editor?.querySelector('[data-g="study"]')?.click()
          if(sample==='tour'||sample==='tabs')editor?.querySelector('[data-g="studyJourney"]')?.click()
          return
       }
       editor?.querySelector('[data-g="preset"]')?.click()
       if(sample==='wait'){
          editor?.querySelector('[data-g="edit:3"]')?.click()
          const mode=editor?.querySelector('[data-field=condition]')
          if(mode){
             mode.value='changed';mode.dispatchEvent(new Event('change',{bubbles:true}))
             const limit=editor.querySelector('[data-field=waitSeconds]')
             if(limit){limit.value='12';limit.dispatchEvent(new Event('input',{bubbles:true}));limit.dispatchEvent(new Event('change',{bubbles:true}))}
          }
       }
       if(e.data?.sample==='review'){
          editor?.querySelector('[data-g="check"]')?.click()
          editor?.querySelector('[data-g="review"]')?.click()
       }
    })
    if(action==='rehearse'){
       requestAnimationFrame(()=>{
          const inner=document.querySelector('#studioMount > div')?.shadowRoot
          if(!inner)return
          if(inner.querySelector('.routes')?.hidden)inner.querySelector('.bar [data-a="routes"]')?.click()
          const target=Array.from(inner.querySelectorAll('.routes [data-visit]')).find(el=>el.textContent.includes(model.rule.name))
          if(!target)return note('model')
          target.click()
          inner.querySelector('[data-debug-open]')?.click()
          inner.querySelector(e.data?.sample==='online'?'[data-conditions="normal"]':'[data-conditions="offline"]')?.click()
          inner.querySelector('[data-preview-route]')?.click()
       })
    }
    if(action==='env')click('sub:0')
    if(action==='files'){click('sub:4');emit({workspace:{op:'disk',machine:cfg.machines[0].name,data:work.disk}})}
    if(action==='panels')click('category:3')
    if(action==='settings')click('category:0')
 })
 const update=()=>{
    parent.postMessage({kind:'air-tint',dark:document.documentElement.dataset.tone==='dark'},'*')
    if(page===4)renderBar()
 }
 new MutationObserver(update).observe(document.documentElement,{attributeFilter:['data-tone']})
 update()
 setInterval(refresh,2000)
 parent.postMessage({kind:'air-ready'},'*')
}

// Do not expose a server or a native bridge. Page reloads intentionally
// discard changes, replies, graph edits and all fictitious cleanup results.
function wrapper(){
 const id=name=>document.getElementById(name),el=id('screen'),meta=id('note'),open=id('open')
 const labels=[
   ['home','Overview','Обзор'],['env','Environments','Среды'],['files','Ubuntu files','Файлы Ubuntu'],
   ['processes','Processes','Процессы'],['services','Services','Службы'],['apps','Startup','Автозагрузка'],
   ['board','Automation board','Доска автоматизаций'],['actions','Website or app','Сайт или приложение'],['parameters','Run inputs','Параметры запуска'],
   ['tools','Diagnostics','Диагностика'],['toolbox','Optimization tools','Инструменты оптимизации'],
   ['rehearse','Step debugger','Пошаговая отладка'],['history','History','История'],
   ['storage','Cleanup','Очистка'],['space','Space map','Карта места'],['mail','Inbox','Центр уведомлений'],
   ['channels','Channels','Каналы'],['status','Status report','Отчёт о состоянии'],
   ['panels','Taskbar','Панель задач'],['settings','Appearance','Оформление']
 ]
 // A link in the evaluation guide can select a view once. Fragments
 // never supply native commands, selectors, data or arbitrary actions.
 const [,locale,route,sample]=/^#(en|ru)(?:\/([a-z]+)(?:\/(online|offline|choose|windows|review|inspect|inspectapp|tour|tabs|wait|skill))?)?$/.exec(location.hash)||[]
 let lang=locale==='ru'?1:0,timer=0
 const variant=!sample||route==='rehearse'&&['online','offline'].includes(sample)||
    route==='settings'&&sample==='skill'||route==='actions'&&['choose','windows','review','inspect','inspectapp','tour','tabs','wait'].includes(sample)
 let initial=variant&&labels.some(([k])=>k===route)?route:''
 const T=(en,ru)=>lang?ru:en
 const dim=matchMedia('(prefers-color-scheme: dark)')
 const token=JSON.parse(id('resource').textContent)
 const tint=dark=>{
   document.documentElement.dataset.tone=dark?'dark':'light'
   const l=dark?T('Light theme','Светлая тема'):T('Dark theme','Тёмная тема')
   id('tone').title=l;id('tone').setAttribute('aria-label',l)
 }
 const show=(topic='info')=>{
   const text={
    info:T('Sample data. System commands disabled.','Пример данных. Команды системы отключены.'),
    model:T('Offline replay covers the original Network check with normal outcomes. Other inputs require the app.','Демо показывает исходную «Проверку сети» со штатным исходом. Остальные варианты доступны в приложении.'),
    close:T('Close the open dialog to continue.','Сначала закройте открытый диалог.'),
    offline:T('This command requires the installed app.','Эта команда доступна в приложении.'),
    local:T('Changed only inside this demo.','Изменено только в демоверсии.'),
    reply:T('Sample reply. Nothing was sent.','Пример ответа. Сообщение никуда не отправлено.'),
    reset:T('Demo reset.','Исходный пример восстановлен.')
   }
   if(!Object.hasOwn(text,topic))return
   if(topic==='offline'&&meta.dataset.key==='offline')return
   clearTimeout(timer)
   meta.dataset.key=topic
   meta.textContent=text[topic]
   if(topic!=='info')timer=setTimeout(()=>show(),4000)
 }
 const send=(action,sample)=>el.contentWindow.postMessage({action,sample},'*')
 // The iframe has an opaque origin. Notify it when the pointer leaves
 // without reading its contents or granting any extra permissions.
 const header=document.querySelector('header')
 function leave(){
   header.removeEventListener('pointermove',leave)
   send('leave')
 }
 el.addEventListener('pointerleave',leave)
 const load=()=>{
   document.documentElement.lang=lang?'ru':'en'
   id('demo').textContent=T('Demo','Демо')
   const title=T('Explore Airkeep','Посмотреть Airkeep')
   document.title=title+' — '+T('offline demo','автономное демо')
   open.replaceChildren(new Option(T('Jump to…','Перейти к…'),''),...labels.map(([key,en,ru])=>new Option(T(en,ru),key)))
   open.setAttribute('aria-label',title)
   const tips={reset:T('Reset demo and discard changes','Начать заново и сбросить изменения'),lang:T('Russian · resets demo','English · сбросит изменения')}
   for(const [key,value] of Object.entries(tips)){id(key).title=value;id(key).setAttribute('aria-label',value)}
   id('lang').textContent=lang?'EN':'RU'
   el.title=title
   show();tint(dim.matches)
   el.srcdoc=token.replace('__AIRKEEP_LOCALE__',String(lang))
 }
 addEventListener('message',e=>{
   if(e.source!==el.contentWindow)return
   const d=e.data
   // A cross-origin transition can produce just pointermove at the top.
   // Notify the frame once per entry, not on every pointer movement.
   if(d?.kind==='air-pointer')header.addEventListener('pointermove',leave,{once:true})
   if(d?.kind==='air-ready'&&initial){send(initial,sample);initial=''}
   if(d?.kind==='air-locale'&&d.lang===1-lang){lang=1-lang;load()}
   if(d?.kind==='air-note'&&typeof d.label==='string')show(d.label)
   if(d?.kind==='air-tint'&&typeof d.dark==='boolean')tint(d.dark)
 })
 open.onchange=()=>{const key=open.value;open.value='';if(labels.some(([k])=>k===key))send(key)}
 id('lang').onclick=()=>{lang=1-lang;load()}
 id('tone').onclick=()=>send('tone')
 id('reset').onclick=()=>{load();show('reset')}
 load()
}
function nativeReplay(){
 const {forecast,flow,row}=require('./air-forecast')
 return [0,1].map(lang=>{
   const T=(en,ru)=>lang?ru:en
   const rule={...flow([
     row('probe',{name:T('Read status','Проверить сеть'),sensor:'online',out:'connected',okTo:1}),
     row('branch',{name:T('Connected?','Есть связь?'),arg:'connected',okTo:2,failTo:3}),
     row('log',{name:T('Ready to sync','Можно синхронизировать'),delay:2}),
     row('log',{name:T('Wait for a connection','Дождаться подключения')})
   ]),name:T('Network check','Проверка сети')}
   const replay=sample=>forecast(rule,{outcome:'ok',...sample},true)
   return {rule,traces:{online:replay({online:true}),offline:replay({online:false}),missing:replay({inputs:{connected:null}}),unknown:replay({})}}
 })
}
// This helper is wired into the offline renderer only. It receives no
// native handles and keeps the simulated answer inside the sandboxed frame.
function tryInputs(){
 const target=T('Example report','Учебный отчёт')
 const options=[T('Store','Магазин'),T('Warehouse','Склад'),T('Partner','Партнёр')]
 const form={
   request:{rule:{name:T('Orders by period','Заказы за период')}},
   fields:[
     {target,label:T('From','Начало периода'),spec:{key:'start_date',type:'date',required:true}},
     {target,label:T('Through','Конец периода'),spec:{key:'end_date',type:'date',required:true,after:'start_date'}},
     {target,label:T('Source','Источник'),options,spec:{key:'source',type:'choice',choices:options.length,required:true}},
     {target,label:T('Row limit','Лимит строк'),spec:{key:'limit',type:'integer',min:1,max:999,required:false}}
   ]
 }
 runForm(form,({start_date,end_date,source,limit})=>{
   const days=Math.round((Date.parse(end_date)-Date.parse(start_date))/86400000)+1
   const rows=Math.min(days*[8,4,2][source],limit??999)
   dialog(T('Practice result','Результат примера'),'<div class="runIntro" id="sampleResult"><b>'+options[source]+' · '+
      T('Days','Дней')+' '+days+' · '+T('Rows','Строк')+' '+rows+'</b><p>'+T('Sample data. No website or app opened. Try another date range or row limit.',
      'Учебные данные. Сайты и приложения не открывались. Попробуйте другой период или лимит строк.')+'</p></div>',
      '<button class="action" data-a="close">'+T('Close','Закрыть')+'</button><button class="action accent" id="sampleAgain">'+T('Try again','Повторить')+'</button>')
   $('#sampleAgain').onclick=()=>{close();tryInputs()}
 })
}
function build(tilePack=nativeTiles()){
 const data=JSON.stringify({lang:'__AIRKEEP_LOCALE__',theme:'system',version,rehearsal:nativeReplay(),cleanup:sample,tiles:tilePack.tiles,pieces:tilePack.pieces,bars:tilePack.samples.map(({image,...layout})=>layout)})
    .replace('"__AIRKEEP_LOCALE__"','__AIRKEEP_LOCALE__')
 const script=js=>'<script>'+js+'</script>'
 const files=['studio.js','director.js','inbox.js','lookup.js','toolbox.js']
 const frame=source('dashboard.html')
    .replaceAll('window.chrome.webview','window.airPreview')
    .replaceAll('navigator.clipboard','window.noClipboard')
    .replace('<head>','<head><meta name="viewport" content="width=device-width, initial-scale=1">')
    .replace('<script>',()=>script('('+bridge+')()')+'<script>')
    .replace("post('ready')",()=> "window.tryInputs="+tryInputs+";window.tryTone=v=>appearance.choose('akTheme',v);post('ready')")
    .replace('</body>',()=>files.map(f=>script(source(f).replaceAll('navigator.clipboard','window.noClipboard'))).join('')+script([showFixture,populate,';('+start+')('+data+')'].join('\n'))+'</body>')
 if(!frame.includes('window.tryInputs=')||!frame.includes('window.tryTone=')||frame.includes('chrome.webview'))throw Error('Host bridge in demo')
 const icons={
   tone:'<g id="sun"><circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M2 12h2m16 0h2M4.93 4.93l1.41 1.41m11.32 11.32 1.41 1.41M4.93 19.07l1.41-1.41M17.66 6.34l1.41-1.41"/></g><path id="moon" d="M20 14.6A9 9 0 0 1 9.4 4 8.5 8.5 0 1 0 20 14.6Z"/>',
   reset:'<path d="M3 4v5h5m-4.9 0a9 9 0 1 1 .8 8"/>'
 }
 const icon=name=>'<button id="'+name+'"><svg width="18" height="18" aria-hidden="true" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">'+icons[name]+'</svg></button>'
 const out=`<!DOCTYPE html>
<html lang="en"><head>
<meta charset="utf-8">
<meta http-equiv="Content-Security-Policy" content="default-src 'none'; script-src 'unsafe-inline'; frame-src 'self' about:; style-src 'unsafe-inline'; img-src data:; base-uri 'none'; form-action 'none'">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Airkeep · Demo</title>
<style>
:root{color-scheme:light;--bg:#edf6ff;--pad:#ffffff;--edge:#c9dcef;--accent:#005eb8;--ink:#193352;--muted:#415d7a}
:root[data-tone=dark]{color-scheme:dark;--bg:#0e1a2e;--pad:#172741;--edge:#2b4668;--accent:#88d4ff;--ink:#e7f2ff;--muted:#b7c9e6}
:root[data-tone=light] #sun,:root[data-tone=dark] #moon{display:none}
*{box-sizing:border-box}
body{margin:0;height:100vh;height:100dvh;font:13px/1.35 "Segoe UI",system-ui,sans-serif;display:flex;flex-direction:column;color:var(--ink);background:var(--bg)}
header{display:flex;align-items:center;gap:8px;min-height:48px;padding:6px 12px;border-bottom:1px solid var(--edge)}
#screen{border:0;width:100%;flex:1;min-height:0}
b{color:var(--accent);font-weight:650;letter-spacing:.02em;margin-right:5px}
b:before{content:'';display:inline-block;width:7px;height:7px;vertical-align:1px;border-radius:100%;background:var(--accent);margin-right:7px}
button,select{font:inherit;color:var(--ink);height:34px;background:var(--pad);border:1px solid var(--edge);border-radius:11px;cursor:pointer}
select{max-width:235px;min-width:0;padding:0 6px}
button{display:flex;justify-content:center;align-items:center;width:34px;flex-shrink:0;padding:0}
button:hover,select:hover{border-color:var(--accent)}
:focus-visible{outline:2px solid var(--accent);outline-offset:1px}
#note{color:var(--muted);flex:1;text-align:center;min-width:0}
#note:not([data-key=info]){color:var(--accent)}
#lang{margin-left:auto;font-size:12px;font-weight:600}
@media(max-width:820px){
header{flex-wrap:wrap;flex-shrink:0;gap:4px;padding:5px;min-height:44px}
#note{order:2;flex:0 0 100%;font-size:12px;line-height:1.35;padding:0 2px}
select{max-width:none;flex:1}
b{margin:0 1px}
}
@media(max-width:390px){button{width:30px}b:before{display:none}header{font-size:12px}}
</style></head>
<body>
<header><b id="demo"></b><select id="open"></select><span id="note" role="status"></span><button id="lang"></button>${icon('tone')}${icon('reset')}</header>
<iframe id="screen" title="Airkeep" sandbox="allow-scripts" referrerpolicy="no-referrer"></iframe>
<noscript>Для демоверсии нужен JavaScript. Enable JavaScript for the demo.</noscript>
<script type="application/json" id="resource">${JSON.stringify(frame).replaceAll('<','\\u003c')}</script>
${script('('+wrapper+')()')}
</body></html>
`
 fs.mkdirSync(path.dirname(html),{recursive:true})
 fs.writeFileSync(html,out,'utf8')
 console.log('Offline sandbox',path.basename(html),Buffer.byteLength(out),'bytes')
}
function nativeTiles(){
 const {tiles,samples,pieces}=JSON.parse(require('node:child_process').execFileSync(process.env.PULSE_WIDGET||path.join(root,'build/widget.exe'),
    ['--test-bar'],{maxBuffer:8<<20,timeout:25000,windowsHide:true,encoding:'utf8'}))
 if(pieces?.length!==12||samples?.length!==144)throw Error('Rebuild the native panel fixtures before exporting a demo')
 return {tiles,samples,pieces}
}
module.exports={build,html}
if(require.main===module)build(nativeTiles())

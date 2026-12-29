// Static examples only. This file has no native bridge or persistent storage.
const $=q=>document.querySelector(q),$$=q=>Array.from(document.querySelectorAll(q))
const el=id=>document.getElementById(id)
const esc=x=>String(x??'').replace(/[<>"'&]/g,k=>({'<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;','&':'&amp;'}[k]))
const lang=()=>document.documentElement.dataset.lang
const L=(en,ru)=>lang()==='ru'?ru:en
const clamp=(x,lo,hi)=>Math.max(lo,Math.min(x,hi))
const units=(n,unit='MB')=>Number(n).toLocaleString(lang()==='ru'?'ru-RU':'en-US',{maximumFractionDigits:1})+' '+unit
const rights={windows:false,mail:false,web:false,credentials:false}
const ids=['home','wsl','resources','services','startup','board','opt','settings','about','feed']
const names=()=>[L('Overview','Обзор'),'WSL',L('Resources','Ресурсы'),L('Services','Службы'),L('Startup','Автозагрузка'),L('Automations','Автоматизации'),L('Optimizer','Оптимизация'),L('Settings','Настройки'),L('About','О программе'),L('Activity','Активность')]
const pageName=k=>names()[ids.indexOf(k)]||'Airkeep'
const baseApps=['files','terminal','editor','browser','pulse']
const paths=['overview','warm','pine']
const profiles=()=>[L('Default','Обычный'),L('Development','Разработка'),L('Gaming','Игра'),L('Presentation','Презентация'),L('Compact','Компактный'),L('Work','Работа')]
const layouts=['Islands','Classic','Minimal']
const initPanel=()=>({...PanelPlan.shape(),layout:'Islands',theme:'dark',glass:true,motion:true,high:false,zoom:true,top:false,wall:0,volume:54,bright:86,
 sound:true,wifi:true,bluetooth:true,eco:false,quiet:false,rate:false,crowd:false,privacy:false,profile:0,keys:'ENG',radius:22,
 modules:['start','apps','wsl','center','metrics','tray','clock'],widgets:['cpu','ram','net'],where:0,follow:false,wrap:false})
const apps=()=>({
 files:[L('Files','Файлы'),'folder','amber'],terminal:[L('Terminal','Терминал'),'terminal','slate'],editor:[L('Editor','Редактор'),'braces','blue'],
 browser:[L('Browser','Браузер'),'globe','aqua'],pulse:['Airkeep','pulse','sky'],chat:[L('Messages','Сообщения'),'chat','violet'],
 docker:['Docker','boxes','blue'],notes:[L('Notes','Заметки'),'note','amber'],calc:[L('Calculator','Калькулятор'),'calc','violet'],
 calendar:[L('Calendar','Календарь'),'calendar','coral'],settings:[L('Settings','Настройки'),'settings','slate'],
 lab:[L('Project','Проект'),'cube','green'],music:[L('Media','Медиа'),'media','coral'],agent:[L('Build agent','Агент сборки'),'spark','violet']})
const envs=()=>[
 {id:'ubuntu',name:'Ubuntu-24.04',icon:'ubuntu',color:'coral',on:true,mem:3264,cpu:12.4,used:78.4,uptime:'3h 25m',units:42},
 {id:'debian',name:'Debian',icon:'swirl',color:'rose',on:false,mem:null,cpu:null,used:18.3,uptime:'—',units:0,held:true},
 {id:'docker',name:'docker-desktop',icon:'boxes',color:'blue',on:true,mem:866,cpu:2.6,used:12.1,uptime:'1h 02m',units:3}
]
const windows=()=>[
 ['pulse','pulse','Airkeep',1232,212,1.3],['project','editor','Desktop · index.ts',1204,986,6.1],['guide','editor','Project · help.md',1204,986,6.1],
 ['term','terminal','Ubuntu-24.04',4120,74,.3],['research','browser','Documentation',1400,1840,8.2],['docs','files','Documents',1080,152,.4],
 ['issues','chat','Team',1512,236,1.1],['notes','notes','Release notes',7102,21,.1],['calc','calc','32 × 3',6352,42,.1],['event','calendar','Today',8852,96,.1],
 ['audio','music','Player',9700,105,.3],['dev','lab','Airkeep Lab',1212,302,1.8],['containers','docker','Containers',8840,212,.2]
].map(([id,app,title,pid,mem,cpu])=>({id,app,title,pid,mem,cpu,born:pid*33+12,desktop:0,monitor:0,top:false,
 self:id==='pulse',packaged:app==='calc',blocked:app==='lab',preview:!['calc','lab'].includes(app),extraApp:!baseApps.includes(app)}))
const serviceData=[
 ['nginx','Ubuntu-24.04','Web server','running','Enabled'],['docker','Ubuntu-24.04','Container engine','running','Manual'],
 ['ssh','Ubuntu-24.04','OpenSSH','stopped','Disabled'],['Network','Windows','Network Store Interface','running','Automatic'],
 ['Airkeep','Windows','Airkeep monitor','running','Automatic'],['Build','Windows','Build agent','running','Manual'],
 ['bthserv','Windows','Bluetooth','stopped','Manual'],['dbus','Debian','D-Bus','unknown','Enabled']
]
const eventBase=()=>[
 {id:'ask',src:'agent',app:'agent',time:'14:32',kind:'question',unread:true,important:2},
 {id:'ram',src:'wsl',app:'terminal',time:'14:31',kind:'alarm',unread:true,important:3},
 {id:'build',src:'agent',app:'editor',time:'14:30',kind:'work',unread:false,important:1,progress:68},
 {id:'os',src:'pulse',app:'pulse',time:'14:23',kind:'ok',unread:false,important:0}
]
const blank=()=>({
 cfg:initPanel(),screen:'home',min:false,top:false,max:false,apps:baseApps.slice(),windows:windows(),guests:envs(),panel:'',pin:null,anchor:'',
 active:'pulse',selected:'project',dist:'ubuntu',sub:'summary',filter:'',sort:'mem',reverse:true,extended:false,expanded:false,held:[],workDraft:null,
 events:eventBase(),answer:'',message:'',feed:'all',stage:'alert',outputs:[],draft:false,rule:false,stopped:false,started:false,clock:0,group:'',pinned:null,
 manual:null,auto:0,hits:[],hit:0,branch:{win:true,wsl:true},seen:new Set(),prefsTab:'layout',menuFor:'',overview:0,notes:[],extra:false,pick:0,original:false,
 dark:true,trialViews:0,highlights:new Set(),recent:['terminal','editor'],empty:false,cause:'',floating:null,boardZoom:100,scale:1,mainScroll:{},postStatus:''
})
let S=blank()
const cfg=()=>S.workDraft||S.cfg
const privacy=()=>cfg().privacy||cfg().profile===3||S.profileRules?.enabled&&S.profileRules?.observed===3||false
const nightly=()=>cfg().theme==='dark'||cfg().theme==='auto'&&matchMedia('(prefers-color-scheme:dark)').matches
const masked=()=>L('Private content','Содержимое скрыто')
const itemById=id=>S.events.find(x=>x.id===id)
const selectedGuest=()=>S.guests.find(x=>x.id===S.dist)||S.guests[0]
const activityTitle=()=>L('Activity','Активность')
function eventText(e){
 if(privacy())return [masked(),L('Reveal in privacy settings','Измените режим приватности')]
 if(e.mailId)return [e.title,e.description]
 const done=S.stage==='restored'&&S.lastScope===1
 switch(e.id){
   case 'ask':return [e.answer?L('Answer sent to agent','Ответ передан агенту'):L('Review the build?','Проверить сборку?'),
      e.answer||L('Agent A · Run the full test suite before packaging?','Агент A · Прогнать все тесты перед упаковкой?')]
   case 'ram':return [done?L('Trial rolled back','Проба отменена'):L('WSL memory is growing','Растёт расход памяти WSL'),
       done?L('Previous settings restored','Возвращены прежние настройки'):L('Ubuntu-24.04 · +820 MB in 5 minutes','Ubuntu-24.04 · +820 МБ за 5 минут')]
   case 'build':return [e.progress===100?L('Checks complete','Проверки завершены'):L('Building the preview','Сборка preview'),
       L('Agent B · Desktop project','Агент B · Проект Desktop')+' · '+e.progress+'%']
   case 'rollback':return [L('Previous settings restored','Настройки восстановлены'),scopes()[S.lastScope??1].title+' · '+(S.trialDuration??0)+L(' s',' с')]
   case 'service':return [L('WSL service stopped','Остановлена служба WSL'),'Ubuntu-24.04 · nginx']
   default:return [L('Distribution ready','Дистрибутив готов'),L('Ubuntu-24.04 · 42 services','Ubuntu-24.04 · 42 службы')]
 }
}
const unread=()=>S.events.filter(e=>e.unread&&!e.later).length
const currentEvent=()=>ActivityModel.current(S.events,S.pinned)
const baseDials=()=>[
 ['cpu','CPU',31,'%',L('8 logical cores','8 потоков'),'sky'],['ram',L('Memory','Память'),12.6,' / 16 GB',L('3.4 GB available','Свободно 3,4 ГБ'),'violet'],
 ['disk',L('Disk','Диск'),7.4,' MB/s','NVMe · C','amber'],['net',L('Network','Сеть'),1.8,' MB/s','↓ 1.4  ↑ 0.4','green'],['gpu','GPU',15,'%','3D · 12%','rose']]
// Airkeep glyphs use a shared 24-unit grid for the dock, launcher and dashboard.
const lines={
 pulse:'M3 19L12 4l9 15M5 19l7-12 7 12',
 emergency:'M8 2h8l6 6v8l-6 6H8l-6-6V8zM9 9l6 6m0-6-6 6',movement:'M6 4v16m6-11v6m6-12v18',
 start:'M4 13h5l2-8 3 14 2-6h5 M17 4h4m-2-2v4',
 home:'M3 4h7v7H3z M14 4h7v4h-7z M3 15h7v5H3z M14 12h7v8h-7z',
 wsl:'M4 4h16q2 0 2 2v12q0 2-2 2H4q-2 0-2-2V6q0-2 2-2z M6 9l3 3-3 3m6 0h5',
 terminal:'M4 6h16M6 10l4 4-4 4m7 0h5',
 services:'M3 4h18v6H3z M3 14h18v6H3z M6 7h1m-1 10h1m9-10h2m-2 10h2',
 resources:'M2 14h4l3-11 5 18 3-10 2 3h3',
 startup:'M5 6a9 9 0 1 1-2 7M3 3v5h5m2 0 6 4-6 4z',
 board:'M3 4h6v5H3z M15 15h6v5h-6z M9 6.5h8a2 2 0 1 1 0 4H7a3.5 3.5 0 0 0 0 7h8',
 opt:'M13 2 4 14h7l-1 8 10-13h-7z',
 settings:'M9 4 10 2h4l1 2 3 1 2 0 2 4-2 2v2l2 2-2 4h-3l-2 1-1 2h-4l-1-2-2-1H4l-2-4 2-2v-2L2 9l2-4h3z M16 12a4 4 0 1 1-8 0 4 4 0 1 1 8 0',
 about:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0 M12 11v6m0-10v.4',
 close:'M6 6l12 12M6 18 18 6',min:'M4 12h16',max:'M5 5h14v14H5z',restore:'M4 9h11v11H4zM8 5h11v11',
 pin:'M14 3l7 7-3 1-4 5-1 4-9-9 4-1 5-4zM3 21l5-5',
 bell:'M7 18H3l2-4V9a7 7 0 1 1 14 0v5l2 4H7M10 21h4',
 search:'M18 10a7.5 7.5 0 1 1-15 0 7.5 7.5 0 1 1 15 0m-2 6 5 5',
 sun:'M17 12a5 5 0 1 1-10 0 5 5 0 1 1 10 0M12 2v2m0 16v2M2 12h2m16 0h2M5 5l1 1m12 12 1 1M5 19l1-1M18 6l1-1',
 moon:'M20 15A9.2 9.2 0 0 1 9 3a9.5 9.5 0 1 0 11 12',
 chat:'M5 4h14q3 0 3 3v8q0 3-3 3H9l-5 3v-4q-2 0-2-3V7q0-3 3-3zM7 9h10M7 13h6',
 spark:'M10 3c0 6 2 9 8 9-6 0-8 3-8 9 0-6-2-9-8-9 6 0 8-3 8-9zM19 2v6m-3-3h6',
 folder:'M2 18V6q0-2 2-2h6l2 3h8q2 0 2 2v9q0 2-2 2H4q-2 0-2-2ZM2 10h20',
 globe:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M2 12h20M12 2q-9 10 0 20 9-10 0-20',
 braces:'M9 4H7Q5 4 5 7v3l-2 2 2 2v3q0 3 2 3h2m6-16h2q2 0 2 3v3l2 2-2 2v3q0 3-2 3h-2M14 7l-4 10',
 boxes:'M3 11h5v5H3zM8 11h5v5H8zM13 11h5v5h-5zM8 6h5v5H8zM13 6h5v5h-5zM2 16q8 11 20-3',
 cube:'M12 2 3 7v10l9 5 9-5V7zM3 7l9 5 9-5m-9 5v10',
 note:'M4 3h16v13l-5 5H4zM15 21v-5h5M8 8h8M8 12h5',
 calc:'M5 3h14v18H5zM8 7h8M9 12h.2M15 12h.2M9 16h.2M15 16h.2',
 calendar:'M3 5h18v16H3zM3 10h18M8 3v4m8-4v4M8 14h2m4 0h2m-8 3h2',
 media:'M9 17V6l11-3v11M9 10l11-3M9 17a3 3 0 1 1-6 0 3 3 0 1 1 6 0m11-3a3 3 0 1 1-6 0 3 3 0 1 1 6 0',
 openFeed:'M10 4H5a1 1 0 0 0-1 1v14a1 1 0 0 0 1 1h14a1 1 0 0 0 1-1v-5M14 4h6v6m0-6-10 10',
 left:'M14 6l-6 6 6 6',right:'M9 6l6 6-6 6',up:'M6 15l6-6 6 6',down:'M6 9l6 6 6-6',plus:'M4 12h16m-8-8v16',
 more:'M5 12v.1M12 12v.1M19 12v.1',ok:'M4 12l5 5L20 6',alert:'M12 3 2 21h20ZM12 10v4m0 3v.1',
 cpu:'M5 5h14v14H5zM9 9h6v6H9zM8 2v3m4-3v3m4-3v3M8 19v3m4-3v3m4-3v3M2 8h3m-3 4h3m-3 4h3M19 8h3m-3 4h3m-3 4h3',
 ram:'M3 6h18v11H3zM7 10v3m5-3v3m5-3v3M5 17v2m4-2v2m6-2v2m4-2v2',
 disk:'M3 13 6 4h12l3 9v6H3zM3 13h18m-5 3h2',net:'M12 3a2 2 0 1 0 .1 0M12 7v5M5 16v-4h14v4M2 16h6v5H2zm14 0h6v5h-6z',
 gpu:'M3 7h18v11H3zM12 12a3 3 0 1 1-6 0 3 3 0 1 1 6 0M15 10h3m-3 4h3M7 18v2h9',
 wifi:'M2 9Q12 0 22 9M6 13q6-6 12 0M10 17q2-2 4 0M12 20v.2',
 volume:'M3 9h4l5-5v16l-5-5H3zM16 9q3 3 0 6M19 6q6 6 0 12',
 mute:'M3 9h4l5-5v16l-5-5H3zM16 10l5 5m0-5-5 5',
 bluetooth:'M5 18 17 6l-5-4v20l5-4L5 6',battery:'M2 7h18v10H2zM22 10v4m-17-4v4m4-4v4m4-4v4',
 shield:'M12 2 4 5v7q0 6 8 10 8-4 8-10V5zM8 12l3 3 5-6',power:'M12 2v10M6 6a9 9 0 1 0 12 0',
 send:'M3 3l19 9-19 9 3-9zM6 12h15',back:'M10 5 3 12l7 7M3 12h18',
 stop:'M5 5h14v14H5z',play:'M6 4v16l14-8z',pause:'M8 4v16m8-16v16',
 ubuntu:'M15 5a8 8 0 0 0-10 4m0 6a8 8 0 0 0 10 4m4-4a8 8 0 0 0 0-6M5 12a1.5 1.5 0 1 1-3 0 1.5 1.5 0 1 1 3 0M19 5a1.5 1.5 0 1 1-3 0 1.5 1.5 0 1 1 3 0M19 19a1.5 1.5 0 1 1-3 0 1.5 1.5 0 1 1 3 0',
 swirl:'M12 22c-16-9-7-22 2-19 6 2 7 10 2 12-6 3-10-6-3-7',
 clock:'M22 12a10 10 0 1 1-20 0 10 10 0 1 1 20 0M12 6v6l4 3',stack:'M12 3 2 8l10 5L22 8zM2 12l10 5 10-5M2 16l10 5 10-5',
 desk:'M3 4h18v13H3zM12 17v3m-5 0h10',sliders:'M3 7h5m5 0h8M3 17h9m5 0h4M8 5h5v4H8zM12 15h5v4h-5z',
 hide:'M3 3l18 18M10 6q7-2 12 6l-3 4m-3 2Q7 21 2 12l3-4',
 point:'M8 5l11 9-6 1-2 6z',wall:'M3 4h18v16H3zM4 17l5-5 4 4 3-3 4 4M16 9h.1',
 keyboard:'M2 6h20v12H2zM6 10h.2M10 10h.2M14 10h.2M18 10h.2M8 14h8',
 searchKey:'M17 8a6 6 0 1 1-12 0 6 6 0 1 1 12 0m-6 6v8m0-4h5',
 record:'M17 12a5 5 0 1 1-10 0 5 5 0 1 1 10 0'
}
function I(k,n=18){
 return '<svg aria-hidden="true" viewBox="0 0 24 24" width="'+n+'" height="'+n+'" fill="none" stroke="currentColor" stroke-width="'+(k==='more'?3.6:1.75)+'" stroke-linecap="round" stroke-linejoin="round"><path d="'+(lines[k]||lines.about)+'"/></svg>'
}
const cmd=(act,body,cls='',label='',attrs='')=>'<button type="button" class="'+cls+'" data-act="'+act+'" '+(label?'aria-label="'+esc(label)+'" data-tip="'+esc(label)+'" ':'')+attrs+'>'+body+'</button>'
const ib=(act,key,label,cls='',size=17)=>cmd(act,I(key,size),'ib '+cls,label)
const pad=(key,size=28)=>{const [,glyph,shade]=apps()[key]||[null,key,'aqua'];return '<i class="pad '+shade+'" style="--s:'+size+'px">'+I(glyph,Math.round(size*.72))+'</i>'}
const glyph=(key,shade='sky',size=32)=>'<i class="pad '+shade+'" style="--s:'+size+'px">'+I(key,Math.round(size*.62))+'</i>'
const label=(t,d='')=>'<span class="label"><strong>'+esc(t)+'</strong>'+(d?'<small>'+esc(d)+'</small>':'')+'</span>'
const dot=(color='green')=>'<i class="dot '+color+'"></i>'
const pill=(text,c='sky')=>'<span class="chip '+c+'">'+esc(text)+'</span>'
const row=(act,g,t,desc='',tail=I('right',14),cls='')=>cmd(act,g+label(t,desc)+tail,'row '+cls)
const toggle=(act,on,title)=>cmd(act,'<span></span>','switch '+(on?'on':''),title,'role="switch" aria-checked="'+!!on+'"')
const titleBar=(t,more='')=>'<div class="section"><h3>'+esc(t)+'</h3>'+more+'</div>'
const split=(prefix,titles,active)=>'<div class="seg">'+titles.map((v,i)=>cmd(prefix+':'+i,esc(v),active===i?'on':'','','aria-pressed="'+(active===i)+'"')).join('')+'</div>'
const one=(title,two='')=>'<div class="single">'+esc(title)+(two?'<small>'+esc(two)+'</small>':'')+'</div>'
function chart(i,flat=false){
 const n=flat?19:52,w=240,h=flat?41:64
 const a=Array.from({length:n},(_,j)=>{
   const y= i===1?27+Math.sin(j*.22)*3-j*.17:
      44-5*Math.cos(j*.35+4*i)-3.4*Math.cos(j*2.7)-23*Math.pow(Math.sin(j*.134+i),8)-6*Math.sin(j*1.41)
   return [Math.round(j*w/(n-1)),Math.round(y*h/64)]
 })
 const str=a.map(t=>t.join(',')).join(' ')
 return '<svg class="chart" aria-hidden="true" viewBox="0 0 '+w+' '+h+'" preserveAspectRatio="none"><polygon points="0,'+h+' '+str+' '+w+','+h+'" fill="currentColor" fill-opacity=".09"/><polyline points="'+str+'" stroke="currentColor" stroke-linejoin="round" stroke-width="1.7" fill="none" vector-effect="non-scaling-stroke"/></svg>'
}

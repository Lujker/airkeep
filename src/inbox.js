// Same view for the dashboard drawer and the optional desktop flyout. Text is
// data, never markup. The host owns delivery, permissions and durable state.
globalThis.PulseInbox=({host,ru=false,compact=false,peek=false,send,close,visit,settings=false})=>{
 const dom=host.attachShadow({mode:'open'}),q=s=>dom.querySelector(s),t=(en,ruText)=>ru?ruText:en
 const esc=s=>String(s??'').replaceAll('&','&amp;').replaceAll('<','&lt;').replaceAll('>','&gt;').replaceAll('"','&quot;')
 const paths={
  bell:'M4 17h16l-2-3V9a6 6 0 0 0-12 0v5zM10 21h4',close:'M6 6l12 12M6 18L18 6',
  check:'M4 12l5 5L20 6',later:'M12 3a9 9 0 1 1 0 18 9 9 0 1 1 0-18M12 7v5l4 2',
  pin:'M14 3l7 7-3 1-4 4-1 5-9-9 5-1 4-4zM8 16l-6 6',jump:'M6 18L18 6M6 6h12v12',
  settings:'M3 7h11m4 0h3M3 17h4m4 0h10M14 5h4v4h-4zM7 15h4v4H7z',
  service:'M3 4h18v6H3zM3 14h18v6H3zM7 7h1m-1 10h1',
  setup:'M6 8l4 4-4 4m7 0h5M3 4h18v16H3z',docker:'M4 13h16c-1 6-4 7-10 7a7 7 0 0 1-7-7zM6 13V9h12v4M10 13V5h4v8',
  graph:'M2 12h5l3-9 4 18 3-9h5',flow:'M4 4h5v5H4zM15 15h5v5h-5zM9 6h8v9M4 15h5v5H4zM9 17h6',
  down:'M12 3v12m-5-5 5 5 5-5M4 17v3h16v-3',back:'M19 12H5m7-7-7 7 7 7',
  moon:'M20 14A9 9 0 0 1 10 3a9 9 0 1 0 10 11z',archive:'M4 8h16l-1 12H5zM3 4h18v4H3zM10 12h4',
  search:'M17 10a7 7 0 1 1-14 0 7 7 0 0 1 14 0M15 15l6 6',chat:'M4 4h16v13H9l-5 4zM8 9h8m-8 4h5',
  dot:'M19 12a7 7 0 1 1-14 0 7 7 0 1 1 14 0',reply:'M9 6l-6 6 6 6m-5-6h10q6 0 6 7'
 }
 const icon=(name,size=16)=>'<svg width="'+size+'" height="'+size+'" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true"><path d="'+(paths[name]||paths.bell)+'"/></svg>'
 const names=['Windows','WSL','Docker',t('Services','Службы'),t('Automations','Автоматизации'),t('Diagnostics','Диагностика'),t('Updates','Обновления'),'Airkeep',t('Agents','Агенты')]
 const symbols=['setup','setup','docker','service','flow','graph','down','bell','chat']
 const colors=['accent','warn','accent','good','violet','warn','good','accent','good'].map(t=>'var(--'+t+')')
 const button=(a,label,cls='',attrs='')=>'<button type="button" class="'+cls+'" data-do="'+a+'" '+attrs+'>'+label+'</button>'
 const tool=(a,img,txt,cls='')=>button(a,icon(img),'tool '+cls,'aria-label="'+esc(txt)+'" title="'+esc(txt)+'"')
 const opt=(items,v)=>items.map((n,i)=>'<option value="'+i+'"'+(i===v?' selected':'')+'>'+esc(n)+'</option>').join('')
 const times=[0,1,2].map(kind=>new Intl.DateTimeFormat(ru?'ru-RU':'en-GB',{
   ...(kind?{day:'2-digit',month:'short'}:{}),hour:'2-digit',minute:'2-digit',...(kind===2?{second:'2-digit'}:{})
 }))
 const fmt=(n,full=false)=>times[full?2:Number(Date.now()-n>=864e5)].format(n)
 const time=n=>String(Math.floor(n/60)).padStart(2,'0')+':'+String(n%60).padStart(2,'0')
 let data={rows:[],prefs:{routes:[],start:1320,end:420},unread:0,waiting:0},filter=0,term='',source=0,replyTo=0,snooze=0,confirm=false
 const draft=new Map(),changed=new Set(),pageSize=compact?24:36
 let localError='',mode=peek,limit=pageSize
 let thread=null,project='',priority=false
 const conversation=n=>n.client&&n.project&&n.thread?JSON.stringify([n.client,n.project,n.thread]):n.by
 const rank=n=>(n.urgent||n.e[2]===2&&!n.back?4:0)+(mayReply(n)?2:0)+(!n.read?1:0)
 const filtered=()=>!!(thread||project||filter||source||term.trim())
 const live=n=>!masked()&&Number.isInteger(n.progress)&&n.progress<100
 const alias=t('Notifications','Уведомления')
 const css='*{box-sizing:border-box} :host{display:block;color:var(--fg);color-scheme:inherit;font:13px/1.45 "Segoe UI",sans-serif;font-variant-numeric:tabular-nums;--line:var(--hair);--muted:var(--sub)}'+
 '.wrap{display:flex;flex-direction:column;background:var(--panel);border:1px solid var(--line);border-radius:13px;overflow:hidden;max-height:100%;height:100%;box-shadow:0 12px 32px var(--darken)}'+
 'header,.line,.tools,label,.search,button,.mark,.tags{display:flex;align-items:center;gap:7px;min-width:0}header{padding:10px 12px 6px 16px}header b{font-size:15px;font-weight:600}b{font-weight:600}svg{flex:none}'+
 'button,input,select{font:inherit;color:inherit;min-width:0;padding:5px 8px;border:1px solid transparent;border-radius:6px;max-width:100%}button{background:none;cursor:pointer;justify-content:center}button:hover,button:focus-visible,select:hover{background:var(--hair)}button:focus-visible,input:focus-visible,select:focus-visible{outline:2px solid var(--accent);outline-offset:-2px}'+
 '.grow{flex:1;min-width:0}.tool{width:29px;height:29px;padding:0;flex:none}.tools,.tags{flex-wrap:wrap;gap:2px}.tags{padding:6px 12px 9px;border-bottom:1px solid var(--line)}.tags button{font-size:12px;padding:5px 8px}button.on,.chip{background:#65cafa19;color:var(--accent)}.chip{font-weight:600;font-size:11px;border-radius:9px;padding:1px 6px}'+
 'input,select,.search{background:var(--canvas);border-color:var(--line)}.search{flex:1;padding-left:9px;border:1px solid var(--line);border-radius:6px;color:var(--muted)}.search input{padding:6px 3px;border:0;width:100%;color:var(--fg)}.search:focus-within{border-color:var(--accent)}.search input:focus-visible{outline:none}.line.filters{padding:6px 14px;gap:9px}.filters select{max-width:45%;font-size:12px;height:32px}'+
 '#body{padding:0 12px 12px;overflow:auto;overflow-anchor:none;position:relative;overscroll-behavior:contain;scrollbar-width:thin;scrollbar-color:var(--edge) transparent;flex:1}.letter{border-bottom:1px solid var(--line);padding:13px 3px 11px 2px;display:grid;grid-template-columns:30px minmax(0,1fr);gap:10px;overflow-wrap:anywhere}.letter:last-child{border-bottom:0}.mark{background:color-mix(in srgb,var(--c) 13%,transparent);color:var(--c);height:30px;border-radius:8px;justify-content:center;position:relative}.new .mark:after{content:"";position:absolute;right:-3px;top:-3px;width:7px;height:7px;border-radius:50%;background:var(--accent);border:2px solid var(--panel)}'+
 '.meta{color:var(--c);font-weight:600;font-size:11.5px;line-height:1.55}.meta time{font-weight:400}.hint,small,time,.tools{color:var(--muted);font-size:12px}.text{white-space:pre-wrap;margin:4px 0;overflow-wrap:anywhere;user-select:text}.title{display:block;font-size:13px;margin:3px 0;line-height:1.45}.tools{margin:6px -4px 0}.tools .link{color:var(--accent);padding:4px}.ok{color:var(--good)}.warning{color:var(--warn)}.empty{text-align:center;margin:15% 0;padding:14px;line-height:1.7}.empty svg{color:var(--accent);margin-bottom:6px}'+
 '.pref{padding:9px 2px;gap:8px;display:flex;align-items:center;justify-content:space-between;border-bottom:1px solid var(--line)}.pref select{max-width:59%}input[type=checkbox]{accent-color:var(--accent);width:16px;height:16px;flex:none}h4{font-size:12px;margin:16px 0 6px;color:var(--muted);font-weight:600}form,.smallbar{display:flex;gap:5px;flex-wrap:wrap;margin-top:8px}form input{min-width:115px;flex:1}progress{min-width:0;flex:1;height:5px;accent-color:var(--c)}progress+small{flex:none;white-space:nowrap}'+
 'footer{padding:8px 12px;border-top:1px solid var(--line)}footer:empty,#alert:empty{display:none}#alert{padding:4px 14px 8px}header,.line.filters,.tags,footer{flex:none}.flat .wrap{border-radius:10px;box-shadow:none}.flat .letter{padding:10px 2px}.flat .tools{gap:0}.flat header{padding:8px 10px 4px 13px}.flat header b{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.flat #body{padding:0 10px 8px}.flat .tags{padding:5px 10px}.flat .tags button{padding:5px 6px}.flat .text{max-height:96px;overflow:auto}.flat .title{font-size:12.5px}main{height:100%} .preview .text,.preview .title{display:-webkit-box;-webkit-line-clamp:2;-webkit-box-orient:vertical;overflow:hidden}'+
 '.wrap{border-radius:18px;background:var(--tile);backdrop-filter:var(--blur);box-shadow:var(--shadow)}.wrap>#body,.wrap>footer{background:var(--panel)}.wrap>header{padding-top:14px}.flat .wrap{border-radius:15px;background:var(--panel)}.flat header{padding-top:10px}.mark{border-radius:10px}button.on,.chip{background:var(--selected)}.tags button,.chip{border-radius:16px}.tags{padding-inline:13px;gap:3px}.tags:has(:nth-child(6)){display:grid;grid-template-columns:repeat(3,minmax(0,1fr))}.tags button{font-size:11.5px;padding:4px}.tags button.on{font-weight:600}input,select,.search,button{border-radius:9px}.new .title{font-weight:650}article:not(.new) .title{font-weight:500}'+
 '.context select{min-width:0;max-width:60%;text-overflow:ellipsis;flex:1}.context .priority{font-size:12px;padding:4px 6px;gap:4px;margin-left:auto}.context:has(select){padding-block:3px;margin-top:0}.context .priority:only-child{margin-left:0}'+
 '.context,.sourceNote{background:var(--soft);border-radius:11px;padding:8px 10px;color:var(--sub);font-size:12px;line-height:1.55}.context{margin:6px 12px;overflow-wrap:anywhere;gap:4px}.context:empty{display:none}.sourceNote b{display:block;color:var(--fg)}.tools .thread{border-radius:9px;padding:4px 7px;background:var(--soft);font-size:12px}.sourceNote{margin:9px 0}.meta .grow{overflow-wrap:anywhere}.meta time{white-space:nowrap}'+
 '.wrap>header{background:var(--mist,none)}.wrap>.filters,.wrap>header{border-color:var(--hair)}.wrap>footer{box-shadow:var(--glint,none)}'+
 '.wrap .letter{border-color:var(--hair)}.letter .mark{border-radius:11px}.wrap .search,.wrap select,.wrap .tool{border-radius:11px}.wrap .chip{padding-inline:7px}'+
 '.tags button,.wrap .tool{transition:background-color var(--speed,0s),color var(--speed,0s)}.wrap .letter .tool svg,.wrap .mark svg{transition:transform var(--swap,0s) var(--ease,ease)}'+
 '.wrap .tool:enabled:hover svg,.wrap .letter:focus-within .mark svg{transform:scale(1.1)}.wrap .tool:enabled:active svg{transform:scale(.94)}'+
 ':host-context([data-resolving]) *,:host-context([data-still]) *{transition:none!important}@media(prefers-reduced-motion:reduce),(forced-colors:active){*{transition:none!important}}'+
 '@media(max-width:370px){.flat header{gap:4px;padding-inline:8px}.flat header b{font-size:13px}.letter{grid-template-columns:24px minmax(0,1fr);gap:8px}.mark{height:24px}.tool{width:26px}.pref select{font-size:12px}}'
 dom.innerHTML='<style>'+css+'</style><main><section role="'+(compact?'region':'dialog')+'" aria-label="'+alias+'" class="wrap"><header></header><aside></aside><div id="alert" role="status" class="warning"></div><div id="body"></div><footer></footer></section></main>'
 const body=q('#body'),head=q('header'),side=q('aside'),foot=q('footer')
 const masked=()=>!!data.prefs.private&&(mode||compact)
 function describe(n){
   const [stamp,src,status,name,host]=n.e
   if(masked())return t('Open Airkeep to view','Откройте Airkeep для просмотра')
   if(n.title)return n.title
   if(src===7)return t('Test notification','Проверочное уведомление')
   if(src===6)return t('Airkeep update available','Доступно обновление Airkeep')+' '+name
   if(src===5)return t('Memory pressure','Недостаточно памяти')
   if(src===4)return status===7?name:t('Workflow failed','Сбой сценария')
   if(src===3)return (host||'Windows')+' · '+String(name).replace(/^(user|system)\//,'')
   if(src===1&&name==='startup')return host+' · '+t('Startup needs attention','Проверьте запуск')
   return (host||names[src])+' · '+t('Operation failed','Ошибка операции')+(name&&name!=='docker'?' · '+name:'')
 }
 const hidden=n=>n.later>Date.now()
 const mayReply=n=>n.question&&n.reply!==false
 const postpone=n=>{
    const until=n.expires||Math.max(n.e[0],n.back||0)+(data.prefs.keep||7)*864e5
    return [15,30,60,120,240,1440].filter(min=>Date.now()+min*60000+10000<until)
 }
 function visible(){
    const match=term.trim().toLocaleLowerCase()
    return data.rows.filter(n=>(!thread||(n.e[1]===8&&conversation(n)===thread.key))&&(!project||n.project===project)&&(!source||source===n.e[1]+1)&&
       (filter===3?hidden(n):!hidden(n)&&(filter===0||filter===1&&!n.read||filter===2&&mayReply(n)||filter===5&&live(n)||filter===4&&(n.pin||n.urgent||n.e[2]===2&&!n.back)))&&
       (!match||[names[n.e[1]],describe(n),...(masked()?[]:[n.text,n.e[4],n.by])].join(' ').toLocaleLowerCase().includes(match)))
       .sort((a,b)=>+b.pin-+a.pin||(filter===3?a.later-b.later:priority&&!masked()&&rank(b)-rank(a)||Math.max(b.e[0],b.back||0)-Math.max(a.e[0],a.back||0))||b.id-a.id)
 }
 function letter(n,threads){
   const [at,src,status,name,host,count]=n.e,id=n.id,privateView=masked(),canReply=mayReply(n),delays=postpone(n)
   const short=n.back?t('Recovered','Восстановлено')+' · '+fmt(n.back):hidden(n)?t('Until ','До ')+fmt(n.later):
       canReply?t('Waiting for reply','Ждёт ответа'):n.question?t('Replies disabled','Ответы отключены'):status===2?t('Failed','Сбой'):n.sent?t('Reply sent','Ответ отправлен'):''
   const detail=privateView?'':(n.text||'')
   const group=src===8&&!thread&&!privateView&&n.by&&threads.get(conversation(n))
   const grouped=group>1?button('thread',icon('chat',13)+t('Thread','Ветка')+' · '+group,'thread link'):''
   let line='<article class="letter'+(n.read?'':' new')+'" style="--c:'+colors[src]+'" data-id="'+id+'"><span class="mark">'+icon(symbols[src],17)+'</span><div>'+
    '<div class="line meta"><span class="grow">'+esc(privateView||!n.by?names[src]:thread?(n.question?t('Question','Вопрос'):Number.isInteger(n.progress)?t('Progress','Ход работы'):names[src]):n.by)+'</span>'+(n.pin?icon('pin',13):'')+
    (n.urgent&&!privateView?'<strong class="warning">'+t('Urgent','Срочно')+'</strong>':'')+
    (count>1?'<span class="chip" title="'+esc(t('First occurrence ','Первый случай ')+fmt(n.first,true))+'">×'+count+'</span>':'')+'<time title="'+esc(fmt(at,true))+'">'+esc(fmt(at))+'</time></div>'+
    '<b class="title">'+esc(describe(n))+'</b>'+(detail?'<div class="text">'+esc(detail)+'</div>':'')+
    (Number.isInteger(n.progress)&&!privateView?'<div class="line"><progress aria-label="'+esc(t('Progress','Ход работы'))+'" value="'+Math.max(0,Math.min(n.progress,100))+'" max="100"></progress><small>'+n.progress+'%</small></div>':'')+
    (short&&!privateView?'<small class="'+(n.back?'ok':n.question||status===2?'warning':'')+'">'+esc(short)+'</small>':'')
   if(!mode){
     line+='<div class="tools">'+(privateView?button('full',t('View in Airkeep','Открыть в Airkeep'),'link'):
       ((canReply?(replyTo===id?tool('reply','close',t('Close reply','Свернуть ответ')):button('reply',icon('reply',14)+t('Reply','Ответить'),'link')):src<=6?button('jump',t('Open','Открыть')+icon('jump',14),'link'):'')+
        grouped+(src<7?tool('history','graph',t('Graph at this time','График в момент события')):'')+
        '<span class="grow"></span>'+tool('read',n.read?'dot':'check',n.read?t('Mark unread','Не прочитано'):t('Mark read','Прочитано'))+
        tool('pin','pin',n.pin?t('Unpin','Открепить'):t('Pin','Закрепить'),n.pin?'on':'')+
        (hidden(n)||delays.length?tool('later','later',hidden(n)?t('Return now','Вернуть сейчас'):t('Snooze','Отложить'),hidden(n)||snooze===id?'on':''):'')+
        tool('remove','archive',t('Remove locally','Убрать из ленты'))))+'</div>'
     if(snooze===id&&!privateView&&delays.length)line+='<div class="smallbar">'+delays.map(min=>button('later:'+min,min<60?min+t(' min',' мин'):(min/60)+t(' h',' ч'),'on')).join('')+'</div>'
     if(!privateView&&replyTo===id&&canReply){
        const check=changed.has(id)
        if(check)line+='<div class="warning" role="status">'+t('The question changed. Review it before replying.','Текст вопроса изменился. Проверьте ответ перед отправкой.')+'</div>'
        line+='<form><input id="piReply" autocomplete="off" maxlength="500" required aria-label="'+t('Your reply','Ваш ответ')+'" placeholder="'+t('Your reply','Ваш ответ')+'" value="'+esc(draft.get(id))+'">'+
          (check?button('review',t('Reviewed','Проверил'),'on'):button('send',t('Send','Отправить'),'on'))+'</form>'+
          (check?'':'<div class="smallbar">'+[t('Done','Готово'),t('Later','Позже')].map((x,i)=>button('quick:'+i,x)).join('')+'</div>')+
          '<small>'+t('Replies do not authorize actions.','Ответ не разрешает выполнение команд.')+'</small>'
     }
   }
   return line+'</div></article>'
 }
 function options(){
    const p=data.prefs
    const flag=(k,label)=>'<label class="pref">'+label+'<input type="checkbox" data-pref="'+k+'" '+(p[k]?'checked':'')+'></label>'
    const route=[t('Off','Выкл.'),t('Feed only','Только лента'),t('Feed + banner','Лента и баннер'),t('Banner only','Только баннер')]
    return flag('quiet',t('Do not disturb','Не беспокоить'))+flag('scheduled',t('Quiet hours','Тихие часы'))+
        (p.scheduled?'<div class="pref"><label>'+t('From','С')+'<input data-pref="start" type="time" value="'+time(p.start)+'"></label><label>'+t('Until','До')+'<input data-pref="end" type="time" value="'+time(p.end)+'"></label></div>':'')+
        flag('private',t('Hide text outside this window','Скрывать текст вне этого окна'))+
        '<h4>'+t('Sources','Источники')+'</h4>'+names.map((n,i)=>'<label class="pref">'+esc(n)+'<select data-route="'+i+'">'+opt(route,p.routes[i])+'</select></label>').join('')+
        '<div class="sourceNote"><b>'+t('Windows · local activity only','Windows · только локальные события')+'</b>'+t('Airkeep reports its own observations and messages from connected agents. It has no access to the Windows notification center. Banners follow system settings.','Airkeep показывает собственные наблюдения и сообщения подключённых агентов. Доступа к центру уведомлений Windows нет. Баннеры учитывают настройки системы.')+'</div>'+
        '<label class="pref">'+t('Airkeep · up to 160 entries','Airkeep · до 160 записей')+'<select data-pref="keep">'+opt([t('1 day','1 день'),t('7 days','7 дней'),t('30 days','30 дней')],[1,7,30].indexOf(p.keep))+'</select></label>'+
        '<p class="hint">'+t('Agent mail has its own limit of 80 entries. Each expires in up to 7 days.','Для агентов отведено ещё 80 записей. Срок каждой задаёт отправитель, максимум 7 дней.')+'</p>'+
        '<div class="smallbar">'+button('test',t('Test notification','Проверить уведомления'),'on')+button('clear',t('Clear local feed','Очистить ленту'))+'</div>'+
        (confirm?'<div class="smallbar"><small>'+t('Permanently remove all Airkeep entries, pins, agent messages and their replies on this PC? This includes replies not yet received by agents.','Удалить все записи Airkeep, закрепления, сообщения агентов и ответы на этом ПК? Даже ответы, которые агенты ещё не успели получить, будут потеряны.')+'</small>'+button('erase',t('Clear','Очистить'),'warning')+button('cancel',t('Cancel','Отмена'))+'</div>':'')
 }
 // Compare renderer output directly. Serialized DOM normalizes attributes
 // and SVG, so comparing it with the original string detached focused buttons
 // even on unrelated progress ticks.
 const markup=new WeakMap()
 function html(el,txt){
    if(markup.get(el)===txt)return
    el.innerHTML=txt
    markup.set(el,txt)
 }
 function paint(reset=false){
    const y=reset?0:body.scrollTop,focus=dom.activeElement
    const focused=focus?.closest('[data-id]')?.dataset.id||0
    const sel=focus?.id?'#'+focus.id:Object.keys(focus?.dataset||{}).filter(x=>['pref','do','route'].includes(x)).map(k=>'[data-'+k+'="'+focus.dataset[k]+'"]')[0]
    const anchor=!reset&&y>5&&[...body.children].find(el=>el.dataset.id&&el.offsetTop>=y)
    const offset=anchor&&anchor.getBoundingClientRect().top
    const start=focus?.selectionStart,end=focus?.selectionEnd
    q('main').className=(compact?'flat':'')+(mode?' preview':'')
    html(head,(settings?tool('back','back',t('Back','Назад')):icon('bell',17))+
      '<b class="grow">'+(settings?t('Delivery','Доставка'):alias)+'</b>'+
      (data.unread?'<span class="chip">'+data.unread+'</span>':'')+
      (data.waiting?'<span class="warning">'+icon('chat',14)+' '+data.waiting+'</span>':'')+
      (mode?'':(settings?'':tool('quiet','moon',t('Do not disturb','Не беспокоить'),data.muted?'on':'')+tool('settings','settings',t('Delivery settings','Настроить доставку')))+tool('close','close',t('Close','Закрыть'))))
    q('#alert').textContent=localError||(data.rejected?t('Action unavailable. Check the entry and pin limit.','Действие недоступно. Проверьте запись и лимит закреплений.'):data.failed?t('Could not save this feed.','Не удалось сохранить ленту.'):'')
    if(filter===5&&!data.rows.some(live))filter=0
    if(project&&(masked()||!data.rows.some(n=>n.project===project)))project=''
    if(thread&&(masked()||!data.rows.some(n=>n.e[1]===8&&conversation(n)===thread.key))){thread=null;filter=0}
    if(settings||mode)side.replaceChildren()
    else{
       if(!q('#term'))side.innerHTML='<div class="line filters"><label class="search">'+icon('search')+'<input autocomplete="off" type="search" id="term" aria-label="'+t('Search notifications','Поиск по уведомлениям')+'" placeholder="'+t('Search','Поиск')+'" value="'+esc(term)+'"></label><select aria-label="'+t('Source','Источник')+'" id="source">'+opt([t('All sources','Все источники'),...names],source)+'</select></div><div class="tags"></div><div class="context line"></div>'
       html(q('.tags'),[t('All','Все'),t('Unread','Новые'),t('Awaiting reply','Ждут ответа'),t('Later','Позже'),t('Important','Важные'),...(!masked()&&data.rows.some(live)?[t('In progress','В работе')]:[])].map((x,i)=>button('filter:'+i,x,filter===i?'on':'','aria-pressed="'+(filter===i)+'"')).join(''))
    }
    if(!settings&&!mode){
       const counts=new Map()
       if(!masked()&&!thread&&(!source||source===9))for(const n of data.rows){
          if(!n.project||n.e[1]!==8)continue
          counts.set(n.project,(counts.get(n.project)||0)+Number(!n.read&&!hidden(n)))
       }
       const projects=counts.size?'<select id="project" aria-label="'+t('Project','Проект')+'"><option value="">'+t('All projects','Все проекты')+'</option>'+
          [...counts].sort(([a],[b])=>a.localeCompare(b)).map(([key,v])=>'<option value="'+esc(key)+'"'+(project===key?' selected':'')+'>'+esc(key)+(v?' · '+v:'')+'</option>').join('')+'</select>':''
       const order=!masked()&&!thread&&filter!==3&&(priority||data.rows.some(n=>n.urgent||mayReply(n)||n.e[2]===2&&!n.back))?
         button('priority',icon('pin',13)+t('Priority first','Сначала важные'),'priority'+(priority?' on':''),'aria-pressed="'+priority+'"'):''
       html(q('.context'),thread?tool('unthread','back',t('All conversations','Все ветки'))+'<b class="grow">'+esc(thread.by)+'</b>':projects+order)
       q('#source').disabled=!!thread
    }
    if(reset)limit=pageSize
    const list=settings?[]:visible()
    if(!reset&&!mode&&list.length>limit&&(anchor||focused)){
       const last=Math.max(list.findIndex(n=>n.id===+anchor?.dataset?.id),list.findIndex(n=>n.id===+focused))
       if(last>=limit-1)limit=Math.min(list.length,last+pageSize)
    }
    const items=list.slice(0,mode?4:limit)
    if(reset||data.failed||data.rejected||localError)markup.delete(body)
    if(settings)html(body,options())
    else if(!items.length)html(body,'<div class="empty">'+icon(term||source?'search':'check',29)+'<br><b>'+(term||source||filter?t('No matches','Ничего не найдено'):t('You’re caught up','Пока всё спокойно'))+'</b><br><span class="hint">'+(term||source||filter?t('Try a different filter','Измените фильтр'):t('Updates and issues that need attention will appear here.','Здесь появятся обновления и события, требующие внимания.'))+'</span></div>')
    else{
       markup.delete(body)
       // Keep live controls intact across unaffected updates.
       const old=new Map([...body.children].map(node=>[node.dataset.id,node]));let prev=null
       const threads=new Map()
       if(!mode&&!thread&&!masked())for(const n of data.rows)if(n.e[1]===8&&n.by&&!hidden(n))threads.set(conversation(n),(threads.get(conversation(n))||0)+1)
       for(const item of items){
          let node=old.get(String(item.id))
          const selected=replyTo===item.id
          const sig=JSON.stringify([item,mode,masked(),threads.get(conversation(item)),!!thread,selected,selected&&changed.has(item.id),
             snooze===item.id,hidden(item),Date.now()-item.e[0]>=864e5,postpone(item).length])
          if(!node||node.piSig!==sig){
             const el=document.createElement('template');el.innerHTML=letter(item,threads)
             const fresh=el.content.firstElementChild;fresh.piSig=sig
             if(node)node.replaceWith(fresh);node=fresh
          }
          if(node.parentNode!==body||node.previousElementSibling!==prev)body.insertBefore(node,prev?prev.nextElementSibling:body.firstElementChild)
          prev=node;old.delete(String(item.id))
       }
       if(!mode&&list.length>limit){
          let next=old.get(undefined)
          if(next?.dataset.do!=='more'){
             next=document.createElement('button');next.type='button';next.dataset.do='more'
             next.className='on';next.style.cssText='width:100%;margin-top:8px'
             body.append(next)
          }else old.delete(undefined)
          next.textContent=t('Show more','Показать ещё')+' · '+Math.min(list.length-limit,pageSize)+'  ('+limit+' / '+list.length+')'
       }
       old.forEach(el=>el.remove())
    }
    html(foot,settings?'':mode?'<small>'+t('Click to pin and reply','ЛКМ для закрепления и ответа')+'</small>':
       '<div class="line">'+(compact?button('full',t('Open Airkeep','Открыть Airkeep'),'on'):data.muted?'<small>'+t('Banners paused','Баннеры на паузе')+'</small>':'')+
       '<span class="grow"></span>'+button('seen',icon('check')+(filtered()?t('Read matches','Прочитать выборку'):t('Read all','Прочитать все')),'',list.some(n=>!hidden(n)&&!n.read)?'':'disabled')+'</div>')
    if(focus&&!mode&&(focus!==dom.activeElement||focus.disabled)){
       const el=sel&&q((focused?'[data-id="'+focused+'"] ':'')+sel)
       // Read all becomes disabled. Replies, filters, and items can vanish.
       // Keep keyboard input in the drawer without arming another row.
       const target=el&&!el.disabled?el:q('#term')||q('[data-do=back]')||q('[data-do=close]')
       target?.focus({preventScroll:true})
       if(el&&target===el&&start!=null&&end!=null&&el.setSelectionRange)el.setSelectionRange(start,end)
    }
    const next=anchor&&q('[data-id="'+anchor.dataset.id+'"]')
    body.scrollTop=next?Math.round(body.scrollTop+next.getBoundingClientRect().top-offset):y
 }
 function finishReply(id,value){
    const text=String(value||'').trim();if(!text)return
    const row=data.rows.find(x=>x.id===id)
    if(!row||!mayReply(row)||changed.has(id)||masked())return
    draft.set(id,text);send({op:'reply',id,text,...(row.cursor?{cursor:row.cursor}:{})})
 }
 function edit(k,v){
    markup.delete(body)
    localError='';const p={...data.prefs,[k]:v}
    if(p.scheduled&&p.start===p.end){localError=t('Choose different start and end times.','Укажите разное время начала и окончания.');return paint()}
    send({op:'settings',prefs:p})
 }
 function handle(el){
    const [a,v]=el.dataset.do.split(':'),id=+el.closest('[data-id]')?.dataset.id,row=data.rows.find(n=>n.id===id)
    const item=(op,extra={})=>send({op,id,...extra})
    if(a==='thread'&&row?.e[1]===8&&row.by&&!masked()){
       thread={key:conversation(row),by:row.by,filter,source,term,id,limit,y:body.scrollTop}
       filter=source=0;term='';side.replaceChildren();paint(true)
       q('[data-do=unthread]')?.focus({preventScroll:true});return
    }
    if(a==='unthread'&&thread){
       const back=thread
       filter=back.filter;source=back.source;term=back.term;limit=back.limit;thread=null;side.replaceChildren();body.scrollTop=0;paint()
       body.scrollTop=back.y
       const origin=q('[data-id="'+back.id+'"] [data-do=thread]')
       ;(origin||q('#term'))?.focus({preventScroll:true});return
    }
    if(a==='close')return close()
    if(a==='full')return visit(null,'full')
    if(a==='quiet')return edit('quiet',!data.prefs.quiet)
    if(a==='settings'||a==='back'){settings=a==='settings';confirm=false;return paint(true)}
    if(a==='test'){settings=false;thread=null;filter=0;term=project='';source=0;paint(true);return send({op:'test'})}
    if(a==='more'){
       const first=limit;limit+=pageSize;paint()
       const target=body.children[first]?.querySelector('button')
       target?.focus({preventScroll:true});target?.scrollIntoView({block:'nearest'});return
    }
    if(a==='priority'){priority=!priority;return paint(true)}
    if(a==='seen'){
       const rows=visible().filter(n=>!hidden(n)&&!n.read)
       if(!rows.length)return
       return send({op:'seen',entries:Object.fromEntries(rows.map(n=>[n.id,n.cursor||Math.max(n.e[0],n.back||0)]))})
    }
    if(a==='erase'){draft.clear();confirm=false;settings=false;paint(true);return send({op:'clear'})}
    if(['clear','cancel'].includes(a)){confirm=a==='clear';paint();if(confirm)body.scrollTop=body.scrollHeight;return}
    if(a==='filter'){filter=+v;return paint(true)}
    if(!row)return
    if(a==='jump'||a==='history'){if(!row.read)item('read',{on:true});return visit(row,a)}
    if(a==='pin'||a==='read')return item(a,{on:!row[a]})
    if(a==='remove'){draft.delete(id);return item(a)}
    if(a==='later'){
       if(hidden(row)||v){snooze=0;return item(a,{mins:+v||0})}
       snooze=snooze===id?0:id;paint()
    }
    if(a==='review'){changed.delete(id);paint();q('#piReply')?.focus();return}
    if(a==='reply'){replyTo=id===replyTo?0:id;paint();q('#piReply')?.focus()}
    if(a==='quick')return finishReply(id,+v?t('Later','Позже'):t('Done','Готово'))
    if(a==='send')return finishReply(id,q('#piReply')?.value)
 }
 dom.addEventListener('click',e=>{const el=e.target.closest('button[data-do]');if(el&&!mode)handle(el)})
 dom.addEventListener('submit',e=>{e.preventDefault();if(!mode)finishReply(replyTo,q('#piReply')?.value)})
 dom.addEventListener('input',e=>{
    if(e.target.id==='term'){term=e.target.value;paint(true)}
    if(e.target.id==='piReply')draft.set(replyTo,e.target.value)
 })
 dom.addEventListener('change',e=>{
    const f=e.target,k=f.dataset.pref
    if(f.id==='source'){source=+f.value;if(source&&source!==9)project='';return paint(true)}
    if(f.id==='project'){project=f.value;return paint(true)}
    if(k){
        if(f.type==='time'&&!Number.isFinite(f.valueAsNumber))return paint()
        return edit(k,k==='keep'?[1,7,30][+f.value]:f.type==='time'?Math.floor(f.valueAsNumber/60000):f.checked)
    }
    if('route' in f.dataset){const routes=[...data.prefs.routes];routes[+f.dataset.route]=+f.value;edit('routes',routes)}
 })
 function escape(){
    if(replyTo||settings||snooze||confirm){settings=false;replyTo=snooze=0;confirm=false;paint()}
    else if(thread)handle(q('[data-do=unthread]'))
    else close()
 }
 dom.addEventListener('keydown',e=>{
    e.stopPropagation()
    if(e.key==='Escape'&&!e.isComposing){
       e.preventDefault()
       if(!e.repeat)escape()
    }
    if(e.ctrlKey&&e.code==='KeyF'){e.preventDefault();q('#term')?.focus()}
    if(e.key==='Tab'){
       const controls=[...dom.querySelectorAll('button:enabled,input:enabled,select:enabled')]
       if(controls.length&&dom.activeElement===(e.shiftKey?controls[0]:controls.at(-1))){e.preventDefault();(e.shiftKey?controls.at(-1):controls[0]).focus()}
    }
 })
 return {escape,update(next){
    const first=!data.revision
    const before=data
    data={...data,rejected:false,...next}
    if(masked()){
       draft.clear();changed.clear();snooze=replyTo=0
       if(term){term='';if(q('#term'))q('#term').value=''}
    }
    if(draft.size||replyTo||changed.size){
       const live=new Map(data.rows.filter(mayReply).map(n=>[n.id,n]))
       const prev=new Map(before.rows.map(n=>[n.id,n]))
       for(const id of new Set([...draft.keys(),...changed,replyTo])){
          const row=live.get(id),old=prev.get(id)
          if(!row||!old||row.first!==old.first||old.by!==row.by){
             draft.delete(id);changed.delete(id);if(replyTo===id)replyTo=0
          }else if(old.title!==row.title||old.text!==row.text)changed.add(id)
       }
    }
    paint()
    if(first&&!mode&&!compact)(q('#term')||q('button'))?.focus({preventScroll:true})
 },reopen(preview){
     // The next visit starts in the feed. Don't expose a previous search,
     // confirmation, settings form or half-written reply during hover.
     mode=!!preview;thread=null;settings=confirm=false;snooze=replyTo=filter=source=0;term=project=localError='';priority=false
     if(q('#term'))q('#term').value=''
     if(q('#source'))q('#source').value='0'
     body.scrollTop=0;limit=pageSize
  },pin(value){mode=!value;paint()},configure(){settings=true;mode=false;paint(true)}}
}

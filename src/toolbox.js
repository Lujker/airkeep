// Local-only tools. Loading the module performs no checks or system changes.
function createAirTools(api){
 const {T,I,tr,esc,btn,valid,percent,duration,load,present,appearance,size}=api
 let before=null,after=null,powerState=null,processOrder=0,idleBefore=null,cap=0
 const stamp=n=>new Date(n).toLocaleTimeString(api.state().s.lang?'ru-RU':'en-US',{hour12:false})
 const format=(i,v)=>!valid(v)?'—':i===0?Number(v.toFixed(1))+'%':size(v,true)
 function reading(){
    const {modeStatus:m,s}=api.state()
    if(s.freeze||!present(m))return
    const age=m.details?.ageMs
    if(valid(age)&&age>15000)return
    const recent=(m.series||[]).filter(x=>valid(x[0])&&x[0]<=60000&&valid(x[2])&&x[2]<=100)
    const cpu=recent.length>=3?recent.reduce((n,x)=>n+x[2],0)/recent.length:null
    return {at:Date.now(),scan:m.details?.scans,values:[cpu,m.free,m.details?.legacy?null:m.vm,
        m.details?.partial?null:m.details?.pulse,m.findings?.system?.disk?.free]}
 }
 function compare(){
    const now=reading(),finish=after||now
    const names=[T('CPU · 1 min','CPU · 1 мин'),T('Available RAM','Доступно ОЗУ'),T('WSL 2 · RAM','ОЗУ WSL 2'),
       T('Airkeep · private','Частная Airkeep'),T('Free disk space','Свободно на диске')]
    const head=[T('Reading','Показатель'),T('Before','До'),after?T('After','После'):T('Now','Сейчас'),T('Change','Разница')]
    const diff=(i,a,b)=>{
       if(!valid(a)||!valid(b))return '—'
       const d=i===0?Number((b-a).toFixed(1)):Math.round(b-a)
       return (d>0?'+':d<0?'−':'')+Math.abs(d)+(i===0?T(' pp',' п. п.'):' MiB')
    }
    const canRead=!!now&&(!before||!now.scan||now.scan!==before.scan)
    const grid='<div class="akCompare" role="table" aria-label="'+esc(T('Changes','Изменения'))+'"><div role="row">'+
      head.map(h=>'<b role="columnheader">'+h+'</b>').join('')+'</div>'+
      names.map((name,i)=>{
        const a=before?.values[i],b=finish?.values[i]
        return '<div role="row"><b role="rowheader">'+name+'</b><span role="cell">'+format(i,a)+'</span><span role="cell">'+format(i,b)+'</span><span role="cell">'+diff(i,a,b)+'</span></div>'
      }).join('')+'</div>'
    const note=!now?T('Resume live readings to measure.','Возобновите сбор данных для замера.'):
      !canRead?T('Waiting for the next measurement.','Ожидаем следующий замер.'):
      after?stamp(before.at)+' → '+stamp(after.at):T('Changes can also come from other apps.','На показатели могут влиять другие программы.')
    return grid+'<div class="h wrap">'+btn('dxToolMark',before?T('Take second reading','Повторить замер'):T('Take first reading','Сделать замер'),'action accent',canRead?'':'disabled')+
        (before?btn('dxToolReset',T('Clear comparison','Сбросить сравнение'),'action'):'')+'</div><small>'+note+'</small>'
 }
 function winPlans(){
    const p=powerState
    if(!p)return ''
    const rows=p.rows||[]
    const conflict=rows.some(x=>x.selectable===false)
    const ambiguous=T('Matching names make the current or target plan unclear. Give the plans distinct names in Windows and refresh.','Названия схем совпадают. Укажите разные имена в Windows и обновите список.')
    const warning={unavailable:T('No supported plans were reported.','Windows не вернула доступных схем.'),
        denied:T('Windows declined the change. Check the power policy.','Windows отклонила изменение. Проверьте политику питания.'),
        changed:T('The plan list changed. Review it again.','Набор схем изменился. Проверьте список ещё раз.'),
        ambiguous,
        restored:T('Original plan restored.','Исходная схема восстановлена.'),
        applied:T('Windows confirmed the change.','Windows подтвердила смену схемы.')}[p.code]||(conflict?ambiguous:'')
    const names={balanced:T('Balanced','Баланс'),save:T('Lower power','Экономия'),fast:T('Performance','Производительность'),custom:T('Custom','Особая')}
    return (warning?'<p role="status">'+warning+'</p>':'')+rows.map((entry,i)=>{
       const current=p.selected===i
       return '<div class="akToolPick">'+I(current?'tick':'bolt',16)+'<div class="grow"><b>'+esc(entry.name)+'</b><small>'+names[entry.kind]+'</small></div>'+
          (current?'<span class="akToolFlag">'+T('Active','Текущая')+'</span>':
            btn('dxToolSet:'+i,T('Choose','Выбрать'),'action',(entry.selectable===false?'disabled ':'')+'aria-label="'+esc(T('Choose ','Выбрать ')+entry.name)+'"'))+'</div>'
    }).join('')+(rows.length===1?'<small>'+T('Only one Windows plan is available on this device.','Windows предоставляет на этом устройстве только одну схему.')+'</small>':'')+
       (p.restore?btn('dxToolRestore',T('Restore ','Вернуть ')+esc(p.restore),'action'):'')
 }
 // Only use the existing sign-in inventory on explicit request. Match full
 // executable paths just like Startup. Arguments and trigger conditions stay private.
 let loginReport=null,scanTimer=0
 function startupReady(){
    if(!scanTimer)return false
    clearTimeout(scanTimer);scanTimer=0
    const {entries,tasks,external}=api.signInMap()
    const complete=Array.isArray(tasks)&&Array.isArray(external)
    const repeated=[...entries].filter(([,links])=>links.length>1).sort((a,b)=>b[1].length-a[1].length||a[0].localeCompare(b[0]))
    const unknown=[...(external||[]),...(tasks||[])].filter(x=>!x.boot&&x.on==null).length
    loginReport={at:Date.now(),complete,unknown,count:entries.size,hits:repeated.length,rows:repeated.slice(0,4)
        .map(([path,links])=>({name:path.split('\\').pop(),sources:links.map(v=>v.label)}))}
    return true
 }
 function startupSummary(){
    const report=loginReport
    const help=T('Compare enabled entries with a full executable path. Boot tasks and services are skipped.',
       'Сравниваем включённые записи с полным путём к программе. Пропускаем службы и задания до входа.')
    const scan=btn('dxToolScan',I('refresh',14)+(report?T('Recheck','Проверить ещё раз'):T('Check for duplicates','Найти повторы')),'action',scanTimer?'disabled':'')
    const result=scanTimer?T('Reading sign-in sources…','Читаем источники запуска…'):!report?help:
       !report.complete?T('Some sources could not be read. Try again.','Данные неполные. Попробуйте ещё раз.'):
       !report.count?T('No paths to compare.','Нет путей для сравнения.'):
       stamp(report.at)+' · '+T('Checked ','Проверено программ — ')+report.count+' · '+T('Possible repeats ','Возможных повторов — ')+report.hits
    const intro='<div class="h wrap"><small role="status" class="grow">'+result+'</small>'+scan+'</div>'
    if(scanTimer||!report?.complete)return intro
    const issue=report.unknown?'<small>'+T('Unknown state, skipped · ','Неизвестное состояние, пропущено · ')+report.unknown+'</small>':''
    if(!report.hits)return intro+issue+(report.count?'<small>'+help+'</small>':'')
    return intro+issue+report.rows.map(r=>'<div class="akBaseline" data-air-literal><b>'+esc(r.name)+' × '+r.sources.length+
      '</b><small>'+esc(r.sources.slice(0,4).join(' · '))+(r.sources.length>4?' …':'')+'</small></div>').join('')+
      '<small>'+T('Same path, possibly different arguments or triggers. Check the original entries before changing one. The table shows available sources. Check the Airkeep queue on the board.',
      'Путь совпадает, аргументы или условия запуска могут отличаться. Сверьте записи в таблице. Очередь Airkeep проверяйте на доске.')+'</small>'+
      '<div>'+btn('optLoginMatches',I('copies',14)+T('Review multiple sources','К повторяющимся записям'),'action')+'</div>'
 }
 function programs(m){
    const labels=['CPU',T('RAM','ОЗУ')]
    const list=present(m)?(processOrder?m.top:m.cpuTop)||[]:[]
    const rows=list.slice(0,5).map((entry,i)=>{
      const value=processOrder?size(entry.ram):load(entry.cpu)
      return btn((processOrder?'optProcess:':'dxCpu:')+i,I('appWindow',15)+'<span class="ellipsis grow">'+esc(entry.name)+'</span><b>'+value+'</b>'+I('right',13),
       'akToolPick','data-dx-name="'+esc(entry.name)+'"')
    }).join('')
    return '<div class="h wrap">'+labels.map((v,i)=>btn('dxToolSort:'+i,v,'action'+(i===processOrder?' current':''),'aria-pressed="'+(i===processOrder)+'"')).join('')+'</div>'+
      (rows||'<small>'+T('No live readings for processes.','Нет текущих замеров по процессам.')+'</small>')+
      '<small>'+T('Open a row to inspect matching processes. Select the instance yourself.','Откройте строку для поиска процессов. Выберите нужный экземпляр вручную.')+'</small>'
 }
 function background(s){
   const times=[0,1,5,15],current=s.idleView?s.idleMinutes:0
   return '<div class="h wrap" role="group" aria-label="'+T('Unload after','Выгружать через')+'">'+
     times.map(v=>btn('dxToolIdle:'+v,v?duration(60*v):T('Off','Выкл.'),'action'+(v===current?' current':''),'aria-pressed="'+(v===current)+'"')).join('')+
     (idleBefore!==null&&idleBefore!==current?btn('dxToolIdleBack',T('Undo','Отменить'),'action'):'')+'</div>'+
     '<small>'+T('Applies immediately. This only affects a clean Overview.','Применяется сразу и только для «Обзора» без несохранённых данных.')+'</small>'
 }
 function guest(m,vm){
   const {machines}=api.state(),all=machines.filter(x=>x.managed)
   if(!all.length)return '<p>'+T('No managed WSL distribution.','Нет управляемых дистрибутивов WSL.')+'</p>'
   let result='<small>'+T('Shared WSL 2 settings · ','Общие настройки WSL 2 · ')+all.length+T(' registered',' зарегистрировано')+'</small>'
   if(valid(m.total)&&m.total>=2048&&present(m)){
     const amounts=[.25,.5,.75].map(x=>Math.max(1,Math.floor(m.total*x/1024))).filter((x,i,a)=>a.indexOf(x)===i)
     result+='<b>'+T('Estimate a cap without applying it','Оцените лимит без применения')+'</b><div class="h wrap">'+amounts.map(v=>
        btn('dxToolCap:'+v,v+' GiB','action'+(v===cap?' current':''),'aria-pressed="'+(v===cap)+'"')).join('')+'</div>'
     if(cap&&amounts.includes(cap)){
       result+='<div class="akCap"><span style="width:'+Math.min(100,cap*102400/m.total)+'%"></span></div><small>'+
        T('If WSL reaches this cap, about ','Если WSL займёт весь лимит, около ')+size(m.total-cap*1024)+
        T(' remains for Windows and other apps, before overhead.',' останется Windows и программам без учёта накладных расходов.')+
        (vm&&m.vm>cap*1024?' '+T('Below the current working set. Avoid this limit during active work.','Это меньше текущего рабочего набора. Избегайте такого лимита во время работы.'):'')+'</small>'
     }
   }
   return result
 }
 function handle(k,i){
   const {s,modeStatus:m}=api.state()
   if(k==='dxToolScan'&&!scanTimer){
     scanTimer=setTimeout(()=>{scanTimer=0;loginReport={complete:false};api.repaint()},18000)
     api.scanLogin()
   }
   if(k==='dxToolPower')return api.power({op:'read'})
   if(k==='dxToolSet'&&powerState?.rows?.[i]&&powerState.rows[i].selectable!==false&&i!==powerState.selected)return api.power({op:'choose',index:i,revision:powerState.revision})
   if(k==='dxToolRestore'&&powerState?.restore)return api.power({op:'restore',revision:powerState.revision})
   if(k==='dxToolIdle'&&[0,1,5,15].includes(i)){
     if(idleBefore===null)idleBefore=s.idleView?s.idleMinutes:0
     api.saveIdle(i)
   }
   if(k==='dxToolIdleBack'&&idleBefore!==null){api.saveIdle(idleBefore);idleBefore=null}
   if(k==='dxToolSort'&&[0,1].includes(i))processOrder=i
   if(k==='dxToolMark'){
     const x=reading()
     if(x&&(!before||!x.scan||before.scan!==x.scan)){if(!before)before=x;else after=x}
   }
   if(k==='dxToolReset')before=after=null
   if(k==='dxToolCap'&&i>=1&&i*1024<=m.total)cap=i
   api.repaint()
 }
 function view(actionId){
   const {modeStatus,modes,s,machines}=api.state()
   const m=modeStatus,analysis=m.findings||{},boot=analysis.system?.login,signin=analysis.signin
   const current=valid(boot?.wait),t=m.trial,top=present(m)?m.cpuTop?.[0]:null
   const sec=x=>!valid(x)?'—':(x/1000).toFixed(1)+T(' s',' с')
   const rate=m.regular||s.interval,slowTarget=rate<5?5:10
   const shortLoad=top?.name?top.name+' · '+load(top.cpu):T('Waiting for readings','Ожидаем данные')
   const motion=appearance.prefs().animate
   const activeTrial=!!t?.active
   const user=T('Current user · no restart','Текущий пользователь · без перезапуска')
   const missing=T('Unavailable','Нет данных')
   const options=[
    {label:T('Startup','Вход в Windows'),icon:'startup',today:current?sec(boot.wait):missing,
     name:T('Does signing in take longer?','Вход занимает больше времени?'),
     evidence:current?T('Windows event 100 · sign-in wait ','Событие Windows 100 · ожидание входа ')+sec(boot.wait)+T(' · after boot ',' · после запуска ')+sec(boot.post)+
       (boot.before?.n>=5?T(' · 90% of earlier starts took up to ',' · у 90% прошлых запусков ожидание до ')+sec(boot.before.hi):T(' · fewer than 5 earlier starts',' · меньше 5 прошлых запусков')):
       T('Windows has not reported sign-in times. Review startup entries while you wait for a comparable sign-in.','Windows не передала длительность входа. Пока нет сопоставимых данных, можно проверить источники запуска.'),
     plan:T('Compare app paths and arguments. Delay one nonessential app or disable only a confirmed duplicate.','Сверьте пути и аргументы. Задайте задержку одной необязательной программы или отключите подтверждённый повтор.'),
     effect:T('Check at the next comparable boot. User input affects the wait. The event cannot identify a slow app.','Проверьте при следующей сопоставимой загрузке. На время влияет ввод пользователя. Событие не указывает на конкретное приложение.'),
     undo:T('Restore the original entry or delay in Startup. Do not disable drivers, protection or required services.','Верните исходную запись или задержку в «Автозагрузке». Не отключайте драйверы, защиту и необходимые службы.'),
     rights:T('Depends on the source · next sign-in','Зависит от источника · при следующем входе'),action:'optReview:6',cta:T('Open Startup','Открыть автозагрузку')},
    {label:T('App load','Приложения'),icon:'appWindow',today:top?.name?load(top.cpu):missing,
     name:T('Which apps are using the CPU?','Что занимает процессор?'),evidence:shortLoad,
     plan:T('Check the busiest process. If it is background work, try a lower priority for this instance.','Проверьте самый загруженный процесс. Если он занят фоновой работой, попробуйте временно понизить его приоритет.'),
     effect:T('May improve responsiveness under contention. No guarantee of a lower CPU percentage.','При конкуренции за CPU интерфейс может стать отзывчивее. Снижение загрузки не гарантировано.'),
     undo:T('That job may run longer. End early or wait for the timer. A separate guard restores only the same process, even on app failure.','Задача может выполняться дольше. Завершите проверку или дождитесь таймера. Отдельный процесс вернёт приоритет только этому экземпляру даже при сбое приложения.'),
     rights:T('Accessible user processes · no restart','Доступные процессы пользователя · без перезапуска'),action:'dxBuild',cta:T('Inspect processes','Проверить процессы')},
    {label:T('Airkeep cost','Затраты Airkeep'),icon:'resources',today:valid(m.details?.appCpu)?load(m.details.appCpu/100):missing,
     name:T('How much does monitoring cost?','Сколько ресурсов уходит на мониторинг?'),evidence:T('Private memory · ','Частная память · ')+size(m.details?.pulse)+' · CPU '+(valid(m.details?.appCpu)?load(m.details.appCpu/100):'—'),
     plan:activeTrial?T('A trial is in progress. Review its effect or end early.','Проба уже идёт. Проверьте результат или завершите досрочно.'):rate<10?
       T('UI refresh interval · ','Интервал обновления интерфейса · ')+duration(rate)+' → '+duration(slowTarget):T('The interval is already at its maximum.','Уже задан максимальный интервал.'),
     effect:T('Slower screen updates can reduce CPU work. Automation timings stay unchanged.','Более редкое обновление экрана может снизить нагрузку на CPU. Интервалы автоматизаций сохраняются.'),
     undo:T('The old interval returns on timeout. Keep the new value only if it helps. You can change it again in Settings.','По таймеру вернётся исходный интервал. Сохраните новое значение, если оно помогает. Его можно поменять в настройках.'),
     rights:user,action:'dxInspectCost',cta:activeTrial?T('See comparison','К сравнению'):rate<10?T('Review trial','Настроить пробу'):T('Check breakdown','Посмотреть затраты')},
    {label:T('Animation','Анимация'),icon:'display',today:motion?tr('Enabled'):tr('Disabled'),
     name:T('Reduce interface motion','Уменьшить движение интерфейса'),
     evidence:T('Airkeep animations · ','Анимация Airkeep · ')+(motion?tr('Enabled'):tr('Disabled')),
     plan:motion?T('On → off. Shortcuts and controls stay in place.','Включена → выключена. Элементы управления остаются на месте.'):
       T('Motion is already disabled in Airkeep.','В Airkeep движение уже отключено.'),
     effect:T('A preference for comfort. There is no measured system-wide speedup.','Настройка для комфорта. Подтверждённых данных об ускорении всей системы нет.'),
     undo:T('Re-enable in Appearance. System accessibility settings still take precedence.','Верните анимацию в оформлении. Системные параметры доступности имеют приоритет.'),
     rights:user,action:'dxAppearance',cta:T('Appearance','Оформление')},
    {label:T('Memory alerts','Порог ОЗУ'),icon:'bell',today:present(m)?percent(m.memory):missing,
     name:T('See when memory pressure lasts','Узнавайте о длительной нагрузке'),
     evidence:T('RAM limit · ','Порог ОЗУ · ')+percent(modes?.threshold)+' · '+duration(modes?.duration),
     plan:T('Preview an alert using the last 15 minutes. Change its threshold or duration if it triggers too often.','Проверьте предупреждение на последних 15 минутах. Измените порог и длительность, если оно возникает слишком часто.'),
     effect:T('A warning does not close apps or reclaim memory.','Предупреждение не закрывает приложения и не очищает память.'),
     undo:T('Restore your previous threshold or turn off warnings.','Верните прежний порог или выключите предупреждения.'),
     rights:user,action:'dxMemory',cta:T('Preview rule','Проверить условие')}
   ]
   const disk=analysis.system?.disk,hasDisk=valid(disk?.free)&&valid(disk.total)&&disk.total>0
   const guests=machines.filter(x=>x.managed)
   const vm=valid(m.vm)&&!m.details?.legacy&&present(m)
   const nowPower=powerState?.rows?.[powerState.selected]
   const timing=T('Manual check · no changes','Проверка по запросу · без изменений')
   const used=T('Free space · ','Свободно · ')+(hasDisk?size(disk.free)+' / '+size(disk.total):missing)
   const idle=s.idleView?duration(60*s.idleMinutes):T('Off','Выкл.')
   options.push(
    {label:T('WSL memory','Память WSL'),icon:'wsl',today:vm?size(m.vm):missing,
     name:T('Leave enough memory for Windows','Оставьте запас памяти для Windows'),
     evidence:vm?T('WSL 2 working set · ','Рабочий набор WSL 2 · ')+size(m.vm)+T(' · Windows available ',' · доступно в Windows ')+size(m.free):
       T('No reliable working set for the WSL 2 virtual machine.','Нет точного замера рабочей памяти виртуальной машины WSL 2.'),
     plan:T('Start with gradual cache reclaim. Consider a limit only if the host regularly runs short of memory.','Сначала проверьте постепенный возврат кэша. Лимит нужен, если Windows регулярно не хватает памяти.'),
     effect:T('Check free memory and the WSL working set under the same workload. The limit covers all WSL 2 distributions together.','Сравните доступную память и рабочий набор при похожей нагрузке. Лимит общий для всех дистрибутивов WSL 2.'),
     undo:T('A low limit can interrupt work. Use Restore in the WSL settings or return the edited value to Default.','Слишком низкий лимит может прервать работу. Верните исходное значение в настройках WSL или выберите «По умолчанию».'),
     rights:T('Current user · after a WSL restart. No distribution is stopped here.','Текущий пользователь · после перезапуска WSL. Airkeep сам не прерывает работу сред.'),
     action:'page:2',cta:guests.length?T('Open shared settings','Общие настройки WSL'):T('Check environments','Проверить среды')},
    {label:T('Cleanup','Очистка'),icon:'brush',today:hasDisk?size(disk.free)+' '+T('free','своб.'):missing,
     name:T('Review files before deletion','Проверьте файлы перед удалением'),evidence:used,
     plan:T('Choose the categories to inspect. Review the reasons, file age and individual paths. Nothing starts on its own.','Выберите категории для поиска. Проверьте причины, возраст и путь каждого файла. Автоматического удаления нет.'),
     effect:T('Compare the number removed with the change in free space. Other apps can write to the disk during cleanup.','Сверьте число удалённых файлов и изменение свободного места. Во время очистки другие программы могут записывать данные.'),
     undo:T('Removal is permanent. Keep anything needed to diagnose an error.','Удаление необратимо. Оставьте материалы, которые могут пригодиться для разбора ошибки.'),
     rights:T('Your files only · confirmation required','Только файлы пользователя · потребуется подтверждение'),
     action:'insight:3',cta:T('Choose categories','Выбрать категории')},
    {label:T('Storage','Анализ места'),icon:'drive',today:T('Files and apps','Файлы и программы'),
     name:T('Find what takes up space','Узнайте, что занимает место'),evidence:used,
     plan:T('Pick a folder, inspect the largest items or compare duplicate files byte by byte. You can also review installed software.','Выберите папку, найдите крупные файлы или сравните содержимое копий по байтам. Отдельно можно посмотреть установленные приложения.'),
     effect:T('Run the same analysis again after changes. Equal content does not mean either copy is disposable.','После изменений повторите анализ той же папки. Даже две одинаковые копии могут быть нужны.'),
     undo:T('The scan leaves files and apps untouched. Offline files and links are skipped.','Анализ сохраняет файлы и программы. Ссылки и файлы, требующие загрузки, пропускаются.'),
     rights:timing,action:'insight:4',cta:T('Analyze storage','Проверить хранилище')},
    {label:T('Power','Питание'),icon:'bolt',today:nowPower?esc(nowPower.name):T('Windows plans','Схемы Windows'),
     name:T('Choose a Windows power plan','Выберите схему электропитания'),
     evidence:nowPower?nowPower.name+(powerState.ac==null?'':powerState.ac?T(' · plugged in',' · от сети'):T(' · battery',' · от батареи'))+
       (valid(powerState.battery)?' '+percent(powerState.battery):''):T('Read the plans offered by Windows on this device.','Запросите схемы, которые доступны на этом устройстве.'),
     plan:T('Balanced is a starting point for everyday use. Power saver can extend battery life. Higher performance can increase heat.','Для повседневных задач начните со сбалансированной схемы. Экономичная поможет продлить работу от батареи. Высокая производительность может увеличить нагрев.'),
     effect:T('Try the same workload on the same power source. This panel does not measure electrical power.','Сравнивайте при одинаковой нагрузке и источнике питания. Эта панель не измеряет потребление в ваттах.'),
     undo:T('The plan persists after exit. Restore the original here in this session or select it again in Windows. A change outside Airkeep cancels quick restore.','Схема сохраняется после выхода. Верните её здесь в текущем сеансе или выберите прежнюю схему в Windows. Внешнее изменение отменит быстрый возврат.'),
     rights:T('Windows · requires confirmation and permission to change the plan','Windows · потребуются подтверждение и право менять схему'),
     action:'dxToolPower',cta:nowPower?T('Refresh plans','Обновить список'):T('Read plans','Показать схемы')},
    {label:T('Background','Фоновая работа'),icon:'panel',today:idle,
     name:T('Free memory when minimized','Освобождайте память свёрнутого окна'),
     evidence:T('Release minimized Overview · ','Выгрузка свёрнутого «Обзора» · ')+idle,
     plan:T('After the chosen time with Overview minimized, Airkeep releases its window. Drafts, terminals and active tasks prevent unloading.','Сверните окно на «Обзоре». Через выбранное время Airkeep выгрузит интерфейс. Черновики, терминалы и активные операции защищены от выгрузки.'),
     effect:T('Monitoring and workflows continue. Reopening may take longer. The browser for a running site workflow stays separate.','Наблюдение и сценарии продолжают работать. Окно может открываться дольше. Браузер текущего сценария работает отдельно.'),
     undo:T('Choose Off to keep the overview loaded. The same preference is in Settings → Resources.','Выберите «Выкл.», чтобы сохранить окно в памяти. Этот же параметр есть в «Настройки → Ресурсы».'),
     rights:user,action:'dxInspectCost',cta:T('Inspect Airkeep','Проверить затраты')},
    {label:T('Before and after','До и после'),icon:'time',today:before?T('Baseline ready','Есть замер'):T('Compare','Сравнить'),
     name:T('Did the change help?','Стало ли лучше?'),
     evidence:before?T('Starting point · ','Первый замер · ')+stamp(before.at):T('Readings stay in this window.','Замеры хранятся до закрытия окна.'),
     plan:T('Take a reading, change one setting and return here with the same apps running. Take a second reading.','Сделайте замер, поменяйте одну настройку, вернитесь сюда с теми же запущенными приложениями и повторите замер.'),
     effect:T('CPU is a recent average. Other values are snapshots. A gap means that a reading was unavailable.','CPU показан в среднем за недавний интервал. Остальные значения соответствуют моменту измерения. Пропуски означают отсутствие данных.'),
     undo:T('Clear the comparison to start over. This does not undo the setting itself.','Сбросьте сравнение для нового замера. Сам параметр останется без изменений.'),
     rights:timing,action:'dxTimer',cta:T('Timed trials','Пробы по таймеру')})
   if(processOrder){
     const peak=present(m)?m.top?.[0]:null
     Object.assign(options[1],{
       name:T('Which apps use the most RAM?','Какие приложения занимают больше ОЗУ?'),
       evidence:peak?.name?peak.name+' · '+size(peak.ram):missing,today:peak?size(peak.ram):missing,
       plan:T('Inspect a large working set. Save any changes and close unused tabs or windows inside that app.',
        'Проверьте крупный рабочий набор. Сохраните изменения и закройте ненужные вкладки или окна в самом приложении.'),
       effect:T('Check available RAM after returning to the same workload. Shared memory can appear in more than one process.',
        'Сравните доступную память при похожей нагрузке. Общая память может учитываться у нескольких процессов.'),
       undo:T('Closing a window can lose unsaved work. Opening the list does not close anything.',
        'При закрытии окна несохранённые данные могут пропасть. Переход к списку ничего не закрывает.'),
       rights:timing,action:'dxAllApps',cta:T('All processes','Все процессы')
     })
   }
   const option=options[actionId]||options[0]
   const row=(name,text)=>'<div class="akGuideRow"><b>'+name+'</b><span>'+esc(text)+'</span></div>'
   const clock=signin?.state
   const shift=n=>(n<0?'−':n>0?'+':'')+sec(Math.abs(n))
   const delta=clock==='ready'?T('Change since baseline · wait ','Изменение с первого замера · ожидание ')+shift(signin.delta.wait)+T(' · after boot ',' · после загрузки ')+shift(signin.delta.post):
     clock==='waiting'?T('Baseline saved. Waiting for the next Windows boot.','Замер сохранён. Ожидается следующая загрузка Windows.'):
     clock==='reset'?T('The Windows boot counter was reset. Set a new baseline.','Счётчик загрузок Windows сброшен. Задайте новый ориентир.'):
     clock==='unavailable'||!signin?.available?T('A normal boot with complete timing data is required. Boots after updates are excluded.','Нужна обычная загрузка с полными данными. Перезагрузки после обновлений исключаются.'):
     T('Save only the event number and timings on this PC.','На этом ПК сохраняются только номер события и длительность этапов.')
   const bootView=actionId!==0||!signin?'':'<div class="akBaseline h wrap"><small class="grow">'+delta+'</small>'+
      (signin?.available?btn('dxSaveLogin',I('time',15)+T('Set baseline','Запомнить замер'),'action'):'')+
      (clock&&clock!=='empty'?btn('dxClearLogin',tr('Clear'),'action'):'')+'</div>'
   const groups=[
      [T('Computer','Компьютер'),[1,0,8]],
      [T('Memory and disk','Память и диск'),[5,6,7]],
      ['Airkeep',[2,9,3,4]],
      [T('Measure','Проверка'),[10]]
   ]
   const order=groups.flatMap(([,ids])=>ids)
   const step=dir=>{
     const id=order[(order.indexOf(actionId)+dir+order.length)%order.length]
     const desc=(dir>0?T('Next tool','Следующий инструмент'):T('Previous tool','Предыдущий инструмент'))+' · '+options[id].label
     return btn('dxStep:'+id,I(dir>0?'right':'left',16),'ib','aria-label="'+esc(desc)+'" title="'+esc(desc)+'"')
   }
   const selector='<div class="akToolSwitch">'+step(-1)+'<select class="field" aria-label="'+T('All tools','Все инструменты')+'" data-tool-list>'+
      groups.map(([group,ids])=>'<optgroup label="'+esc(group)+'">'+ids.map(i=>'<option value="'+i+'"'+(i===actionId?' selected':'')+'>'+esc(options[i].label)+'</option>').join('')+'</optgroup>').join('')+'</select>'+step(1)+'</div>'
   const nav=groups.map(([group,ids])=>'<div class="akToolGroup"><b>'+group+'</b>'+ids.map(i=>{
      const x=options[i]
      return btn('dxGuide:'+i,I(x.icon,17)+'<span>'+x.label+'</span><small class="ellipsis">'+x.today+'</small>',
        '','aria-pressed="'+(i===actionId)+'"')
   }).join('')+'</div>').join('')
   const setting=(key,title,val)=>btn('dxToolLook:'+key,I(val?'tick':'display',15)+title+' · '+(val?T('On','Вкл.'):T('Off','Выкл.')),'action','aria-pressed="'+val+'"')
   const panel=actionId===10?compare():actionId===9?background(s):actionId===8?winPlans():
     actionId===0?startupSummary():actionId===5?guest(m,vm):actionId===1?programs(m):actionId===3?'<div class="h wrap">'+
        setting('animate',T('Motion','Анимации'),!!motion)+setting('glass',T('Glass','Стекло'),!!appearance.prefs().glass)+'</div>':
     actionId===2?'<div class="akMeterTiles">'+[T('Private memory','Частная память'),T('Browser UI','Окно WebView2'),T('Automation','Автоматизации')].map((v,i)=>
       '<span><small>'+v+'</small><b>'+(i===0?size(m.details?.pulse):size(m.details?.parts?.[i+1]?.private))+'</b></span>').join('')+'</div>':''
   const capLink=actionId===5&&guests.length?'dxCache:'+machines.findIndex(x=>x.managed):option.action
   const compareLink=actionId===10?'':btn('dxGuide:10',I('time',14)+(before?T('Check result','Проверить эффект'):T('Before and after','До и после')),'action')
   const strip=before&&actionId!==10?'<div class="akBaseline h wrap"><small>'+T('Starting point · ','Первый замер · ')+stamp(before.at)+'</small></div>':''
   const tag=T('How to check','Как проверить')
   return '<div class="akGuideWrap"><div class="akToolMenu">'+selector+'<nav class="akChoices" aria-label="'+T('Tools','Инструменты')+'">'+nav+'</nav></div>'+
     '<section class="akGuide" aria-labelledby="akGuideTitle"><div class="h">'+I(option.icon,20)+'<div class="grow"><h2 id="akGuideTitle">'+option.name+'</h2><small>'+esc(option.evidence)+'</small></div></div>'+
     '<p class="akToolIntro">'+esc(option.plan)+'</p>'+
     (panel?'<div class="akToolBody">'+panel+'</div>':'')+bootView+
     '<div class="h wrap akToolRun">'+btn(capLink,option.cta+I('right',14),'action accent')+compareLink+'</div>'+strip+
     '<div class="akToolNotes">'+row(tag,option.effect)+row(T('Risk and undo','Риск и возврат'),option.undo)+row(T('Access and timing','Доступ и применение'),option.rights)+'</div></section></div>'
 }
 return {view,handle,startupReady,cap:()=>cap,accept:data=>{powerState=data}}
}

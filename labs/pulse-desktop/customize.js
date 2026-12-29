const settingRow=(name,icon,body='')=>'<div class="setting">'+glyph(icon,'sky',28)+label(switchNames()[name],body)+toggle('flip:'+name,cfg()[name],switchNames()[name])+'</div>'
const moduleLabel=k=>({start:starts(),apps:L('Applications','Окна приложений'),wsl:'WSL',center:activityTitle(),metrics:pageName('resources'),tray:L('Tray','Трей'),clock:L('Clock','Часы')})[k]
const mIcon=k=>({start:'start',apps:'stack',wsl:'terminal',center:'bell',metrics:'resources',tray:'up',clock:'clock'})[k]
const themes=()=>[L('Dark','Тёмная'),L('Light','Светлая'),L('System','Системная')]
function editorActions(){
 return S.workDraft?btn('revertLayout',cancelLabel(),'back')+btn('saveLayout',L('Apply','Применить'),'ok','primary'):btn('editLayout',L('Customize','Настроить'),'sliders','primary')
}
const prefsKeys=['layout','visual','apps','access']
function preferences(){
 const key=S.prefsTab,c=cfg()
 let body=''
 if(key==='visual'){
  body='<div class="card">'+titleBar(visuals(),split('tone',themes(),['dark','light','auto'].indexOf(c.theme)))+
   settingRow('glass','stack',L('Effects on outer surfaces only','Эффекты на внешних поверхностях'))+
   settingRow('motion','media')+settingRow('zoom','search')+settingRow('high','sun')+settingRow('privacy','shield')+
   '<div class="setting">'+glyph('globe','green',28)+label(L('Language','Язык'))+btn('lang',langRu()?'English':'Русский')+'</div></div>'
 }else if(key==='apps'){
  body='<div class="card">'+titleBar(L('Applications','Приложения'))+
   row('page:startup',I('startup'),pageName('startup'))+row('page:services',I('services'),pageName('services'))+
   row('page:board',I('board'),pageName('board'))+row('page:agents',I('spark'),'MCP')+settingRow('rate','clock')+
   settingRow('quiet','moon')+'</div>'
 }else if(key==='access'){
  body='<div class="card">'+titleBar(L('Permissions','Разрешения'))+
    note(L('This demo has no system privileges. No data leaves this window.','У макета нет системных прав. Данные не покидают окно.'))+
    [L('Windows settings','Параметры Windows'),L('System notifications','Уведомления Windows'),L('MCP connections','Подключения MCP'),L('WSL commands','Команды WSL')].map(t=>'<div class="setting">'+glyph('shield')+label(t)+pill(L('Not connected','Нет подключения'),'amber')+'</div>').join('')+'</div>'
 }else{
  body=panelBuilder()
 }
 return head(settingsLabel(),editorActions())+
 '<div class="rail prefPane">'+prefSide(key)+
 '<div class="v preferences">'+body+'</div></div>'
}
function preferenceMatches(q){
 const items=[
  ['pref:layout',desktopLabel(),'layout monitor панель экран виджеты widgets desktop'],
  ['pref:visual',visuals(),'lang theme dark light contrast язык тема цвет тёмная светлая'],
  ['pref:apps',L('Applications','Приложения'),'applications sleep awake запуск сон экран запуск'],
  ['pref:access',L('Permissions','Разрешения'),'service access права служба разрешения uac admin'],
  ['page:startup',pageName('startup'),'startup автозагрузка autostart'],
  ['page:services',pageName('services'),'service службы'],
  ['page:agents','MCP','agents агенты'],
  ['page:about',pageName('about'),'update version обновление версия канал']
 ]
 const f=q.trim().toLowerCase().replace(/ё/g,'е')
 return items.filter(([,a,b])=>(a+' '+b).toLowerCase().replace(/ё/g,'е').includes(f))
}
function preferenceSearch(){
 const value=S.prefsSearch||''
 if(!value)return ''
 const items=preferenceMatches(value)
 return (items.map(([a,t])=>row(a,I('right',15),t,'','')).join('')||empty(L('No matches','Совпадений нет')))
}
function prefSide(key){
 const words=prefsTabs()
 return '<div class="card side prefSide">'+inputSearch('prefsQuery',L('Find a setting','Найти настройку'),S.prefsSearch,'slimField')+
  '<div id="prefsMatches"'+(S.prefsSearch?'':' hidden')+'>'+preferenceSearch()+'</div><div id="prefsSections"'+(S.prefsSearch?' hidden':'')+'>'+
   words.map((t,i)=>row('pref:'+prefsKeys[i],I(['desk','sun','braces','shield'][i],17),t,'','',chosen(key,prefsKeys[i]))).join('')+'</div></div>'
}
function aboutPage(){
 const state=S.updateDemo||0
 const msg=[L('Check for updates','Проверить обновления'),L('Checking files','Проверка файлов'),L('Demo complete','Проверка в макете завершена')][state]
 return '<div class="bounded v">'+head(pageName('about'))+
 '<div class="card about"><div class="h">'+pad('pulse',55)+'<div class="v"><h1>Airkeep</h1><p>Airkeep Desktop · '+L('Design study','Интерактивный макет')+' · 1.14</p></div></div>'+
 '<p>'+L('Try the panel, Activity and the main window with simulated applications and events. Nothing is installed or saved when you close the page.','Проверьте панель, активность и окно на тестовых приложениях и событиях. После закрытия ничего не устанавливается и не сохраняется.')+'</p>'+
 '<div class="actions">'+btn('pop:help',L('Walkthroughs','Маршруты'),'about','primary')+btn('origin',L('Return to Windows','Вернуть Windows'),'desk')+'</div></div>'+
 '<div class="card">'+titleBar(L('Reference build','Исходная сборка'),pill('1.13.9-preview.1'))+
 '<div class="setting">'+glyph('cube')+label(L('Update channel','Канал обновлений'),'Preview · '+L('Offline example','Автономный пример'))+
 btn('updateExample',msg,state===1?'clock':'search','','',state===1?'disabled':'')+'</div>'+
 (state===1?progress(62):state===2?note(L('Simulation only. Nothing was downloaded.','Только пример. Загрузки не было.')):'')+
 row('page:permissions',glyph('shield'),L('Offline demo','Автономный макет'),L('No update service in a mockup','Без подключения к обновлениям'))+'</div>'+
 '<div class="card v">'+titleBar(L('Project','Проект'))+
 '<div class="actions">'+btn('aboutLinks:docs',L('Documentation','Документация'),'note')+btn('aboutLinks:fund',L('Support the project','Поддержать проект'),'spark')+
 btn('aboutLinks:source',L('Source code','Код проекта'),'braces')+'</div>'+
 (S.linksDemo?note(L('The live links are in the installed app. This demo stays offline.','Ссылки доступны в установленном Airkeep. В макете все действия выполняются без сети.')):'')+'</div></div>'
}

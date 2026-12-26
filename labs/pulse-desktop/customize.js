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
  const fixed=['start','tray','center']
  const all=initPanel().modules
  const allowedMove=k=>['apps','wsl','start','metrics','tray'].includes(k)
  const list=c.modules.concat(all.filter(k=>!c.modules.includes(k)))
  const selected=k=>c.modules.includes(k)
  const demo='<div class="previewDock"><div class="previewBg">'+
   '<div class="previewTip">'+I('bell',17)+'<span>'+esc(eventText(selectedEvent()||eventBase()[0])[0])+'</span>'+countBadge()+'</div><div class="h miniature '+c.layout.toLowerCase()+'">'+
   c.modules.map(k=>'<div class="miniPill">'+I(mIcon(k),17)+(k==='apps'?I('braces',17)+I('folder',17):k==='center'?'<span>Pulse</span>':k==='clock'?'<span>14:32</span>':'')+'</div>').join('')+'</div></div></div>'
  body='<div class="card">'+titleBar(layoutLabel(),split('layout',layouts,layouts.indexOf(c.layout)))+
   demo+'<div class="h wrap">'+btn('pop:profiles',profiles()[c.profile],'point')+btn('pop:visits',activityTitle(),'bell')+
   btn('resetLayout',L('Reset layout','Сбросить раскладку'),'back','push link')+'</div>'+
   (S.workDraft?note(L('Preview on the desktop. Apply or discard changes here.','Изменения видны на панели. Примените их или отмените здесь.')):'')+'</div>'+
   '<div class="card">'+titleBar(L('Modules','Модули'))+
   list.map(k=>'<div class="setting module" data-drop="panel:'+k+'" '+(selected(k)&&allowedMove(k)?'draggable="true" data-order="panel:'+k+'"':'')+'>'+
    glyph(mIcon(k),'blue',25)+label(moduleLabel(k))+
    (selected(k)&&allowedMove(k)?ib('modMove:'+k+':-1','left',L('Move left','Сдвинуть влево'))+ib('modMove:'+k+':1','right',L('Move right','Сдвинуть вправо')):'')+
    (fixed.includes(k)?pill(L('Required','Обязательно'),'sky'):toggle('module:'+k,selected(k),moduleLabel(k)))+'</div>').join('')+
   '<hr>'+settingRow('top','desk')+settingRow('crowd','stack')+
   '<div class="slide">'+I('sliders',16)+'<label for="rounding">'+L('Corners','Скругление')+'</label><input id="rounding" type="range" min="6" max="25" data-slide="radius" value="'+c.radius+'"><output>'+c.radius+' px</output></div></div>'
 }
 return head(settingsLabel(),editorActions())+
 '<div class="rail prefPane"><div class="card side">'+prefsTabs().map((t,i)=>row('pref:'+prefsKeys[i],I(['desk','sun','braces','shield'][i],17),t,'','',chosen(key,prefsKeys[i]))).join('')+'</div>'+
 '<div class="v preferences">'+body+'</div></div>'
}
function aboutPage(){
 return '<div class="bounded v">'+head(pageName('about'))+
 '<div class="card about"><div class="h">'+pad('pulse',55)+'<div class="v"><h1>WSL Pulse</h1><p>Pulse Desktop · '+L('Design study','Интерактивный макет')+' · 1.14</p></div></div>'+
 '<p>'+L('Try the panel, Activity and the main window with simulated applications and events. Nothing is installed or saved when you close the page.','Проверьте панель, активность и окно на тестовых приложениях и событиях. После закрытия ничего не устанавливается и не сохраняется.')+'</p>'+
 '<div class="actions">'+btn('pop:help',L('Walkthroughs','Маршруты'),'about','primary')+btn('origin',L('Return to Windows','Вернуть Windows'),'desk')+'</div></div>'+
 '<div class="card">'+titleBar(L('Current build','Текущая сборка'))+row('page:permissions',glyph('shield'),L('Offline demo','Автономный макет'),L('No update service in a mockup','Без подключения к обновлениям'))+'</div></div>'
}

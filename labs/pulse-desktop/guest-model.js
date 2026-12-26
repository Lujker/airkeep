// Optional examples of setup and maintenance. All guest data is fictional.
function guestInstallationName(){
 return S.nextName??'openSUSE-Tumbleweed'
}
function validateGuest(text){
 const v=text.trim()
 return text!==v||!/^[a-z0-9][a-z0-9._-]{0,62}$/i.test(v)||v.endsWith('.')?L('Use letters, digits, dot, underscore or dash.','Допустимы латинские буквы, цифры, точка, дефис и подчёркивание.'):
  v.toLowerCase()==='docker-desktop'||S.guests.some(g=>g.name.toLowerCase()===v.toLowerCase())?L('Already in use. Choose a unique name.','Имя занято. Укажите уникальное имя.'):''
}
function guestFormState(){
 const b=el('installBtn'),reason=validateGuest(guestInstallationName())
 if(!b)return
 b.disabled=!!reason
 el('installWarning').textContent=reason
 el('installWarning').hidden=!reason
}
function catalogPage(){
 const g=S.guests.find(x=>x.id==='suse')
 const name=guestInstallationName(),warning=validateGuest(name)
 const noWSL=!S.guests.length
 const stage=n=>n<25?L('Checking','Проверка'):n<78?L('Downloading','Загрузка'):L('Registering','Регистрация')
 if(S.noWSL)return head(L('WSL setup','Настройка WSL'))+
  '<div class="card v">'+titleBar(L('No WSL installation','WSL не установлен'))+
  note(L('Offline example. Windows features are not changed.','Автономный пример. Компоненты Windows не изменяются.'))+
  '<div class="actions">'+btn('enableWSL',L('Enable in demo','Включить в макете'),'wsl','primary')+'</div></div>'
 return head(L('Distribution catalog','Каталог дистрибутивов'))+
 '<div class="card v">'+(noWSL?note(L('WSL is available. No guests installed.','WSL доступен. Дистрибутивы не установлены.')):'')+
 '<div class="h">'+glyph('cube','green',38)+label('openSUSE-Tumbleweed','Microsoft WSL · x64')+
 (g?btn('guest:suse',openLabel(),'right'):S.installing?'<div class="v grow"><div class="between"><b id="installPhase">'+stage(S.installing)+'</b><small id="installValue">'+S.installing+'%</small></div>'+progress(S.installing)+
 '<div class="actions">'+btn('cancelInstall',cancelLabel(),'close','link')+btn('interrupt',L('Simulate failure','Проверить ошибку'),'alert','link')+'</div></div>':
 btn('install',S.installError?L('Retry','Повторить'):L('Install in demo','Установить в макете'),'plus','primary','','id="installBtn"'+(warning?' disabled':'')))+'</div>'+
 (S.installError?note(L('Download interrupted. Try again.','Загрузка прервана. Можно повторить.'),'alert'):'')+
 (g?'':S.installing?note(name+' · '+L('Safe to cancel in this demo.','В макете можно прервать установку.')):
  '<label>'+L('New distribution name','Имя нового дистрибутива')+'<input autocomplete="off" id="installName" maxlength="64" class="field" value="'+esc(name)+'"></label>'+
  '<p id="installWarning" class="tint amber" role="status"'+(warning?'':' hidden')+'>'+esc(warning)+'</p>')+
 note(L('Only a progress simulation. No download or registration.','Демонстрация хода установки. Загрузки и регистрации в WSL нет.'))+'</div>'+
 (!S.guests.some(x=>x.id==='docker')?'<div class="card v">'+titleBar('Docker Desktop')+
  note(L('Docker Desktop is unavailable. The launcher will explain why.','Docker Desktop недоступен. Поиск показывает причину.'))+'</div>':'')
}
function pathsFor(id){
 S.tabs??={}
 return S.tabs[id]??={selected:0,list:[S.dir?.[id]||'/home/demo']}
}
function resolveDir(v,mode='open'){
 const id=S.dist,tab=pathsFor(id),current=tab.list[tab.selected]
 let p=v==='home'?current.split('/').slice(0,-1).join('/')||'/':(current==='/'?'':current)+'/'+v
 if(mode==='close'&&tab.list.length>1){
  tab.list.splice(+v,1)
  tab.selected=Math.min(tab.selected,tab.list.length-1)
 }else if(mode==='jump'&&tab.list[+v])tab.selected=+v
 else if(mode==='new'&&tab.list.length<5){
  tab.list.push('/home/demo');tab.selected=tab.list.length-1
 }else if(mode==='open'&&p.length<=256)tab.list[tab.selected]=p
 S.dir={...S.dir,[id]:tab.list[tab.selected]};S.fileInfo=''
}
function filePage(g){
 const tabs=pathsFor(g.id),path=tabs.list[tabs.selected]
 const files=S.showFiles?[['index.ts','-rw-r--r--','4 KB'],['README.md','-rw-r--r--','9 KB']]:[]
 const list=privacy()?empty(masked()):['projects','src','docs','build'].map((t,i)=>row('folder:'+t,pad('files'),t,'drwxr-xr-x',units(145-i*23))).join('')+
 files.map(([n,b,s])=>row('fileInfo:'+n,pad('notes'),n,b,s)).join('')
 return '<div class="actions fileTabs">'+tabs.list.map((p,i)=>'<div class="h">'+btn('dirTab:'+i,privacy()?masked():p.split('/').at(-1)||'/','folder',chosen(i,tabs.selected))+
  (tabs.list.length>1?ib('dirClose:'+i,'close',closeLabel(),'smallIb',14):'')+'</div>').join('')+
  (tabs.list.length<5?ib('dirNew','plus',L('New tab','Новая вкладка')):'')+'</div>'+
  titleBar(privacy()?masked():path,'<div class="h">'+flag('showFiles','note',L('Files','Файлы'),S.showFiles)+ib('folder:home','up',L('Parent directory','Вверх'))+'</div>')+
  list+(S.fileInfo&&!privacy()?note(S.fileInfo+' · demo:demo · -rw-r--r--'):'')
}
function guestMaintenance(g){
 if(S.maintenance==='backup')return titleBar(L('Backups','Копии'),ib('maintenance:main','back',backLabel()))+
  row('backup:save',I('stack'),L('Create backup in demo','Сделать копию в макете'),g.name+' · TAR')+
  note(S.backups?.[g.id]?L('Demo backup ready · 14:32','Копия в макете готова · 14:32'):L('No backups in this demo yet.','Пока нет копий в макете.'))
 if(S.maintenance==='config')return titleBar(L('Configuration','Конфигурация'),ib('maintenance:main','back',backLabel()))+
  '<div class="setting">'+glyph('ram')+label('autoMemoryReclaim','.wslconfig · experimental')+
  split('reclaim',['gradual','dropCache','disabled'],S.reclaim??1)+'</div>'+note(L('A real change would require restarting WSL. This is an example.','Для реального изменения понадобится перезапуск WSL. Здесь показан пример.'))
 return titleBar(L('Management','Управление'))+row('maintenance:backup',I('stack'),L('Backups','Копии'),'TAR')+
   row('maintenance:config',I('sliders'),L('Configuration','Конфигурация'),'.wslconfig · /etc/wsl.conf')+
   row('askRemove:'+g.id,I('stop'),L('Delete distribution…','Удалить дистрибутив…'),g.name)
}
function guestExtraAction(k,v,a){
 if(k==='dirTab'||k==='dirClose'||k==='dirNew')resolveDir(v,{dirTab:'jump',dirClose:'close',dirNew:'new'}[k])
 else if(k==='folder')resolveDir(v)
 else if(k==='fileInfo')S.fileInfo=v
 else if(k==='showFiles')S.showFiles=!S.showFiles
 else if(k==='maintenance')S.maintenance=v
 else if(k==='backup')S.backups={...S.backups,[S.dist]:true}
 else if(k==='reclaim')S.reclaim=a
 else if(k==='enableWSL')S.noWSL=false
 else return false
 return true
}

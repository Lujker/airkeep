// Window groups may contain several views of a single process or separate instances.
function panelWindows(){
 return S.windows.filter(w=>!w.closed&&w.desktop===0&&!w.cloaked&&(!cfg().localWindows||w.monitor===screenNumber()||w.app==='pulse'&&S.min))
}
function activeWindows(){
 return panelWindows().filter(w=>(!w.extraApp||cfg().crowd||w.id===S.active||S.apps.includes(w.app)))
}
function visibleApps(){
 const seen=new Set([...(S.min?['pulse']:[]),...S.apps,...activeWindows().map(w=>w.app)])
 return Array.from(seen).filter(k=>Object.hasOwn(apps(),k))
}
const winProblem=reason=>({
 gone:L('This window has closed or changed','Окно закрыто или уже другое'),
 unknown:L('Window identity is unavailable','Не удалось подтвердить окно'),
 restricted:L('Higher access level. Read-only here.','Повышенные права. Здесь доступен только просмотр.'),
 broker:L('This app uses a shared host. Close its window instead.','У приложения общий системный процесс. Можно закрыть его окно.'),
 self:L('Monitor protected. Close the panel independently.','Монитор защищён. Панель закрывается отдельно.'),
 preview:L('Preview unavailable · showing app icon','Превью недоступно · показан значок')
})[reason]||''
function pinApplication(k){
 if(!Object.hasOwn(apps(),k))return
 if(S.apps.includes(k))S.apps=S.apps.filter(x=>x!==k)
 else S.apps.push(k)
}
function windowTicket(k,action){
 return WindowIndex.intent(S.windows.find(w=>w.id===k),action)
}
function sameWindow(w,action){
 return WindowIndex.check(S.windows,WindowIndex.intent(w,action)).window
}
function changeWindow(k,action,source){
 const old=S.menuTarget&&S.menuTarget.id===k?S.menuTarget:source?.closest('.winItem')?.dataset.ident
 const w=S.windows.find(w=>w.id===k)
 if(old&&(typeof old==='string'?old:old.identity)!==WindowIndex.identity(w)){announce(winProblem('gone'));return}
 const ticket=windowTicket(k,action)
 const result=WindowIndex.check(S.windows,ticket)
 S.menuTarget=null
 if(result.reason)return announce(winProblem(result.reason))
 const x=result.window
 if(action==='focus')return activate(x.id)
 if(action==='close')return closeWin(x.id)
 if(action==='move')x.monitor=x.monitor?0:1
 if(action==='top')x.top=!x.top
 if(action==='priority')x.priority=x.priority?'':L('Below normal','Ниже обычного')
 announce(action==='move'?L('Demo display ','Дисплей макета ')+(x.monitor+1):L('Updated in demo','Изменено в макете'))
 drawUI()
}
function tryNewWindow(k){
 if(!Object.hasOwn(apps(),k))return
 if(k==='pulse')return activate('pulse')
 const v=S.windows.find(w=>w.app===k)
 if(!v)return launch(k,null,true)
 const serial=++S.clock,id='local'+serial
 const w={...v,id,serial,extraApp:false,top:false,title:appNames(k)+' · '+(1+S.windows.filter(x=>x.app===k).length),pid:32000+serial,born:483977+serial}
 S.windows.push(w)
 activate(id)
}
function windowTags(w){
 return [w.packaged?pill('UWP','violet'):'',w.blocked?pill(L('Elevated','Администратор'),'amber'):'',w.top?pill(L('Pinned','Поверх'),'sky'):'',
  w.monitor?pill(L('Display 2','Экран 2'),'green'):''].join('')
}
function captionFor(w){return privacy()?masked():w.title}
function windowCard(x){
 const detail=WindowIndex.capability(x,'terminate')
 const show=!(privacy()||WindowIndex.capability(x,'thumbnail'))
 const reason=winProblem(detail)
 const controls=ib('topWin:'+x.id,'pin',L('On top','Поверх окон'),x.top?'on':'',15)+ib('moveWin:'+x.id,'desk',L('Other monitor · demo','Другой экран · пример'),'smallIb',15)+ib('closeWin:'+x.id,'close',closeLabel(),'smallIb',15)
 const issue=WindowIndex.capability(x,'close')
 return '<div class="winItem" data-ident="'+esc(WindowIndex.identity(x))+'"><div class="h">'+pad(x.app,19)+'<b class="cut grow">'+esc(captionFor(x))+'</b>'+
  (issue?cmd('readOnly:'+issue,I('shield',16),'ib smallIb',winProblem(issue)):controls)+'</div>'+
  cmd('win:'+x.id,(show?'<i></i><i></i><i></i><i></i><i></i><i></i>':'')+pad(x.app,39),'thumb '+(show?'':'substitute'),captionFor(x))+
  '<div class="h winMeta">'+windowTags(x)+'</div>'+
  (detail&&!privacy()?'<small>'+esc(reason)+'</small>':'')+
  '<div class="between">'+btn('process:'+x.id,pageName('resources'),'resources','link')+
  '<small>'+esc(x.cpu)+'% · '+units(x.mem)+'</small></div></div>'
}
function nextSnapshot(){
 if(S.stopped)return
 const body=el('processTable'),top=body?.scrollTop||0
 const held=document.activeElement?.dataset.act,topId=body?.querySelector('[data-pid]')?.dataset.pid
 for(const x of S.windows){
  x.cpu=+(Math.max(0,x.cpu+(x.pid%3-1)*.1)).toFixed(1)
 }
 if(body){
  body.scrollTop=top
  drawProcessRows()
  if(held?.startsWith('proc:'))focusSoon($$('#processTable button').find(b=>b.dataset.act===held)||body)
  if($('.procInfo'))$('.procInfo').innerHTML=processInfo()
 }
 return topId
}

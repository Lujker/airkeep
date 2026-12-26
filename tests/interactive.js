'use strict';
const http = require('http');
const assert = require('assert/strict');
const {spawn} = require('child_process');
const fs=require('node:fs');
const {setTimeout:delay}=require('node:timers/promises');
const profiles=()=>{
  const directory='build/fixtures/WebActions/EBWebView';
  return fs.existsSync(directory)?fs.readdirSync(directory).filter(name=>/^WV2Profile_[\da-f-]{36}$/i.test(name)):[];
};
const before=new Set(profiles());
let pageCount=0,posts=0,access=0;
const server=http.createServer((req,res)=>{
  if(req.url==='/save'){
    assert.equal(req.method,'POST');posts++;res.end('46');return;
  }
  if(req.url==='/session'){
    assert.equal(req.headers.cookie,'test=1');access++;res.end('42');return;
  }
  if(req.url==='/same'){res.writeHead(302,{Location:'/dynamic'});res.end();return;}
  assert.equal(req.method,'GET');
  const pages={
    '/dynamic':'<div id="x">loading</div><script>setTimeout(()=>{x.innerText=41;x.id="dynamic"},350)</script>',
    '/table':'<table id="report"><thead><tr><th>Job</th><th>Count</th></tr></thead><tbody>'+
        '<tr><td>1</td><td>10</td></tr><tr><td>2</td><td>-4</td></tr>'+
        '<tr hidden><td>3</td><td>100</td></tr><tr style="opacity:0"><td>4</td><td>200</td></tr>'+
        '<tr><td>5</td><td>16</td></tr></tbody></table>'+
        '<table id="overflow"><tr><td>1000000000</td></tr><tr><td>1</td></tr></table>'+
        '<table id="private"><tr><td>1<input type="password"></td></tr></table>',
    '/form':'<input id="search"><input id="protected" type="password"><button id="searchNow" onclick="if(document.querySelector(\'#search\').value===\'fixture\')document.querySelector(\'table\').id=\'result\'">Go</button><button>Other</button><table><tbody><tr><td>First</td></tr><tr id="complete"><td>Second</td></tr></tbody></table>',
    '/login':'<button id="signIn">Continue</button><script>signIn.onclick=async()=>{document.cookie="test=1";localStorage.setItem("test","1");const code=await(await fetch("/session")).text();document.body.innerHTML="<p id=ready>"+code+"</p>"}</script>',
    '/reads':'<p id="state"></p><script>function deny(){state.textContent=44;state.id="denied"}fetch("/forbidden",{method:"POST"}).then(r=>{if(!r.ok)deny()}).catch(deny)</script>',
    '/assets':'<p id="state"></p><img src="http://localhost:'+server.address().port+'/forbidden" onerror="state.textContent=45;state.id=\'denied\'">',
    '/write':'<button id="send">Send</button><output></output><script>send.onclick=async()=>{const code=await(await fetch("/save",{method:"POST"})).text();const out=document.querySelector("output");out.innerText=code;out.id="stored"}</script>',
    '/choose':'<input type="file" id="selected"><button id="mockFile">Local fixture</button><p id="count">0</p><script>mockFile.onclick=()=>{const transfer=new DataTransfer();transfer.items.add(new File(["example"],"example.txt"));selected.files=transfer.files;count.innerText=selected.files.length}</script>',
    '/retire':'<p id="wait">43</p><script>setTimeout(()=>{document.querySelector("p").id="ready"},6500)</script>',
    '/check':'<p id="ready">0</p><script>if(!document.cookie&&!localStorage.getItem("test"))ready.innerText=43</script>',
    '/cancel':'<p>cancelled</p>', '/favicon.ico':''
  };
  if(req.url==='/elsewhere'){
    res.writeHead(302,{Location:'http://localhost:'+server.address().port+'/forbidden'});return res.end();
  }
  assert.ok(Object.hasOwn(pages,req.url),'unexpected path '+req.url);
  if(req.url==='/check')assert.equal(req.headers.cookie,undefined);
  if(req.url!=='/favicon.ico')pageCount++;
  res.writeHead(200,{'Content-Type':'text/html; charset=utf-8','Cache-Control':'no-store'});
  res.end('<!doctype html><meta charset="utf-8">'+pages[req.url]);
});
server.listen(0,'127.0.0.1',()=>{
  const child=spawn('build/view-test.exe',[],{
    env:{...process.env,PULSE_VIEW_PORT:String(server.address().port)},windowsHide:true,stdio:'inherit',timeout:115000
  });
  child.on('exit',async code=>{
    try{
      assert.equal(code,0);assert.ok(pageCount>=16);
      assert.equal(posts,1);assert.equal(access,1);
      // WebView2 removes marked profiles on browser exit or the next cold
      // launch when a background database keeps a file open at shutdown.
      await delay(1500);
      const old=new Set(profiles().filter(name=>!before.has(name)));
      if(old.size){
        const restarted=spawn('build/view-test.exe',['--restart-fixture'],{
          env:{...process.env,PULSE_VIEW_PORT:String(server.address().port)},windowsHide:true,stdio:'inherit',timeout:35000
        });
        assert.equal(await new Promise(resolve=>restarted.once('exit',resolve)),0);
        const remaining=()=>profiles().filter(name=>old.has(name)).length;
        for(let i=0;i<100&&remaining();i++)await delay(100);
        assert.equal(remaining(),0,'Retired profiles survived a cold WebView2 restart');
      }
      console.log('Loopback only. No retained profiles from the test series after restart.');
    }finally{server.close()}
  });
});

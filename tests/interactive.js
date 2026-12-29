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
const guide=process.argv.includes('--guide')
let pageCount=0,posts=0,access=0;
const pressed=new Map()
const server=http.createServer((req,res)=>{
  if(req.url.startsWith('/pressed/')){
    const name=req.url.slice(9)
    assert.equal(req.method,'GET');assert(!pressed.has(name),'command repeated '+name)
    pressed.set(name,1);res.end('1');return
  }
  if(req.url==='/save'){
    assert.equal(req.method,'POST');posts++;res.end('46');return;
  }
  if(req.url==='/session'){
    assert.equal(req.headers.cookie,'test=1');access++;res.end('42');return;
  }
  if(req.url==='/same'){res.writeHead(302,{Location:'/dynamic'});res.end();return;}
  assert.equal(req.method,'GET');
  const pages={
    ...Object.fromEntries(['instant','later','stuck','absent','move','stop'].map(name=>['/wait-'+name,
      '<button id="refresh">Refresh</button><output id="result">0</output><input type="checkbox" id="agree">'+
      '<script>refresh.onclick=()=>{fetch("/pressed/'+name+'");'+
      (name==='instant'?'result.textContent=12':name==='later'?'setTimeout(()=>{result.textContent=42;agree.checked=true},520)':
        name==='move'?'history.pushState(null,"","/changed");result.textContent=13':'')+'}</script>'])),
    '/wait-parts':`<input type="checkbox" id="mixed">
      <table><tbody><tr><td class="price">4</td></tr><tr><td id="later" class="price">…</td></tr></tbody></table>
      <script>
       const option=document.querySelector('#mixed')
       option.indeterminate=true
       setTimeout(()=>{option.indeterminate=false;option.checked=true},370)
       setTimeout(()=>document.querySelector('#later').textContent=6,950)
      </script>`,
    '/wait-group':`<section aria-busy="true"><div id="amount">8</div></section>
      <script>setTimeout(()=>{
        document.querySelector('#amount').textContent=12
        document.querySelector('section').removeAttribute('aria-busy')
      },600)</script>`,
    '/repair':`<button id="renamed" onclick="fetch('/forbidden')">Refresh</button>
       <button id="stale" hidden>Old</button><button id="visible">Fetch</button>
       <button id="first">Update</button><button id="second">Update</button>
       <input id="entry" aria-label="Search">
       <input id="protected" aria-label="Protected" type="password"><input id="other" type="checkbox" aria-label="Send">
       <output id="renamedTotal" aria-label="Open orders">16</output>`,
    '/study':`<div style="height:130vh"></div><nav><a id="orders" href="/orders">Orders</a>
      <a href="https://invalid.invalid/">External</a>
      <a href="/forbidden" download>File</a><a href="/forbidden" onclick="return true">Command</a>
      <a href="/forbidden">Log out</a><a href="/sign_out">Close</a><a href="/forbidden">Подтвердить</a>
      <a href="/remove">Remove</a><a href="/forbidden?t=1">Query</a>
      <a href="/forbidden" target="_blank">Popup</a><a href="/forbidden" hidden>Invisible</a>
      </nav><a href="/forbidden">Outside</a><script>document.addEventListener('click',()=>fetch('/forbidden'))</script>`,
    '/orders':`<nav><a id="history" href="/history">History</a><a id="return" href="/study">Overview</a></nav>
      <button onclick="fetch('/forbidden')">Remove</button><input id="pass" type=password>
      <output id="sum" aria-label="Total">81</output>`,
    '/history':'<output id="total" aria-label="Total">87</output>',
    '/desk':'<div style="height:130vh"></div><nav><a id="analytics" href="/analytics">Analytics</a></nav>',
    '/analytics':'<nav><a id="reports" href="/reports">Orders</a><a href="/desk">Back</a></nav>',
    '/reports':`<select id="period" aria-label="Period">
        <option value="local-only">Today</option><option value="private-option">This week</option></select>
        <button id="refresh">Refresh</button><output id="total" aria-label="Total">10</output>
        <script>
         let clicks=0
         refresh.onclick=()=>{
           if(++clicks!==1||period.value!=="private-option"){fetch('/forbidden');return}
           fetch('/pressed/report')
           setTimeout(()=>total.textContent='187',440)
         }
        </script>`,
    '/study-block':'<nav><a href="/redirect">History</a></nav>',
    '/design':`<style>body{margin:0}body>*{margin:0;box-sizing:border-box;display:block;width:60vw;height:12vh}table{display:table}</style>
      <button data-testid="download-view" onclick="changed()">Open</button>
      <input id="find" value="omit-local" oninput="changed()">
      <input id="password" type="password"><input autocomplete="one-time-code">
      <input id="accept" type="checkbox" onclick="changed()">
      <output id="quantity">2149</output>
      <table id="amounts"><tbody><tr><td>43</td></tr></tbody></table>
      <select id="sort" onchange="changed()"><option>One</option><option>Two</option></select>
      <div id="unchanged" class="many" style="position:fixed;right:0;top:0;width:20vw">Not touched</div>
      <button id="occluded" class="many" style="position:fixed;right:0;top:20vh;width:20vw" onclick="changed()">Blocked</button>
      <div style="position:fixed;right:0;top:20vh;width:20vw">Cover</div>
      <script>function changed(){document.getElementById('unchanged').id='effect'}
      addEventListener('pointerdown',()=>document.body.id='mouseEvent',true)</script>`,
    '/input-report':`<input id="fromDate" type=date><input id="toDate" type=date>
       <select id="source"><option>Local list one</option><option>Other list two</option></select>
       <input id="area"><input id="limit" type=number><button id="apply" type=button>Check</button><output id="total">1</output>
       <script>document.getElementById('apply').onclick=()=>{
         const fields=['fromDate','toDate','source','area','limit'].map(id=>document.getElementById(id).value).join('|')
         const reading=fields==='2024-02-01|2024-02-29|Local list one|SYNTHETIC_ANSWER_8f969|'?163:
           fields==='2025-11-02|2025-11-28|Other list two|SYNTHETIC_ANSWER_8f969|7'?274:0
         document.getElementById('total').textContent=String(reading)
       }</script>`,
    '/dynamic':'<div id="x">loading</div><script>setTimeout(()=>{x.innerText=41;x.id="dynamic"},350)</script>',
    '/table':'<table id="report"><thead><tr><th>Job</th><th>Count</th></tr></thead><tbody>'+
        '<tr><td>1</td><td>10</td></tr><tr><td>2</td><td>-4</td></tr>'+
        '<tr hidden><td>3</td><td>100</td></tr><tr style="opacity:0"><td>4</td><td>200</td></tr>'+
        '<tr><td>5</td><td>16</td></tr></tbody></table>'+
        '<table id="overflow"><tr><td>1000000000</td></tr><tr><td>1</td></tr></table>'+
        '<table id="private"><tr><td>1<input type="password"></td></tr></table>',
    '/form':'<input id="search"><input id="protected" type="password"><button id="searchNow" onclick="if(document.querySelector(\'#search\').value===\'fixture\')document.querySelector(\'table\').id=\'result\'">Go</button><button>Other</button><table><tbody><tr><td>First</td></tr><tr id="complete"><td>Second</td></tr></tbody></table>',
    '/choices':'<input id="agree" type="checkbox" onclick="flips.textContent=+flips.textContent+1"><output id="flips">0</output><select id="sort" onchange="report.textContent=this.selectedIndex"><option>Default</option><option>Последние</option><option>Same</option><option>Same</option></select><p id="report">0</p>',
    '/covered':'<button id="submit" onclick="statusFlag.textContent=7">Apply</button><div style="background:white;position:fixed;inset:0"></div><p id="statusFlag">0</p>',
    '/temporarily-covered':'<button id="apply" onclick="count.textContent=1">Apply</button><div id="cover" style="position:fixed;inset:0"></div><p id="count">0</p><script>setTimeout(()=>cover.remove(),600)</script>',
    '/login':'<button id="signIn">Continue</button><script>signIn.onclick=async()=>{document.cookie="test=1";localStorage.setItem("test","1");const code=await(await fetch("/session")).text();document.body.innerHTML="<p id=ready>"+code+"</p>"}</script>',
    '/reads':'<p id="state"></p><script>function deny(){state.textContent=44;state.id="denied"}fetch("/forbidden",{method:"POST"}).then(r=>{if(!r.ok)deny()}).catch(deny)</script>',
    '/assets':'<p id="state"></p><img src="http://localhost:'+server.address().port+'/forbidden" onerror="state.textContent=45;state.id=\'denied\'">',
    '/write':'<button id="send">Send</button><output></output><script>send.onclick=async()=>{const code=await(await fetch("/save",{method:"POST"})).text();const out=document.querySelector("output");out.innerText=code;out.id="stored"}</script>',
    '/choose':'<input type="file" id="selected"><button id="mockFile">Local fixture</button><p id="count">0</p><script>mockFile.onclick=()=>{const transfer=new DataTransfer();transfer.items.add(new File(["example"],"example.txt"));selected.files=transfer.files;count.innerText=selected.files.length}</script>',
    '/retire':'<p id="wait">43</p><script>setTimeout(()=>{document.querySelector("p").id="ready"},6500)</script>',
    '/check':'<p id="ready">0</p><script>if(!document.cookie&&!localStorage.getItem("test"))ready.innerText=43</script>',
    '/cancel':'<p>cancelled</p>', '/favicon.ico':''
  };
  if(req.url==='/redirect'){
    res.writeHead(302,{Location:'/forbidden'});return res.end();
  }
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
  const child=spawn('build/view-test.exe',guide?['--guide']:[],{
    env:{...process.env,PULSE_VIEW_PORT:String(server.address().port)},windowsHide:true,stdio:'inherit',timeout:155000
  });
  child.on('exit',async code=>{
    try{
      assert.equal(code,0);
      if(!process.argv.includes('--view-only')){
        for(const mode of ['','1','2']){
          const pair=spawn(process.env.PULSE_WIDGET||'build/widget.exe',['--action-guide-test'],{
            env:{...process.env,PULSE_VIEW_PORT:String(server.address().port),AIR_TEST_TRIP:mode},windowsHide:true,stdio:'inherit',timeout:85000
          });
          assert.equal(await new Promise(resolve=>pair.once('exit',resolve)),0);
        }
      }
      if(!process.argv.includes('--view-only')){
        assert.equal(pressed.get('report'),1)
        pressed.delete('report')
      }
      if(guide){assert.equal(posts+access,0);return}assert.ok(pageCount>=16);
      assert.equal(posts,1);assert.equal(access,1);
      assert.deepEqual([...pressed.keys()].sort(),['instant','later','move','stop','stuck'])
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

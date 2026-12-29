'use strict';
const http = require('http');
const assert = require('assert/strict');
const {spawn} = require('child_process');
const requests = {};
const server = http.createServer(async (req, res) => {
  const path = req.url, count = requests[path] = (requests[path] || 0) + 1;
  let body = '';
  for await (const part of req) body += part;
  assert.equal(req.headers.authorization, 'Bearer fixture-only-token');
  assert.equal(req.headers['x-demo'], 'fixture-header');
  assert.equal(req.headers.cookie, undefined);
  switch (path) {
    case '/ok': return res.end('{"answer":{"count":17}}');
    case '/bad': return res.end('{"answer":{"count":"private"}}');
    case '/redirect': res.writeHead(302, {Location: '/forbidden'}); break;
    case '/too-big': return res.end(' '.repeat(262145));
    case '/retry': res.statusCode = count === 1 ? 503 : 200; break;
    case '/limit': res.statusCode = 429; break;
    case '/missing': res.statusCode = 404; break;
    case '/cancel': case '/timeout': case '/revoke': return void setTimeout(() => res.end(), 2200).unref();
    case '/unavailable': return req.socket.destroy();
    case '/concurrent': return void setTimeout(() => res.end(), 180);
    case '/post':
      assert.equal(req.method, 'POST');
      assert.deepEqual(JSON.parse(body), {number:14,ok:true});
      res.statusCode = 503;
      break;
    case '/custom':
      assert.equal(req.method,'POST');
      assert.deepEqual(JSON.parse(body),{message:'Airkeep · Test'});
      break;
    case '/first': case '/second': case '/message':
      assert.equal(req.method, 'POST');
      assert.deepEqual(JSON.parse(body), {text:path==='/message'?'Pulse 14':'Batch', severity:'silent'});
      break;
    default: assert.fail('Unexpected destination');
  }
  res.end();
});
server.listen(0,'127.0.0.1',() => {
  const child=spawn('build/widget.exe',['--migration-test'], {
    env:{...process.env,PULSE_HTTP_PORT:String(server.address().port)}, windowsHide:true, timeout:45000, stdio:'inherit'
  });
  child.on('exit', code=>{
    server.close();
    assert.equal(code,0);
    assert.deepEqual(requests, {'/ok':2,'/bad':1,'/redirect':1,'/too-big':1,'/retry':2,'/limit':1,'/missing':1,
      '/timeout':1,'/cancel':1,'/revoke':1,'/unavailable':1,'/post':1,'/message':1,'/concurrent':1,'/first':1,'/second':1,'/custom':1});
    console.log('Exact request counts verified. No I/O during validation, no redirect, no repeated write.');
  });
});

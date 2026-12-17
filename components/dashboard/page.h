#pragma once
static const char PAGE[] = R"HTML(<!doctype html><html lang="en"><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>PC Waker</title>
<style>
:root{color-scheme:light dark;--bg:#e9edf2;--fg:#17212e;--card:#fff;--on:#0a8f6a;--off:#7b8794;--bad:#c23b32}
@media(prefers-color-scheme:dark){:root{--bg:#131a24;--fg:#e6ebf2;--card:#1e2836;--on:#35d6a4}}
body{margin:0;background:var(--bg);color:var(--fg);font:16px/1.5 system-ui,sans-serif}
main{max-width:24rem;margin:auto;padding:1.5rem;display:grid;gap:.75rem;text-align:center}
[hidden]{display:none!important}
button,input{font:inherit;color:inherit;background:var(--card);border:1px solid var(--off);border-radius:.7rem;padding:.8rem;min-width:0}
button{cursor:pointer}
form,.g{display:grid;gap:.75rem}.g{grid-template-columns:1fr 1fr}
#power{width:11rem;height:11rem;border-radius:50%;margin:1rem auto;border:.6rem solid var(--off);font-size:1.3rem}
#power.on{border-color:var(--on);box-shadow:0 0 2rem var(--on)}
.d{color:var(--bad);border-color:var(--bad)}
</style>
<main><h1>PC Waker</h1>
<form id="login"><input name="username" autocomplete="username" placeholder="Username" required>
<input name="password" type="password" autocomplete="current-password" placeholder="Password" required>
<button>Sign in</button></form>
<section id="app" class="g" hidden>
<button id="power" style="grid-column:1/-1" onclick="send(2)">Wake</button>
<button onclick="send(1)">Send WoL only</button><button onclick="send(3)">Power tap</button>
<button class="d" onclick="send(4,'Force the PC off? Unsaved work will be lost.')">Force off</button>
<button class="d" onclick="send(5,'Reset the PC? Unsaved work will be lost.')">Reset</button>
<input id="sec" type="number" min="0.1" max="10" step="0.1" value="1" aria-label="Hold seconds">
<button onclick="send(6,'Hold the power button for '+sec.value+' s?')">Hold power</button>
<a style="grid-column:1/-1;color:inherit" id="adv">Device details and updates</a></section>
<p id="msg" role="status"></p></main>
<script>
const $=i=>document.getElementById(i),sec=$('sec');
$('adv').href='http://'+location.hostname+':8080/';
const post=(u,b)=>fetch(u,{method:'POST',body:b});
function show(a){$('app').hidden=!a;$('login').hidden=a}
async function poll(){try{const r=await fetch('/state');show(r.ok);if(r.ok){const on=await r.text()=='on';
$('power').className=on?'on':'';$('power').textContent=on?'PC is on':'Wake'}}catch(e){$('msg').textContent='Cannot reach the ESP32.'}}
async function send(c,q){if(q&&!confirm(q))return;
const r=await post('/cmd',c+' '+Math.round(sec.value*1000));
$('msg').textContent=r.ok?'Command sent.':'Command failed. Check the value or sign in again.';poll()}
$('login').onsubmit=async e=>{e.preventDefault();const f=e.target;
const r=await post('/login',f.username.value+'\n'+f.password.value);
$('msg').textContent=r.ok?'':r.status==429?'Wait a few seconds and try again.':'Wrong username or password.';poll()};
poll();setInterval(poll,3000);
</script></html>)HTML";

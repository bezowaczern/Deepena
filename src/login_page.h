#pragma once
static const char loginPage[] PROGMEM=R"HTML(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Deepena · DP-666</title>
<style>
*{box-sizing:border-box}body{margin:0;background:radial-gradient(ellipse at 50% 0,#163636,transparent 65%),#0b1215;color:#f8f5e8;font:16px/1.5 system-ui;min-height:100svh;display:grid;place-items:center;padding:clamp(12px,4vw,36px);color-scheme:dark}
main{width:min(100%,420px);min-width:0;padding:clamp(18px,6vw,36px);border:1px solid #335054;background:#142024;border-radius:26px;box-shadow:0 24px 80px #0005;overflow-wrap:anywhere}
header,div{display:flex;align-items:center;justify-content:space-between;gap:8px;flex-wrap:wrap}
b{font:600 14px monospace;letter-spacing:.1em;color:#6ce4d0}a{color:#d5e7e5;text-underline-offset:4px;padding:8px}
svg{display:block;width:100%;margin:16px 0;color:#66ecd0}h1{font-size:clamp(30px,8vw,42px);line-height:1.1;margin:.3em 0;letter-spacing:-.04em}
p,small{color:#b4c9ca}p{margin:10px 0 24px}label{font-weight:600}input,button{font:inherit;min-height:48px;border-radius:12px;padding:12px;background:#0d191e;border:1px solid #486068;color:inherit}
input{width:100%;margin:6px 0 16px}button{cursor:pointer}button[type=button]{border:none;background:none;color:#6ce4d0;padding:4px}
button[type=submit]{width:100%;background:#66ecd0;color:#092825;font-weight:700}button:disabled{opacity:.6}
:focus-visible{outline:3px solid #ffcc81;outline-offset:3px}output{display:block;color:#ffca91;margin:12px 0}small{display:block;font-size:13px}
</style>
<main><header><b>DP-666 / RX</b><a id="lang" href="/?lang=pl">Polski</a></header>
<svg viewBox="0 0 336 64" aria-hidden="true"><defs><pattern id="ticks" width="12" height="64" patternUnits="userSpaceOnUse"><path d="M1 0v8M1 56v8" stroke="#416360"/></pattern></defs>
<rect width="336" height="64" fill="url(#ticks)"/><path d="M0 43l18 -2 6 3 10 -7 5 4 21 -4 5 -11 4 13 9 -3 8 6 17 -2 12 4 8 -6 11 2 6 -6 6 4 8 -12 5 4 9 -25 7 28 5 -6 7 12 13 -4 6 7 13 -3 6 3 12 -4 4 -14 5 15 7 -4 12 7 13 -4 14 3 7 -7 4 6 33 2" fill="none" stroke="currentColor" stroke-width="2"/><path d="M168 0V64" stroke="#ffc476"/></svg>
<h1>Deepena</h1><p id="intro">Sign in to your receiver</p>
<form method="post" action="/session">
<input type="hidden" name="username" value="deepena" autocomplete="username">
<div><label for="secret" id="label">Password or PIN</label><button type="button" id="show">Show</button></div>
<input id="secret" type="password" autocomplete="current-password" maxlength="63" required autofocus aria-describedby="hint">
<button id="submit" type="submit" disabled>Sign in →</button>
<output role="status" id="msg"></output><small id="hint">Find the PIN on your radio under Menu → System → Wi-Fi / WWW. Use a trusted network.</small>
</form></main>
<script src="/digest.js"></script><script>
const by=id=>document.getElementById(id),secret=by('secret'),submit=by('submit');
const en=!document.cookie.split(';').some(c=>c.trim()==='dpLang=pl');
document.documentElement.lang=en?'en':'pl';
if(!en){
  by('lang').href='/?lang=en';
  for(const [id,value] of Object.entries({lang:'English',intro:'Zaloguj się do odbiornika',label:'Hasło lub PIN',show:'Pokaż',submit:'Zaloguj się →',hint:'PIN znajdziesz w radiu w Menu → System → Wi-Fi / WWW. Korzystaj z zaufanej sieci.'}))by(id).textContent=value;
}
by('show').onclick=()=>{
  const visible=secret.type==='password';
  secret.type=visible?'text':'password';
  by('show').textContent=visible?(en?'Hide':'Ukryj'):(en?'Show':'Pokaż');
};
document.querySelector('form').onsubmit=async e=>{
  e.preventDefault();
  if(submit.disabled)return;
  submit.disabled=true;
  by('msg').textContent=en?'Connecting…':'Łączenie…';
  try{
    const challenge=await fetch('/challenge',{credentials:'omit',cache:'no-store'});
    const header=challenge.headers.get('WWW-Authenticate')||'';
    const nonce=/nonce="([a-f0-9]+)"/i.exec(header)[1],opaque=/opaque="([a-f0-9]+)"/i.exec(header)[1];
    const cnonce=Array.from(crypto.getRandomValues(new Uint8Array(16)),b=>b.toString(16).padStart(2,'0')).join('');
    const response=md5(md5('deepena:Deepena:'+secret.value)+':'+nonce+':00000001:'+cnonce+':auth:'+md5('POST:/session'));
    secret.value='';
    const authorization='Digest username="deepena", realm="Deepena", nonce="'+nonce+'", uri="/session", qop=auth, nc=00000001, cnonce="'+cnonce+'", response="'+response+'", opaque="'+opaque+'"';
    const result=await fetch('/session',{method:'POST',headers:{Authorization:authorization}});
    if(result.ok){location.replace('/');return}
    by('msg').textContent=en?'Check the password or PIN and try again.':'Sprawdź hasło lub PIN i spróbuj ponownie.';
    secret.focus();
  }catch(err){by('msg').textContent=en?'Connection failed. Try again.':'Brak połączenia. Spróbuj ponownie.'}
  submit.disabled=false;
};
submit.disabled=typeof md5!=='function';
if(submit.disabled)by('msg').textContent=en?'Reload the page to sign in.':'Odśwież stronę, aby się zalogować.';
</script></html>)HTML";

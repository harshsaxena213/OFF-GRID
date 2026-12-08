#pragma once

const char PAGE_ADMIN[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Mesh Node Admin</title>
<link rel="stylesheet" href="/s.css">
</head><body>
<header>
 <div class="logo">M</div>
 <div><h1>Admin panel</h1><small id="sub"></small></div>
 <span class="sp"></span>
 <a class="btn" href="/">Dashboard</a>
</header>
<main class="grid">
 <section class="card wide">
  <h3>API keys</h3>
  <form id="fk"><input id="lbl" maxlength="20" placeholder="Label, for example Raspberry Pi" required><button>Create key</button></form>
  <div id="kmsg" class="hint"></div>
  <div class="tw"><table>
   <thead><tr><th>Label</th><th>Key</th><th>Requests</th><th>Last used</th><th></th></tr></thead>
   <tbody id="keys"></tbody></table></div>
  <p class="hint">Up to 8 keys. Deleting a key stops every device that uses it. Request counts reset when the board restarts.</p>
 </section>

 <section class="card">
  <h3>Using the API</h3>
  <pre id="ex"></pre>
 </section>

 <section class="card">
  <h3>Wi-Fi access point</h3>
  <form id="fw"><input id="ssid" maxlength="32" placeholder="Network name (SSID)" required><input id="wpass" type="password" minlength="8" maxlength="63" placeholder="New Wi-Fi password (8-63 chars)" required><button>Save</button></form>
  <div id="wmsg" class="hint">Changes apply after a reboot.</div>
 </section>

 <section class="card">
  <h3>Admin password</h3>
  <form id="fp"><input id="np1" type="password" minlength="8" maxlength="40" placeholder="New password (8-40 chars)" required><input id="np2" type="password" minlength="8" maxlength="40" placeholder="Repeat new password" required><button>Change</button></form>
  <div id="pmsg" class="hint">Username stays "admin". You will be asked to log in again.</div>
 </section>

 <section class="card">
  <h3>Device</h3>
  <button id="reboot" class="bad">Reboot board</button>
  <div id="dmsg" class="hint"></div>
 </section>
</main>
<script>
const $=id=>document.getElementById(id);
const esc=s=>String(s==null?'':s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const H={'X-Requested-With':'fetch'};
const MASK='\u2022\u2022\u2022\u2022\u2022\u2022\u2022\u2022\u2022\u2022\u2022\u2022\u2022\u2022\u2022\u2022';
async function post(u,o){
 const r=await fetch(u,{method:'POST',headers:H,body:new URLSearchParams(o||{})});
 let j={};try{j=await r.json()}catch(e){}
 if(!r.ok&&!j.error)j.error='HTTP '+r.status;
 return j;
}
function say(id,j,okmsg){const e=$(id);e.className='hint '+(j.error?'err':'ok');e.textContent=j.error||okmsg}
function copy(t){
 const a=document.createElement('textarea');a.value=t;a.style.position='fixed';a.style.opacity='0';
 document.body.appendChild(a);a.select();let ok=false;
 try{ok=document.execCommand('copy')}catch(e){}
 a.remove();return ok;
}
async function load(){
 const r=await fetch('/admin/keys',{cache:'no-store'});const j=await r.json();
 $('keys').innerHTML=j.keys.length?j.keys.map(k=>'<tr><td>'+esc(k.label)+'</td><td class="key"><span id="k'+k.id+'" data-k="'+esc(k.key)+'">'+esc(k.key.slice(0,6))+MASK+'</span></td><td>'+k.requests+'</td><td>'+(k.last_used_s==null?'never':k.last_used_s+' s ago')+'</td><td><button class="sec" data-a="show" data-i="'+k.id+'">Show</button> <button class="sec" data-a="copy" data-i="'+k.id+'">Copy</button> <button class="bad" data-a="del" data-i="'+k.id+'">Delete</button></td></tr>').join(''):'<tr><td colspan="5" class="mut">No keys yet. Create one above.</td></tr>';
 const o=location.origin;
 $('ex').textContent='# header\ncurl -H "X-API-Key: YOUR_KEY" '+o+'/api/v1/all\n\n# or query string\ncurl "'+o+'/api/v1/mesh?key=YOUR_KEY"\n\n# python\nimport requests\nr = requests.get("'+o+'/api/v1/ble", headers={"X-API-Key": "YOUR_KEY"})\nprint(r.json())\n\nEndpoints (GET, JSON):\n/api/v1/all\n/api/v1/system\n/api/v1/sensors\n/api/v1/wifi\n/api/v1/ble\n/api/v1/mesh\n/api/v1/messages';
}
$('keys').onclick=async e=>{
 const b=e.target.closest('button');if(!b)return;
 const i=b.dataset.i,s=$('k'+i);
 if(b.dataset.a==='show'){s.textContent=s.textContent.indexOf('\u2022')>=0?s.dataset.k:s.dataset.k.slice(0,6)+MASK}
 if(b.dataset.a==='copy'){say('kmsg',copy(s.dataset.k)?{}:{error:'Copy failed. Press Show and copy by hand.'},'Copied to clipboard')}
 if(b.dataset.a==='del'&&confirm('Delete this key? Devices using it will stop working.')){await post('/admin/key/delete',{id:i});load()}
};
$('fk').onsubmit=async e=>{e.preventDefault();const j=await post('/admin/key/create',{label:$('lbl').value});say('kmsg',j,'Key created');$('lbl').value='';load()};
$('fw').onsubmit=async e=>{e.preventDefault();const j=await post('/admin/wifi',{ssid:$('ssid').value,pass:$('wpass').value});say('wmsg',j,'Saved. Reboot the board to apply.');$('wpass').value=''};
$('fp').onsubmit=async e=>{e.preventDefault();
 if($('np1').value!==$('np2').value){say('pmsg',{error:'The two passwords do not match'});return}
 const j=await post('/admin/password',{np:$('np1').value});say('pmsg',j,'Password changed. Reload the page and log in again.');$('np1').value='';$('np2').value=''};
$('reboot').onclick=async()=>{if(!confirm('Reboot the board now? The Wi-Fi drops for a few seconds.'))return;const j=await post('/admin/reboot');say('dmsg',j,'Rebooting. Reconnect to the Wi-Fi in a few seconds.')};
fetch('/admin/info',{cache:'no-store'}).then(r=>r.json()).then(j=>{$('ssid').value=j.ssid;$('sub').textContent=j.ssid+' | '+j.ip}).catch(()=>{});
load();
</script>
</body></html>
)HTML";

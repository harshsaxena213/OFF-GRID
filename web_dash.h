#pragma once

const char PAGE_DASH[] PROGMEM = R"HTML(<!doctype html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Mesh Node</title>
<link rel="stylesheet" href="/s.css">
</head><body>
<header>
 <div class="logo">M</div>
 <div><h1 id="title">Mesh Node</h1><small id="sub">connecting...</small></div>
 <span class="sp"></span>
 <span id="chip" class="chip off">offline</span>
 <select id="rate" title="Refresh rate"><option value="1000">1 s</option><option value="2000">2 s</option><option value="5000">5 s</option></select>
 <a class="btn" href="/admin">Admin</a>
</header>
<main class="grid">
 <section class="tiles" id="tiles"></section>
 <div class="card"><h3>Free heap <b id="v_heap"></b></h3><canvas id="c_heap"></canvas></div>
 <div class="card"><h3>Chip temperature <b id="v_temp"></b></h3><canvas id="c_temp"></canvas></div>
 <div class="card"><h3>BLE adverts per second <b id="v_adv"></b></h3><canvas id="c_adv"></canvas></div>
 <div class="card"><h3>Best neighbour RSSI <b id="v_rssi"></b></h3><canvas id="c_rssi"></canvas></div>
 <div class="card wide"><h3>Mesh nodes <b id="n_nodes"></b></h3><div class="tw"><table>
  <thead><tr><th>Node</th><th>RSSI</th><th>Loss</th><th>Hears</th><th>Queue</th><th>Est.</th><th>Seen</th></tr></thead>
  <tbody id="t_nodes"></tbody></table></div></div>
 <div class="card wide"><h3>Nearby BLE devices <b id="n_ble"></b></h3><div class="tw"><table>
  <thead><tr><th>Address</th><th>Name</th><th>Vendor</th><th>RSSI</th><th>Adverts</th><th>Seen</th></tr></thead>
  <tbody id="t_ble"></tbody></table></div></div>
 <div class="card"><h3>Live messages</h3><div id="msgs"></div></div>
 <div class="card"><h3>Wi-Fi access point</h3><div id="k_wifi"></div><div id="clients"></div></div>
 <div class="card"><h3>Memory and storage</h3><div id="mem"></div></div>
 <div class="card"><h3>Sensors</h3><div id="k_sens"></div></div>
 <div class="card"><h3>System</h3><div id="k_sys"></div></div>
 <div class="card"><h3>Bluetooth radio</h3><div id="k_ble"></div></div>
 <div class="card"><h3>Mesh counters</h3><div id="k_mesh"></div></div>
</main>
<script>
const $=id=>document.getElementById(id);
const esc=s=>String(s==null?'':s).replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const fb=n=>n==null?'-':n<1024?n+' B':n<1048576?(n/1024).toFixed(1)+' KB':(n/1048576).toFixed(2)+' MB';
const up=s=>{s=Math.floor(s);const d=Math.floor(s/86400);return(d?d+'d ':'')+[Math.floor(s%86400/3600),Math.floor(s%3600/60),s%60].map(x=>String(x).padStart(2,'0')).join(':')};
const qual=r=>r>=-65?'q4':r>=-80?'q3':r>=-90?'q2':'q1';
const sig=r=>'<span class="sig '+qual(r)+'"><i></i><i></i><i></i><i></i></span>';
const VEND={76:'Apple',6:'Microsoft',117:'Samsung',224:'Google',89:'Nordic',15:'Broadcom',65535:'Mesh Chat'};
const kv=(id,rows)=>{$(id).innerHTML=rows.map(r=>'<div class="r"><span>'+esc(r[0])+'</span><b>'+esc(r[1])+'</b></div>').join('')};
const bar=(l,u,t)=>{const p=t?Math.min(100,u*100/t):0;return '<div class="m"><div class="mh"><span>'+esc(l)+'</span><b>'+fb(u)+' / '+fb(t)+'</b></div><div class="bar"><i class="'+(p>85?'bad':p>65?'warn':'')+'" style="width:'+p.toFixed(1)+'%"></i></div></div>'};

class Spark{
 constructor(id){this.c=$(id);this.d=[]}
 push(v){if(v==null||isNaN(v))return;this.d.push(v);if(this.d.length>120)this.d.shift();this.draw()}
 draw(){
  const c=this.c,r=window.devicePixelRatio||1,w=c.clientWidth,h=c.clientHeight,d=this.d;
  if(!w||d.length<2)return;
  c.width=w*r;c.height=h*r;const x=c.getContext('2d');x.scale(r,r);
  let mn=Math.min(...d),mx=Math.max(...d);if(mx-mn<1e-6){mx+=1;mn-=1}
  const p=5,n=120,X=i=>p+(i+n-d.length)*(w-2*p)/(n-1),Y=v=>h-p-(v-mn)*(h-2*p)/(mx-mn);
  const col=getComputedStyle(document.documentElement).getPropertyValue('--ac').trim();
  const g=x.createLinearGradient(0,0,0,h);g.addColorStop(0,col+'66');g.addColorStop(1,col+'00');
  x.beginPath();d.forEach((v,i)=>i?x.lineTo(X(i),Y(v)):x.moveTo(X(i),Y(v)));
  x.lineTo(X(d.length-1),h);x.lineTo(X(0),h);x.closePath();x.fillStyle=g;x.fill();
  x.beginPath();d.forEach((v,i)=>i?x.lineTo(X(i),Y(v)):x.moveTo(X(i),Y(v)));
  x.strokeStyle=col;x.lineWidth=2;x.lineJoin='round';x.stroke();
 }
}
const S={heap:new Spark('c_heap'),temp:new Spark('c_temp'),adv:new Spark('c_adv'),rssi:new Spark('c_rssi')};
let prev=null,delay=1000;

function render(j){
 const s=j.system,se=j.sensors,w=j.wifi,b=j.ble,m=j.mesh,now=performance.now();
 $('title').textContent='Mesh Node #'+m.node_id;
 $('sub').textContent=s.chip+' | '+w.ssid+' | '+w.ip;

 let rate=0;
 if(prev){const dt=(now-prev.t)/1000;if(dt>0)rate=Math.max(0,(b.adverts_total-prev.adv)/dt)}
 prev={t:now,adv:b.adverts_total};
 const nodes=(m.nodes||[]).slice().sort((a,c)=>a.age_s-c.age_s);
 const on=nodes.filter(n=>n.online);
 const best=on.length?Math.max(...on.map(n=>n.rssi_avg)):null;

 const tiles=[
  ['Temperature',se.temp_c==null?'-':se.temp_c.toFixed(1)+' \u00b0C','internal chip sensor'],
  ['Free heap',fb(s.heap.free),'lowest '+fb(s.heap.min_free)],
  ['Wi-Fi clients',w.clients.length,'max '+w.max_clients],
  ['Mesh nodes online',m.nodes_online,nodes.length+' known'],
  ['BLE adverts/s',rate.toFixed(0),b.adverts_total+' total'],
  ['Uptime',up(s.uptime_s),'reset: '+s.reset_reason]];
 $('tiles').innerHTML=tiles.map(t=>'<div class="tile"><span>'+esc(t[0])+'</span><b>'+esc(t[1])+'</b><small>'+esc(t[2])+'</small></div>').join('');

 S.heap.push(s.heap.free/1024);$('v_heap').textContent=fb(s.heap.free);
 if(se.temp_c!=null){S.temp.push(se.temp_c);$('v_temp').textContent=se.temp_c.toFixed(1)+' \u00b0C'}
 S.adv.push(rate);$('v_adv').textContent=rate.toFixed(0)+'/s';
 if(best!=null){S.rssi.push(best);$('v_rssi').textContent=Math.round(best)+' dBm'}else $('v_rssi').textContent='none';

 $('n_nodes').textContent=m.nodes_online+' online';
 $('t_nodes').innerHTML=nodes.length?nodes.map(n=>'<tr><td><span class="dot '+(n.online?'on':'')+'"></span>'+esc(n.name||'?')+' <small>#'+esc(n.id)+' '+(n.kind?'phone':'esp32')+'</small></td><td>'+sig(n.rssi_avg)+n.rssi+' <small>avg '+Math.round(n.rssi_avg)+' ('+n.rssi_min+'..'+n.rssi_max+')</small></td><td>'+n.loss_pct+'%</td><td>'+n.hears+'</td><td>'+n.queue+'</td><td>~'+n.est_m+' m</td><td>'+n.age_s+' s</td></tr>').join(''):'<tr><td colspan="7" class="mut">No mesh nodes heard yet</td></tr>';

 const dev=(b.nearby||[]).slice().sort((a,c)=>a.age_s-c.age_s);
 $('n_ble').textContent=dev.length+' seen';
 $('t_ble').innerHTML=dev.length?dev.map(d=>'<tr><td class="key">'+esc(d.mac)+'</td><td>'+esc(d.name||'-')+'</td><td>'+esc(d.company?(VEND[d.company]||'0x'+d.company.toString(16).toUpperCase()):'-')+'</td><td>'+sig(d.rssi)+d.rssi+' <small>max '+d.rssi_max+'</small></td><td>'+d.count+'</td><td>'+d.age_s+' s</td></tr>').join(''):'<tr><td colspan="6" class="mut">No BLE devices heard yet</td></tr>';

 const ms=j.messages||[];
 $('msgs').innerHTML=ms.length?ms.map(x=>'<div class="msg '+(x.mine?'me':'')+'">'+esc(x.text)+'<small>'+x.age_s+' s ago'+(x.mine?' | sent by this node':' | '+x.hops+' hop'+(x.hops==1?'':'s')+' | '+x.rssi+' dBm')+'</small></div>').join(''):'<small>No messages yet</small>';

 kv('k_wifi',[['SSID',w.ssid],['IP address',w.ip],['MAC',w.mac],['Channel',w.channel],['TX power',w.tx_power_dbm+' dBm'],['Clients',w.clients.length+' / '+w.max_clients],['HTTP requests',s.http.requests],['API requests',s.http.api_requests],['Auth failures',s.http.auth_failures]]);
 $('clients').innerHTML=w.clients.length?'<div class="tw"><table><thead><tr><th>Client MAC</th><th>RSSI</th></tr></thead><tbody>'+w.clients.map(c=>'<tr><td class="key">'+esc(c.mac)+'</td><td>'+sig(c.rssi)+c.rssi+' dBm</td></tr>').join('')+'</tbody></table></div>':'';

 let mem=bar('Heap used',s.heap.total-s.heap.free,s.heap.total);
 if(s.psram.total>0)mem+=bar('PSRAM used',s.psram.total-s.psram.free,s.psram.total);
 mem+=bar('Sketch in flash',s.sketch.size,s.sketch.size+s.sketch.free);
 mem+='<div class="r"><span>Largest free block</span><b>'+fb(s.heap.max_block)+'</b></div><div class="r"><span>Flash chip</span><b>'+fb(s.flash.size)+' | '+s.flash.speed_mhz+' MHz | '+esc(s.flash.mode)+'</b></div>';
 $('mem').innerHTML=mem;

 const sr=[['Chip temperature',se.temp_c==null?'n/a':se.temp_c.toFixed(1)+' \u00b0C'],['Hall sensor',se.hall==null?'not available on this chip/core':se.hall]];
 Object.keys(se.touch||{}).forEach(k=>sr.push(['Touch '+k,se.touch[k]]));
 sr.push(['ADC pin GPIO'+se.adc.pin,se.adc.mv+' mV (raw '+se.adc.raw+')'],['ADC scaled (x'+se.adc.ratio+')',se.adc.scaled_v.toFixed(3)+' V'],['Loop rate',s.loop_hz+' /s'],['RTOS tasks',s.tasks],['Web task stack left',s.web_stack_free+' B']);
 kv('k_sens',sr);

 kv('k_sys',[['Chip',s.chip+' rev '+s.revision],['Cores',s.cores],['CPU',s.cpu_mhz+' MHz'],['XTAL / APB',s.xtal_mhz+' / '+s.apb_mhz+' MHz'],['Features',(s.features||[]).join(', ')],['SDK',s.sdk],['Reset reason',s.reset_reason],['MAC (Wi-Fi STA)',s.mac_wifi_sta],['MAC (Wi-Fi AP)',s.mac_wifi_ap],['MAC (Bluetooth)',s.mac_bt]]);
 kv('k_ble',[['Address',b.address],['TX power',b.tx_power_dbm+' dBm'],['Scanning',b.scanning?'yes, continuous':'no'],['Scan interval / window',b.scan_interval_ms+' / '+b.scan_window_ms+' ms'],['Advertising now',b.advertising?'yes':'idle'],['Adverts heard (all)',b.adverts_total],['Adverts heard (mesh)',b.mesh_adverts],['Adverts sent',b.adverts_sent]]);
 kv('k_mesh',[['Node ID','#'+m.node_id],['Beacon sequence',m.beacon_seq],['Start TTL',m.start_ttl+' hops'],['Chat fragments new / dup',m.fragments_new+' / '+m.fragments_dup],['Relays queued / dropped',m.relays_queued+' / '+m.relays_dropped],['Messages sent / received',m.messages_sent+' / '+m.messages_received],['TX queue',m.tx_queue]]);
}

async function tick(){
 if(!document.hidden){
  try{const r=await fetch('/ui/all',{cache:'no-store'});if(!r.ok)throw new Error('HTTP '+r.status);const j=await r.json();
   $('chip').textContent='live';$('chip').className='chip';render(j)}
  catch(e){console.error(e);$('chip').textContent='offline';$('chip').className='chip off'}
 }
 setTimeout(tick,delay);
}
$('rate').onchange=e=>{delay=+e.target.value};
tick();
</script>
</body></html>
)HTML";

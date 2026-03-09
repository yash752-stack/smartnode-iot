#include "WebDashboard.h"
WebDashboard Dashboard;
SensorReading_t g_latestReading = {0};
AnalyticsResult_t g_latestAnalytics = {0};
WebDashboard::WebDashboard() : _server(WEBSERVER_PORT) {}
void WebDashboard::begin() {
    _server.on("/",             HTTP_GET,  [this]{ _handleRoot(); });
    _server.on("/api/data",     HTTP_GET,  [this]{ _handleApiData(); });
    _server.on("/api/analytics",HTTP_GET,  [this]{ _handleApiAnalytics(); });
    _server.on("/api/heatmap",  HTTP_GET,  [this]{ _handleApiHeatmap(); });
    _server.on("/api/cmd",      HTTP_POST, [this]{ _handleApiCmd(); });
    _server.onNotFound(         [this]{ _handleNotFound(); });
    _server.begin();
    Serial.printf("[Web] Dashboard at http://%s/\n", WiFi.localIP().toString().c_str());
}
void WebDashboard::loop() { _server.handleClient(); }
void WebDashboard::_handleApiData() {
    String j="{";
    j+="\"device\":\"" DEVICE_ID "\",\"fw\":\"" FIRMWARE_VERSION "\",";
    j+="\"uptime\":"+String(millis()/1000)+",\"heap\":"+String(ESP.getFreeHeap())+",";
    j+="\"rssi\":"+String(WiFi.RSSI())+",";
    j+="\"temp\":"+String(g_latestReading.temperature,2)+",";
    j+="\"hum\":"+String(g_latestReading.humidity,2)+",";
    j+="\"hi\":"+String(g_latestReading.heatIndex,2)+",";
    j+="\"ts\":"+String(g_latestReading.timestamp)+"}";
    _server.sendHeader("Access-Control-Allow-Origin","*");
    _server.send(200,"application/json",j);
}
void WebDashboard::_handleApiAnalytics() {
    _server.sendHeader("Access-Control-Allow-Origin","*");
    _server.send(200,"application/json",Analytics.analyticsToJSON());
}
void WebDashboard::_handleApiHeatmap() {
    _server.sendHeader("Access-Control-Allow-Origin","*");
    _server.send(200,"application/json",Analytics.heatmapToJSON());
}
void WebDashboard::_handleApiCmd() {
    Serial.printf("[Web] CMD: %s\n",_server.arg("plain").c_str());
    _server.send(200,"application/json","{\"ok\":true}");
}
void WebDashboard::_handleNotFound() { _server.send(404,"text/plain","Not found"); }
void WebDashboard::_handleRoot() { _server.send(200,"text/html",_buildHTML()); }
String WebDashboard::_buildHTML() {
return R"rawhtml(<!DOCTYPE html><html lang="en"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>SmartNode</title>
<style>*{margin:0;padding:0;box-sizing:border-box}body{font-family:'Segoe UI',sans-serif;background:#0f172a;color:#e2e8f0}
header{background:linear-gradient(135deg,#1e3a5f,#0f172a);padding:20px 30px;border-bottom:1px solid #1e40af}
header h1{font-size:1.5rem;color:#60a5fa;letter-spacing:2px}header p{font-size:0.8rem;color:#64748b;margin-top:4px}
.status-bar{display:flex;gap:12px;padding:10px 30px;background:#1e293b;font-size:0.75rem}
.badge{padding:3px 10px;border-radius:20px;font-weight:600}.badge.online{background:#052e16;color:#4ade80;border:1px solid #166534}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:16px;padding:24px 30px}
.card{background:#1e293b;border-radius:12px;padding:20px;border:1px solid #334155}
.card .label{font-size:0.7rem;text-transform:uppercase;letter-spacing:1px;color:#64748b;margin-bottom:8px}
.card .value{font-size:2.2rem;font-weight:700;color:#f1f5f9}.card .unit{font-size:0.9rem;color:#94a3b8;margin-left:4px}
.card .sub{font-size:0.75rem;color:#64748b;margin-top:6px}.card.good{border-color:#16a34a}
.card.alert-critical{border-color:#dc2626;background:#1f0808}.card.alert-warning{border-color:#d97706;background:#1a1005}
.trend-up{color:#f87171}.trend-down{color:#4ade80}.trend-flat{color:#94a3b8}
.section-title{padding:0 30px;font-size:0.8rem;text-transform:uppercase;letter-spacing:2px;color:#475569;margin-top:8px}
.chart-container{padding:0 30px 24px}canvas{background:#1e293b;border-radius:12px;border:1px solid #334155;width:100%!important}
footer{text-align:center;padding:20px;color:#334155;font-size:0.75rem;border-top:1px solid #1e293b}</style></head>
<body>
<header><h1>⚡ SmartNode v1.0</h1><p>Device: smartnode-01 | <span id="uptime">--</span></p></header>
<div class="status-bar">
<span class="badge online">WiFi</span><span class="badge online" id="mqtt-badge">MQTT</span>
<span id="rssi-val" style="color:#94a3b8">RSSI:--</span><span id="heap-val" style="color:#94a3b8">Heap:--</span>
<span id="last-update" style="color:#94a3b8;margin-left:auto">--</span></div>
<div class="grid">
<div class="card" id="card-temp"><div class="label">🌡 Temperature</div><div><span class="value" id="temp-val">--</span><span class="unit">°C</span></div><div class="sub" id="temp-sub">MA:-- Trend:--</div></div>
<div class="card" id="card-hum"><div class="label">💧 Humidity</div><div><span class="value" id="hum-val">--</span><span class="unit">%</span></div><div class="sub" id="hum-sub">MA:-- Trend:--</div></div>
<div class="card"><div class="label">🔥 Heat Index</div><div><span class="value" id="hi-val">--</span><span class="unit">°C</span></div><div class="sub">Perceived temperature</div></div>
<div class="card" id="card-anomaly"><div class="label">🔍 Anomaly</div><div><span class="value" id="anomaly-val" style="font-size:1.2rem">--</span></div><div class="sub" id="anomaly-sub">--</div></div>
<div class="card"><div class="label">📡 Adaptive Threshold</div><div class="sub" id="thresh-temp">Temp:--</div><div class="sub" id="thresh-hum" style="margin-top:6px">Hum:--</div></div>
<div class="card"><div class="label">📶 System</div><div class="sub" id="conn-info">RSSI:--</div><div class="sub" id="heap-info" style="margin-top:6px">Heap:--</div></div>
</div>
<p class="section-title">📈 Live History</p>
<div class="chart-container"><canvas id="chart" height="80"></canvas></div>
<footer>SmartNode v1.0 | Yash Chaudhary | LNMIIT Jaipur</footer>
<script>
const tH=[],hH=[],lb=[];const MAX=30;
async function fetchData(){
try{const[d,a]=await Promise.all([fetch('/api/data').then(r=>r.json()),fetch('/api/analytics').then(r=>r.json())]);
document.getElementById('temp-val').textContent=d.temp.toFixed(1);
document.getElementById('hum-val').textContent=d.hum.toFixed(1);
document.getElementById('hi-val').textContent=d.hi.toFixed(1);
document.getElementById('uptime').textContent='Up:'+d.uptime+'s';
document.getElementById('rssi-val').textContent='RSSI:'+d.rssi+'dBm';
document.getElementById('heap-val').textContent='Heap:'+(d.heap/1024).toFixed(1)+'KB';
document.getElementById('last-update').textContent=new Date().toLocaleTimeString();
const tr=v=>v>0.05?'<span class="trend-up">▲'+v.toFixed(2)+'/min</span>':v<-0.05?'<span class="trend-down">▼'+Math.abs(v).toFixed(2)+'/min</span>':'<span class="trend-flat">→stable</span>';
document.getElementById('temp-sub').innerHTML='MA:'+a.tempMA.toFixed(1)+'°C Trend:'+tr(a.tempTrend);
document.getElementById('hum-sub').innerHTML='MA:'+a.humMA.toFixed(1)+'% Trend:'+tr(a.humTrend);
document.getElementById('thresh-temp').textContent='Temp:'+a.tLow.toFixed(1)+' to '+a.tHigh.toFixed(1)+'°C';
document.getElementById('thresh-hum').textContent='Hum:'+a.hLow.toFixed(1)+' to '+a.hHigh.toFixed(1)+'%';
const ac=document.getElementById('card-anomaly'),av=document.getElementById('anomaly-val');
ac.className='card';
if(a.anomaly===2){ac.classList.add('alert-critical');av.textContent='⚠ CRITICAL';}
else if(a.anomaly===1){ac.classList.add('alert-warning');av.textContent='⚡ WARNING';}
else{ac.classList.add('good');av.textContent='✓ Nominal';}
document.getElementById('anomaly-sub').textContent='Z T:'+a.tempZ.toFixed(2)+' H:'+a.humZ.toFixed(2);
if(tH.length>=MAX){tH.shift();hH.shift();lb.shift();}
tH.push(d.temp);hH.push(d.hum);lb.push(new Date().toLocaleTimeString());
drawChart();
}catch(e){console.error(e);}}
function drawChart(){
const cv=document.getElementById('chart'),c=cv.getContext('2d');
cv.width=cv.offsetWidth;const W=cv.width,H=cv.height;
c.clearRect(0,0,W,H);
c.strokeStyle='#334155';c.lineWidth=1;
for(let i=0;i<5;i++){const y=H*0.1+i*(H*0.8/4);c.beginPath();c.moveTo(40,y);c.lineTo(W-10,y);c.stroke();}
function dl(data,color,mn,mx){
if(data.length<2)return;c.beginPath();c.strokeStyle=color;c.lineWidth=2;
data.forEach((v,i)=>{const x=40+(W-50)*i/(MAX-1),y=H*0.9-(v-mn)/(mx-mn)*H*0.8;i===0?c.moveTo(x,y):c.lineTo(x,y);});c.stroke();}
dl(tH,'#f97316',0,50);dl(hH,'#38bdf8',0,100);
c.font='11px sans-serif';
c.fillStyle='#f97316';c.fillRect(50,8,12,4);c.fillStyle='#94a3b8';c.fillText('Temp(°C)',66,14);
c.fillStyle='#38bdf8';c.fillRect(150,8,12,4);c.fillStyle='#94a3b8';c.fillText('Humidity(%)',166,14);}
fetchData();setInterval(fetchData,2000);
</script></body></html>)rawhtml";}

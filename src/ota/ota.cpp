#include "ota.h"
#include <WiFi.h>
#include <WiFiClient.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <time.h>
#include "../secrets.h"
#include "../schedule/schedule_manager.h"
#include "../time/time_manager.h"
#include "../wifi/wifi.h"

#ifndef WEB_USER
#define WEB_USER "admin"
#endif
#ifndef WEB_PASS
#define WEB_PASS "comfosense"
#endif

namespace comfoair {

// Static members for log buffer
char OTA::logBuffer[LOG_BUFFER_SIZE][LOG_MESSAGE_MAX_LEN];
int OTA::logIndex = 0;
int OTA::logCount = 0;

static ScheduleManager* web_sched = nullptr;
static TimeManager* web_time = nullptr;
static comfoair::WiFi* web_wifi = nullptr;

void OTA::setContext(ScheduleManager* sched, TimeManager* time, WiFi* wifi) {
  web_sched = sched;
  web_time = time;
  web_wifi = wifi;
}

// Add log message to circular buffer
void OTA::addLog(const char* message) {
  time_t now;
  struct tm timeinfo;
  time(&now);
  localtime_r(&now, &timeinfo);

  // Format: HH:MM:SS - message (milliseconds if the clock is not set yet)
  if (timeinfo.tm_year > (2020 - 1900)) {
    snprintf(logBuffer[logIndex], LOG_MESSAGE_MAX_LEN, "%02d:%02d:%02d - %s",
             timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec, message);
  } else {
    snprintf(logBuffer[logIndex], LOG_MESSAGE_MAX_LEN, "%lums: %s", millis(), message);
  }

  logIndex = (logIndex + 1) % LOG_BUFFER_SIZE;
  if (logCount < LOG_BUFFER_SIZE) logCount++;
}

// ============================================================================
// Pages (no external scripts, so they also work on the setup access point)
// ============================================================================

static const char PAGE_STYLE[] PROGMEM = R"CSS(
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
body{font-family:system-ui,Arial,sans-serif;background:#000;color:#eee;margin:0;padding:16px;max-width:640px}
h1{font-size:22px;margin:0 0 12px}h2{font-size:17px;margin:0 0 10px;color:#FFC802}
.card{background:#002138;border-radius:10px;padding:14px;margin-bottom:14px}
label{display:block;margin:8px 0 4px}
input,select,button{font-size:16px;padding:8px;border-radius:6px;border:1px solid #456;background:#0b2d47;color:#fff}
button{background:#FFC802;color:#000;border:0;font-weight:600;cursor:pointer;margin:4px 4px 4px 0}
button.sec{background:#456;color:#fff}
.row{display:flex;gap:12px;flex-wrap:wrap}.row>div{flex:1;min-width:120px}
.months{display:grid;grid-template-columns:repeat(6,1fr);gap:6px}
.months label{margin:0;background:#0b2d47;border-radius:6px;padding:6px;text-align:center}
#status{font-size:18px;font-weight:600}.muted{color:#9ab;font-size:14px}
#logs{background:#000;color:#0f0;padding:10px;height:360px;overflow-y:scroll;font-family:monospace;font-size:12px;white-space:pre-wrap}
a{color:#FFC802}
</style>
)CSS";

static const char PAGE_MAIN[] PROGMEM = R"HTML(
<title>ComfoSense</title>
<h1>ComfoSense</h1>
<div class="card">
  <div id="status">Loading...</div>
  <div class="muted">Clock: <span id="clock">-</span></div>
  <button class="sec" onclick="setClock()">Set clock from this device</button>
</div>
<div class="card">
  <h2>Smoke mode now</h2>
  <div class="muted">Drops to the smoke speed straight away, then back to normal.</div>
  <button onclick="smoke(60)">1 h</button><button onclick="smoke(120)">2 h</button>
  <button onclick="smoke(180)">3 h</button><button class="sec" onclick="smoke(0)">Stop</button>
</div>
<div class="card">
  <h2>Evening schedule</h2>
  <label><input type="checkbox" id="en"> Schedule on</label>
  <div class="row">
    <div><label>Start</label><input type="time" id="st" step="300"></div>
    <div><label>End</label><input type="time" id="et" step="300"></div>
  </div>
  <div class="row">
    <div><label>Normal speed</label><select id="nl"></select></div>
    <div><label>Smoke speed</label><select id="sl"></select></div>
  </div>
  <label>Months</label>
  <div class="months" id="months"></div>
  <p><button onclick="save()">Save</button> <span id="msg" class="muted"></span></p>
</div>
<div class="card">
  <h2>WiFi</h2>
  <div class="muted" id="wifiinfo">-</div>
  <label>Network name</label><input id="ssid" autocomplete="off">
  <label>Password</label><input id="pass" type="password" autocomplete="off">
  <p><button class="sec" onclick="saveWifi()">Save and restart</button> <span id="wmsg" class="muted"></span></p>
</div>
<p class="muted"><a href="/debug">Logs and firmware update</a></p>
<script>
const M=['Jan','Feb','Mar','Apr','May','Jun','Jul','Aug','Sep','Oct','Nov','Dec'];
const L=['Away','1','2','3'];
function el(i){return document.getElementById(i)}
['nl','sl'].forEach(id=>L.forEach((t,i)=>{let o=document.createElement('option');o.value=i;o.text=t;el(id).add(o)}));
M.forEach((m,i)=>{el('months').insertAdjacentHTML('beforeend','<label><input type="checkbox" id="m'+(i+1)+'"> '+m+'</label>')});
function post(url,data){return fetch(url,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:new URLSearchParams(data)})}
function showStatus(s){el('status').textContent=s.status;el('clock').textContent=s.clock_valid?s.clock:'not set';}
function load(){fetch('/api/schedule').then(r=>r.json()).then(s=>{
  showStatus(s);el('en').checked=s.enabled;el('st').value=s.start;el('et').value=s.end;
  el('nl').value=s.normal_level;el('sl').value=s.smoke_level;
  const on=s.months.split(',').filter(x=>x);for(let i=1;i<=12;i++)el('m'+i).checked=on.includes(String(i));
});
fetch('/api/wifi').then(r=>r.json()).then(w=>{
  el('wifiinfo').textContent=(w.connected?'Connected to '+w.ssid+' ('+w.ip+')':'Not connected to '+w.ssid)+(w.ap?' - setup network is on':'');
  el('ssid').value=w.ssid;});}
function refresh(){fetch('/api/schedule').then(r=>r.json()).then(showStatus)}
function save(){let m=[];for(let i=1;i<=12;i++)if(el('m'+i).checked)m.push(i);
  post('/api/schedule',{enabled:el('en').checked?1:0,start:el('st').value,end:el('et').value,
    normal:el('nl').value,smoke:el('sl').value,months:m.join(',')})
  .then(r=>r.text()).then(t=>{el('msg').textContent=t;refresh()});}
function smoke(min){post('/api/smoke',{minutes:min}).then(()=>setTimeout(refresh,500))}
function setClock(){post('/api/clock',{epoch:Math.floor(Date.now()/1000)}).then(()=>setTimeout(refresh,500))}
function saveWifi(){if(!el('ssid').value)return;if(!confirm('Save WiFi settings and restart the display?'))return;
  post('/api/wifi',{ssid:el('ssid').value,pass:el('pass').value}).then(r=>r.text()).then(t=>el('wmsg').textContent=t)}
load();setInterval(refresh,10000);
</script>
)HTML";

static const char PAGE_DEBUG[] PROGMEM = R"HTML(
<title>ComfoSense - logs</title>
<h1>Logs and firmware update</h1>
<p><a href="/">Back to schedule</a></p>
<div class="card">
  <h2>Serial log (last 300 lines)</h2>
  <div id="logs">Loading logs...</div>
  <button onclick="refreshLogs()">Refresh</button>
  <button class="sec" id="autoBtn" onclick="autoRefresh()">Auto-refresh: off</button>
  <button class="sec" onclick="restartDevice()">Restart display</button>
</div>
<div class="card">
  <h2>Firmware update</h2>
  <input type="file" id="fw" accept=".bin">
  <button onclick="upload()">Upload firmware</button>
  <div id="prg" class="muted"></div>
</div>
<script>
let timer=null;
function refreshLogs(){fetch('/logs').then(r=>r.text()).then(t=>{const l=document.getElementById('logs');l.textContent=t;l.scrollTop=l.scrollHeight})}
function autoRefresh(){const b=document.getElementById('autoBtn');if(timer){clearInterval(timer);timer=null;b.textContent='Auto-refresh: off'}else{timer=setInterval(refreshLogs,1000);b.textContent='Auto-refresh: on'}}
function restartDevice(){if(confirm('Restart the display?'))fetch('/restart',{method:'POST'}).then(()=>alert('Restarting - reload in 15 seconds'))}
function upload(){const f=document.getElementById('fw').files[0];if(!f)return;
  const fd=new FormData();fd.append('update',f);const x=new XMLHttpRequest();
  x.upload.onprogress=e=>{if(e.lengthComputable)document.getElementById('prg').textContent='Uploading: '+Math.round(e.loaded/e.total*100)+'%'};
  x.onload=()=>{document.getElementById('prg').textContent=x.responseText=='OK'?'Done - restarting':'Update failed: '+x.responseText};
  x.open('POST','/update');x.send(fd)}
refreshLogs();
</script>
)HTML";

// ============================================================================
// Server
// ============================================================================
WebServer server(80);
static bool upload_authorized = false;

static bool checkAuth() {
  if (!server.authenticate(WEB_USER, WEB_PASS)) {
    server.requestAuthentication(BASIC_AUTH, "ComfoSense");
    return false;
  }
  return true;
}

static void sendPage(const char* body) {
  String html = "<!doctype html><html><head><meta charset=\"utf-8\">";
  html += FPSTR(PAGE_STYLE);
  html += "</head><body>";
  html += FPSTR(body);
  html += "</body></html>";
  server.sendHeader("Connection", "close");
  server.send(200, "text/html", html);
}

void OTA::setup() {
  if (started) return;

  if (!MDNS.begin("comfoesp32")) {  // http://comfoesp32.local
    Serial.println("Error setting up MDNS responder!");
  }

  server.on("/", HTTP_GET, []() {
    if (!checkAuth()) return;
    sendPage(PAGE_MAIN);
  });

  server.on("/debug", HTTP_GET, []() {
    if (!checkAuth()) return;
    sendPage(PAGE_DEBUG);
  });

  // ---- Schedule API ----
  server.on("/api/schedule", HTTP_GET, []() {
    if (!checkAuth()) return;
    server.send(200, "application/json", web_sched ? web_sched->toJson() : String("{}"));
  });

  server.on("/api/schedule", HTTP_POST, []() {
    if (!checkAuth()) return;
    if (!web_sched) { server.send(503, "text/plain", "Schedule not available"); return; }
    ScheduleSettings s = web_sched->getSettings();
    if (server.hasArg("enabled")) s.enabled = server.arg("enabled") == "1";
    if (server.hasArg("start") && !ScheduleManager::parseHHMM(server.arg("start").c_str(), &s.start_min)) {
      server.send(400, "text/plain", "Start time not valid"); return;
    }
    if (server.hasArg("end") && !ScheduleManager::parseHHMM(server.arg("end").c_str(), &s.end_min)) {
      server.send(400, "text/plain", "End time not valid"); return;
    }
    if (server.hasArg("normal")) s.normal_level = server.arg("normal").toInt();
    if (server.hasArg("smoke")) s.smoke_level = server.arg("smoke").toInt();
    if (server.hasArg("months")) s.month_mask = ScheduleManager::parseMonthList(server.arg("months").c_str());
    bool ok = web_sched->updateSettings(s);
    server.send(ok ? 200 : 400, "text/plain", ok ? "Saved" : "Settings not valid");
  });

  server.on("/api/smoke", HTTP_POST, []() {
    if (!checkAuth()) return;
    if (!web_sched) { server.send(503, "text/plain", "Schedule not available"); return; }
    int minutes = server.arg("minutes").toInt();
    if (minutes < 0) minutes = 0;
    web_sched->startSmokeNow((uint16_t)minutes);
    server.send(200, "text/plain", minutes ? "Smoke mode on" : "Smoke mode off");
  });

  server.on("/api/clock", HTTP_POST, []() {
    if (!checkAuth()) return;
    long epoch = server.arg("epoch").toInt();
    if (epoch < 1700000000L || !web_time) { server.send(400, "text/plain", "Time not valid"); return; }
    web_time->setClock((time_t)epoch);
    server.send(200, "text/plain", "Clock set");
  });

  // ---- WiFi API ----
  server.on("/api/wifi", HTTP_GET, []() {
    if (!checkAuth()) return;
    String j = "{\"ssid\":\"";
    j += web_wifi ? web_wifi->getSSID() : String(WIFI_SSID);
    j += "\",\"connected\":";
    j += (web_wifi && web_wifi->isConnected()) ? "true" : "false";
    j += ",\"ap\":";
    j += (web_wifi && web_wifi->isAPActive()) ? "true" : "false";
    j += ",\"ip\":\"" + ::WiFi.localIP().toString() + "\"}";
    server.send(200, "application/json", j);
  });

  server.on("/api/wifi", HTTP_POST, []() {
    if (!checkAuth()) return;
    String ssid = server.arg("ssid");
    if (ssid.length() == 0 || ssid.length() > 32) { server.send(400, "text/plain", "Network name not valid"); return; }
    comfoair::WiFi::saveCredentials(ssid, server.arg("pass"));
    server.send(200, "text/plain", "Saved - restarting");
    delay(800);
    ESP.restart();
  });

  // ---- Logs / restart / firmware update ----
  server.on("/logs", HTTP_GET, []() {
    if (!checkAuth()) return;
    String response = "";
    response.reserve(LOG_BUFFER_SIZE * 96);
    int start = (logCount < LOG_BUFFER_SIZE) ? 0 : logIndex;
    for (int i = 0; i < logCount; i++) {
      int idx = (start + i) % LOG_BUFFER_SIZE;
      response += logBuffer[idx];
      response += "\n";
    }
    server.send(200, "text/plain", response);
  });

  server.on("/restart", HTTP_POST, []() {
    if (!checkAuth()) return;
    server.send(200, "text/plain", "Restarting...");
    delay(500);
    ESP.restart();
  });

  server.on("/update", HTTP_POST, []() {
    if (!upload_authorized) { checkAuth(); return; }
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain", (Update.hasError()) ? "FAIL" : "OK");
    delay(500);
    ESP.restart();
  }, []() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      upload_authorized = server.authenticate(WEB_USER, WEB_PASS);
      if (!upload_authorized) return;
      Serial.printf("Update: %s\n", upload.filename.c_str());
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
        Update.printError(Serial);
      }
    } else if (!upload_authorized) {
      return;
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
        Update.printError(Serial);
      }
    } else if (upload.status == UPLOAD_FILE_END) {
      if (Update.end(true)) {
        Serial.printf("Update Success: %u\nRebooting...\n", upload.totalSize);
      } else {
        Update.printError(Serial);
      }
    }
  });

  server.begin();
  started = true;
  Serial.println("Web: Page started (login required)");
}

void OTA::loop() {
  if (started) server.handleClient();
}

} // namespace comfoair

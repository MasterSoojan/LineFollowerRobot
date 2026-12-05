/**
 * WebTelemetry.cpp
 * Non-blocking Core 0 HTTP dashboard reading Core 1 snapshots.
 */

#include "WebTelemetry.h"
#include "WiFiOTA.h"
#include "RobotConfig.h"
#include <WebServer.h>

namespace {
    WebServer server(80);
    bool serverStarted = false;
    TelemetrySnapshot cachedSnap = {};

    const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width,initial-scale=1">
  <title>ESP32 LFR Live Telemetry</title>
  <style>
    body{font-family:system-ui,sans-serif;background:#0f172a;color:#e2e8f0;text-align:center;padding:20px;margin:0}
    h2{margin:0 0 14px}
    .row{display:flex;justify-content:center;gap:8px;margin:16px 0;flex-wrap:wrap}
    .box{width:56px;padding:10px 4px;border-radius:8px;background:#1e293b;border:2px solid #334155}
    .on{background:#16a34a;border-color:#4ade80;color:#fff}
    .lbl{font-size:12px;font-weight:700}
    .val{font-size:20px;font-weight:800;margin-top:4px}
    .cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(130px,1fr));gap:10px;max-width:600px;margin:18px auto}
    .card{background:#1e293b;border-radius:10px;padding:12px;border:1px solid #334155}
    .k{font-size:12px;color:#94a3b8}
    .v{font-size:22px;font-weight:700;margin-top:4px}
  </style>
</head>
<body>
  <h2>Line Follower Live Telemetry</h2>
  <div class="row" id="grid"></div>
  <div class="cards" id="cards"></div>
  <script>
    const names=['D1(R)','D2','D3','D4','D5','D6','D7','D8(L)'];
    const states=['IDLE','TRACKING','TURNING_90','RECOVERING','HOLD_STOP'];
    async function poll(){
      try{
        const r=await fetch('/data'); const d=await r.json();
        let g='';
        for(let i=7;i>=0;i--){
          const on=(d.mask>>i)&1;
          g+=`<div class="box ${on?'on':''}"><div class="lbl">${names[i]}</div><div class="val">${on}</div></div>`;
        }
        document.getElementById('grid').innerHTML=g;
        document.getElementById('cards').innerHTML=`
          <div class="card"><div class="k">State</div><div class="v">${states[d.st]||d.st}</div></div>
          <div class="card"><div class="k">Error</div><div class="v">${d.err}</div></div>
          <div class="card"><div class="k">Correction</div><div class="v">${d.cor}</div></div>
          <div class="card"><div class="k">Left PWM</div><div class="v">${d.l}</div></div>
          <div class="card"><div class="k">Right PWM</div><div class="v">${d.r}</div></div>
          <div class="card"><div class="k">Loop Hz</div><div class="v">${d.hz}</div></div>`;
      }catch(e){}
    }
    setInterval(poll,100); poll();
  </script>
</body>
</html>
)rawliteral";
}

void WebTelemetry::handle(const TelemetrySnapshot& snap) {
    cachedSnap = snap;

    if (!WiFiOTA::isConnected() || WiFiOTA::isUpdating()) {
        return;
    }

    if (!serverStarted) {
        server.on("/", []() {
            server.send_P(200, "text/html", DASHBOARD_HTML);
        });
        server.on("/data", []() {
            char buf[128];
            snprintf(buf, sizeof(buf),
                     "{\"mask\":%u,\"err\":%d,\"cor\":%d,\"l\":%d,\"r\":%d,\"hz\":%u,\"st\":%u}",
                     cachedSnap.sensorMask,
                     cachedSnap.error,
                     cachedSnap.correction,
                     cachedSnap.leftSpeed,
                     cachedSnap.rightSpeed,
                     cachedSnap.loopHz,
                     static_cast<unsigned>(cachedSnap.state));
            server.send(200, "application/json", buf);
        });
        server.begin();
        serverStarted = true;
        Serial.printf("[Web] Live dashboard ready at http://%s/\n",
                      WiFiOTA::getIP().toString().c_str());
    }

    server.handleClient();
}

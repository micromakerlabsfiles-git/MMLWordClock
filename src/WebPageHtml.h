#ifndef WEB_PAGE_HTML_H
#define WEB_PAGE_HTML_H

#include <Arduino.h>

const char WEB_PAGE_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0, viewport-fit=cover" />
  <title>WORD CLOCK</title>
  <style>
    :root {
      color-scheme:light;
      --bg:#e6f1ff;
      --bg-grad:radial-gradient(circle at 12% 10%, rgba(147,197,253,0.65), transparent 48%), radial-gradient(circle at 88% 18%, rgba(186,230,253,0.75), transparent 50%), radial-gradient(circle at 50% 90%, rgba(191,219,254,0.65), transparent 54%), #eaf4ff;
      --glass:rgba(255,255,255,0.56);
      --glass-border:rgba(255,255,255,0.86);
      --glass-shadow:0 10px 32px rgba(37,99,235,0.12), inset 0 1px 0 rgba(255,255,255,0.95);
      --border:rgba(59,130,246,0.18);
      --text:#0f172a;
      --heading:#0f274a;
      --muted:#475569;
      --accent:#2563eb;
      --accent-text:#ffffff;
      --in:rgba(255,255,255,0.55);
      --sec-bg:rgba(255,255,255,0.66);
      --pill-bg:rgba(59,130,246,0.08);
      --pill-text:#64748b;
      --pill-lit-bg:#2563eb;
      --pill-lit-text:#ffffff;
      --ok-bg:rgba(34,197,94,0.14);
      --ok-border:rgba(34,197,94,0.35);
      --ok-text:#15803d;
      --del-bg:rgba(239,68,68,0.12);
      --del-border:rgba(239,68,68,0.34);
      --del-text:#b91c1c;
      --tab-bg:rgba(239,246,255,0.76);
      --tab-active:rgba(255,255,255,0.92);
      --opt-bg:#f8fbff;
    }
    [data-theme="dark"] {
      color-scheme:dark;
      --bg:#09090b;
      --bg-grad:radial-gradient(circle at 12% 10%, rgba(255,255,255,0.10), transparent 46%), radial-gradient(circle at 88% 20%, rgba(161,161,170,0.09), transparent 48%), radial-gradient(circle at 50% 92%, rgba(255,255,255,0.06), transparent 52%), #09090b;
      --glass:rgba(28,28,32,0.58);
      --glass-border:rgba(255,255,255,0.16);
      --glass-shadow:0 12px 34px rgba(0,0,0,0.48), inset 0 1px 0 rgba(255,255,255,0.18);
      --border:rgba(255,255,255,0.14);
      --text:#f4f4f5;
      --heading:#ffffff;
      --muted:#a1a1aa;
      --accent:#f4f4f5;
      --accent-text:#09090b;
      --in:rgba(255,255,255,0.07);
      --sec-bg:rgba(255,255,255,0.10);
      --pill-bg:rgba(255,255,255,0.06);
      --pill-text:#71717a;
      --pill-lit-bg:#ffffff;
      --pill-lit-text:#09090b;
      --ok-bg:rgba(34,197,94,0.18);
      --ok-border:rgba(34,197,94,0.42);
      --ok-text:#86efac;
      --del-bg:rgba(239,68,68,0.18);
      --del-border:rgba(239,68,68,0.42);
      --del-text:#fca5a5;
      --tab-bg:rgba(24,24,28,0.74);
      --tab-active:rgba(255,255,255,0.18);
      --opt-bg:#18181b;
    }
    * { box-sizing:border-box; }
    body { margin:0; font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif; background:var(--bg-grad); background-attachment:fixed; color:var(--text); padding:16px; line-height:1.4; min-height:100vh; }
    .wrap { max-width:1080px; margin:0 auto; }
    header, .card {
      background:var(--glass);
      backdrop-filter:blur(24px) saturate(180%);
      -webkit-backdrop-filter:blur(24px) saturate(180%);
      border:1px solid var(--glass-border);
      border-radius:20px;
      box-shadow:var(--glass-shadow);
    }
    header { display:flex; flex-wrap:wrap; gap:10px; align-items:center; justify-content:space-between; padding:14px 18px; margin-bottom:16px; }
    header h1 { margin:0; font-size:1.2rem; letter-spacing:0.4px; color:var(--heading); }
    header p { margin:2px 0 0; font-size:0.84rem; color:var(--muted); }
    .badge { display:inline-flex; align-items:center; gap:6px; padding:5px 12px; border-radius:999px; font-size:0.8rem; font-weight:600; background:var(--ok-bg); color:var(--ok-text); border:1px solid var(--ok-border); }
    .grid { display:grid; grid-template-columns:repeat(auto-fit,minmax(min(100%,300px),1fr)); gap:14px; }
    .card { padding:16px; display:flex; flex-direction:column; gap:12px; }
    .card h2 { margin:0; font-size:0.98rem; color:var(--heading); border-bottom:1px solid var(--border); padding-bottom:8px; }
    .stat { display:flex; justify-content:space-between; gap:8px; font-size:0.88rem; }
    .stat span:first-child { color:var(--muted); }
    .stat span:last-child { font-weight:600; text-align:right; }
    .clock { font-size:2rem; font-weight:700; letter-spacing:2px; text-align:center; padding:10px; background:var(--in); border:1px solid var(--border); border-radius:14px; font-variant-numeric:tabular-nums; color:var(--heading); }
    .pills { display:flex; flex-wrap:wrap; gap:5px; justify-content:center; background:var(--in); padding:9px; border-radius:14px; border:1px solid var(--border); }
    .pill { padding:2px 7px; border-radius:6px; font-size:0.7rem; font-weight:700; color:var(--pill-text); background:var(--pill-bg); border:1px solid var(--border); }
    .pill.lit { color:var(--pill-lit-text); background:var(--pill-lit-bg); border-color:var(--pill-lit-bg); box-shadow:0 2px 8px rgba(0,0,0,0.16); }
    label { display:block; font-size:0.8rem; color:var(--muted); margin-bottom:4px; }
    input[type="text"],input[type="password"],input[type="number"],input[type="time"],select { width:100%; padding:8px 10px; background:var(--in); border:1px solid var(--border); border-radius:12px; color:var(--text); font-size:0.9rem; }
    select option { background:var(--opt-bg); color:var(--text); }
    input[type="range"] { width:100%; accent-color:var(--accent); }
    input[type="color"] { width:48px; height:36px; padding:2px; border:1px solid var(--border); border-radius:10px; background:var(--in); }
    .row { display:flex; gap:8px; align-items:center; flex-wrap:wrap; }
    .grow { flex:1; min-width:110px; }
    button { border:1px solid transparent; border-radius:11px; padding:8px 12px; font-size:0.85rem; font-weight:600; cursor:pointer; color:var(--accent-text); background:var(--accent); }
    button.sec { background:var(--sec-bg); border-color:var(--border); color:var(--text); }
    button.ok { background:var(--ok-bg); border-color:var(--ok-border); color:var(--ok-text); }
    button.del { background:var(--del-bg); border-color:var(--del-border); color:var(--del-text); }
    button:disabled { opacity:0.45; cursor:not-allowed; }
    .hint { font-size:0.76rem; color:var(--muted); }
    .wifi-list { display:flex; flex-direction:column; gap:6px; }
    .wifi-item { display:flex; justify-content:space-between; align-items:center; background:var(--in); border:1px solid var(--border); border-radius:12px; padding:6px 10px; font-size:0.85rem; }
    .day-btn { padding:5px 7px; font-size:0.75rem; background:var(--pill-bg); border:1px solid var(--border); color:var(--muted); border-radius:8px; }
    .day-btn.on { background:var(--pill-lit-bg); border-color:var(--pill-lit-bg); color:var(--pill-lit-text); }
    .tab-bar { display:none; }
    @media (max-width:768px) {
      body { padding:12px 12px calc(92px + env(safe-area-inset-bottom)); }
      header, .card { border-radius:22px; }
      header { padding:13px 15px; margin-bottom:14px; }
      header h1 { font-size:1.1rem; }
      button { border-radius:12px; padding:10px 13px; }
      .grid { grid-template-columns:1fr; gap:14px; }
      .grid .card { display:none; }
      .grid .card.tab-show { display:flex; animation:iosFade 0.18s ease; }
      @keyframes iosFade { from { opacity:0; transform:translateY(6px); } to { opacity:1; transform:none; } }
      .tab-bar {
        display:grid;
        grid-template-columns:repeat(4,1fr);
        gap:4px;
        position:fixed;
        left:12px;
        right:12px;
        bottom:max(10px, env(safe-area-inset-bottom));
        padding:6px;
        background:var(--tab-bg);
        backdrop-filter:blur(28px) saturate(190%);
        -webkit-backdrop-filter:blur(28px) saturate(190%);
        border:1px solid var(--glass-border);
        border-radius:26px;
        box-shadow:var(--glass-shadow);
        z-index:99;
      }
      .tab-btn {
        display:flex;
        flex-direction:column;
        align-items:center;
        justify-content:center;
        gap:3px;
        padding:7px 4px;
        border-radius:20px;
        background:transparent;
        border:1px solid transparent;
        color:var(--muted);
        font-size:0.68rem;
        font-weight:600;
      }
      .tab-btn svg { width:20px; height:20px; stroke:currentColor; fill:none; stroke-width:1.9; stroke-linecap:round; stroke-linejoin:round; }
      .tab-btn.active {
        background:var(--tab-active);
        border-color:var(--glass-border);
        color:var(--heading);
        box-shadow:0 2px 10px rgba(0,0,0,0.08);
      }
    }
  </style>
</head>
<body>
  <div class="wrap">
    <header>
      <div>
        <h1>WORD CLOCK</h1>
        <p id="hostSubtitle">Wireless Web Controller</p>
      </div>
      <div class="row">
        <span id="connBadge" class="badge">Online</span>
        <button id="themeBtn" type="button" class="sec" onclick="toggleTheme()" aria-label="Toggle theme" style="display:inline-flex;align-items:center;justify-content:center;width:36px;height:36px;padding:0;border-radius:12px;"></button>
        <button class="sec" onclick="refreshStatus()">Refresh</button>
        <button class="del" onclick="sendCmd({cmd:'reboot'})">Reboot</button>
      </div>
    </header>

    <div class="grid">
      <section class="card tab-show" data-tab="clock">
        <h2>Live Clock &amp; Status</h2>
        <div id="timeReadout" class="clock">--:--:--</div>
        <div id="wordPreview" class="pills"></div>
        <div class="stat"><span>Active Phrase</span><span id="wordsText">—</span></div>
        <div class="stat"><span>Wi-Fi</span><span id="wifiText">—</span></div>
        <div class="stat"><span>Timezone</span><span id="tzText">—</span></div>
        <div class="stat"><span>Custom GIF</span><span id="gifText">—</span></div>
      </section>

      <section class="card tab-show" data-tab="clock">
        <h2>Display &amp; Lighting</h2>
        <div class="row">
          <button class="ok grow" onclick="sendCmd({cmd:'set_power',enabled:true})">Display ON</button>
          <button class="sec grow" onclick="sendCmd({cmd:'set_power',enabled:false})">Display OFF</button>
        </div>
        <div>
          <div class="stat"><label for="brightnessRange" style="margin:0">Brightness</label><span id="brightnessVal">80</span></div>
          <input id="brightnessRange" type="range" min="0" max="255" value="80" />
        </div>
        <div>
          <label for="colorModeSelect">Color Mode</label>
          <div class="row">
            <select id="colorModeSelect" class="grow">
              <option value="random">Random Palette (Per Word)</option>
              <option value="solid">Solid Color</option>
              <option value="aura">Aura (Rainbow Flow)</option>
              <option value="breathing">Breathing (Pulse)</option>
              <option value="fairy">Fairy (Warm Twinkle)</option>
              <option value="aurora">Aurora (Northern Lights)</option>
              <option value="sunset">Sunset Glow</option>
              <option value="cyber">Cyberpunk Neon</option>
            </select>
            <input id="colorPicker" type="color" value="#ffffff" />
            <button onclick="sendColor()">Apply</button>
          </div>
        </div>
      </section>

      <section class="card" data-tab="time">
        <h2>Wi-Fi Networks &amp; mDNS</h2>
        <div>
          <label>Saved Wi-Fi Networks (auto-connects in priority order)</label>
          <div id="savedWifiList" class="wifi-list"></div>
        </div>
        <div>
          <label for="ssidInput">Add / Update 2.4 GHz Wi-Fi</label>
          <div class="row">
            <input id="ssidInput" type="text" class="grow" placeholder="SSID" />
            <input id="passInput" type="password" class="grow" placeholder="Password" />
          </div>
        </div>
        <div class="row">
          <button class="grow" onclick="addWifi()">Save &amp; Connect</button>
          <button class="sec" onclick="sendCmd({cmd:'reconnect_wifi'})">Reconnect</button>
        </div>
        <div style="border-top:1px solid var(--border); padding-top:8px;">
          <label>Default Fallback Wi-Fi (used if saved Wi-Fis fail)</label>
          <div class="row">
            <input id="defSsidInput" type="text" class="grow" placeholder="Default SSID" />
            <input id="defPassInput" type="password" class="grow" placeholder="Default Password" />
            <button class="sec" onclick="saveDefaultWifi()">Set Default</button>
          </div>
        </div>
        <div>
          <label for="mdnsInput">mDNS Hostname (http://&lt;name&gt;.local)</label>
          <div class="row">
            <input id="mdnsInput" type="text" class="grow" value="wordclock" />
            <button class="sec" onclick="saveMdns()">Save Host</button>
          </div>
        </div>
        <div>
          <label for="sleepAfterMin">Full WIFI_OFF After (min, 0 = Modem Sleep only)</label>
          <div class="row">
            <input id="sleepAfterMin" type="number" class="grow" min="0" step="0.5" value="0" />
            <button class="sec" onclick="saveSleep()">Save Timer</button>
          </div>
          <div class="hint">At 0, Wi-Fi enters low-power Modem Sleep 30s after closing the page and wakes automatically on visit.</div>
        </div>
      </section>

      <section class="card" data-tab="time">
        <h2>Timezone &amp; Country</h2>
        <div>
          <label for="tzModeSelect">Timezone Source</label>
          <select id="tzModeSelect">
            <option value="auto">Automatic (Public IP)</option>
            <option value="manual">Select Country (Manual)</option>
          </select>
        </div>
        <div id="manualTzBox" style="display:none;">
          <label for="tzPresetSelect">Country / Region</label>
          <div class="row">
            <select id="tzPresetSelect" class="grow"></select>
            <input id="tzOffsetInput" type="number" style="width:95px" value="19800" step="900" />
          </div>
        </div>
        <div class="row">
          <button class="grow" onclick="applyTz()">Apply Timezone</button>
          <button class="sec grow" onclick="sendCmd({cmd:'sync_time'})">Sync NTP</button>
          <button class="ok grow" onclick="syncPhoneTime()">Use Phone Time</button>
        </div>
      </section>

      <section class="card" data-tab="alarms">
        <h2>Hourly Chime &amp; Buzzer</h2>
        <div>
          <label for="chimeModeSelect">Hourly Chime Effect (At :00)</label>
          <div class="row">
            <select id="chimeModeSelect" class="grow">
              <option value="pulse_count">Hour Count Pulses (1–12&times;)</option>
              <option value="ripple">Radial Ripple Wave</option>
              <option value="sparkle">Sparkle Burst</option>
              <option value="sweep">Curtain Sweep</option>
              <option value="off">Off</option>
            </select>
            <button class="sec" onclick="sendChime()">Apply</button>
          </div>
        </div>
        <button onclick="sendCmd({cmd:'test_chime'})">Test Hourly Chime</button>
        <div>
          <label>Hourly Buzzer (GPIO 3)</label>
          <div class="row">
            <select id="buzEn" class="grow" onchange="sendBuzzer()">
              <option value="on">Buzzer ON</option>
              <option value="off">Muted</option>
            </select>
            <select id="buzType" class="grow" onchange="sendBuzzer()">
              <option value="passive">Passive Piezo</option>
              <option value="active">Active Buzzer</option>
            </select>
            <button class="sec" onclick="sendCmd({cmd:'test_buzzer'})">Test Beep</button>
          </div>
        </div>
        <div class="row">
          <select id="testWordSelect" class="grow">
            <option>IT</option><option>IS</option><option>FIVE</option><option>TEN</option>
            <option>FIFTEEN</option><option>TWENTY</option><option>TWENTYFIVE</option><option>THIRTY</option>
            <option>MINUTES</option><option>PAST</option><option>TO</option><option>OCLOCK</option>
            <option>HOUR_1</option><option>HOUR_2</option><option>HOUR_3</option><option>HOUR_4</option>
            <option>HOUR_5</option><option>HOUR_6</option><option>HOUR_7</option><option>HOUR_8</option>
            <option>HOUR_9</option><option>HOUR_10</option><option>HOUR_11</option><option>HOUR_12</option>
          </select>
          <button class="sec" onclick="sendCmd({cmd:'test_word',word:document.getElementById('testWordSelect').value})">Light</button>
        </div>
        <div class="row">
          <button class="sec grow" onclick="sendCmd({cmd:'test_all'})">Test All</button>
          <button class="sec grow" onclick="sendCmd({cmd:'clear'})">Clear</button>
          <button class="ok grow" onclick="sendCmd({cmd:'resume'})">Resume</button>
        </div>
      </section>

      <section class="card" data-tab="alarms">
        <h2>Custom Alarms</h2>
        <div id="alarmRingBanner" class="row" style="display:none;background:var(--del-bg);border:1px solid var(--del-border);border-radius:12px;padding:8px;justify-content:space-between;">
          <span style="font-weight:700;color:var(--del-text);">Alarm Ringing!</span>
          <button class="del" onclick="sendCmd({cmd:'stop_alarm'})">Stop Alarm</button>
        </div>
        <div class="row">
          <input id="alarmTimeIn" type="time" value="07:00" class="grow" style="padding:8px;background:var(--in);border:1px solid var(--border);border-radius:12px;color:var(--text);" />
          <button onclick="addAlarm()">Add Alarm</button>
          <button class="sec" onclick="sendCmd({cmd:'test_alarm'})">Test</button>
        </div>
        <div>
          <label>Repeat Days (leave all off for one-time alarm)</label>
          <div id="alarmDaysRow" class="row" style="gap:5px;">
            <button type="button" class="day-btn on" data-b="1">Sun</button>
            <button type="button" class="day-btn on" data-b="2">Mon</button>
            <button type="button" class="day-btn on" data-b="4">Tue</button>
            <button type="button" class="day-btn on" data-b="8">Wed</button>
            <button type="button" class="day-btn on" data-b="16">Thu</button>
            <button type="button" class="day-btn on" data-b="32">Fri</button>
            <button type="button" class="day-btn on" data-b="64">Sat</button>
          </div>
        </div>
        <div id="alarmList" class="wifi-list"></div>
      </section>

      <section class="card" data-tab="gif">
        <h2>Custom GIF Player (12&times;11)</h2>
        <input id="gifFileInput" type="file" accept="image/gif,image/*" />
        <div class="row" style="justify-content:center">
          <canvas id="gifPreviewCanvas" width="12" height="11" style="width:132px;height:121px;image-rendering:pixelated;background:#111318;border:1px solid var(--border);border-radius:12px"></canvas>
        </div>
        <div id="gifStatus" class="hint" style="text-align:center">Choose any GIF to resize to 12&times;11 and upload.</div>
        <div class="row">
          <button id="uploadGifBtn" class="grow" disabled onclick="uploadGif()">Upload &amp; Play</button>
          <button class="del" onclick="sendCmd({cmd:'clear_gif'})">Delete</button>
        </div>
        <div class="row">
          <button class="ok grow" onclick="sendCmd({cmd:'play_gif'})">Play Saved</button>
          <button class="sec grow" onclick="sendCmd({cmd:'stop_gif'})">Stop</button>
        </div>
      </section>

      <section class="card" data-tab="gif">
        <h2>Firmware Update (OTA)</h2>
        <input id="otaFileInput" type="file" accept=".bin,application/octet-stream" />
        <button id="otaBtn" onclick="uploadOta()">Upload Firmware (.bin)</button>
        <div id="otaStatus" class="hint">Upload compiled firmware.bin wirelessly (reboots automatically).</div>
      </section>
    </div>
  </div>

  <nav class="tab-bar" aria-label="Navigation">
    <button type="button" class="tab-btn active" onclick="setTab('clock',this)">
      <svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><polyline points="12 7 12 12 15.5 14"/></svg>
      <span>Clock</span>
    </button>
    <button type="button" class="tab-btn" onclick="setTab('alarms',this)">
      <svg viewBox="0 0 24 24"><path d="M18 8a6 6 0 0 0-12 0c0 7-3 9-3 9h18s-3-2-3-9"/><path d="M13.73 21a2 2 0 0 1-3.46 0"/></svg>
      <span>Alarms</span>
    </button>
    <button type="button" class="tab-btn" onclick="setTab('time',this)">
      <svg viewBox="0 0 24 24"><circle cx="12" cy="12" r="9"/><path d="M2 12h20"/><path d="M12 3a14 14 0 0 1 0 18"/><path d="M12 3a14 14 0 0 0 0 18"/></svg>
      <span>Time &amp; Wi-Fi</span>
    </button>
    <button type="button" class="tab-btn" onclick="setTab('gif',this)">
      <svg viewBox="0 0 24 24"><rect x="3" y="4" width="18" height="16" rx="3"/><circle cx="8.5" cy="9.5" r="1.5"/><path d="M21 16l-5-5L5 20"/></svg>
      <span>GIF &amp; OTA</span>
    </button>
  </nav>

  <script>
    const WORDS=["IT","IS","TWENTY","FIVE","TEN","FIFTEEN","TWENTYFIVE","THIRTY","MINUTES","PAST","TO","OCLOCK","HOUR_1","HOUR_2","HOUR_3","HOUR_4","HOUR_5","HOUR_6","HOUR_7","HOUR_8","HOUR_9","HOUR_10","HOUR_11","HOUR_12"];
    const wp=document.getElementById("wordPreview"), pills={};
    WORDS.forEach(w=>{const s=document.createElement("span");s.className="pill";s.textContent=w.replace("HOUR_","");wp.appendChild(s);pills[w]=s;});

    const ZONES=[
      ["India","Asia/Kolkata",19800],["United Kingdom","Europe/London",0],["US Eastern","America/New_York",-18000],
      ["US Central","America/Chicago",-21600],["US Pacific","America/Los_Angeles",-28800],["Canada Toronto","America/Toronto",-18000],
      ["France / Germany / Poland","Europe/Berlin",3600],["Greece / Egypt","Europe/Athens",7200],["UAE (Dubai)","Asia/Dubai",14400],
      ["Saudi Arabia","Asia/Riyadh",10800],["Pakistan","Asia/Karachi",18000],["Nepal","Asia/Kathmandu",20700],
      ["Bangladesh","Asia/Dhaka",21600],["Thailand","Asia/Bangkok",25200],["Singapore / China","Asia/Singapore",28800],
      ["Japan / Korea","Asia/Tokyo",32400],["Australia Sydney","Australia/Sydney",39600],["New Zealand","Pacific/Auckland",46800],["UTC","UTC",0]
    ];
    function fmtOff(sec){const sg=sec>=0?"+":"-",a=Math.abs(sec);return `UTC${sg}${String(Math.floor(a/3600)).padStart(2,"0")}:${String(Math.floor((a%3600)/60)).padStart(2,"0")}`;}
    (function(){
      const sel=document.getElementById("tzPresetSelect");
      ZONES.forEach(([n,z,fb])=>{
        let o=fb;try{const d=new Date();o=Math.round((new Date(d.toLocaleString("en-US",{timeZone:z}))-new Date(d.toLocaleString("en-US",{timeZone:"UTC"})))/1000);}catch(_){}
        const opt=document.createElement("option");opt.value=String(o);opt.textContent=`${n} (${fmtOff(o)})`;sel.appendChild(opt);
      });
    })();

    async function sendCmd(obj){
      const r=await fetch("/api/command",{method:"POST",headers:{"Content-Type":"application/json"},body:JSON.stringify(obj)});
      if(r.ok){try{applyStatus(await r.json());}catch(_){}}
    }
    async function refreshStatus(){
      try{const r=await fetch("/api/status");if(r.ok){applyStatus(await r.json());document.getElementById("connBadge").textContent="Online";}}
      catch(_){document.getElementById("connBadge").textContent="Reconnecting...";}
    }
    function applyStatus(s){
      document.getElementById("timeReadout").textContent=s.timeStr||"--:--:--";
      document.getElementById("wordsText").textContent=s.words||"—";
      const ws=new Set((s.words||"").split(/\s+/));
      WORDS.forEach(w=>pills[w].classList.toggle("lit",ws.has(w)));
      document.getElementById("hostSubtitle").textContent=s.apActive?`Hotspot Mode (${s.apSsid||"WordClock"}) • http://${s.ip||"192.168.4.1"}`:`Phone/Web URL: http://${s.ip||""} • http://${s.mdnsHost||"wordclock"}.local`;
      document.getElementById("wifiText").textContent=s.wifiConnected?`${s.ssid}${s.usingDefaultWifi?" [Default]":""}${s.wifiModemSleep?" [Modem Sleep]":""} (${s.ip}, ${s.rssi} dBm)`:(s.apActive?`Hotspot Active (${s.apSsid||"WordClock"} @ ${s.ip})`:"Disconnected");
      document.getElementById("tzText").textContent=`${fmtOff(s.gmtOffset||0)} (${s.tzAuto?"Auto IP":"Manual"})`;
      document.getElementById("gifText").textContent=s.gifReady?`${s.gifPlaying?"Playing":"Saved"} (${((s.gifSize||0)/1024).toFixed(1)} KB)`:"None";
      const br=document.getElementById("brightnessRange");if(document.activeElement!==br){br.value=s.brightness??80;document.getElementById("brightnessVal").textContent=br.value;}
      const cm=document.getElementById("colorModeSelect");if(document.activeElement!==cm&&s.colorMode)cm.value=s.colorMode;
      const cp=document.getElementById("colorPicker");if(document.activeElement!==cp&&s.color)cp.value=s.color.toLowerCase();
      const ch=document.getElementById("chimeModeSelect");if(document.activeElement!==ch&&s.chimeMode)ch.value=s.chimeMode;
      const be=document.getElementById("buzEn");if(document.activeElement!==be&&s.buzzerEnabled!==undefined)be.value=s.buzzerEnabled?"on":"off";
      const bt=document.getElementById("buzType");if(document.activeElement!==bt&&s.buzzerActiveType!==undefined)bt.value=s.buzzerActiveType?"active":"passive";
      const tm=document.getElementById("tzModeSelect");if(document.activeElement!==tm&&!tm.dataset.dirty){tm.value=s.tzAuto?"auto":"manual";document.getElementById("manualTzBox").style.display=s.tzAuto?"none":"block";}
      const to=document.getElementById("tzOffsetInput");if(document.activeElement!==to&&!to.dataset.dirty&&!tm.dataset.dirty&&s.gmtOffset!==undefined)to.value=s.gmtOffset;
      const ds=document.getElementById("defSsidInput");if(document.activeElement!==ds&&!ds.dataset.dirty&&s.defaultSsid!==undefined)ds.value=s.defaultSsid;
      const mh=document.getElementById("mdnsInput");if(document.activeElement!==mh&&!mh.dataset.dirty&&s.mdnsHost)mh.value=s.mdnsHost;
      const sm=document.getElementById("sleepAfterMin");if(document.activeElement!==sm&&!sm.dataset.dirty&&s.wifiSleepDelayMs!==undefined)sm.value=Math.round((s.wifiSleepDelayMs/60000)*100)/100;

      const list=document.getElementById("savedWifiList");
      list.innerHTML="";
      (s.savedWifis||[]).forEach(w=>{
        const div=document.createElement("div");div.className="wifi-item";
        const sp=document.createElement("span");sp.textContent=w;
        const b=document.createElement("button");b.className="del";b.textContent="Remove";b.onclick=()=>sendCmd({cmd:"remove_wifi",ssid:w});
        div.append(sp,b);list.appendChild(div);
      });
      if(!(s.savedWifis&&s.savedWifis.length)) list.innerHTML='<span class="hint">No saved Wi-Fi networks (using Default Wi-Fi).</span>';

      document.getElementById("alarmRingBanner").style.display=s.alarmRinging?"flex":"none";
      const al=document.getElementById("alarmList"),dn=["Sun","Mon","Tue","Wed","Thu","Fri","Sat"];
      al.innerHTML="";
      (s.alarms||[]).forEach((a,i)=>{
        const div=document.createElement("div");div.className="wifi-item";
        const hh=String(a.hour).padStart(2,"0"),mm=String(a.minute).padStart(2,"0");
        const ds=a.daysMask===0?"Once":(a.daysMask===127?"Every day":dn.filter((_,bi)=>a.daysMask&(1<<bi)).join(" "));
        const sp=document.createElement("span");sp.textContent=`${hh}:${mm} • ${ds}`;if(!a.enabled)sp.style.opacity="0.5";
        const acts=document.createElement("div");acts.className="row";acts.style.gap="6px";
        const tb=document.createElement("button");tb.className=a.enabled?"ok":"sec";tb.textContent=a.enabled?"ON":"OFF";tb.onclick=()=>sendCmd({cmd:"toggle_alarm",index:i,enabled:!a.enabled});
        const db=document.createElement("button");db.className="del";db.textContent="Del";db.onclick=()=>sendCmd({cmd:"delete_alarm",index:i});
        acts.append(tb,db);div.append(sp,acts);al.appendChild(div);
      });
      if(!(s.alarms&&s.alarms.length)) al.innerHTML='<span class="hint">No alarms set (max 5).</span>';
    }

    let bT=null;
    document.getElementById("brightnessRange").addEventListener("input",e=>{
      document.getElementById("brightnessVal").textContent=e.target.value;
      clearTimeout(bT);bT=setTimeout(()=>sendCmd({cmd:"set_brightness",brightness:Number(e.target.value)}),120);
    });
    function sendColor(){sendCmd({cmd:"set_color",mode:document.getElementById("colorModeSelect").value,color:document.getElementById("colorPicker").value});}
    document.getElementById("colorModeSelect").addEventListener("change",sendColor);
    function sendChime(){sendCmd({cmd:"set_chime",mode:document.getElementById("chimeModeSelect").value});}
    document.getElementById("chimeModeSelect").addEventListener("change",sendChime);
    function sendBuzzer(){sendCmd({cmd:"set_buzzer",enabled:document.getElementById("buzEn").value==="on",activeType:document.getElementById("buzType").value==="active"});}
    function addWifi(){const s=document.getElementById("ssidInput").value.trim(),p=document.getElementById("passInput").value;if(s){sendCmd({cmd:"set_wifi",ssid:s,password:p});document.getElementById("ssidInput").value="";document.getElementById("passInput").value="";}}
    function saveDefaultWifi(){const el=document.getElementById("defSsidInput");delete el.dataset.dirty;sendCmd({cmd:"set_default_wifi",ssid:el.value.trim(),password:document.getElementById("defPassInput").value});}
    function saveMdns(){const el=document.getElementById("mdnsInput");delete el.dataset.dirty;sendCmd({cmd:"set_mdns",host:el.value.trim()});}
    function saveSleep(){const el=document.getElementById("sleepAfterMin");delete el.dataset.dirty;sendCmd({cmd:"set_wifi_timers",sleepDelayMs:Math.max(0,Math.round((Number(el.value)||0)*60000))});}
    document.getElementById("defSsidInput").addEventListener("input",e=>e.target.dataset.dirty="1");
    document.getElementById("mdnsInput").addEventListener("input",e=>e.target.dataset.dirty="1");
    document.getElementById("sleepAfterMin").addEventListener("input",e=>e.target.dataset.dirty="1");
    document.getElementById("tzModeSelect").addEventListener("change",e=>{e.target.dataset.dirty="1";document.getElementById("manualTzBox").style.display=e.target.value==="manual"?"block":"none";});
    document.getElementById("tzOffsetInput").addEventListener("input",e=>e.target.dataset.dirty="1");
    document.getElementById("tzPresetSelect").addEventListener("change",e=>{document.getElementById("tzOffsetInput").value=e.target.value;document.getElementById("tzModeSelect").value="manual";delete document.getElementById("tzModeSelect").dataset.dirty;sendCmd({cmd:"set_timezone",auto:false,offset:Number(e.target.value)||0});});
    function applyTz(){const m=document.getElementById("tzModeSelect"),o=document.getElementById("tzOffsetInput");delete m.dataset.dirty;delete o.dataset.dirty;sendCmd({cmd:"set_timezone",auto:m.value==="auto",offset:Number(o.value)||0});}
    document.querySelectorAll("#alarmDaysRow .day-btn").forEach(b=>b.addEventListener("click",()=>b.classList.toggle("on")));
    function addAlarm(){
      const v=document.getElementById("alarmTimeIn").value||"07:00",p=v.split(":");
      let m=0;document.querySelectorAll("#alarmDaysRow .day-btn.on").forEach(b=>{m|=Number(b.dataset.b);});
      sendCmd({cmd:"add_alarm",hour:Number(p[0])||0,minute:Number(p[1])||0,daysMask:m,enabled:true});
    }
    function syncPhoneTime(){const off=-new Date().getTimezoneOffset()*60;document.getElementById("tzOffsetInput").value=off;document.getElementById("tzModeSelect").value="manual";delete document.getElementById("tzModeSelect").dataset.dirty;delete document.getElementById("tzOffsetInput").dataset.dirty;sendCmd({cmd:"set_time",epoch:Math.floor(Date.now()/1000),offset:off});}

    let prepGif=null,pvTimer=null;
    function encodeGif(frames){
      const out=[],ps=s=>{for(let i=0;i<s.length;i++)out.push(s.charCodeAt(i));},p16=v=>out.push(v&255,(v>>8)&255);
      ps("GIF89a");p16(12);p16(11);out.push(0xF7,0,0);
      for(let r=0;r<6;r++)for(let g=0;g<6;g++)for(let b=0;b<6;b++)out.push(r*51,g*51,b*51);
      for(let i=216;i<256;i++)out.push(0,0,0);
      out.push(0x21,0xFF,0x0B);ps("NETSCAPE2.0");out.push(3,1,0,0,0);
      const list=frames.length===1?[frames[0],frames[0]]:frames;
      for(const f of list){
        out.push(0x21,0xF9,4,4);p16(Math.max(2,Math.round(f.delayMs/10)));out.push(0,0,0x2C);p16(0);p16(0);p16(12);p16(11);out.push(0,8);
        let bb=0,bc=0,lb=[];const wc=c=>{bb|=(c&511)<<bc;bc+=9;while(bc>=8){lb.push(bb&255);bb>>=8;bc-=8;}};
        wc(256);for(let i=0;i<f.idx.length;i++)wc(f.idx[i]);wc(257);if(bc>0)lb.push(bb&255);
        for(let o=0;o<lb.length;o+=255){const l=Math.min(255,lb.length-o);out.push(l);for(let j=0;j<l;j++)out.push(lb[o+j]);}
        out.push(0);
      }
      out.push(0x3B);return new Uint8Array(out);
    }
    function decodeGifJs(buf,ctx,pv,ef){
      if(buf.length<13||buf[0]!==0x47||buf[1]!==0x49||buf[2]!==0x46)return;
      const u16=p=>buf[p]|(buf[p+1]<<8),sw=u16(6),sh=u16(8);if(!sw||!sh)return;
      let pos=10;const pk=buf[pos++],gf=pk&0x80,gs=1<<((pk&7)+1);pos+=2;
      let gct=null;if(gf){gct=buf.subarray(pos,pos+gs*3);pos+=gs*3;}
      const sc=document.createElement("canvas");sc.width=sw;sc.height=sh;
      const sctx=sc.getContext("2d"),imgD=sctx.createImageData(sw,sh),comp=imgD.data;
      let dp=0,ht=0,ti=0,dm=80;const raw=[];
      while(pos<buf.length){
        const blk=buf[pos++];if(blk===0x3B)break;
        if(blk===0x21){
          const lb=buf[pos++];
          if(lb===0xF9){const l=buf[pos++];if(l>=4){const g=buf[pos];dp=(g>>2)&7;ht=g&1;dm=Math.max(40,u16(pos+1)*10||80);ti=buf[pos+3];}pos+=l;while(pos<buf.length){const s=buf[pos++];if(!s)break;pos+=s;}}
          else{while(pos<buf.length){const s=buf[pos++];if(!s)break;pos+=s;}}
        }else if(blk===0x2C){
          const ix=u16(pos),iy=u16(pos+2),iw=u16(pos+4),ih=u16(pos+6),ip=buf[pos+8];pos+=9;
          let pal=gct;if(ip&0x80){const ls=1<<((ip&7)+1);pal=buf.subarray(pos,pos+ls*3);pos+=ls*3;}
          const mc=buf[pos++],lzw=[];
          while(pos<buf.length){const s=buf[pos++];if(!s)break;for(let k=0;k<s&&pos<buf.length;k++)lzw.push(buf[pos++]);}
          const cc=1<<mc,eoi=cc+1;let cs=mc+1,nc=eoi+1,oc=-1,fc=0,bb=0,bc=0,bp=0,pi=0,tot=iw*ih;
          const pr=new Int32Array(4096),sf=new Uint8Array(4096),stk=new Uint8Array(4096),px=new Uint8Array(tot);
          const rd=()=>{while(bc<cs&&bp<lzw.length){bb|=lzw[bp++]<<bc;bc+=8;}if(bc<cs)return eoi;const c=bb&((1<<cs)-1);bb>>=cs;bc-=cs;return c;};
          while(pi<tot){
            const c=rd();if(c===eoi)break;
            if(c===cc){cs=mc+1;nc=eoi+1;oc=-1;continue;}
            let ln=0;
            if(c<nc){if(c>=cc){let x=c;while(x>=cc&&ln<4096){stk[ln++]=sf[x];x=pr[x];}fc=x;stk[ln++]=x;}else{fc=c;stk[ln++]=c;}if(oc>=0&&nc<4096){pr[nc]=oc;sf[nc]=fc;nc++;if(nc>=(1<<cs)&&cs<12)cs++;}}
            else if(c===nc&&oc>=0){let x=oc;stk[ln++]=fc;while(x>=cc&&ln<4096){stk[ln++]=sf[x];x=pr[x];}fc=x;stk[ln++]=x;if(nc<4096){pr[nc]=oc;sf[nc]=fc;nc++;if(nc>=(1<<cs)&&cs<12)cs++;}}
            else break;
            for(let j=ln-1;j>=0&&pi<tot;j--)px[pi++]=stk[j];
            oc=c;
          }
          const prev=dp===3?new Uint8ClampedArray(comp):null;
          const ys=[];if(ip&0x40){for(const[st,sp]of[[0,8],[4,8],[2,4],[1,2]])for(let y=st;y<ih;y+=sp)ys.push(y);}else for(let y=0;y<ih;y++)ys.push(y);
          for(let ry=0;ry<ih;ry++){const dy=iy+ys[ry];if(dy>=sh)continue;for(let rx=0;rx<iw;rx++){const dx=ix+rx;if(dx>=sw)continue;const ci=px[ry*iw+rx];if(ht&&ci===ti)continue;if(pal){const o=(dy*sw+dx)*4,co=ci*3;comp[o]=pal[co];comp[o+1]=pal[co+1];comp[o+2]=pal[co+2];comp[o+3]=255;}}}
          sctx.putImageData(imgD,0,0);ctx.fillStyle="#000";ctx.fillRect(0,0,12,11);ctx.drawImage(sc,0,0,12,11);
          const im=ctx.getImageData(0,0,12,11),idx=new Uint8Array(132);
          for(let p=0;p<132;p++){const a=im.data[p*4+3]/255;idx[p]=Math.round(im.data[p*4]*a/51)*36+Math.round(im.data[p*4+1]*a/51)*6+Math.round(im.data[p*4+2]*a/51);}
          raw.push({im,idx,dm});
          if(dp===2){for(let y=iy;y<Math.min(sh,iy+ih);y++)for(let x=ix;x<Math.min(sw,ix+iw);x++){const o=(y*sw+x)*4;comp[o]=comp[o+1]=comp[o+2]=comp[o+3]=0;}}
          else if(dp===3&&prev){comp.set(prev);}
          dp=0;ht=0;dm=80;
        }else break;
      }
      const step=Math.max(1,Math.ceil(raw.length/45));
      for(let i=0;i<raw.length;i+=step){const r=raw[i],d=Math.min(1000,r.dm*step);pv.push({im:r.im,dm:d});ef.push({idx:r.idx,delayMs:d});}
    }
    document.getElementById("gifFileInput").addEventListener("change",async e=>{
      const f=e.target.files&&e.target.files[0];if(!f)return;
      const st=document.getElementById("gifStatus");st.textContent="Resizing to 12×11...";
      try{
      const buf=new Uint8Array(await f.arrayBuffer()),c=document.createElement("canvas");c.width=12;c.height=11;
      const ctx=c.getContext("2d",{willReadFrequently:true}),pv=[],ef=[];
      if("ImageDecoder"in window){
        try{
          const dec=new ImageDecoder({data:buf,type:f.type||"image/gif"});await dec.tracks.ready;
          const n=dec.tracks.selectedTrack.frameCount||1,step=Math.max(1,Math.ceil(n/45));
          for(let i=0;i<n;i+=step){
            const res=await dec.decode({frameIndex:i}),du=res.image.duration||80000,dm=Math.max(40,Math.round((du/1000)*step));
            ctx.fillStyle="#000";ctx.fillRect(0,0,12,11);ctx.drawImage(res.image,0,0,12,11);res.image.close();
            const im=ctx.getImageData(0,0,12,11),idx=new Uint8Array(132);
            for(let p=0;p<132;p++){const a=im.data[p*4+3]/255;idx[p]=Math.round(im.data[p*4]*a/51)*36+Math.round(im.data[p*4+1]*a/51)*6+Math.round(im.data[p*4+2]*a/51);}
            pv.push({im,dm});ef.push({idx,delayMs:dm});
          }
          dec.close();
        }catch(_){}
      }
      if(!ef.length){try{decodeGifJs(buf,ctx,pv,ef);}catch(_){}}
      if(!ef.length){
        const u=URL.createObjectURL(f);const img=await new Promise((res,rej)=>{const i=new Image();i.onload=()=>res(i);i.onerror=rej;i.src=u;});URL.revokeObjectURL(u);
        ctx.fillStyle="#000";ctx.fillRect(0,0,12,11);ctx.drawImage(img,0,0,12,11);
        const im=ctx.getImageData(0,0,12,11),idx=new Uint8Array(132);
        for(let p=0;p<132;p++){const a=im.data[p*4+3]/255;idx[p]=Math.round(im.data[p*4]*a/51)*36+Math.round(im.data[p*4+1]*a/51)*6+Math.round(im.data[p*4+2]*a/51);}
        pv.push({im,dm:200});ef.push({idx,delayMs:200});
      }
      const isG=buf.length>=10&&buf[0]===0x47&&buf[1]===0x49&&buf[2]===0x46&&(buf[6]|(buf[7]<<8))===12&&(buf[8]|(buf[9]<<8))===11&&buf.length<=32768;
      if(isG){prepGif=buf;}else{let ft=ef,enc=encodeGif(ft);while(enc.length>32768&&ft.length>1){ft=ft.slice(0,Math.floor(ft.length*0.8));enc=encodeGif(ft);}prepGif=enc;}
      clearTimeout(pvTimer);const pc=document.getElementById("gifPreviewCanvas").getContext("2d");let pi=0;
      (function nx(){pc.putImageData(pv[pi].im,0,0);pi=(pi+1)%pv.length;if(pv.length>1)pvTimer=setTimeout(nx,pv[pi].dm);})();
      st.textContent=`Ready: ${(prepGif.length/1024).toFixed(1)} KB • ${ef.length} frame(s)`;
      document.getElementById("uploadGifBtn").disabled=false;
      }catch(err){prepGif=null;st.textContent=`Error: ${err.message}`;}
    });
    async function uploadGif(){
      if(!prepGif)return;const st=document.getElementById("gifStatus");st.textContent="Uploading...";
      try{
        const fd=new FormData();fd.append("file",new Blob([prepGif],{type:"image/gif"}),"custom.gif");
        const r=await fetch("/api/gif",{method:"POST",body:fd});
        if(r.ok){st.textContent="Uploaded & playing!";refreshStatus();}
        else{let msg="Upload failed";try{const j=await r.json();if(j.error)msg=j.error;}catch(_){}st.textContent=msg;}
      }catch(err){st.textContent=`Upload error: ${err.message}`;}
    }
    function uploadOta(){
      const f=document.getElementById("otaFileInput").files[0],st=document.getElementById("otaStatus"),btn=document.getElementById("otaBtn");
      if(!f){st.textContent="Choose firmware.bin first.";return;}
      btn.disabled=true;st.textContent="Uploading: 0%";
      const fd=new FormData();fd.append("firmware",f,f.name||"firmware.bin");
      const x=new XMLHttpRequest();x.open("POST","/api/ota",true);
      x.upload.onprogress=e=>{if(e.lengthComputable){const p=Math.round(e.loaded*100/e.total);st.textContent=p<100?`Uploading: ${p}%`:"Flashing firmware... please wait";}};
      x.onload=()=>{
        btn.disabled=false;
        if(x.status===200){st.textContent="OTA complete! Rebooting clock...";setTimeout(refreshStatus,5000);}
        else{let msg="OTA failed";try{const j=JSON.parse(x.responseText);if(j.error)msg=j.error;}catch(_){}st.textContent=msg;}
      };
      x.onerror=()=>{btn.disabled=false;st.textContent="OTA connection error (device may be rebooting).";};
      x.send(fd);
    }
    function setTab(t,el){
      document.querySelectorAll(".tab-btn").forEach(b=>b.classList.remove("active"));
      if(el)el.classList.add("active");
      document.querySelectorAll(".grid .card").forEach(c=>c.classList.toggle("tab-show",c.dataset.tab===t));
      window.scrollTo({top:0,behavior:"smooth"});
    }
    const SUN_SVG='<svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><circle cx="12" cy="12" r="4"/><path d="M12 2v2m0 16v2M4.93 4.93l1.41 1.41m11.32 11.32l1.41 1.41M2 12h2m16 0h2M4.93 19.07l1.41-1.41m11.32-11.32l1.41-1.41"/></svg>';
    const MOON_SVG='<svg width="18" height="18" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"><path d="M21 12.79A9 9 0 1 1 11.21 3 7 7 0 0 0 21 12.79z"/></svg>';
    function applyTheme(t){
      const dk=t==="dark",b=document.getElementById("themeBtn");
      document.documentElement.dataset.theme=dk?"dark":"light";
      b.innerHTML=dk?SUN_SVG:MOON_SVG;
      b.title=dk?"Switch to Light Mode":"Switch to Dark Mode";
      b.setAttribute("aria-label",b.title);
      try{localStorage.setItem("wordclock_theme",dk?"dark":"light");}catch(_){}
    }
    function toggleTheme(){applyTheme(document.documentElement.dataset.theme==="dark"?"light":"dark");}
    try{applyTheme(localStorage.getItem("wordclock_theme")||"light");}catch(_){applyTheme("light");}
    refreshStatus();setInterval(refreshStatus,2000);
  </script>
</body>
</html>)rawliteral";

#endif

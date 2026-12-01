#include <WiFi.h>
#include <WebServer.h>
#include <EEPROM.h>

const char* AP_SSID = "MazeRobot";
const char* AP_PASS = "12345678";
WebServer server(80);

#define TRIG_DEPAN  23
#define ECHO_DEPAN  32
#define TRIG_KIRI   33
#define ECHO_KIRI   25
#define TRIG_KANAN  18
#define ECHO_KANAN  19

#define DR1  27
#define DR2  26
#define DR3  13
#define DR4  21

#define PWM_FREQ  1000
#define PWM_RES   8

#define ADDR_BELOK   0
#define ADDR_BALIK   4
#define ADDR_JARAK   8
#define ADDR_SPD_M   12
#define ADDR_SPD_B   16

int DELAY_BELOK = 400;
int DELAY_BALIK = 800;
int JARAK_AMAN  = 20;
int SPEED_MAJU  = 200;
int SPEED_BELOK = 200;

#define JARAK_STOP  15
#define DELAY_MAJU  300

bool modeJalan = false;

// ── EEPROM ──
void simpanNilai() {
  EEPROM.put(ADDR_BELOK, DELAY_BELOK);
  EEPROM.put(ADDR_BALIK, DELAY_BALIK);
  EEPROM.put(ADDR_JARAK, JARAK_AMAN);
  EEPROM.put(ADDR_SPD_M, SPEED_MAJU);
  EEPROM.put(ADDR_SPD_B, SPEED_BELOK);
  EEPROM.commit();
}

void muatNilai() {
  int b, bk, j, sm, sb;
  EEPROM.get(ADDR_BELOK, b);
  EEPROM.get(ADDR_BALIK, bk);
  EEPROM.get(ADDR_JARAK, j);
  EEPROM.get(ADDR_SPD_M, sm);
  EEPROM.get(ADDR_SPD_B, sb);
  if (b  > 100 && b  < 2000) DELAY_BELOK = b;
  if (bk > 200 && bk < 4000) DELAY_BALIK = bk;
  if (j  > 5   && j  < 100)  JARAK_AMAN  = j;
  if (sm > 50  && sm < 256)   SPEED_MAJU  = sm;
  if (sb > 50  && sb < 256)   SPEED_BELOK = sb;
}

// ── SENSOR ──
long ukurJarak(int trig, int echo) {
  digitalWrite(trig, LOW);  delayMicroseconds(2);
  digitalWrite(trig, HIGH); delayMicroseconds(10);
  digitalWrite(trig, LOW);
  long durasi = pulseIn(echo, HIGH, 30000);
  if (durasi == 0) return 999;
  return durasi * 0.0343 / 2;
}

// ── MOTOR ──
void maju() {
  ledcWrite(DR1, SPEED_MAJU); ledcWrite(DR2, 0);
  ledcWrite(DR3, SPEED_MAJU); ledcWrite(DR4, 0);
}
void mundur() {
  ledcWrite(DR1, 0); ledcWrite(DR2, SPEED_MAJU);
  ledcWrite(DR3, 0); ledcWrite(DR4, SPEED_MAJU);
}
void belokKanan() {
  ledcWrite(DR1, SPEED_BELOK); ledcWrite(DR2, 0);
  ledcWrite(DR3, 0);           ledcWrite(DR4, SPEED_BELOK);
}
void belokKiri() {
  ledcWrite(DR1, 0);           ledcWrite(DR2, SPEED_BELOK);
  ledcWrite(DR3, SPEED_BELOK); ledcWrite(DR4, 0);
}
void berhenti() {
  ledcWrite(DR1, 0); ledcWrite(DR2, 0);
  ledcWrite(DR3, 0); ledcWrite(DR4, 0);
}

// ── WEB ──
String halamanWeb() {
  String h = "";
  h += "<!DOCTYPE html><html><head>";
  h += "<meta charset='UTF-8'>";
  h += "<meta name='viewport' content='width=device-width, initial-scale=1, maximum-scale=1'>";
  h += "<title>Maze Robot</title><style>";
  h += "* { box-sizing:border-box; margin:0; padding:0; }";
  h += "body { font-family:-apple-system,BlinkMacSystemFont,sans-serif; background:#f0f0f0; padding:12px; max-width:420px; margin:0 auto; }";
  h += ".topbar { background:#1D9E75; color:white; padding:14px 16px; border-radius:14px; display:flex; justify-content:space-between; align-items:center; margin-bottom:12px; }";
  h += ".topbar h1 { font-size:16px; font-weight:700; }";
  h += ".badge { background:rgba(255,255,255,0.25); font-size:11px; padding:3px 10px; border-radius:20px; }";
  h += ".card { background:white; border-radius:14px; padding:14px; margin-bottom:10px; box-shadow:0 1px 6px rgba(0,0,0,0.08); }";
  h += ".sec-title { font-size:10px; font-weight:700; color:#aaa; letter-spacing:1px; text-transform:uppercase; margin-bottom:10px; }";
  h += ".algo-badge { display:inline-block; background:#E1F5EE; color:#085041; font-size:11px; font-weight:700; padding:4px 10px; border-radius:8px; margin-bottom:10px; }";
  h += ".sensor-grid { display:grid; grid-template-columns:repeat(3,1fr); gap:8px; }";
  h += ".scard { background:#f8f8f8; border-radius:10px; padding:10px 4px; text-align:center; }";
  h += ".scard .label { font-size:10px; color:#aaa; font-weight:600; }";
  h += ".scard .val { font-size:24px; font-weight:800; color:#1D9E75; }";
  h += ".scard .unit { font-size:10px; color:#ccc; }";
  h += ".adj { margin-bottom:14px; }";
  h += ".adj-top { display:flex; justify-content:space-between; align-items:center; margin-bottom:6px; }";
  h += ".adj-name { font-size:13px; font-weight:600; color:#333; }";
  h += ".adj-value { font-size:18px; font-weight:800; color:#1D9E75; }";
  h += ".adj-value.spd { color:#2563EB; }";
  h += ".adj-unit { font-size:11px; color:#aaa; }";
  h += ".speed-pct { display:inline-block; font-size:10px; background:#EFF6FF; color:#2563EB; border-radius:6px; padding:2px 7px; font-weight:700; margin-left:4px; }";
  h += "input[type=range] { width:100%; height:6px; border-radius:3px; appearance:none; background:#e0e0e0; outline:none; cursor:pointer; margin-bottom:6px; }";
  h += "input[type=range]::-webkit-slider-thumb { appearance:none; width:22px; height:22px; border-radius:50%; background:#1D9E75; cursor:pointer; }";
  h += "input[type=range].spd-range::-webkit-slider-thumb { background:#2563EB; }";
  h += ".adj-footer { display:flex; justify-content:space-between; align-items:center; }";
  h += ".adj-hint { font-size:10px; color:#ccc; }";
  h += ".pm-btns { display:flex; gap:6px; }";
  h += ".pm { width:32px; height:32px; border:none; border-radius:8px; font-size:18px; font-weight:700; cursor:pointer; }";
  h += ".pm.min { background:#FCEBEB; color:#E24B4A; }";
  h += ".pm.pls { background:#E1F5EE; color:#1D9E75; }";
  h += ".pm.pls.spd { background:#EFF6FF; color:#2563EB; }";
  h += ".btn-grid { display:grid; grid-template-columns:1fr 1fr; gap:8px; }";
  h += ".btn { border:none; border-radius:12px; padding:14px 8px; font-size:13px; font-weight:700; cursor:pointer; width:100%; }";
  h += ".btn-go { background:#1D9E75; color:white; }";
  h += ".btn-stop { background:#E24B4A; color:white; }";
  h += ".btn-test { background:#2563EB; color:white; }";
  h += ".btn-save { background:#F59E0B; color:white; }";
  h += ".log { background:#111; color:#4DF0B0; border-radius:10px; padding:10px 12px; font-family:monospace; font-size:11px; min-height:60px; max-height:100px; overflow-y:auto; margin-top:10px; }";
  h += "</style></head><body>";

  h += "<div class='topbar'><h1>&#129302; Maze Robot</h1>";
  h += "<span class='badge' id='modebadge'>KALIBRASI</span></div>";

  // Sensor
  h += "<div class='card'><div class='sec-title'>Sensor Jarak</div>";
  h += "<div class='sensor-grid'>";
  h += "<div class='scard'><div class='label'>KIRI</div><div class='val' id='s-kiri'>--</div><div class='unit'>cm</div></div>";
  h += "<div class='scard'><div class='label'>DEPAN</div><div class='val' id='s-depan'>--</div><div class='unit'>cm</div></div>";
  h += "<div class='scard'><div class='label'>KANAN</div><div class='val' id='s-kanan'>--</div><div class='unit'>cm</div></div>";
  h += "</div></div>";

  // Kalibrasi Waktu
  h += "<div class='card'><div class='sec-title'>Kalibrasi Waktu</div>";
  h += "<span class='algo-badge'>&#8592; Left-Hand Rule: Kiri &#8594; Depan &#8594; Kanan &#8594; Balik</span>";

  h += "<div class='adj'><div class='adj-top'><span class='adj-name'>Delay Belok 90&deg;</span>";
  h += "<span><span class='adj-value' id='v-belok'>" + String(DELAY_BELOK) + "</span><span class='adj-unit'> ms</span></span></div>";
  h += "<input type='range' id='r-belok' min='100' max='1000' step='10' value='" + String(DELAY_BELOK) + "' oninput=\"updateVal('belok',this.value)\">";
  h += "<div class='adj-footer'><span class='adj-hint'>100 – 1000 ms</span><div class='pm-btns'>";
  h += "<button class='pm min' onclick=\"adjust('belok',-10)\">&#8722;</button>";
  h += "<button class='pm pls' onclick=\"adjust('belok',+10)\">&#43;</button></div></div></div>";

  h += "<div class='adj'><div class='adj-top'><span class='adj-name'>Delay Balik 180&deg;</span>";
  h += "<span><span class='adj-value' id='v-balik'>" + String(DELAY_BALIK) + "</span><span class='adj-unit'> ms</span></span></div>";
  h += "<input type='range' id='r-balik' min='200' max='2000' step='10' value='" + String(DELAY_BALIK) + "' oninput=\"updateVal('balik',this.value)\">";
  h += "<div class='adj-footer'><span class='adj-hint'>200 – 2000 ms</span><div class='pm-btns'>";
  h += "<button class='pm min' onclick=\"adjust('balik',-10)\">&#8722;</button>";
  h += "<button class='pm pls' onclick=\"adjust('balik',+10)\">&#43;</button></div></div></div>";

  h += "<div class='adj'><div class='adj-top'><span class='adj-name'>Jarak Aman</span>";
  h += "<span><span class='adj-value' id='v-jarak'>" + String(JARAK_AMAN) + "</span><span class='adj-unit'> cm</span></span></div>";
  h += "<input type='range' id='r-jarak' min='5' max='60' step='1' value='" + String(JARAK_AMAN) + "' oninput=\"updateVal('jarak',this.value)\">";
  h += "<div class='adj-footer'><span class='adj-hint'>5 – 60 cm</span><div class='pm-btns'>";
  h += "<button class='pm min' onclick=\"adjust('jarak',-1)\">&#8722;</button>";
  h += "<button class='pm pls' onclick=\"adjust('jarak',+1)\">&#43;</button></div></div></div>";
  h += "</div>";

  // Kalibrasi Speed
  h += "<div class='card'><div class='sec-title'>Kalibrasi Speed Motor</div>";

  h += "<div class='adj'><div class='adj-top'><span class='adj-name'>Speed Maju</span>";
  h += "<span><span class='adj-value spd' id='v-spdm'>" + String(SPEED_MAJU) + "</span>";
  h += "<span class='adj-unit'> /255</span><span class='speed-pct' id='pct-spdm'>" + String((int)(SPEED_MAJU/255.0*100)) + "%</span></span></div>";
  h += "<input type='range' class='spd-range' id='r-spdm' min='50' max='255' step='5' value='" + String(SPEED_MAJU) + "' oninput=\"updateVal('spdm',this.value)\">";
  h += "<div class='adj-footer'><span class='adj-hint'>50 – 255</span><div class='pm-btns'>";
  h += "<button class='pm min' onclick=\"adjust('spdm',-5)\">&#8722;</button>";
  h += "<button class='pm pls spd' onclick=\"adjust('spdm',+5)\">&#43;</button></div></div></div>";

  h += "<div class='adj'><div class='adj-top'><span class='adj-name'>Speed Belok</span>";
  h += "<span><span class='adj-value spd' id='v-spdb'>" + String(SPEED_BELOK) + "</span>";
  h += "<span class='adj-unit'> /255</span><span class='speed-pct' id='pct-spdb'>" + String((int)(SPEED_BELOK/255.0*100)) + "%</span></span></div>";
  h += "<input type='range' class='spd-range' id='r-spdb' min='50' max='255' step='5' value='" + String(SPEED_BELOK) + "' oninput=\"updateVal('spdb',this.value)\">";
  h += "<div class='adj-footer'><span class='adj-hint'>50 – 255</span><div class='pm-btns'>";
  h += "<button class='pm min' onclick=\"adjust('spdb',-5)\">&#8722;</button>";
  h += "<button class='pm pls spd' onclick=\"adjust('spdb',+5)\">&#43;</button></div></div></div>";
  h += "</div>";

  // Kontrol
  h += "<div class='card'><div class='sec-title'>Kontrol</div>";
  h += "<div class='btn-grid'>";
  h += "<button class='btn btn-test' onclick=\"kirim('/tes')\">&#128260; Tes Belok</button>";
  h += "<button class='btn btn-save' onclick=\"kirim('/simpan')\">&#128190; Simpan</button>";
  h += "<button class='btn btn-go'   onclick=\"kirim('/mulai')\">&#9654; Mulai</button>";
  h += "<button class='btn btn-stop' onclick=\"kirim('/stop')\">&#9209; Stop</button>";
  h += "</div><div class='log' id='log'>Siap...</div></div>";

  h += "<script>";
  h += "function updateVal(p,v){v=parseInt(v);document.getElementById('v-'+p).textContent=v;";
  h += "if(p==='spdm'||p==='spdb'){document.getElementById('pct-'+p).textContent=Math.round(v/255*100)+'%';}";
  h += "fetch('/set?param='+p+'&val='+v).then(r=>r.text()).then(t=>addLog(t)).catch(()=>{})}";
  h += "function adjust(p,d){var s=document.getElementById('r-'+p);var v=Math.max(parseInt(s.min),Math.min(parseInt(s.max),parseInt(s.value)+d));s.value=v;updateVal(p,v);}";
  h += "function kirim(u){fetch(u).then(r=>r.text()).then(t=>addLog(t)).catch(()=>addLog('Gagal...'))}";
  h += "function addLog(m){var e=document.getElementById('log');e.innerHTML='> '+m+'<br>'+e.innerHTML;}";
  h += "function updateSensor(){fetch('/sensor').then(r=>r.json()).then(d=>{";
  h += "document.getElementById('s-kiri').textContent=d.kiri;";
  h += "document.getElementById('s-depan').textContent=d.depan;";
  h += "document.getElementById('s-kanan').textContent=d.kanan;";
  h += "var j=parseInt(document.getElementById('v-jarak').textContent);";
  h += "['kiri','depan','kanan'].forEach(function(k){document.getElementById('s-'+k).style.color=d[k]<j?'#E24B4A':'#1D9E75';});";
  h += "}).catch(()=>{})}";
  h += "function updateMode(){fetch('/mode').then(r=>r.text()).then(t=>{";
  h += "var b=document.getElementById('modebadge');b.textContent=t;";
  h += "b.style.background=t==='JALAN'?'rgba(255,255,255,0.4)':'rgba(255,255,255,0.2)';";
  h += "}).catch(()=>{})}";
  h += "setInterval(updateSensor,1000);setInterval(updateMode,2000);updateSensor();";
  h += "</script></body></html>";
  return h;
}

// ── HANDLER ──
void handleRoot()   { server.send(200, "text/html", halamanWeb()); }

void handleSensor() {
  long d  = ukurJarak(TRIG_DEPAN, ECHO_DEPAN);
  long ka = ukurJarak(TRIG_KANAN, ECHO_KANAN);
  long ki = ukurJarak(TRIG_KIRI,  ECHO_KIRI);
  server.send(200, "application/json",
    "{\"depan\":" + String(d) + ",\"kanan\":" + String(ka) + ",\"kiri\":" + String(ki) + "}");
}

void handleSet() {
  if (server.hasArg("param") && server.hasArg("val")) {
    String param = server.arg("param");
    int val = server.arg("val").toInt();
    if      (param == "belok") { DELAY_BELOK = val; server.send(200, "text/plain", "Belok: " + String(val) + "ms"); }
    else if (param == "balik") { DELAY_BALIK = val; server.send(200, "text/plain", "Balik: " + String(val) + "ms"); }
    else if (param == "jarak") { JARAK_AMAN  = val; server.send(200, "text/plain", "Jarak: " + String(val) + "cm"); }
    else if (param == "spdm")  { SPEED_MAJU  = val; server.send(200, "text/plain", "Speed maju: " + String(val) + " (" + String((int)(val/255.0*100)) + "%)"); }
    else if (param == "spdb")  { SPEED_BELOK = val; server.send(200, "text/plain", "Speed belok: " + String(val) + " (" + String((int)(val/255.0*100)) + "%)"); }
  }
}

void handleTes() {
  server.send(200, "text/plain", "Tes belok kiri " + String(DELAY_BELOK) + "ms @ " + String(SPEED_BELOK));
  berhenti(); delay(300);
  belokKiri(); delay(DELAY_BELOK);
  berhenti();
}

void handleSimpan() {
  simpanNilai();
  server.send(200, "text/plain",
    "Tersimpan! BELOK:" + String(DELAY_BELOK) +
    "ms BALIK:" + String(DELAY_BALIK) +
    "ms JARAK:" + String(JARAK_AMAN) +
    "cm SPD-M:" + String(SPEED_MAJU) +
    " SPD-B:" + String(SPEED_BELOK));
}

void handleMulai() {
  simpanNilai();
  modeJalan = true;
  server.send(200, "text/plain", "Robot mulai! LHR aktif.");
}

void handleStop() {
  modeJalan = false;
  berhenti();
  server.send(200, "text/plain", "Robot berhenti.");
}

void handleMode() {
  server.send(200, "text/plain", modeJalan ? "JALAN" : "KALIBRASI");
}

// ── MAZE SOLVER — LEFT HAND RULE ──
void solveMaze(long depan, long kanan, long kiri) {
  bool jalanDepan = depan > JARAK_AMAN;
  bool jalanKanan = kanan > JARAK_AMAN;
  bool jalanKiri  = kiri  > JARAK_AMAN;

  if (jalanKiri) {
    berhenti(); delay(150);
    belokKiri(); delay(DELAY_BELOK);
    berhenti(); delay(150);
    maju(); delay(DELAY_MAJU);

  } else if (jalanDepan) {
    maju();
    delay(200);

  } else if (jalanKanan) {
    berhenti(); delay(150);
    belokKanan(); delay(DELAY_BELOK);
    berhenti(); delay(150);
    maju(); delay(DELAY_MAJU);

  } else {
    berhenti(); delay(150);
    belokKanan(); delay(DELAY_BALIK);
    berhenti(); delay(150);
  }
}

// ── SETUP ──
void setup() {
  Serial.begin(115200);
  EEPROM.begin(32);
  muatNilai();

  pinMode(TRIG_DEPAN, OUTPUT); pinMode(ECHO_DEPAN, INPUT);
  pinMode(TRIG_KIRI,  OUTPUT); pinMode(ECHO_KIRI,  INPUT);
  pinMode(TRIG_KANAN, OUTPUT); pinMode(ECHO_KANAN, INPUT);

  ledcAttach(DR1, PWM_FREQ, PWM_RES);
  ledcAttach(DR2, PWM_FREQ, PWM_RES);
  ledcAttach(DR3, PWM_FREQ, PWM_RES);
  ledcAttach(DR4, PWM_FREQ, PWM_RES);
  berhenti();

  WiFi.softAP(AP_SSID, AP_PASS);
  Serial.println("WiFi: MazeRobot | IP: 192.168.4.1");

  server.on("/",       handleRoot);
  server.on("/sensor", handleSensor);
  server.on("/set",    handleSet);
  server.on("/tes",    handleTes);
  server.on("/simpan", handleSimpan);
  server.on("/mulai",  handleMulai);
  server.on("/stop",   handleStop);
  server.on("/mode",   handleMode);
  server.begin();
  Serial.println("Web server aktif!");
}

// ── LOOP ──
void loop() {
  server.handleClient();
  if (!modeJalan) return;

  long depan = ukurJarak(TRIG_DEPAN, ECHO_DEPAN);
  long kanan  = ukurJarak(TRIG_KANAN, ECHO_KANAN);
  long kiri   = ukurJarak(TRIG_KIRI,  ECHO_KIRI);

  if (depan < JARAK_STOP) {
    berhenti(); delay(150);
    mundur(); delay(400);
    berhenti(); delay(150);
    return;
  }

  solveMaze(depan, kanan, kiri);
  delay(50);
}

/**
 * EYEON — MCU 2: BRAMHASTRA 38-Pin ESP32 Sorter Controller & Web Dashboard
 * Hardware Hackathon 4.0 (Team 77 / PCB Cupid — rithishr4)
 *
 * EXACT PINOUT VERIFIED FROM pcb/bramahastra.kicad_pcb:
 *   - J1 Pin  7 -> GPIO32 : LED_SIG   (via R1 220R -> J7 LED +/-)
 *   - J1 Pin  9 -> GPIO25 : STEP_STEP (J3 Pin 7 -> A4988 STEP)
 *   - J1 Pin 10 -> GPIO26 : STEP_DIR  (J3 Pin 8 -> A4988 DIR)
 *   - J1 Pin 11 -> GPIO27 : STEP_EN   (J3 Pin 1 -> A4988 EN, active LOW)
 *   - J2 Pin  8 -> GPIO16 : ESP_RX2   (J13 jumper -> J11 Pin 2 CAM_U0T)
 *   - J2 Pin  9 -> GPIO17 : ESP_TX2   (J12 jumper -> J11 Pin 3 CAM_U0R)
 *   - J2 Pin 14 -> GPIO21 : I2C_SDA   (J6 Pin 4 -> ESP32-CAM SDA)
 *   - J2 Pin 17 -> GPIO22 : I2C_SCL   (J6 Pin 3 -> ESP32-CAM SCL)
 *   - J2 Pin 18 -> GPIO23 : BUZZ_SIG  (J8 Pin 1 -> Buzzer +)
 *
 *   A4988 Driver Notes:
 *     - J3 Pins 5 & 6 (RST and SLP) are bridged on the BRAMHASTRA PCB.
 *     - J4 Pin 1 = +12V (from J9 Phoenix), Pin 7 = +3V3 logic, Pins 2 & 8 = GND.
 *     - J5 outputs: 1A, 1B, 2A, 2B -> NEMA 17 stepper coils.
 *
 *   Flashing Note:
 *     - Pull jumpers J12 and J13 before flashing if ESP32-CAM is connected.
 *
 * Benchtop note:
 *   Generated directly from the BRAMHASTRA PCB netlist and Edge Impulse class
 *   labels ("ball", "cube", "pyramid"). Tune STEP_DELAY_US and MICROSTEPS for
 *   your specific A4988 MS1–MS3 jumper setting and tri-arm inertia.
 */

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Preferences.h>

// ---------------------------------------------------------------------------
// Hardware Pin Map (from bramahastra.kicad_pcb)
// ---------------------------------------------------------------------------
static const int PIN_STEP     = 25;  // J1 Pin 9  -> A4988 STEP
static const int PIN_DIR      = 26;  // J1 Pin 10 -> A4988 DIR
static const int PIN_EN       = 27;  // J1 Pin 11 -> A4988 EN (LOW = enabled)
static const int PIN_I2C_SDA  = 21;  // J2 Pin 14 -> J6 Pin 4
static const int PIN_I2C_SCL  = 22;  // J2 Pin 17 -> J6 Pin 3
static const int PIN_UART_RX2 = 16;  // J2 Pin 8  -> J13 -> J11 Pin 2
static const int PIN_UART_TX2 = 17;  // J2 Pin 9  -> J12 -> J11 Pin 3
static const int PIN_LED      = 32;  // J1 Pin 7  -> R1 (220R) -> J7
static const int PIN_BUZZER   = 23;  // J2 Pin 18 -> J8

// ---------------------------------------------------------------------------
// Stepper / Tri-Arm Sorter Configuration
// ---------------------------------------------------------------------------
static const int STEPS_PER_REV = 200;     // Standard 1.8 deg NEMA 17
static const int MICROSTEPS    = 1;       // Match A4988 MS1-MS3 setting (1/2/4/8/16)
static const int TOTAL_STEPS   = STEPS_PER_REV * MICROSTEPS;
static const int STEP_DELAY_US = 1400;    // Pulse half-period (increase for torque)

// 3 buckets equally spaced around tri_arm_seg_holder (0 deg, 120 deg, 240 deg)
enum ShapeId : uint8_t {
    SHAPE_BALL    = 0,
    SHAPE_CUBE    = 1,
    SHAPE_PYRAMID = 2,
    SHAPE_COUNT   = 3
};

static const char *SHAPE_NAMES[SHAPE_COUNT] = { "ball", "cube", "pyramid" };
static const int BUCKET_STEP_POS[SHAPE_COUNT] = {
    0,
    TOTAL_STEPS / 3,
    (TOTAL_STEPS * 2) / 3
};

// ---------------------------------------------------------------------------
// Inter-MCU Link Configuration
// ---------------------------------------------------------------------------
static const uint8_t I2C_SLAVE_ADDR = 0x42;

// Wi-Fi AP fallback (also tries STA if credentials are set)
static const char *WIFI_STA_SSID = "";
static const char *WIFI_STA_PASS = "";
static const char *WIFI_AP_SSID  = "EYEON-Sorter";
static const char *WIFI_AP_PASS  = "eyeon1234";

// ---------------------------------------------------------------------------
// Runtime State & Persistent Storage
// ---------------------------------------------------------------------------
WebServer server(80);
Preferences prefs;

volatile bool pending_i2c_event = false;
volatile uint8_t pending_class_id = 0;
volatile uint8_t pending_conf_pct = 0;

uint32_t counts[SHAPE_COUNT] = { 0, 0, 0 };
uint32_t limits[SHAPE_COUNT] = { 10, 10, 10 }; // Default batch cap: 10 per shape
bool limit_reached[SHAPE_COUNT] = { false, false, false };
bool alert_active = false;
bool alert_silenced = false;

int current_step_pos = 0;
uint8_t last_shape = 0;
uint8_t last_conf = 0;
String last_source = "none";
unsigned long last_blink_ms = 0;
bool alert_phase = false;
String uart_buf = "";

// ---------------------------------------------------------------------------
// Stepper Control (Shortest-Path Rotary Positioning)
// ---------------------------------------------------------------------------
static void step_pulse(int delay_us) {
    digitalWrite(PIN_STEP, HIGH);
    delayMicroseconds(delay_us);
    digitalWrite(PIN_STEP, LOW);
    delayMicroseconds(delay_us);
}

static void move_to_bucket(uint8_t shape_id) {
    if (shape_id >= SHAPE_COUNT) return;
    int target = BUCKET_STEP_POS[shape_id];
    int diff = target - current_step_pos;

    // Shortest angular path around the 360-degree circle
    if (diff > TOTAL_STEPS / 2)  diff -= TOTAL_STEPS;
    if (diff < -TOTAL_STEPS / 2) diff += TOTAL_STEPS;

    if (diff == 0) return;

    digitalWrite(PIN_EN, LOW);  // Enable A4988
    digitalWrite(PIN_DIR, diff > 0 ? HIGH : LOW);
    int steps = abs(diff);

    // Gentle accel/decel ramp at start & end of motion
    for (int i = 0; i < steps; i++) {
        int d = STEP_DELAY_US;
        if (i < 12) d += (12 - i) * 180;
        else if (steps - i < 12) d += (12 - (steps - i)) * 180;
        step_pulse(d);
    }

    current_step_pos = target;
    // Keep driver enabled briefly to settle part into cup
    delay(80);
}

// ---------------------------------------------------------------------------
// Persistence Helpers (NVS)
// ---------------------------------------------------------------------------
static void save_state() {
    prefs.putUInt("c0", counts[0]);
    prefs.putUInt("c1", counts[1]);
    prefs.putUInt("c2", counts[2]);
    prefs.putUInt("l0", limits[0]);
    prefs.putUInt("l1", limits[1]);
    prefs.putUInt("l2", limits[2]);
}

static void load_state() {
    counts[0] = prefs.getUInt("c0", 0);
    counts[1] = prefs.getUInt("c1", 0);
    counts[2] = prefs.getUInt("c2", 0);
    limits[0] = prefs.getUInt("l0", 10);
    limits[1] = prefs.getUInt("l1", 10);
    limits[2] = prefs.getUInt("l2", 10);
    for (int i = 0; i < SHAPE_COUNT; i++) {
        limit_reached[i] = (limits[i] > 0 && counts[i] >= limits[i]);
    }
    alert_active = limit_reached[0] || limit_reached[1] || limit_reached[2];
}

// ---------------------------------------------------------------------------
// Alert Helpers (LED on GPIO32, Buzzer on GPIO23)
// ---------------------------------------------------------------------------
static void chime_sorted() {
    digitalWrite(PIN_LED, HIGH);
    digitalWrite(PIN_BUZZER, HIGH);
    delay(55);
    digitalWrite(PIN_BUZZER, LOW);
    digitalWrite(PIN_LED, LOW);
}

static void update_alert_outputs() {
    if (!alert_active) {
        digitalWrite(PIN_BUZZER, LOW);
        digitalWrite(PIN_LED, LOW);
        return;
    }

    unsigned long now = millis();
    if (now - last_blink_ms >= 350) {
        last_blink_ms = now;
        alert_phase = !alert_phase;
        digitalWrite(PIN_LED, alert_phase ? HIGH : LOW);
        digitalWrite(PIN_BUZZER, (!alert_silenced && alert_phase) ? HIGH : LOW);
    }
}

// ---------------------------------------------------------------------------
// Core Sorting Logic
// ---------------------------------------------------------------------------
static void process_sorted_item(uint8_t class_id, uint8_t conf_pct, const char *src) {
    if (class_id >= SHAPE_COUNT) return;

    last_shape = class_id;
    last_conf = conf_pct;
    last_source = src;

    Serial.printf("[SORT] %s (conf=%u%%, src=%s)\n", SHAPE_NAMES[class_id], conf_pct, src);

    move_to_bucket(class_id);
    counts[class_id]++;

    if (limits[class_id] > 0 && counts[class_id] >= limits[class_id]) {
        limit_reached[class_id] = true;
        alert_active = true;
        alert_silenced = false;
        Serial.printf("[ALERT] Batch limit reached for '%s' (%lu / %lu)!\n",
                      SHAPE_NAMES[class_id],
                      (unsigned long)counts[class_id],
                      (unsigned long)limits[class_id]);
    } else {
        chime_sorted();
    }

    save_state();
}

// ---------------------------------------------------------------------------
// I2C Slave Callback (from ESP32-CAM -> BRAMHASTRA J6)
//   Expected 3 bytes: [class_id, confidence_pct, class_id ^ conf ^ 0xA5]
// ---------------------------------------------------------------------------
static void on_i2c_receive(int num_bytes) {
    if (num_bytes < 3) {
        while (Wire.available()) Wire.read();
        return;
    }
    uint8_t cid = Wire.read();
    uint8_t conf = Wire.read();
    uint8_t chk = Wire.read();
    while (Wire.available()) Wire.read();

    if (((cid ^ conf ^ 0xA5) & 0xFF) == chk && cid < SHAPE_COUNT) {
        pending_class_id = cid;
        pending_conf_pct = conf;
        pending_i2c_event = true;
    }
}

// Optional UART2 Receiver (from ESP32-CAM -> BRAMHASTRA J11/J12/J13)
static void poll_uart2() {
    while (Serial2.available()) {
        char c = (char)Serial2.read();
        if (c == '\n') {
            uart_buf.trim();
            if (uart_buf.startsWith("SORT:")) {
                String payload = uart_buf.substring(5);
                int comma = payload.indexOf(',');
                String label = comma >= 0 ? payload.substring(0, comma) : payload;
                uint8_t conf = comma >= 0 ? (uint8_t)payload.substring(comma + 1).toInt() : 90;
                for (uint8_t i = 0; i < SHAPE_COUNT; i++) {
                    if (label.equalsIgnoreCase(SHAPE_NAMES[i])) {
                        process_sorted_item(i, conf, "UART2");
                        break;
                    }
                }
            }
            uart_buf = "";
        } else if (uart_buf.length() < 64) {
            uart_buf += c;
        }
    }
}

// ---------------------------------------------------------------------------
// Embedded Web Dashboard HTML
// ---------------------------------------------------------------------------
static const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>EYEON — Smart Sorting Dashboard</title>
<style>
  :root{--bg:#0f172a;--card:#1e293b;--line:#334155;--text:#f8fafc;--muted:#94a3b8;--ok:#34d399;--warn:#f87171;--accent:#38bdf8;}
  *{box-sizing:border-box;font-family:system-ui,-apple-system,Segoe UI,Roboto,sans-serif;}
  body{margin:0;background:var(--bg);color:var(--text);padding:18px;}
  .wrap{max-width:860px;margin:0 auto;}
  h1{margin:0 0 4px;font-size:1.5rem;letter-spacing:.5px;}
  .sub{color:var(--muted);font-size:.88rem;margin-bottom:16px;}
  .alert{display:none;background:#450a0a;border:1px solid var(--warn);color:#fecaca;padding:12px 14px;border-radius:10px;margin-bottom:14px;font-weight:600;}
  .grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(240px,1fr));gap:14px;}
  .card{background:var(--card);border:1px solid var(--line);border-radius:12px;padding:16px;}
  .card.hit{border-color:var(--warn);box-shadow:0 0 0 1px rgba(248,113,113,.35);}
  .title{display:flex;justify-content:space-between;align-items:center;font-weight:700;text-transform:uppercase;font-size:.9rem;color:var(--accent);}
  .badge{font-size:.72rem;padding:2px 8px;border-radius:99px;background:#064e3b;color:#6ee7b7;}
  .badge.full{background:#7f1d1d;color:#fecaca;}
  .big{font-size:2.1rem;font-weight:800;margin:10px 0 4px;}
  .big span{font-size:1rem;color:var(--muted);font-weight:500;}
  .bar{height:8px;background:#0f172a;border-radius:99px;overflow:hidden;margin:8px 0 12px;}
  .fill{height:100%;background:var(--ok);width:0%;transition:width .25s;}
  .fill.full{background:var(--warn);}
  label{font-size:.78rem;color:var(--muted);display:block;margin-bottom:4px;}
  input[type=number]{width:100%;background:#0f172a;border:1px solid var(--line);color:var(--text);padding:8px 10px;border-radius:8px;font-size:.95rem;}
  .row{display:flex;flex-wrap:wrap;gap:8px;margin-top:14px;}
  button{background:#0284c7;color:#fff;border:none;padding:9px 14px;border-radius:8px;font-weight:600;cursor:pointer;font-size:.85rem;}
  button.sec{background:#334155;}
  button.dan{background:#b91c1c;}
  button:hover{filter:brightness(1.12);}
  .meta{margin-top:14px;color:var(--muted);font-size:.8rem;}
</style>
</head>
<body>
<div class="wrap">
  <h1>EYEON — Sorting &amp; Batch-Limit Dashboard</h1>
  <div class="sub">BRAMHASTRA ESP32-38P Controller · NEMA 17 + A4988 · Edge Impulse (ball / cube / pyramid)</div>
  <div id="alertBox" class="alert">⚠ Batch limit reached! Buzzer &amp; LED alert active. Reset or silence to resume.</div>
  <div class="grid" id="cards"></div>
  <div class="card" style="margin-top:14px;">
    <div class="title" style="margin-bottom:10px;">Operator Controls</div>
    <div class="grid">
      <div><label>Ball Limit (0 = unlimited)</label><input id="lim0" type="number" min="0" value="10"></div>
      <div><label>Cube Limit (0 = unlimited)</label><input id="lim1" type="number" min="0" value="10"></div>
      <div><label>Pyramid Limit (0 = unlimited)</label><input id="lim2" type="number" min="0" value="10"></div>
    </div>
    <div class="row">
      <button onclick="saveLimits()">Save Limits</button>
      <button class="sec" onclick="post('/api/silence')">Silence Alert</button>
      <button class="dan" onclick="post('/api/reset')">Reset Counts</button>
      <button class="sec" onclick="post('/api/sort?id=0')">Test: Ball</button>
      <button class="sec" onclick="post('/api/sort?id=1')">Test: Cube</button>
      <button class="sec" onclick="post('/api/sort?id=2')">Test: Pyramid</button>
    </div>
    <div class="meta" id="meta">Waiting for device...</div>
  </div>
</div>
<script>
const NAMES = ["ball","cube","pyramid"];
let inputsInit = false;
async function post(url){ await fetch(url,{method:'POST'}); refresh(); }
async function saveLimits(){
  const l0=document.getElementById('lim0').value||0;
  const l1=document.getElementById('lim1').value||0;
  const l2=document.getElementById('lim2').value||0;
  await fetch(`/api/limits?ball=${l0}&cube=${l1}&pyramid=${l2}`,{method:'POST'});
  refresh();
}
async function refresh(){
  try{
    const r = await fetch('/api/status');
    const d = await r.json();
    document.getElementById('alertBox').style.display = d.alert ? 'block' : 'none';
    const cards = document.getElementById('cards');
    cards.innerHTML = '';
    d.items.forEach((it,i)=>{
      const pct = it.limit > 0 ? Math.min(100, Math.round(it.count * 100 / it.limit)) : 0;
      const full = it.reached;
      cards.innerHTML += `<div class="card ${full?'hit':''}">
        <div class="title">${it.name}<span class="badge ${full?'full':''}">${full?'LIMIT HIT':'ACTIVE'}</span></div>
        <div class="big">${it.count} <span>/ ${it.limit>0?it.limit:'∞'}</span></div>
        <div class="bar"><div class="fill ${full?'full':''}" style="width:${pct}%"></div></div>
        <div style="font-size:.78rem;color:#94a3b8">${it.limit>0?pct+'% of target batch':'Unlimited mode'}</div>
      </div>`;
      if(!inputsInit) document.getElementById('lim'+i).value = it.limit;
    });
    inputsInit = true;
    document.getElementById('meta').textContent =
      `Last detected: ${d.last_shape} (${d.last_conf}% via ${d.last_source}) · Total sorted: ${d.total}`;
  }catch(e){
    document.getElementById('meta').textContent = 'Connection lost — retrying...';
  }
}
refresh();
setInterval(refresh, 1000);
</script>
</body>
</html>
)rawliteral";

// ---------------------------------------------------------------------------
// HTTP Route Handlers
// ---------------------------------------------------------------------------
static void handle_root() {
    server.send_P(200, "text/html", DASHBOARD_HTML);
}

static void handle_status() {
    uint32_t total = counts[0] + counts[1] + counts[2];
    String json = "{";
    json += "\"alert\":" + String(alert_active ? "true" : "false") + ",";
    json += "\"silenced\":" + String(alert_silenced ? "true" : "false") + ",";
    json += "\"total\":" + String(total) + ",";
    json += "\"last_shape\":\"" + String(SHAPE_NAMES[last_shape]) + "\",";
    json += "\"last_conf\":" + String(last_conf) + ",";
    json += "\"last_source\":\"" + last_source + "\",";
    json += "\"items\":[";
    for (int i = 0; i < SHAPE_COUNT; i++) {
        if (i) json += ",";
        json += "{\"name\":\"" + String(SHAPE_NAMES[i]) + "\",";
        json += "\"count\":" + String(counts[i]) + ",";
        json += "\"limit\":" + String(limits[i]) + ",";
        json += "\"reached\":" + String(limit_reached[i] ? "true" : "false") + "}";
    }
    json += "]}";
    server.send(200, "application/json", json);
}

static void handle_limits() {
    if (server.hasArg("ball"))    limits[SHAPE_BALL]    = (uint32_t)max(0L, server.arg("ball").toInt());
    if (server.hasArg("cube"))    limits[SHAPE_CUBE]    = (uint32_t)max(0L, server.arg("cube").toInt());
    if (server.hasArg("pyramid")) limits[SHAPE_PYRAMID] = (uint32_t)max(0L, server.arg("pyramid").toInt());

    bool any = false;
    for (int i = 0; i < SHAPE_COUNT; i++) {
        limit_reached[i] = (limits[i] > 0 && counts[i] >= limits[i]);
        any |= limit_reached[i];
    }
    alert_active = any;
    save_state();
    server.send(200, "application/json", "{\"ok\":true}");
}

static void handle_reset() {
    for (int i = 0; i < SHAPE_COUNT; i++) {
        counts[i] = 0;
        limit_reached[i] = false;
    }
    alert_active = false;
    alert_silenced = false;
    digitalWrite(PIN_BUZZER, LOW);
    digitalWrite(PIN_LED, LOW);
    save_state();
    server.send(200, "application/json", "{\"ok\":true}");
}

static void handle_silence() {
    alert_silenced = true;
    digitalWrite(PIN_BUZZER, LOW);
    server.send(200, "application/json", "{\"ok\":true}");
}

static void handle_sort_test() {
    int id = server.hasArg("id") ? server.arg("id").toInt() : 0;
    if (id >= 0 && id < SHAPE_COUNT) {
        process_sorted_item((uint8_t)id, 100, "WEB_TEST");
    }
    server.send(200, "application/json", "{\"ok\":true}");
}

// ---------------------------------------------------------------------------
// Arduino Setup & Loop
// ---------------------------------------------------------------------------
void setup() {
    Serial.begin(115200);
    delay(200);
    Serial.println("\n=== EYEON MCU 2: BRAMHASTRA ESP32-38P Controller ===");

    pinMode(PIN_STEP, OUTPUT);
    pinMode(PIN_DIR, OUTPUT);
    pinMode(PIN_EN, OUTPUT);
    pinMode(PIN_LED, OUTPUT);
    pinMode(PIN_BUZZER, OUTPUT);

    digitalWrite(PIN_STEP, LOW);
    digitalWrite(PIN_DIR, LOW);
    digitalWrite(PIN_EN, LOW);    // Enable A4988 driver
    digitalWrite(PIN_LED, LOW);
    digitalWrite(PIN_BUZZER, LOW);

    prefs.begin("eyeon", false);
    load_state();

    // Primary inter-MCU link: I2C Slave on J6 (GPIO21 SDA, GPIO22 SCL)
    Wire.begin(I2C_SLAVE_ADDR, PIN_I2C_SDA, PIN_I2C_SCL, 100000);
    Wire.onReceive(on_i2c_receive);
    Serial.printf("I2C Slave listening at 0x%02X (SDA=%d, SCL=%d)\n",
                  I2C_SLAVE_ADDR, PIN_I2C_SDA, PIN_I2C_SCL);

    // Optional secondary inter-MCU link: UART2 on J11/J12/J13 (GPIO16 RX, GPIO17 TX)
    Serial2.begin(115200, SERIAL_8N1, PIN_UART_RX2, PIN_UART_TX2);

    // Wi-Fi STA (if configured) with automatic SoftAP fallback
    if (strlen(WIFI_STA_SSID) > 0) {
        WiFi.mode(WIFI_STA);
        WiFi.begin(WIFI_STA_SSID, WIFI_STA_PASS);
        unsigned long t0 = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - t0 < 8000) delay(250);
    }
    if (WiFi.status() != WL_CONNECTED) {
        WiFi.mode(WIFI_AP);
        WiFi.softAP(WIFI_AP_SSID, WIFI_AP_PASS);
        Serial.printf("AP Mode: SSID=%s  PASS=%s  URL=http://%s\n",
                      WIFI_AP_SSID, WIFI_AP_PASS, WiFi.softAPIP().toString().c_str());
    } else {
        Serial.printf("STA Connected! Dashboard URL: http://%s\n",
                      WiFi.localIP().toString().c_str());
    }

    // Register HTTP routes
    server.on("/", handle_root);
    server.on("/api/status", HTTP_GET, handle_status);
    server.on("/api/limits", HTTP_POST, handle_limits);
    server.on("/api/reset", HTTP_POST, handle_reset);
    server.on("/api/silence", HTTP_POST, handle_silence);
    server.on("/api/sort", HTTP_POST, handle_sort_test);
    server.begin();
    Serial.println("[OK] Web dashboard started on port 80.");
}

void loop() {
    server.handleClient();

    if (pending_i2c_event) {
        noInterrupts();
        uint8_t cid = pending_class_id;
        uint8_t conf = pending_conf_pct;
        pending_i2c_event = false;
        interrupts();
        process_sorted_item(cid, conf, "I2C");
    }

    poll_uart2();
    update_alert_outputs();
}

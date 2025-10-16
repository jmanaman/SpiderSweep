// Spider_Controller_ContinuousBurst - PlatformIO version
// ESP32-C3 Mini + SG90 + 2 LEDs
// AP-mode UI, smooth sine-wave sweep bursts on a timer.

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <math.h>

// ==== Pins (adjust if needed) ====
// Note: On ESP32-C3 Mini, GPIO4/5/6 are safe. If servo jitters on 3, try 4.
#define SERVO_PIN 3
#define LED1_PIN  5
#define LED2_PIN  6

// ==== Motion Tunables ====
const int CENTER_DEG        = 90;   // mechanical neutral
const int AMP_DEG           = 30;   // ± swing angle
const int CYCLES_PER_BURST  = 2;    // full back-and-forth cycles per burst
const int WAVE_PERIOD_MS    = 1000; // one full back+forth sine period (ms)

// ==== LED Blink Tunables (non-blocking) ====
const int LED_BLINK_INTERVAL_MS = 120;
const int LED_BLINK_TIMES       = 2; // start/end burst blinks

// ==== Wi-Fi AP Credentials ====
const char* ssid     = "Spider-Control";
const char* password = "spookytime";

// ==== Globals ====
Servo spiderServo;
WebServer server(80);

bool isRunning = false;
int  delayTime = 5000;                // ms between bursts (UI slider)
unsigned long lastBurstEnded = 0;     // last time a burst finished

// Burst state
bool          inBurst      = false;
unsigned long burstStart   = 0;

// LED blink state (non-blocking)
bool          ledBlinking   = false;
bool          ledState      = false;
int           ledStepsLeft  = 0;      // ON/OFF toggles remaining
unsigned long ledNextToggle = 0;

// ==== HTML UI ====
String htmlPage() {
  String s = R"rawliteral(
<!DOCTYPE html><html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
  body{background:#111;color:#0f0;font-family:Arial,Helvetica,sans-serif;text-align:center;margin:0;padding:24px;}
  input[type=range]{width:80%;}
  button{background:#222;color:#0f0;border:1px solid #0f0;padding:10px 20px;margin:10px;border-radius:6px;}
  h2{color:#0f0;margin-top:8px;}
</style>
</head>
<body>
  <h2>Spider Controller</h2>
  <p>Sweep Delay: <span id="val">5</span>s</p>
  <input type="range" id="slider" min="2" max="30" value="5" oninput="val.innerText=this.value;sendDelay(this.value)">
  <br>
  <button onclick="toggleRun()">Start / Stop</button>
  <button onclick="fetch('/move')">Test Move</button>
<script>
  function sendDelay(v){ fetch('/delay?val='+v); }
  function toggleRun(){ fetch('/toggle'); }
</script>
</body></html>
)rawliteral";
  return s;
}

// ==== LED control (non-blocking) ====
void setLEDs(bool on) {
  digitalWrite(LED1_PIN, on ? HIGH : LOW);
  digitalWrite(LED2_PIN, on ? HIGH : LOW);
}

void startLEDBlink(int times) {
  ledBlinking  = true;
  ledState     = false;
  ledStepsLeft = times * 2;               // ON+OFF per blink
  ledNextToggle = millis();               // toggle immediately
}

void serviceLEDBlink() {
  if (!ledBlinking) return;
  unsigned long now = millis();
  if ((long)(now - ledNextToggle) >= 0) {
    ledState = !ledState;
    setLEDs(ledState);
    ledStepsLeft--;
    ledNextToggle = now + LED_BLINK_INTERVAL_MS;
    if (ledStepsLeft <= 0) {
      ledBlinking = false;
      setLEDs(false);
    }
  }
}

// ==== Burst control ====
void startBurst() {
  inBurst    = true;
  burstStart = millis();
  startLEDBlink(LED_BLINK_TIMES);        // blink at start
}

void endBurst() {
  inBurst = false;
  lastBurstEnded = millis();
  spiderServo.write(CENTER_DEG);         // park at center
  startLEDBlink(LED_BLINK_TIMES);        // blink at end
}

// Smooth sine-wave update during a burst
void serviceBurstMotion() {
  if (!inBurst) return;
  unsigned long now = millis();
  unsigned long elapsed = now - burstStart;

  // End condition for the burst
  const unsigned long burstDuration = (unsigned long)CYCLES_PER_BURST * (unsigned long)WAVE_PERIOD_MS;
  if (elapsed >= burstDuration) {
    endBurst();
    return;
  }

  // Continuous sine motion: one period = full back-and-forth
  float phase = (float)(elapsed % WAVE_PERIOD_MS) / (float)WAVE_PERIOD_MS; // 0..1
  float angle = (float)AMP_DEG * sinf(phase * 2.0f * PI);                  // -AMP..+AMP
  int target = CENTER_DEG + (int)roundf(angle);
  target = constrain(target, 0, 180);
  spiderServo.write(target);
}

// ==== Web handlers ====
void handleRoot()   { server.send(200, "text/html", htmlPage()); }
void handleToggle() { isRunning = !isRunning; server.send(200, "text/plain", isRunning ? "Running" : "Stopped"); }
void handleDelay()  {
  if (server.hasArg("val")) delayTime = server.arg("val").toInt() * 1000;
  server.send(200, "text/plain", "OK");
}
void handleMove()   { if (!inBurst) startBurst(); server.send(200, "text/plain", "Burst"); }

// ==== Setup / Loop ====
void setup() {
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  setLEDs(false);

  // SG90 likes 50 Hz; ESP32Servo does sensible defaults, but we can be explicit:
  spiderServo.setPeriodHertz(50);
  spiderServo.attach(SERVO_PIN, 500, 2400);
  spiderServo.write(CENTER_DEG);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid, password);

  server.on("/",        handleRoot);
  server.on("/toggle",  handleToggle);
  server.on("/delay",   handleDelay);
  server.on("/move",    handleMove);
  server.begin();
}

void loop() {
  server.handleClient();

  // Start bursts on the chosen interval when running
  if (isRunning && !inBurst) {
    if (millis() - lastBurstEnded >= (unsigned long)delayTime) {
      startBurst();
    }
  }

  // Service motion + LED blinks without blocking
  serviceBurstMotion();
  serviceLEDBlink();
}
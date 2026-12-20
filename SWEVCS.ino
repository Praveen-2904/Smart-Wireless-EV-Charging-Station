#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_INA219.h>
#include <LiquidCrystal_I2C.h>

// ---------------- WIFI ----------------
const char* ssid = "iQOO Z9 Lite 5G";
const char* password = "87654321";

WebServer server(80);

// ---------------- SENSORS ----------------
Adafruit_INA219 ina219;
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Sensor values
float voltage = 0;
float current = 0;
float power   = 0;

// ---------------- WIFI CONNECT ----------------
void connectWiFi() {
  Serial.println("Connecting to WiFi...");
  
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(1000);

  WiFi.begin(ssid, password);

  int timeout = 0;
  while (WiFi.status() != WL_CONNECTED && timeout < 30) {
    delay(500);
    Serial.print(".");
    timeout++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ Connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("IP Address:");
    lcd.setCursor(0, 1);
    lcd.print(WiFi.localIP());
    delay(3000);
    lcd.clear();
  } else {
    Serial.println("\n❌ Failed to connect");
    Serial.println(WiFi.status());
  }
}

// ---------------- SENSOR UPDATE ----------------
void updateSensor() {
  voltage = ina219.getBusVoltage_V();
  current = ina219.getCurrent_mA() / 1000.0;
  power   = voltage * current;
}

// ---------------- LCD UPDATE ----------------
void updateLCD() {
  lcd.setCursor(0, 0);
  lcd.print("V:");
  lcd.print(voltage, 2);
  lcd.print(" I:");
  lcd.print(current, 2);
  lcd.print("   ");

  lcd.setCursor(0, 1);
  lcd.print("P:");
  lcd.print(power, 2);
  lcd.print(" W   ");
}

// ---------------- WEB PAGE ----------------
void handleRoot() {
  String page = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<title>Power Monitor</title>
<style>
body { font-family:Arial; background:#111827; color:white; text-align:center; }
.card { background:#374151; padding:20px; margin:10px; border-radius:15px; display:inline-block; width:200px; }
.value { font-size:2em; color:#facc15; }
</style>
</head>
<body>
<h1>Power Monitor</h1>
<div class="card">
Voltage
<div class="value" id="v">--</div>
</div>
<div class="card">
Current
<div class="value" id="c">--</div>
</div>
<div class="card">
Power
<div class="value" id="p">--</div>
</div>

<script>
function updateValues(){
 fetch("/data")
 .then(r=>r.json())
 .then(d=>{
   document.getElementById("v").innerHTML = d.voltage.toFixed(2)+" V";
   document.getElementById("c").innerHTML = d.current.toFixed(2)+" A";
   document.getElementById("p").innerHTML = d.power.toFixed(2)+" W";
 });
}
setInterval(updateValues,1000);
</script>
</body>
</html>
)rawliteral";

  server.send(200, "text/html", page);
}

// ---------------- JSON DATA ----------------
void handleData() {
  updateSensor();

  String json = "{";
  json += "\"voltage\":" + String(voltage) + ",";
  json += "\"current\":" + String(current) + ",";
  json += "\"power\":" + String(power);
  json += "}";

  server.send(200, "application/json", json);
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);

  Wire.begin(21, 22);

  if (!ina219.begin()) {
    Serial.println("INA219 not found");
    while (1);
  }

  lcd.init();
  lcd.backlight();
  lcd.print("Connecting WiFi...");
  delay(1000);

  connectWiFi();

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();

  Serial.println("System Ready");
}

// ---------------- LOOP ----------------
void loop() {

  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  static unsigned long lastUpdate = 0;

  if (millis() - lastUpdate > 1000) {
    lastUpdate = millis();
    updateSensor();
    updateLCD();
  }

  server.handleClient();
}

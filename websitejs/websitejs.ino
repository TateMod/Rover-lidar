#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <time.h>
#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

#define CE_PIN 2
#define CSN_PIN 21
#define SCK_PIN 47
#define MISO_PIN 48
#define MOSI_PIN 38

RF24 radio(CE_PIN, CSN_PIN);
uint8_t address[6] = "1Node";

#define RXD2 17  // ESP32 RX wired to STM32 TX
#define TXD2 18  // ESP32 TX wired to STM32 RX

float R_dist = 0;
float L_dist = 0;

int8_t leftPWM = 0;
int8_t rightPWM = 0;

float X = 0;
float Y = 0;
float theta = 0;

float ax = 0;
float ay = 0;
float az = 0;
float gx = 0;
float gy = 0;
float gz = 0;

// ===== WIFI =====
const char* ssid = "Manor Mesh";
const char* password = "2C@ts1D0g";

// ===== NTP =====
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 3600;   
const int   daylightOffset_sec = 0;

// ===== WEB =====
WebServer server(80);

// Format time
String getTimeString() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "Time not ready";
  }
  char buf[32];
  strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &timeinfo);
  return String(buf);
}
void sendSTMdata(int16_t left_pwm, int16_t right_pwm){
  
  uint8_t header = 0xAA;
  // Suppose val is an int16_t from -255 to 255
  uint8_t R_lo = (uint8_t)(right_pwm & 0xFF);         // bottom 8 bits
  uint8_t R_hi = (uint8_t)((right_pwm >> 8) & 0xFF);  // top 8 bits

  uint8_t L_lo = (uint8_t)(left_pwm & 0xFF);         // bottom 8 bits
  uint8_t L_hi = (uint8_t)((left_pwm >> 8) & 0xFF);  // top 8 bits

  // Using header 0xAA and 4 data bytes (L_lo, L_hi, R_lo, R_hi)
  uint8_t csum = (uint8_t)(header ^ L_lo ^ L_hi ^ R_lo ^ R_hi);

  uint8_t pkt[6] = { header, L_lo, L_hi, R_lo, R_hi, csum };
  Serial2.write(pkt, sizeof(pkt));
}

void reciveSTMdata() {
  // Non-blocking 46-byte packet check: 0xAB header + 11 floats (44 bytes) + 1 XOR checksum byte
  while (Serial2.available() > 0) {
    if (Serial2.peek() == 0x55) {
      if (Serial2.available() < 46) {
        return; // Wait for full 46-byte packet
      }

      uint8_t pkt[46];
      Serial2.readBytes(pkt, 46);

      uint8_t csum = 0;
      for (int i = 0; i < 45; i++) {
        csum ^= pkt[i];
      }
      if (csum != pkt[45]) {
        return; // Drop bad packet
      }

      memcpy(&R_dist, pkt + 1, 4);
      memcpy(&L_dist, pkt + 5, 4);
      memcpy(&X, pkt + 9, 4);
      memcpy(&Y, pkt + 13, 4);
      memcpy(&theta, pkt + 17, 4);

      memcpy(&ax, pkt + 21, 4);
      memcpy(&ay, pkt + 25, 4);
      memcpy(&az, pkt + 29, 4);
      memcpy(&gx, pkt + 33, 4);
      memcpy(&gy, pkt + 37, 4);
      memcpy(&gz, pkt + 41, 4);

      Serial.print("R: ");
      Serial.println(R_dist);
      Serial.print("L: ");
      Serial.println(L_dist);
      Serial.print("X: ");
      Serial.println(X);
      Serial.print("Y: ");
      Serial.println(Y);
      Serial.print("theta: ");
      Serial.println(theta);
      Serial.print("ax: ");
      Serial.print(ax);
      Serial.print(" ay: ");
      Serial.print(ay);
      Serial.print(" az: ");
      Serial.println(az);
      Serial.print("gx: ");
      Serial.print(gx);
      Serial.print(" gy: ");
      Serial.print(gy);
      Serial.print(" gz: ");
      Serial.println(gz);
      return;
    } else {
      Serial2.read(); // Flush junk bytes out of alignment
    }
  }
}

// Root page
void handleRoot() {
  String page = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <title>ESP32 Local Time</title>
 
</head>
<body>
  <h2>ESP32 Local Time</h2>
  <p>)rawliteral" + getTimeString() + R"rawliteral(</p>
<p>right motors: Distance <span id="rval">-</span></p>
<p>left motors: Distance <span id="lval">-</span></p>

<p>X: <span id="xval">-</span></p>
<p>Y: <span id="yval">-</span></p>
<p>theta: <span id="tval">-</span></p>
<p>IMU Accel (ax, ay, az): <span id="accval">-</span></p>
<p>IMU Gyro (gx, gy, gz): <span id="gyroval">-</span></p>
<p>Left PWM: <span id="lpwmval">-</span></p>
<p>Right PWM: <span id="rpwmval">-</span></p>

<canvas id="track" width="400" height="400" style="border:1px solid black;"></canvas>

<script>
const canvas = document.getElementById('track');
const ctx = canvas.getContext('2d');

// shift so (0,0) from the rover appears at the center of the canvas
const originX = canvas.width / 2;
const originY = canvas.height / 2;

function update() {
  fetch('/data')
    .then(response => response.text())
    .then(text => {
      const parts = text.split(',');
      const x = parseFloat(parts[0]);
      const y = parseFloat(parts[1]);
      const theta = parseFloat(parts[2]);
      const rdist = parseFloat(parts[3]);
      const ldist = parseFloat(parts[4]);
      const ax = parseFloat(parts[5]);
      const ay = parseFloat(parts[6]);
      const az = parseFloat(parts[7]);
      const gx = parseFloat(parts[8]);
      const gy = parseFloat(parts[9]);
      const gz = parseFloat(parts[10]);
      const lpwm = parseInt(parts[11], 10);
      const rpwm = parseInt(parts[12], 10);

      const scale = 0.2;

      ctx.fillStyle = 'blue';
      ctx.beginPath();
      ctx.arc(originX + x * scale, originY - y * scale, 2, 0, 2 * Math.PI);
      ctx.fill();

      document.getElementById('xval').textContent = x.toFixed(2);
      document.getElementById('yval').textContent = y.toFixed(2);
      document.getElementById('tval').textContent = theta.toFixed(2);
      document.getElementById('rval').textContent = rdist.toFixed(2);
      document.getElementById('lval').textContent = ldist.toFixed(2);
      document.getElementById('accval').textContent =
        `${ax.toFixed(2)}, ${ay.toFixed(2)}, ${az.toFixed(2)}`;
      document.getElementById('gyroval').textContent =
        `${gx.toFixed(2)}, ${gy.toFixed(2)}, ${gz.toFixed(2)}`;
      document.getElementById('lpwmval').textContent = lpwm;
      document.getElementById('rpwmval').textContent = rpwm;
    });
}

setInterval(update, 500); // runs every 500ms
</script>

 
</body>
</html>
)rawliteral";

  server.send(200, "text/html", page);
}

void handleData() {
  String data = String(X) + "," + String(Y) + "," + String(theta) + "," +
  String(R_dist) + "," + String(L_dist) + "," +
  String(ax) + "," + String(ay) + "," + String(az) + "," +
  String(gx) + "," + String(gy) + "," + String(gz) + "," +
  String(leftPWM) + "," + String(rightPWM);
  server.send(200, "text/plain", data);
}

void setup() {
  Serial.begin(115200);

  SPI.begin(SCK_PIN, MISO_PIN, MOSI_PIN, CSN_PIN);
  radio.begin(&SPI);
  radio.setPALevel(RF24_PA_LOW);
  radio.openReadingPipe(1, address);
  radio.startListening();


  Serial2.begin(115200, SERIAL_8N1, RXD2, TXD2);

  // WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connecting");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // mDNS name -> myhome.local
  if (!MDNS.begin("myhome")) {
    Serial.println("mDNS failed");
  } else {
    Serial.println("mDNS started: http://myhome.local/");
  }

  // Time
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // Web server
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.begin();

  Serial.println("Web server started");
}

void loop() {
  server.handleClient();

  if (radio.available()) {
   // Serial.println("RX packet");
    int8_t motorData[2];
    radio.read(&motorData, sizeof(motorData)); // Should be 2 bytes
    Serial.print("L: 0x"); Serial.print((uint8_t)leftPWM, HEX);
  Serial.print(" R: 0x"); Serial.println((uint8_t)rightPWM, HEX);

    leftPWM = motorData[0];
    rightPWM = motorData[1];
    sendSTMdata(leftPWM, rightPWM);

    //Serial.println(leftPWM);
    //Serial.println(rightPWM);

   


  }

  reciveSTMdata();
}
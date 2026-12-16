#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

const char* AP_SSID = "RoverControl";
const char* AP_PASS = "12345678";

static const int STM_BAUD = 115200;
static const int STM_RX_PIN = 16;
static const int STM_TX_PIN = 17;
static const uint32_t SEND_INTERVAL_MS = 50;
static const uint8_t FRAME_HEADER = 0xAA;

WebServer server(80);
WebSocketsServer ws(81);

// 0 = idle (nothing sent over UART2 so STM32 250ms timeout stops motors)
volatile uint8_t activeCmd = 0;
uint32_t lastSendMs = 0;

static uint8_t calcChecksum(uint8_t hdr, uint8_t cmd) {
  return (uint8_t)(hdr ^ cmd);
}

static void writePacket(uint8_t cmd) {
  if (cmd == 'F' || cmd == 'R' || cmd == 'L' || cmd == 'B' || cmd == 'S') {
    uint8_t pkt[3];
    pkt[0] = FRAME_HEADER;
    pkt[1] = cmd;
    pkt[2] = calcChecksum(FRAME_HEADER, cmd);

    Serial2.write(pkt, sizeof(pkt));
    Serial.printf("[TX PKT] 0x%02X '%c' chk=0x%02X\n", pkt[0], (char)pkt[1], pkt[2]);
  }
}

static uint8_t parseCmdByte(const char* text) {
  if (strcmp(text, "F") == 0 || strcmp(text, "w") == 0 || strcmp(text, "W") == 0) return 'F';
  if (strcmp(text, "R") == 0 || strcmp(text, "d") == 0 || strcmp(text, "D") == 0) return 'R';
  if (strcmp(text, "L") == 0 || strcmp(text, "a") == 0 || strcmp(text, "A") == 0) return 'L';
  if (strcmp(text, "B") == 0 || strcmp(text, "s") == 0 || strcmp(text, "S") == 0) return 'B';
  return 0;
}

static void onWsEvent(uint8_t clientNum, WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      activeCmd = 0;
      Serial.printf("[WS %u] connected\n", clientNum);
      ws.sendTXT(clientNum, "connected");
      break;

    case WStype_DISCONNECTED:
      activeCmd = 0;
      Serial.printf("[WS %u] disconnected\n", clientNum);
      break;

    case WStype_TEXT: {
      char buf[16];
      size_t n = (length < sizeof(buf) - 1) ? length : sizeof(buf) - 1;
      memcpy(buf, payload, n);
      buf[n] = '\0';

      uint8_t nextCmd = parseCmdByte(buf);
      Serial.printf("[WS %u] text=%s -> %c\n", clientNum, buf, nextCmd ? (char)nextCmd : '0');

      if (nextCmd != 0) {
        activeCmd = nextCmd;
        writePacket(activeCmd);
        lastSendMs = millis();
        char ack[2] = { (char)activeCmd, '\0' };
        ws.sendTXT(clientNum, ack);
      } else {
        activeCmd = 0;
        ws.sendTXT(clientNum, "IDLE");
      }
      break;
    }

    case WStype_BIN:
      if (length >= 1) {
        uint8_t b = payload[0];
        activeCmd = (b == 'F' || b == 'R' || b == 'L' || b == 'B') ? b : 0;
        if (activeCmd != 0) {
          writePacket(activeCmd);
          lastSendMs = millis();
        }
      }
      break;

    default:
      break;
  }
}

const char PAGE_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Rover WASD Control</title>
  <style>
    body { font-family: sans-serif; text-align: center; padding: 24px; user-select: none; }
    .grid { display: inline-grid; grid-template-columns: repeat(3, 84px); gap: 8px; margin-top: 16px; }
    button { font-size: 20px; height: 72px; border-radius: 8px; border: 1px solid #888; background: #f2f2f2; }
    button.active { background: #3b82f6; color: white; }
    #status { margin-top: 16px; font-weight: bold; }
  </style>
</head>
<body>
  <h2>Rover Control (Hold W / A / S / D)</h2>
  <div class="grid">
    <div></div>
    <button id="btn-F" onpointerdown="hold('F')" onpointerup="release()" onpointerleave="release()" onpointercancel="release()">W (F)</button>
    <div></div>
    <button id="btn-L" onpointerdown="hold('L')" onpointerup="release()" onpointerleave="release()" onpointercancel="release()">A (L)</button>
    <button id="btn-B" onpointerdown="hold('B')" onpointerup="release()" onpointerleave="release()" onpointercancel="release()">S (B)</button>
    <button id="btn-R" onpointerdown="hold('R')" onpointerup="release()" onpointerleave="release()" onpointercancel="release()">D (R)</button>
  </div>
  <div id="status">Connecting...</div>

  <script>
    const statusEl = document.getElementById('status');
    let ws;
    let current = '';
    let reconnectTimer = null;

    const keyMap = {
      w: 'F', W: 'F', ArrowUp: 'F',
      a: 'L', A: 'L', ArrowLeft: 'L',
      s: 'B', S: 'B', ArrowDown: 'B',
      d: 'R', D: 'R', ArrowRight: 'R'
    };

    function highlight(cmd) {
      ['F', 'L', 'B', 'R'].forEach(c => {
        document.getElementById('btn-' + c).classList.toggle('active', c === cmd);
      });
    }

    function hold(cmd) {
      if (current === cmd) return;
      current = cmd;
      highlight(cmd);
      if (ws && ws.readyState === WebSocket.OPEN) ws.send(cmd);
    }

    function release() {
      if (current === '') return;
      current = '';
      highlight('');
      if (ws && ws.readyState === WebSocket.OPEN) ws.send('STOP');
    }

    function connectWs() {
      if (reconnectTimer) {
        clearTimeout(reconnectTimer);
        reconnectTimer = null;
      }
      statusEl.textContent = 'Connecting...';
      ws = new WebSocket('ws://' + location.hostname + ':81/');

      ws.onopen = () => {
        statusEl.textContent = 'Connected — hold W/A/S/D or a button';
      };

      ws.onclose = () => {
        current = '';
        highlight('');
        statusEl.textContent = 'Disconnected — reconnecting...';
        reconnectTimer = setTimeout(connectWs, 1000);
      };

      ws.onmessage = e => {
        statusEl.textContent = 'State: ' + e.data;
      };
    }

    window.addEventListener('keydown', e => {
      if (e.repeat) return;
      const cmd = keyMap[e.key];
      if (cmd) { e.preventDefault(); hold(cmd); }
    });

    window.addEventListener('keyup', e => {
      const cmd = keyMap[e.key];
      if (cmd && cmd === current) { e.preventDefault(); release(); }
    });

    window.addEventListener('blur', release);

    connectWs();
  </script>
</body>
</html>
)rawliteral";

static void handleRoot() {
  Serial.println("[HTTP] GET /");
  server.send_P(200, "text/html", PAGE_HTML);
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  Serial.println();
  Serial.println("BOOTING...");

  Serial2.begin(STM_BAUD, SERIAL_8N1, STM_RX_PIN, STM_TX_PIN);

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);
  WiFi.setSleep(false);

  Serial.print("AP SSID: ");
  Serial.println(AP_SSID);
  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.begin();

  ws.begin();
  ws.onEvent(onWsEvent);
  ws.enableHeartbeat(30000, 5000, 3);

  Serial.println("READY");
}

void loop() {
  server.handleClient();
  ws.loop();

  if (activeCmd != 0 && (millis() - lastSendMs >= SEND_INTERVAL_MS)) {
    lastSendMs = millis();
    writePacket(activeCmd);
  }
}
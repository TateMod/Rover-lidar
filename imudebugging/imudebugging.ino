#include <Arduino.h>
#include <string.h>

static const uint8_t TX_HEADER = 0xAB;
static const size_t PKT_LEN = 46;
#define RXD2 17
#define TXD2 18
float R_dist = 0.0f, L_dist = 0.0f, X = 0.0f, Y = 0.0f, theta = 0.0f;








void reciveSTMdata() {
  static uint8_t pkt[PKT_LEN];
  static size_t idx = 0;

  while (Serial2.available() > 0) {
    uint8_t b = (uint8_t)Serial2.read();

    if (idx == 0) {
      if (b == TX_HEADER) {
        pkt[idx++] = b;
      }
    } else {
      pkt[idx++] = b;
      if (idx == PKT_LEN) {
        idx = 0;

        uint8_t csum = 0;
        for (size_t i = 0; i < PKT_LEN - 1; i++) {
          csum ^= pkt[i];
        }

        if (csum == pkt[PKT_LEN - 1]) {
          float odo_vals[5];
          float imu_vals[6];

          memcpy(odo_vals, &pkt[1], sizeof(odo_vals));
          memcpy(imu_vals, &pkt[21], sizeof(imu_vals));

          R_dist = odo_vals[0];
          L_dist = odo_vals[1];
          X      = odo_vals[2];
          Y      = odo_vals[3];
          theta  = odo_vals[4];

          float ax = imu_vals[0];
          float ay = imu_vals[1];
          float az = imu_vals[2];
          float gx = imu_vals[3];
          float gy = imu_vals[4];
          float gz = imu_vals[5];

          Serial.printf("R:%.2f L:%.2f X:%.2f Y:%.2f th:%.2f | ax:%.2f ay:%.2f az:%.2f gx:%.1f gy:%.1f gz:%.1f\n",
                        R_dist, L_dist, X, Y, theta, ax, ay, az, gx, gy, gz);
        } else {
          Serial.println("Checksum mismatch");
        }
        return;
      }
    }
  }
}


void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("S3 booted");
  Serial.println("ESP32 OK");
  Serial2.begin(115200, SERIAL_8N1, RXD2, TXD2);
  
}

void loop() {
  reciveSTMdata();
}
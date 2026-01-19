#include <Arduino.h>
#include <NimBLEDevice.h>

/*
  ESP32-S3 BLE <-> UART Bridge

  Serial        : Native USB CDC (Debug)
  Serial0       : UART0  (GPIO43/44) Status / Terminal
  Serial2       : UART2  (GPIO17/18) Application Controller
*/

// ================= UART CONFIG =================
static const uint32_t BAUD_DEBUG  = 115200;
static const uint32_t BAUD_STATUS = 115200;
static const uint32_t BAUD_APP    = 115200;

// UART instances
static HardwareSerial& STATUS_UART = Serial0;   // UART0
static HardwareSerial& APP_UART    = Serial2;   // UART2

// UART2 pins (Application Controller)
static const int UART2_TX = 17;
static const int UART2_RX = 18;

// ================= NUS UUIDs =================
static NimBLEUUID NUS_SERVICE_UUID("6E400001-B5A3-F393-E0A9-E50E24DCCA9E");
static NimBLEUUID NUS_RX_UUID     ("6E400002-B5A3-F393-E0A9-E50E24DCCA9E");
static NimBLEUUID NUS_TX_UUID     ("6E400003-B5A3-F393-E0A9-E50E24DCCA9E");

static NimBLECharacteristic* nusTxChar = nullptr;
static bool bleConnected = false;

// ================= LINE BUFFER =================
static String appLineBuf;
static const size_t APP_LINE_MAX = 512;

// ================= BLE SEND =================
static void bleSendLine(const String& s) {
  if (!bleConnected || !nusTxChar) return;

  const size_t CHUNK = 180;
  for (size_t i = 0; i < s.length(); i += CHUNK) {
    size_t n = min(CHUNK, s.length() - i);
    nusTxChar->setValue((uint8_t*)s.c_str() + i, n);
    nusTxChar->notify();
    delay(2);
  }
}

// ================= BLE CALLBACKS =================
class ServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer*) override {
    bleConnected = true;
    Serial.println("[BLE] Connected");
    STATUS_UART.println("[STATUS] BLE connected");
  }

  void onDisconnect(NimBLEServer*) override {
    bleConnected = false;
    Serial.println("[BLE] Disconnected");
    STATUS_UART.println("[STATUS] BLE disconnected");
    NimBLEDevice::startAdvertising();
  }
};

class RxCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic* c) override {
    std::string v = c->getValue();
    if (v.empty()) return;

    // BLE -> Application Controller
    APP_UART.write((uint8_t*)v.data(), v.size());

    // Status log
    STATUS_UART.print("[BLE->APP] ");
    STATUS_UART.write((uint8_t*)v.data(), v.size());
    STATUS_UART.println();
  }
};

// ================= BLE SETUP =================
static void setupBle() {
  NimBLEDevice::init("ESP32S3-NUS-Bridge");
  NimBLEDevice::setPower(ESP_PWR_LVL_P9);

  auto* server = NimBLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());

  auto* svc = server->createService(NUS_SERVICE_UUID);

  nusTxChar = svc->createCharacteristic(
    NUS_TX_UUID,
    NIMBLE_PROPERTY::NOTIFY
  );

  auto* rx = svc->createCharacteristic(
    NUS_RX_UUID,
    NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR
  );
  rx->setCallbacks(new RxCallbacks());

  svc->start();

  auto* adv = NimBLEDevice::getAdvertising();
  adv->addServiceUUID(NUS_SERVICE_UUID);
  adv->start();

  Serial.println("[BLE] Nordic UART Service advertising");
  STATUS_UART.println("[STATUS] BLE advertising started");
}

// ================= ARDUINO =================
void setup() {
  // Debug over native USB
  Serial.begin(BAUD_DEBUG);
  delay(300);

  Serial.println();
  Serial.println("ESP32-S3 BLE <-> UART Bridge");
  Serial.println("--------------------------------");

  // Status UART (UART0)
  STATUS_UART.begin(BAUD_STATUS);
  STATUS_UART.println("[STATUS] UART0 ready");

  // Application UART (UART2)
  APP_UART.begin(BAUD_APP, SERIAL_8N1, UART2_RX, UART2_TX);
  STATUS_UART.println("[STATUS] UART2 (App Controller) ready");

  setupBle();
}

void loop() {
  // ===== Application Controller -> BLE =====
  while (APP_UART.available()) {
    char c = APP_UART.read();
    appLineBuf += c;

    // Mirror to status UART
    STATUS_UART.write(c);

    if (c == '\n' || appLineBuf.length() >= APP_LINE_MAX) {
      bleSendLine(appLineBuf);

      STATUS_UART.print("[APP->BLE] ");
      STATUS_UART.print(appLineBuf);

      appLineBuf = "";
    }
  }

  // ===== Status UART input -> App Controller (optional) =====
  while (STATUS_UART.available()) {
    char c = STATUS_UART.read();
    APP_UART.write(c);
  }

  delay(2);
}

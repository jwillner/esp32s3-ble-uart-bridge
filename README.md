Du kannst den folgenden Inhalt 1:1 als README.md in dein Projekt kopieren:

# ESP32-S3 BLE ⇄ UART Bridge (Nordic UART Service)

Dieses Projekt implementiert eine stabile und klar getrennte
**BLE ⇄ UART Bridge** auf Basis eines **ESP32-S3 DevKitC-1**.

Der ESP32-S3 fungiert als Kommunikations-Gateway zwischen:
- einem **BLE-Client** (z. B. iPhone mit BLE-Terminal)
- einem **externen Applikations-Controller** (UART)
- einem **Status-/Service-Terminal** (separate UART-Schnittstelle)

Die Kommunikation erfolgt **zeilenbasiert (`\n`)** über den  
**Nordic UART Service (NUS)**.

---

## ✨ Features

- Nordic UART Service (NUS) über BLE
- Zeilenbasierte Kommunikation (`\n`)
- Klare Trennung der Schnittstellen:
  - Debug
  - Status
  - Applikation
- Keine Hardware-Flow-Control
- Kompatibel mit iOS / Android BLE-Terminals
- Getestet mit PlatformIO + Arduino Framework

---

## 🧩 Systemarchitektur


        BLE (Nordic UART)
    ┌─────────────────────┐
    │  Smartphone / PC    │
    └─────────┬───────────┘
              │
        ┌─────▼─────┐
        │  ESP32-S3 │
        │           │
        │  BLE ⇄ UART Bridge
        │


Native USB │ UART0 UART2
(Debug) │ (Status) (Application)
┌─────▼───┐ ┌───────┐ ┌───────────────┐
│ PC Log │ │ USB-UART │ │ App-Controller │
└─────────┘ └─────────┘ └────────────────┘


---

## 🔌 Schnittstellen-Zuordnung

| Schnittstelle | Arduino | Pins | Zweck |
|--------------|---------|------|------|
| Native USB | `Serial` | USB | Debug / Flash / Logs |
| UART0 | `Serial0` | GPIO43 / GPIO44 | Status / Service-Terminal |
| UART2 | `Serial2` | GPIO17 / GPIO18 | Applikations-Controller |
| BLE | NUS | – | BLE-Terminal |

---

## 📡 BLE – Nordic UART Service (NUS)

**Service UUID**


6E400001-B5A3-F393-E0A9-E50E24DCCA9E


**Characteristics**

| Richtung | UUID | Beschreibung |
|--------|------|-------------|
| RX (Write) | `6E400002-...` | BLE → Applikations-Controller |
| TX (Notify) | `6E400003-...` | Applikations-Controller → BLE |

> ⚠️ Die Kommunikation ist **zeilenbasiert** – Nachrichten müssen mit `\n` enden.

---

## 📱 Empfohlene BLE-Terminals

### iOS
- **BLE Terminal**
- **LightBlue**
- **nRF Connect**

### Android
- **nRF Connect**
- **Serial Bluetooth Terminal**

---

## 🛠️ Build & Flash (PlatformIO)

### Voraussetzungen
- PlatformIO
- ESP32-S3 DevKitC-1
- USB-Kabel (Native USB-Port)

### Flashen

```bash
pio run -t upload

Monitor (Debug)
pio device monitor

⚙️ platformio.ini (Auszug)
upload_protocol = esptool
upload_port = /dev/ttyACM0

build_flags =
  -DARDUINO_USB_CDC_ON_BOOT=1
  -DARDUINO_USB_MODE=1

📁 Projektstruktur
.
├── platformio.ini
├── src
│   └── main.cpp
└── README.md

🚀 Status

✅ Funktionsfähig
✅ Getestet mit iOS BLE-Terminal
✅ Saubere UART-Trennung
✅ Produktionsnahe Architektur

📄 Lizenz

MIT (oder nach Bedarf anpassen)

# WemosD1mini_ESP02_VL53L0X_MCP9808

Wemos D1 mini (ESP8266) mierzy temperaturę w kotłowni (MCP9808) i poziom soli (VL53L0X, odległość w mm). Oba czujniki są na magistrali I2C, a wyniki trafiają co 60 s na broker MQTT przez Wi-Fi. Aktualizacja oprogramowania przez OTA.

## Co to jest

Szkic Arduino dla Wemosa D1 mini (urządzenie `ESP_02`) z dwoma czujnikami I2C:

- **VL53L0X** — laserowy czujnik odległości; mierzy odległość do powierzchni soli w **mm** (im mniej soli, tym większa odległość).
- **MCP9808** — czujnik temperatury; mierzy temperaturę w kotłowni w **°C**.

Co 60 s szkic publikuje odległość, temperaturę i siłę sygnału Wi-Fi na MQTT (z flagą retain). Na żądanie można poprosić o ostatni pomiar komendą MQTT albo zrestartować moduł.

## Lista sprzętu

- Wemos D1 mini (ESP8266)
- Moduł z czujnikiem VL53L0X (pomiar poziomu soli)
- Moduł z czujnikiem MCP9808 (temperatura kotłowni)
- Zasilanie 5 V: ładowarka/kabel USB albo źródło 5 V na pin 5V *(typowy układ, dobierz do swojej instalacji)*
- Przewody połączeniowe

## Połączenia

Szczegółowy opis i diagram Mermaid: [`docs/schemat_polaczen.md`](docs/schemat_polaczen.md). Wersja wektorowa: [`docs/schemat_polaczen.svg`](docs/schemat_polaczen.svg).

![Schemat połączeń](docs/schemat_polaczen.png)

| Źródło | Pin | Cel | Pin | Sygnał |
| --- | --- | --- | --- | --- |
| Zasilacz USB | USB | Wemos D1 mini | gniazdo USB | 5 V |
| Zasilacz 5 V (alternatywa) | +5 V | Wemos D1 mini | 5V | 5 V |
| Wemos D1 mini | 3V3 | VL53L0X | VCC | 3,3 V |
| Wemos D1 mini | 3V3 | MCP9808 | VCC | 3,3 V |
| Wemos D1 mini | D2 (GPIO4) | VL53L0X | SDA | I2C SDA |
| Wemos D1 mini | D2 (GPIO4) | MCP9808 | SDA | I2C SDA |
| Wemos D1 mini | D1 (GPIO5) | VL53L0X | SCL | I2C SCL |
| Wemos D1 mini | D1 (GPIO5) | MCP9808 | SCL | I2C SCL |
| Wemos D1 mini | G | VL53L0X | GND | masa wspólna |
| Wemos D1 mini | G | MCP9808 | GND | masa wspólna |

Piny I2C wynikają ze szkicu (`Wire.begin(SDA_IO, SCL_IO)` z `SDA_IO = 4`, `SCL_IO = 5`). Zasilanie Wemosa z 5 V i zasilanie czujników z 3V3 to typowy układ dla Wemosa D1 mini. Adresy I2C są domyślne: VL53L0X **0x29**, MCP9808 **0x18**.

### Ostrzeżenie

**Nie podłączaj 5 V do żadnego GPIO ani linii I2C.** GPIO ESP8266 pracuje wyłącznie przy 3,3 V. VCC obu czujników zasilaj z pinu **3V3** Wemosa, nie z 5 V — moduły często mają rezystory podciągające SDA/SCL do VCC, więc 5 V na VCC mogłoby podać 5 V na linie I2C i uszkodzić ESP8266.

## Działanie szkicu

- I2C startuje na D2 (SDA) i D1 (SCL).
- VL53L0X: timeout 500 ms, obniżony próg sygnału (0.1), wydłużone impulsy VCSEL i budżet pomiaru 200 ms (tryb dalekiego zasięgu). Jeśli czujnik nie zostanie wykryty, szkic zatrzymuje się w pętli `while (1)` — bez Wi-Fi i bez OTA; pomaga restart lub odłączenie zasilania po sprawdzeniu połączeń.
- MCP9808: jeśli czujnik nie zostanie wykryty, szkic ponawia próbę co 1 s. Przed odczytem czujnik jest wybudzany, po odczycie usypiany.
- Pierwsza publikacja następuje ok. 5 s po starcie, kolejne co 60 s. Przy każdej wysyłce miga wbudowana dioda na D4 (GPIO2).
- Logi (start, odczyty, odebrane komendy) są na porcie szeregowym USB, 115200 baud.

## Tematy MQTT

Klient MQTT: `ESP_02_mqtt`.

### Publikowane przez Wemos (co 60 s, retain)

| Temat | Treść |
| --- | --- |
| `ESP_02_mqtt/distancemm` | odległość VL53L0X w mm |
| `ESP_02_mqtt/temperature` | temperatura MCP9808 w °C |
| `ESP_02_mqtt/signalstrength` | RSSI Wi-Fi w dBm |

### Komendy na `ESP_02_inCommand`

Komenda musi być dokładnie taka jak w tabeli (bez spacji, małe litery):

| Komenda | Działanie |
| --- | --- |
| `temperature` | publikuje ostatnio zmierzoną temperaturę na `ESP_02_mqtt/temperature` (bez nowego pomiaru) |
| `distance` | publikuje ostatnio zmierzoną odległość na `ESP_02_mqtt/distancemm` (bez nowego pomiaru) |
| `reset` | restart modułu (po 1 s) |

Szkic nie publikuje tematu dostępności (LWT).

## Przykład encji MQTT w Home Assistant

Konfiguracja ogólna, zbudowana z tematów szkicu. Dostosuj nazwy do swojej instalacji.

```yaml
mqtt:
  sensor:
    - name: "Poziom soli - odległość"
      unique_id: kotlownia_sol_odleglosc
      state_topic: "ESP_02_mqtt/distancemm"
      unit_of_measurement: "mm"
      device_class: distance
      state_class: measurement
    - name: "Temperatura kotłowni"
      unique_id: kotlownia_temperatura
      state_topic: "ESP_02_mqtt/temperature"
      unit_of_measurement: "°C"
      device_class: temperature
      state_class: measurement
    - name: "ESP_02 sygnał Wi-Fi"
      unique_id: esp_02_rssi
      state_topic: "ESP_02_mqtt/signalstrength"
      unit_of_measurement: "dBm"
      device_class: signal_strength
      state_class: measurement
      entity_category: diagnostic
```

## Kompilacja i wgrywanie

1. Arduino IDE, płyta **LOLIN(WEMOS) D1 R2 & mini**, rdzeń **ESP8266**.
2. Biblioteki (Menedżer bibliotek):
   - **PubSubClient** (Nick O'Leary)
   - **VL53L0X** (Pololu)
   - **cactus_io_MCP9808** (Cactus.io)
   - **ArduinoOTA**, **Wire**, **ESP8266WiFi**, **ESP8266mDNS**, **WiFiUdp** — z rdzenia ESP8266
3. Skopiuj `WemosD1mini_ESP02_VL53L0X_MCP9808/secrets.example.h` do `WemosD1mini_ESP02_VL53L0X_MCP9808/secrets.h` i uzupełnij SSID, hasło Wi-Fi, dane brokera MQTT oraz hasło OTA. Pliku `secrets.h` nie wgrywaj do repozytorium.
4. Otwórz `WemosD1mini_ESP02_VL53L0X_MCP9808/WemosD1mini_ESP02_VL53L0X_MCP9808.ino` (nazwa folderu i pliku musi być taka sama).
5. Pierwsze wgranie przez USB, kolejne przez **OTA**: host `ESP-02-ota-vl53l0x`, port 8266.

### secrets.h

```cpp
#define WIFI_SSID      "YOUR_WIFI_SSID"
#define WIFI_PASSWD    "YOUR_WIFI_PASSWORD"
#define MQTT_HOST      "YOUR_MQTT_HOST"
#define MQTT_PORT      1883
#define MQTT_USER_ID   "YOUR_MQTT_USER"
#define MQTT_USER_PWD  "YOUR_MQTT_PASSWORD"
#define OTA_USER_PWD   "YOUR_OTA_PASSWORD"
```

## Licencja

MIT — zobacz [`LICENSE`](LICENSE).

## Schemat połączeń (kotłownia i poziom soli)

Okablowanie Wemosa D1 mini (ESP8266, `ESP_02`) z dwoma czujnikami na magistrali I2C: **VL53L0X** (odległość do powierzchni soli, w mm) i **MCP9808** (temperatura w kotłowni, w °C). Piny I2C pochodzą ze szkicu (`Wire.begin(SDA_IO, SCL_IO)`, `SDA_IO = 4`, `SCL_IO = 5`). Zasilanie oznaczone \* to założenie.

Grafika: [`schemat_polaczen.svg`](schemat_polaczen.svg) · [`schemat_polaczen.png`](schemat_polaczen.png).

> **UWAGA:** nie podłączaj 5 V do żadnego GPIO ani linii I2C. GPIO ESP8266 pracuje wyłącznie przy 3,3 V.

### Schemat blokowy

```mermaid
flowchart LR
  PWR["Zasilanie 5 V *<br/>USB albo pin 5V"]

  subgraph Wemos["Wemos D1 mini (ESP8266)"]
    P5V["5V / USB"]
    P3V3["3V3"]
    PD2["D2 (GPIO4) SDA"]
    PD1["D1 (GPIO5) SCL"]
    PG["G"]
  end

  PWR -->|"5 V"| P5V

  subgraph VL["VL53L0X — poziom soli<br/>adres 0x29 (domyślny)"]
    VVCC["VCC"]
    VSDA["SDA"]
    VSCL["SCL"]
    VGND["GND"]
  end

  subgraph MCP["MCP9808 — temperatura kotłowni<br/>adres 0x18 (domyślny)"]
    MVCC["VCC"]
    MSDA["SDA"]
    MSCL["SCL"]
    MGND["GND"]
  end

  P3V3 -->|"3,3 V"| VVCC
  P3V3 -->|"3,3 V"| MVCC
  PD2 ---|"SDA"| VSDA
  PD2 ---|"SDA"| MSDA
  PD1 ---|"SCL"| VSCL
  PD1 ---|"SCL"| MSCL
  PG ---|"GND"| VGND
  PG ---|"GND"| MGND

  classDef pwr fill:#FFCDD2,stroke:#B71C1C,color:#1A1A1A
  classDef gnd fill:#EEEEEE,stroke:#212121,color:#1A1A1A
  classDef sda fill:#BBDEFB,stroke:#1565C0,color:#1A1A1A
  classDef scl fill:#C8E6C9,stroke:#2E7D32,color:#1A1A1A
  class PWR,P5V,P3V3,VVCC,MVCC pwr
  class PG,VGND,MGND gnd
  class PD2,VSDA,MSDA sda
  class PD1,VSCL,MSCL scl
```

### Tabela połączeń

| Źródło | Pin | Cel | Pin | Sygnał |
| --- | --- | --- | --- | --- |
| Zasilacz USB / komputer | USB | Wemos D1 mini | gniazdo USB | 5 V *(założenie)* |
| Zasilacz 5 V (alternatywa) | +5 V | Wemos D1 mini | 5V | 5 V *(założenie)* |
| Wemos D1 mini | 3V3 | VL53L0X | VCC (VIN) | 3,3 V *(założenie)* |
| Wemos D1 mini | 3V3 | MCP9808 | VCC (VIN) | 3,3 V *(założenie)* |
| Wemos D1 mini | D2 (GPIO4) | VL53L0X | SDA | I2C SDA |
| Wemos D1 mini | D2 (GPIO4) | MCP9808 | SDA | I2C SDA |
| Wemos D1 mini | D1 (GPIO5) | VL53L0X | SCL | I2C SCL |
| Wemos D1 mini | D1 (GPIO5) | MCP9808 | SCL | I2C SCL |
| Wemos D1 mini | G | VL53L0X | GND | masa wspólna |
| Wemos D1 mini | G | MCP9808 | GND | masa wspólna |

Adresy I2C są domyślne: VL53L0X **0x29**, MCP9808 **0x18** (piny A0–A2 niezmienione). Nie kolidują ze sobą.

### Uwagi montażowe

- I2C: D2 (GPIO4) = SDA, D1 (GPIO5) = SCL — tak ustawia szkic: `Wire.begin(SDA_IO, SCL_IO)`.
- Oba czujniki wiszą na tej samej magistrali; VCC obu z pinu 3V3, GND obu z pinu G.
- Nie podawaj 5 V na VCC czujników, jeśli moduł podciąga SDA/SCL do VCC — 5 V trafiłoby na linie I2C i mogłoby uszkodzić ESP8266.
- \* Zasilanie Wemosa 5 V przez USB lub pin 5V oraz zasilanie czujników z 3V3 to typowy układ dla Wemosa D1 mini, niepotwierdzony zdjęciem instalacji.
- Typowe moduły VL53L0X i MCP9808 mają rezystory podciągające SDA/SCL — dodatkowe zwykle nie są potrzebne (założenie, sprawdź swój moduł).
- VL53L0X do pomiaru poziomu soli: montaż nad powierzchnią soli, okienko skierowane w dół (założenie co do montażu).
- MQTT przez Wi-Fi: publikacja co 60 s (retained) na `ESP_02_mqtt/distancemm`, `ESP_02_mqtt/temperature`, `ESP_02_mqtt/signalstrength`; komendy `temperature`, `distance`, `reset` na `ESP_02_inCommand`.
- OTA: host `ESP-02-ota-vl53l0x`, port 8266.

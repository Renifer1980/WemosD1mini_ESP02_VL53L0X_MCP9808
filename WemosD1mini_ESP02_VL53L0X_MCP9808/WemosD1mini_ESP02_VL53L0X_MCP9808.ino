
// *****************************************************************
// Wemos D1 mini with OTA functionality - connected VL53L0X sensor
// *****************************************************************

#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <VL53L0X.h>
// Wifi Setup and other secrets
#include "cactus_io_MCP9808.h"
// Wifi Setup and other secrets
#include "secrets.h"

// WiFi details:
const char* ssid = WIFI_SSID;
const char* password = WIFI_PASSWD;
const char* devname = "ESP-02-ota-vl53l0x";
// MQTT server details:
const char* mqtt_server = MQTT_HOST;  // Server IP addres
short unsigned int mqtt_port = MQTT_PORT;        // Server port number
// MQTT client details
const char* clientID = "ESP_02_mqtt";
const char* userID = MQTT_USER_ID;
const char* userPWD = MQTT_USER_PWD;
// MQTT inTopic subscription and publish topics
const char* inTopic = "ESP_02_inCommand";
const char* signalstrength_topic = "ESP_02_mqtt/signalstrength";
const char* distance_topic = "ESP_02_mqtt/distancemm";
const char* temperature_topic = "ESP_02_mqtt/temperature";

// WEMOS D1 Mini - pin description
// https://wiki.wemos.cc/products:d1:d1_mini  WEMOS D1 Mini - pin description
#define SERIAL_BAUD 115200  // Serial port baud rate
#define LED_PIN 2           // WEMOS D1 Mini - Blue Led Connected to pin GPIO2 (D4)
#define LED_ON LOW          // WEMOS D1 Mini - blue led on status
#define LED_OFF HIGH        // WEMOS D1 Mini - blue led off status
#define SDA_IO 4            // WEMOS D1 Mini - D2-IO: SDA GPIO4
#define SCL_IO 5            // WEMOS D1 Mini - D1-IO: SCL GPIO5

// Initial variables
const int watchdog = 60000;  // Frequency of sending data in main loop
unsigned long previousMillis = millis() - 55000;
unsigned long currentMillis = 0;

// Supporting non standard variables for sensors
float temp = 0.0;   // Values read from sensor
long distancemm = 0;

// Auxiliar variables to store the sensor output state
String tempState = "0.0*C";
String humiState = " 0.0% RH";
String distanceState = "0.0 cm";

// Create MQTT client
WiFiClient espClient;
PubSubClient client(espClient);

// Create object for VL53L0X sensor
VL53L0X sensor_VL53;

// Create object for MCP9808 sensor
MCP9808 mcp = MCP9808();

// ************************** MQTT callback **************************
void callback(char* topic, byte* payload, unsigned int length) {
  // Conver the incoming byte array to a string
  payload[length] = '\0';  // Null terminator used to terminate the char array
  String message = (char*)payload;

  Serial.print("Message arrived on topic: [");
  Serial.print(topic);
  Serial.print("], ");
  Serial.println(message);

  if (message == "temperature") {
    // gettemperature();
    Serial.print("Sending temperature:");
    Serial.println(temp);
    client.publish(temperature_topic, String(temp).c_str(), true);
  } else if (message == "distance") {
    // gettemperature();
    Serial.print("Sending distance:");
    Serial.println(distancemm);
    client.publish(distance_topic, String(distancemm).c_str(), true);
  } else if (message == "reset") {
    Serial.print("Resetting ESP module.");
    delay(1000);
    ESP.restart();
  }
}

// ************************** MQTT reconnect **************************
void reconnect() {
  // Loop until we're reconnected
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    // Attempt to connect
    if (client.connect(clientID, userID, userPWD)) {
      Serial.println("connected");
      // Once connected, publish an announcement...
      // client.publish(outTopic, clientID);
      // ... and resubscribe
      client.subscribe(inTopic);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      // Wait 5 seconds before retrying
      delay(5000);
    }
  }
}

// ************************** SETUP **************************
void setup() {
  // put your setup code here, to run once:
  // Set up serial port
  Serial.begin(SERIAL_BAUD);  // Setup the serial connection
  // Set the debug mode on / off
  Serial.setDebugOutput(false);
  Serial.println("Booting");

  // Set up the LED pin to output mode
  pinMode(LED_PIN, OUTPUT);        // LED_PIN pin definition to output
  digitalWrite(LED_PIN, LED_OFF);  // Switch the led off

  // Setup the pins for the I2C bus
  Wire.begin(SDA_IO, SCL_IO);  // Setup the I2C terminals
  delay(10);

  // Connecting VL53L0X sensor on I2C bus
  Serial.println();
  Serial.println("Microchip VL53L0X distance Sensor");
  sensor_VL53.setTimeout(500);
  // Waiting for sensor connection
  if (!sensor_VL53.init())
  {
    Serial.println("Failed to detect and initialize sensor!");
    while (1) {}
  }
  // lower the return signal rate limit (default is 0.25 MCPS)
  sensor_VL53.setSignalRateLimit(0.1);
  // increase laser pulse periods (defaults are 14 and 10 PCLKs)
  sensor_VL53.setVcselPulsePeriod(VL53L0X::VcselPeriodPreRange, 18);
  sensor_VL53.setVcselPulsePeriod(VL53L0X::VcselPeriodFinalRange, 14);
  // increase timing budget to 200 ms
  sensor_VL53.setMeasurementTimingBudget(200000);

  // Connecting MCP9808 sensor on I2C bus 
  Serial.println();
  Serial.println("Microchip MCP9808 Temperature Sensor");
  // Waiting for sensor connection
  while(!mcp.begin()) {
    Serial.println("Could not find MCP9808!");
    delay(1000);
  }   

  // WiFi connection
  WiFi.mode(WIFI_STA);
  WiFi.hostname(devname);
  WiFi.begin(ssid, password);
  while (WiFi.waitForConnectResult() != WL_CONNECTED) {
    Serial.println("Connection Failed! Rebooting...");
    delay(5000);
    ESP.restart();
  }
  Serial.println("WiFi Connected.");

  // Port defaults to 8266
  ArduinoOTA.setPort(8266);
  // Hostname defaults to esp8266-[ChipID]
  ArduinoOTA.setHostname(devname);
  // No authentication by default
  ArduinoOTA.setPassword((const char*)OTA_USER_PWD);

  ArduinoOTA.onStart([]() {
    Serial.println("Start");
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("\nEnd");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Error[%u]: ", error);
    if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
    else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
    else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
    else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
    else if (error == OTA_END_ERROR) Serial.println("End Failed");
  });
  ArduinoOTA.begin();
  Serial.println("Ready");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  // MQTT broker connection
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

// ************************** LOOP **************************
void loop() {
  // put your main code here, to run repeatedly:
  currentMillis = millis();

  //Over The Air handling function call
  ArduinoOTA.handle();

  // MQTT client subscription
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Main loop to send the data to Domoticz every time watchdog elapsed
  if (currentMillis - previousMillis > watchdog) {
    previousMillis = currentMillis;

    // Action performed every time watchdog time passed for VL53L0X
    distancemm = sensor_VL53.readRangeSingleMillimeters();
    if (sensor_VL53.timeoutOccurred()) { Serial.print(" TIMEOUT"); }
    Serial.println();
    
    // Publish to MQTT server
    client.publish(distance_topic, String(distancemm).c_str(), true);
    
    Serial.println("");
    Serial.print("Distance: ");
    Serial.print(String(distancemm).c_str());
    Serial.print("mm");
    
    // Action performed every time watchdog time passed for MCP9808
    mcp.sensorPowerUp();    // Wake up MCP9808
    mcp.readSensor();       // Read from MCP9808
    temp = mcp.getTemperature_C();
    delay(500);             // Delay to shut down
    mcp.sensorPowerDown();  // Put sensor to sleap

    // Publish to MQTT server
    client.publish(temperature_topic, String(temp).c_str(), true);
  
    Serial.println("");
    Serial.print("Temp: ");
    Serial.print(temp);
    Serial.print("°C");

    // Turn on LED to blinke when data send to Domoticz
    digitalWrite(LED_PIN, LED_ON);
    delay(250);
    // Turn off LED when data send to Domoticz
    digitalWrite(LED_PIN, LED_OFF);

    // WiFi signal strength
    client.publish(signalstrength_topic, String(WiFi.RSSI()).c_str(), true);

    Serial.println("");
    Serial.print("Wifi signal strength: ");
    Serial.print(WiFi.RSSI());
    Serial.print(" dB");
  }
  delay(1000);
}

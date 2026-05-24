#include <WiFi.h>

#include <WiFiClientSecure.h>

#include <PubSubClient.h>

#include <ArduinoJson.h>

#include <IRremoteESP8266.h>

#include <IRsend.h>

#include <DHT.h>

// ====================================
// WIFI
// ====================================

const char* ssid = "ioL";

const char* password = "123123123";

// ====================================
// MQTT
// ====================================

const char* mqtt_server =
"dc443b2fd4a74d1cb9c84e37d6970f68.s1.eu.hivemq.cloud";

const int mqtt_port = 8883;

const char* mqtt_user = "admin";

const char* mqtt_password = "Admin123";

// ====================================
// ROOM
// ====================================

String ROOM_ID =
"97084944-7d6b-4d04-8bf4-4d0eeadc63b8";

// ====================================
// MQTT CLIENT
// ====================================

WiFiClientSecure espClient;

PubSubClient client(
    espClient
);

// ====================================
// IR
// ====================================

const uint16_t IR_PIN = 4;

IRsend irsend(IR_PIN);

// ====================================
// DHT22
// ====================================

#define DHT_PIN 27

#define DHT_TYPE DHT22

DHT dht(
    DHT_PIN,
    DHT_TYPE
);

float roomTemperature = 0;

// ====================================
// LAST COMMAND
// ====================================

String lastButtonName = "";

// ====================================
// WIFI CONNECT
// ====================================

void connectWifi() {

    Serial.println("");

    Serial.print(
        "CONNECTING WIFI"
    );

    WiFi.begin(
        ssid,
        password
    );

    while (
        WiFi.status()
        != WL_CONNECTED
    ) {

        delay(500);

        Serial.print(".");
    }

    Serial.println("");

    Serial.println(
        "WIFI CONNECTED"
    );

    Serial.println(
        WiFi.localIP()
    );
}

// ====================================
// READ TEMPERATURE
// ====================================

float readTemperature() {

    float temperature =
        dht.readTemperature();

    if (
        isnan(temperature)
    ) {

        Serial.println(
            "FAILED TO READ DHT22"
        );

        return -1;
    }

    Serial.print(
        "ROOM TEMP => "
    );

    Serial.println(
        temperature
    );

    return temperature;
}

// ====================================
// SEND IR
// ====================================

void sendIR(

    String irName,

    uint32_t code
) {

    if (
        irName == "COOLIX"
    ) {

        irsend.sendCOOLIX(
            code,
            24
        );
    }

    else if (
        irName == "NEC"
    ) {

        irsend.sendNEC(
            code,
            32
        );
    }

    else if (
        irName == "SAMSUNG"
    ) {

        irsend.sendSAMSUNG(
            code,
            32
        );
    }

    else if (
        irName == "SONY"
    ) {

        irsend.sendSony(
            code,
            12
        );
    }

    else {

        Serial.println(
            "UNSUPPORTED IR PROTOCOL"
        );

        Serial.println(
            irName
        );

        return;
    }

    Serial.print(
        "IR SENT => "
    );

    Serial.println(
        irName
    );

    Serial.print(
        "CODE => 0x"
    );

    Serial.println(
        code,
        HEX
    );
}

// ====================================
// PROCESS COMMAND
// ====================================

void processCommand(

    String buttonName,

    String irCode,

    String irName
) {

    roomTemperature =
        readTemperature();

    if (
        roomTemperature == -1
    ) {

        return;
    }

    if (

        buttonName != "POWER_OFF" &&

        roomTemperature < 25
    ) {

        Serial.println(
            "ROOM ALREADY COOL"
        );

        Serial.println(
            "SKIP TURN ON AC"
        );

        return;
    }

    if (
        buttonName == lastButtonName
    ) {

        Serial.println(
            "SKIP SAME COMMAND"
        );

        return;
    }

    lastButtonName =
        buttonName;

    uint32_t code =

        strtoul(

            irCode.c_str(),

            NULL,

            16
        );

    Serial.println("");

    Serial.println(
        "PROCESS COMMAND"
    );

    Serial.print(
        "BUTTON => "
    );

    Serial.println(
        buttonName
    );

    Serial.print(
        "IR NAME => "
    );

    Serial.println(
        irName
    );

    Serial.print(
        "IR CODE => "
    );

    Serial.println(
        irCode
    );

    sendIR(
        irName,
        code
    );
}

// ====================================
// MQTT CALLBACK
// ====================================

void callback(

    char* topic,

    byte* payload,

    unsigned int length
) {

    Serial.println("");

    Serial.println(
        "MQTT MESSAGE RECEIVED"
    );

    String json = "";

    for (
        int i = 0;
        i < length;
        i++
    ) {

        json +=
            (char)payload[i];
    }

    DynamicJsonDocument doc(
        2048
    );

    DeserializationError error =

        deserializeJson(
            doc,
            json
        );

    if (error) {

        Serial.println(
            "JSON ERROR"
        );

        return;
    }

    String buttonName =

        doc["buttonName"]
        .as<String>();

    String irCode =

        doc["irCode"]
        .as<String>();

    String irName =

        doc["irName"]
        .as<String>();

    processCommand(
        buttonName,
        irCode,
        irName
    );
}

// ====================================
// MQTT RECONNECT
// ====================================

void reconnect() {

    while (
        !client.connected()
    ) {

        Serial.println("");

        Serial.println(
            "MQTT CONNECTING..."
        );

        String clientId =

            "ESP32_" +

            String(
                random(0xffff),
                HEX
            );

        if (

            client.connect(

                clientId.c_str(),

                mqtt_user,

                mqtt_password
            )
        ) {

            Serial.println(
                "MQTT CONNECTED"
            );

            String topic =

                "room/" +

                ROOM_ID +

                "/ac/command";

            client.subscribe(
                topic.c_str(),
                1
            );

            Serial.println(
                "SUBSCRIBED =>"
            );

            Serial.println(
                topic
            );
        }

        else {

            Serial.print(
                "MQTT FAILED => "
            );

            Serial.println(
                client.state()
            );

            delay(5000);
        }
    }
}

// ====================================
// SETUP
// ====================================

void setup() {

    Serial.begin(115200);

    irsend.begin();

    dht.begin();

    connectWifi();

    espClient.setInsecure();

    client.setServer(
        mqtt_server,
        mqtt_port
    );

    client.setCallback(
        callback
    );
}

// ====================================
// LOOP
// ====================================

void loop() {

    if (

        WiFi.status()
        != WL_CONNECTED
    ) {

        Serial.println(
            "WIFI LOST"
        );

        connectWifi();
    }

    if (
        !client.connected()
    ) {

        reconnect();
    }

    client.loop();

    delay(10);
}
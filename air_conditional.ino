#include <WiFi.h>

#include <WiFiClientSecure.h>

#include <PubSubClient.h>

#include <ArduinoJson.h>

#include <IRremoteESP8266.h>

#include <IRsend.h>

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
"574d1993-3443-47c5-abd4-9bf7fb873df4";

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
// COOLIX CODES
// ====================================

uint32_t AC_OFF  = 0xB27BE0;

uint32_t TEMP_24 = 0xB2BF40;
uint32_t TEMP_25 = 0xB2BFC0;
uint32_t TEMP_26 = 0xB2BFD0;
uint32_t TEMP_27 = 0xB2BF90;
uint32_t TEMP_28 = 0xB2BF80;

// ====================================
// LAST STATE
// ====================================

String lastStatus = "";

int lastTemp = -1;

// ====================================
// WIFI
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
// SEND IR
// ====================================

void sendAC(
    uint32_t code
) {

    irsend.sendCOOLIX(
        code,
        24
    );

    Serial.print(
        "IR SENT: "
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

    String status,

    int temp
) {

    // ================================
    // ANTI SPAM
    // ================================

    if (

        status == lastStatus &&

        temp == lastTemp
    ) {

        Serial.println(
            "SKIP SAME COMMAND"
        );

        return;
    }

    lastStatus = status;

    lastTemp = temp;

    // ================================
    // OFF
    // ================================

    if (status == "OFF") {

        Serial.println(
            "TURN OFF"
        );

        sendAC(
            AC_OFF
        );

        return;
    }

    // ================================
    // ON
    // ================================

    Serial.print(
        "TEMP: "
    );

    Serial.println(
        temp
    );

    switch(temp) {

        case 24:

            sendAC(
                TEMP_24
            );

            break;

        case 25:

            sendAC(
                TEMP_25
            );

            break;

        case 26:

            sendAC(
                TEMP_26
            );

            break;

        case 27:

            sendAC(
                TEMP_27
            );

            break;

        case 28:

            sendAC(
                TEMP_28
            );

            break;

        default:

            sendAC(
                TEMP_24
            );

            break;
    }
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

    Serial.print(
        "TOPIC: "
    );

    Serial.println(
        topic
    );

    // ================================
    // PAYLOAD
    // ================================

    String json = "";

    for (
        int i = 0;
        i < length;
        i++
    ) {

        json +=
            (char)payload[i];
    }

    Serial.println(
        json
    );

    // ================================
    // JSON
    // ================================

    DynamicJsonDocument doc(
        1024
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

    // ================================
    // DATA
    // ================================

    String status =
        doc["status"];

    int temperature =
        doc["temperature"];

    Serial.print(
        "STATUS: "
    );

    Serial.println(
        status
    );

    Serial.print(
        "TEMP: "
    );

    Serial.println(
        temperature
    );

    // ================================
    // PROCESS
    // ================================

    processCommand(

        status,

        temperature
    );
}

// ====================================
// MQTT CONNECT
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

            String(random(0xffff),
            HEX);

        // ============================
        // CONNECT
        // ============================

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

            // ========================
            // TOPIC
            // ========================

            String topic =

                "room/" +

                ROOM_ID +

                "/ac/command";

            // ========================
            // SUBSCRIBE
            // ========================

            client.subscribe(
                topic.c_str(),
                1
            );

            Serial.println(
                "SUBSCRIBED:"
            );

            Serial.println(
                topic
            );
        }

        else {

            Serial.print(
                "MQTT FAILED: "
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

    // ================================
    // IR
    // ================================

    irsend.begin();

    // ================================
    // WIFI
    // ================================

    connectWifi();

    // ================================
    // TLS
    // ================================

    espClient.setInsecure();

    // ================================
    // MQTT
    // ================================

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

    // ================================
    // WIFI RECONNECT
    // ================================

    if (

        WiFi.status()
        != WL_CONNECTED
    ) {

        Serial.println(
            "WIFI LOST"
        );

        connectWifi();
    }

    // ================================
    // MQTT RECONNECT
    // ================================

    if (
        !client.connected()
    ) {

        reconnect();
    }

    // ================================
    // MQTT LOOP
    // ================================

    client.loop();

    delay(10);
}
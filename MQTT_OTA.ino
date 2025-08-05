#include <WiFi.h>
#include <PubSubClient.h>
#include <HTTPUpdate.h>

const char* ssid = "ooredoo-5D8B79"; 
const char* password = "6EF57E0FWk#86";

const char* mqttServer = "test.mosquitto.org";
const int mqttPort = 1883;

WiFiClient wifiClient;
PubSubClient client(wifiClient);

String firmwareUrl = "";  

void callback(char* topic, byte* payload, unsigned int length) {
  String message = "";
  for (int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  if (String(topic) == "update/info") {
    firmwareUrl = message;
    Serial.println("URL du firmware reçue : " + firmwareUrl);
    client.publish("update/ack", "URL reçue");
  }

  if (String(topic) == "update/start") {
    if (firmwareUrl != "") {
      Serial.println("🔁 Lancement de l'OTA...");
      t_httpUpdate_return ret = httpUpdate.update(wifiClient, firmwareUrl);
      switch (ret) {
        case HTTP_UPDATE_FAILED:
          Serial.printf("❌ OTA échouée : %s\n", httpUpdate.getLastErrorString().c_str());
          break;
        case HTTP_UPDATE_NO_UPDATES:
          Serial.println("ℹ️ Aucun nouveau firmware.");
          break;
        case HTTP_UPDATE_OK:
          Serial.println("✅ Mise à jour réussie !");
          break;
      }
    } else {
      Serial.println("⚠️ Aucun lien firmware reçu !");
    }
  }
}

void reconnect() {
  while (!client.connected()) {
    if (client.connect("esp32Client")) {
      client.subscribe("update/info");
      client.subscribe("update/start");
    } else {
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  client.setServer(mqttServer, mqttPort);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();
}

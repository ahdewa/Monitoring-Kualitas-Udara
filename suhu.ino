KODE ESP NODEMCU

#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

// ===== WIFI =====
const char* ssid     = "DEWA DEWI 01";
const char* password = "generasibiru0102";

// ===== MQTT (HiveMQ Cloud) =====
const char* mqtt_host = "2a831c699a7d4afea9051f1d9b840fac.s1.eu.hivemq.cloud";
const int   mqtt_port = 8883;           // MQTT TLS
const char* mqtt_user = "dewaiot";
const char* mqtt_pass = "Dewa1234";
const char* mqtt_topic = "kandang/sensor";

WiFiClientSecure secureClient;
PubSubClient client(secureClient);

// ================= WIFI =================
void setup_wifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi CONNECTED");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

// ================= MQTT =================
void reconnect() {
  while (!client.connected()) {
    Serial.print("MQTT TLS... ");

    String clientId = "NodeMCU-";
    clientId += String(ESP.getChipId(), HEX);

    // connect pakai username & password HiveMQ Cloud
    if (client.connect(clientId.c_str(), mqtt_user, mqtt_pass)) {
      Serial.println("CONNECTED");
    } else {
      Serial.print("FAILED rc=");
      Serial.println(client.state());
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(9600);   // harus sama dengan Arduino UNO
  setup_wifi();

  // Demo cepat: lewati verifikasi sertifikat TLS
  // Untuk production: gunakan CA cert.
  secureClient.setInsecure();

  client.setServer(mqtt_host, mqtt_port);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  if (Serial.available()) {
    String data = Serial.readStringUntil('\n');
    data.trim();

    // format dari UNO: DATA,suhu,hum,amonia_raw,fan(0/1)
    if (data.startsWith("DATA")) {
      int suhu, hum, amonia, kipas;

      int ok = sscanf(data.c_str(), "DATA,%d,%d,%d,%d", &suhu, &hum, &amonia, &kipas);
      if (ok == 4) {
        String kipasStatus = (kipas == 1) ? "ON" : "OFF";

        // payload teks (sesuai parser web kamu)
        String payload = "";
        payload += "Suhu        = " + String(suhu) + " C\n";
        payload += "Kelembaban  = " + String(hum) + " %\n";
        payload += "Amonia      = " + String(amonia) + "\n";
        payload += "Kipas       = " + kipasStatus;

        boolean sent = client.publish(mqtt_topic, payload.c_str());
        Serial.println(sent ? "Publish OK" : "Publish FAIL");
      } else {
        Serial.println("Parse gagal: " + data);
      }
    }
  }
}
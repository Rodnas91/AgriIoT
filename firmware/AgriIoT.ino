
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Wire.h>
#include <BH1750.h>

// Wi-Fi
const char* ssid = "";
const char* password = "";

// Szerver
const char* serverURL = "https://example.com/iot/api/fogad.php";
const char* apiKey = "";
 
 // Szenzorok
BH1750 lightMeter;
const int soilPin = 34;

// Időzítések
const unsigned long MERES_IDOKOZ = 30000;
const unsigned long WIFI_IDOKOZ = 15000;

unsigned long utolsoMeres = 0;
unsigned long utolsoWifiProba = 0;

bool wifiKapcsolodva = false;
bool elsoMeres = true;

// Wi-Fi kapcsolat ellenőrzése
void wifiEllenorzes() {
  unsigned long most = millis();

  if (WiFi.status() == WL_CONNECTED) {
    if (!wifiKapcsolodva) {
      wifiKapcsolodva = true;

      Serial.println("\nWi-Fi: CSATLAKOZVA");
      Serial.print("IP-cim: ");
      Serial.println(WiFi.localIP());
      Serial.print("Jelerosseg: ");
      Serial.print(WiFi.RSSI());
      Serial.println(" dBm");
    }
    return;
  }

  if (wifiKapcsolodva) {
    wifiKapcsolodva = false;
    Serial.println("Wi-Fi kapcsolat megszakadt!");
  }

  if (most - utolsoWifiProba >= WIFI_IDOKOZ) {
    utolsoWifiProba = most;

    Serial.println("Wi-Fi ujracsatlakozasi kiserlet...");
    WiFi.reconnect();
  }
}

// Inicializálás
void setup() {
  Serial.begin(115200);
  delay(1000);

  Wire.begin(21, 22);

  if (lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE, 0x23)) {
    Serial.println("BH1750: OK");
  } else {
    Serial.println("BH1750: HIBA");
  }

  analogReadResolution(12);

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid, password);

  utolsoWifiProba = millis();

  Serial.println("Wi-Fi csatlakozas elinditva...");
}

// Mérés és adatküldés
void meresEsAdatkuldes() {
  float lux = lightMeter.readLightLevel();
  int soilValue = analogRead(soilPin);

  Serial.println("------------------------");

  Serial.print("Fenyero: ");
  Serial.print(lux, 2);
  Serial.println(" lux");

  Serial.print("Talajnedvesseg (ADC): ");
  Serial.println(soilValue);

  // Mérési hiba ellenőrzése
  if (!isfinite(lux) || lux < 0 ||
      soilValue < 0 || soilValue > 4095) {
    Serial.println("HIBA: Ervenytelen meresi adat!");
    return;
  }

  // Hálózati kapcsolat ellenőrzése
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("HIBA: Nincs Wi-Fi kapcsolat.");
    Serial.println("A meres megtortent, adatkuldes kihagyva.");
    return;
  }

  Serial.print("Wi-Fi jelerosseg: ");
  Serial.print(WiFi.RSSI());
  Serial.println(" dBm");

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.setConnectTimeout(5000);
  http.setTimeout(10000);

  if (!http.begin(client, serverURL)) {
    Serial.println("HIBA: HTTPS kapcsolat inditasa sikertelen.");
    return;
  }

  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-API-Key", apiKey);

  String json = "{\"lux\":" + String(lux, 2) +
                ",\"soil_adc\":" + String(soilValue) + "}";

  int code = http.POST(json);

  Serial.print("Szerver HTTP valasz: ");
  Serial.println(code);

  if (code == 200) {
    Serial.println("Adatkuldes sikeres!");
    Serial.println(http.getString());
  } else if (code > 0) {
    Serial.println("HIBA: Szerveroldali hiba.");
    Serial.println(http.getString());
  } else {
    Serial.println("HIBA: HTTPS kommunikacios hiba.");
    Serial.println(http.errorToString(code));
  }

  http.end();
}

// Főprogram
void loop() {
  wifiEllenorzes();

  unsigned long most = millis();

  if (elsoMeres || most - utolsoMeres >= MERES_IDOKOZ) {
    elsoMeres = false;
    utolsoMeres = most;

    meresEsAdatkuldes();
  }

  delay(100);
}


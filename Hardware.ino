#include <WiFi.h>
#include <Firebase_ESP_Client.h>
#include <TinyGPSPlus.h>

// ================= WIFI =================
#define WIFI_SSID "realme"
#define WIFI_PASSWORD "123456788"
 
// ============== FIREBASE =================
#define API_KEY "AIzaSyANkSy9yGcORlDYCLIQ9nW1RWNXbp3sqXM"
#define DATABASE_URL "https://bus-tracker-5ef06-default-rtdb.asia-southeast1.firebasedatabase.app"

// ============== GPS ======================
TinyGPSPlus gps;
#define gpsSerial Serial2   // RX=16, TX=17

//=========== LED ==========
#define LED_PIN 2
// ========== FIREBASE OBJECTS ============
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

unsigned long lastUpload = 0;

void setup() {
   
  Serial.begin(115200);
  
  pinMode(LED_PIN, OUTPUT); 
  // GPS Serial (RX=16, TX=17)
  gpsSerial.begin(9600, SERIAL_8N1, 16, 17);

  // ================= WiFi =================
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");
  Serial.println(WiFi.localIP());

  // =============== Firebase Config ===============
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  // Anonymous Sign Up (IMPORTANT)
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("Firebase Anonymous SignUp OK");
  } else {
    Serial.printf("SignUp Error: %s\n", config.signer.signupError.message.c_str());
  }

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);

  Serial.println("Firebase Initialized");
}

void loop() {

  // Read GPS continuously
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }

  // Check if GPS fix is valid
  if (gps.location.isValid() && gps.satellites.value() >= 3) {

    if (millis() - lastUpload > 5000) {   // 10 seconds interval
      lastUpload = millis();
      sendToFirebase();
    }

  } else {
    Serial.println("Waiting for valid GPS fix...");
    delay(2000);
  }
}

void sendToFirebase() {

  float latitude  = gps.location.lat();
  float longitude = gps.location.lng();
  float altitude  = gps.altitude.meters();
  float speed     = gps.speed.kmph();

  Serial.println("\nSending Data To Firebase...");
  Serial.println("Latitude: " + String(latitude, 6));
  Serial.println("Longitude: " + String(longitude, 6));
  Serial.println("Altitude: " + String(altitude));
  Serial.println("Speed: " + String(speed));

  // Create JSON object
  FirebaseJson json;
  json.set("latitude", latitude);
  json.set("longitude", longitude);
  json.set("altitude", altitude);
  json.set("speed", speed);
  json.set("timestamp", millis());

  // Upload JSON to path bus_1
  if (Firebase.RTDB.setJSON(&fbdo, "bus_2", &json)) {
    Serial.println("Data Uploaded Successfully\n");

    digitalWrite(LED_PIN, HIGH);  // Turn LED ON
    delay(1000);                  // Wait 1 second

    digitalWrite(LED_PIN, LOW);   // Turn LED OFF
    delay(1000);  
         
  } else {
    Serial.println("Upload Failed");
    Serial.println("Reason: " + fbdo.errorReason());
  }
}
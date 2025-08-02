#include <WiFi.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>

// === WiFi config ===
const char* ssid = "Galaxy A31334E";
const char* password = "888888888";

// === ThingSpeak config ===
const char* thingspeakApiKey = "TIK2NBELG4ATLKXJ";
const char* thingspeakServer = "api.thingspeak.com";

// === Pins capteurs et servos ===
const int TRIG_ENTREE = 14;
const int ECHO_ENTREE = 12;
const int SERVO_ENTREE_PIN = 27;
Servo servoEntree;

const int TRIG_SORTIE = 0;
const int ECHO_SORTIE = 2;
const int SERVO_SORTIE_PIN = 4;
Servo servoSortie;

// === Paramètres ===
const int DISTANCE_TRIGGER = 4;       // cm
const int SERVO_OPEN_ANGLE = 90;
const int SERVO_CLOSED_ANGLE = 0;
const int DURATION_OPEN_MS = 1000;    // servo open time

// === Lire distance ===
long readDistanceCM(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  long duration = pulseIn(echoPin, HIGH, 30000); // max 30ms
  if (duration == 0) return 999; // aucun écho
  return (duration * 0.0343) / 2;
}

// === Envoyer état à ThingSpeak ===
void sendServoState(int entreeState, int sortieState) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;

    String url = String("http://") + thingspeakServer + "/update?api_key=" + thingspeakApiKey;
    url += "&field1=" + String(entreeState);
    url += "&field2=" + String(sortieState);

    http.begin(url);
    int httpCode = http.GET();
    if (httpCode > 0) {
      Serial.printf("✅ ThingSpeak OK: Code %d\n", httpCode);
    } else {
      Serial.printf("❌ Erreur HTTP: %s\n", http.errorToString(httpCode).c_str());
    }
    http.end();
  } else {
    Serial.println("🚫 WiFi non connecté");
  }
}

void setup() {
  Serial.begin(115200);

  // Connexion WiFi
  WiFi.begin(ssid, password);
  Serial.print("Connexion WiFi...");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" ✅ Connecté");

  // Setup capteurs/servos
  pinMode(TRIG_ENTREE, OUTPUT);
  pinMode(ECHO_ENTREE, INPUT);
  servoEntree.attach(SERVO_ENTREE_PIN);
  servoEntree.write(SERVO_CLOSED_ANGLE);

  pinMode(TRIG_SORTIE, OUTPUT);
  pinMode(ECHO_SORTIE, INPUT);
  servoSortie.attach(SERVO_SORTIE_PIN);
  servoSortie.write(SERVO_CLOSED_ANGLE);
}

void loop() {
  // --- Détection entrée ---
  long distanceEntree = readDistanceCM(TRIG_ENTREE, ECHO_ENTREE);
  if (distanceEntree > 0 && distanceEntree <= DISTANCE_TRIGGER) {
    Serial.println("🚗 Voiture détectée à l'entrée !");
    servoEntree.write(SERVO_OPEN_ANGLE);

    Serial.println("Envoi vers ThingSpeak: field1=1, field2=0");
    sendServoState(1, 0);

    delay(DURATION_OPEN_MS);
    servoEntree.write(SERVO_CLOSED_ANGLE);

    delay(5000);

    Serial.println("Envoi vers ThingSpeak: field1=0, field2=0");
    sendServoState(0, 0);
  }

  // --- Détection sortie ---
  long distanceSortie = readDistanceCM(TRIG_SORTIE, ECHO_SORTIE);
  if (distanceSortie > 0 && distanceSortie <= DISTANCE_TRIGGER) {
    Serial.println("🚙 Voiture détectée à la sortie !");
    servoSortie.write(SERVO_OPEN_ANGLE);

    Serial.println("Envoi vers ThingSpeak: field1=0, field2=1");
    sendServoState(0, 1);

    delay(DURATION_OPEN_MS);
    servoSortie.write(SERVO_CLOSED_ANGLE);

    delay(5000);

    Serial.println("Envoi vers ThingSpeak: field1=0, field2=0");
    sendServoState(0, 0);
  }

  delay(200);  // Pause légère
}

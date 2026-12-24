const char* ssid = "Esha";
const char* password = "eshaazazii";
String botToken = "9190588900:AAE5tiqP4Dzxviu5aSXyjw0g7TbMVqt2Az4";
String chatID = "1156175350";

#include <DHT.h>
#include <Servo.h>

#define RAIN_SENSOR 12
#define DHTPIN 11
#define DHTTYPE DHT22
#define SERVO_PIN 13
#define BUZZER 10

DHT dht(DHTPIN, DHTTYPE);
Servo myServo;

bool covered = false;

// Laraskan masa mengikut pergerakan ampaian
int moveTime = 500;

void setup() {
  Serial.begin(115200);

  pinMode(RAIN_SENSOR, INPUT);
  pinMode(BUZZER, OUTPUT);

  dht.begin();
  myServo.attach(SERVO_PIN);

  myServo.write(90);
  digitalWrite(BUZZER, LOW);
}

void loop() {

  int rain = digitalRead(RAIN_SENSOR);

  // SITUASI 1: HUJAN
  if (rain == LOW && covered == false) {

    Serial.println("\nRAIN DETECTED!");
    Serial.println("Clothesline Moving Inside");

    // Buzzer berbunyi
    digitalWrite(BUZZER, HIGH);

    // Servo menarik ampaian masuk
    myServo.write(180);
    delay(800); //BAHAGIAN SINI KENA ADJUST UNTUK CENTER KAN SERVO

    // Servo berhenti
    myServo.write(90);

    covered = true;

    // Buzzer berbunyi selama 5 saat
    delay(5000 - moveTime);
    digitalWrite(BUZZER, LOW);
  }

  // SITUASI 2: HUJAN BERHENTI
  else if (rain == HIGH && covered == true) {

    float temperature = dht.readTemperature();

    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" C");

    // Tunggu sehingga suhu 34°C atau lebih
    if (!isnan(temperature) && temperature >= 34) {

      Serial.println("\nTemperature Reached 34 C!");
      Serial.println("Clothesline Moving Outside");

      // Servo menarik ampaian keluar
      myServo.write(0);
      delay(1200);  //BAHAGIAN SINI KENA ADJUST UNTUK CENTER KAN SERVO

      // Servo berhenti
      myServo.write(90);

      covered = false;
    }

    else {
      Serial.println("\nWaiting for Suitable Temperature");
      Serial.println("Clothesline Remains Under Roof");
    }
  }

  delay(2000);
}
  


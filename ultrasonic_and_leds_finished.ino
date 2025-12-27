#include <esp_now.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Ultrasonic.h>
#include <WiFi.h>

#define trigPin 26
#define echoPin 25

LiquidCrystal_I2C lcd(0x27, 20, 4);
Ultrasonic ultrasonic(25, 26);

int distance;
bool previousReadyToCharge = false;

typedef struct struct_message {
    int distance;
    bool readyToCharge;
} struct_message;

struct_message myData;

void broadcast(const struct_message &data) 
{
  uint8_t broadcastAddress[] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  esp_now_peer_info_t peerInfo = {};
  memcpy(&peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;  // use the current channel
  peerInfo.encrypt = false;

  // Try adding the peer again every time we broadcast
  if (esp_now_is_peer_exist(broadcastAddress)) {
    esp_now_del_peer(broadcastAddress);
  }
  esp_now_add_peer(&peerInfo);
  esp_err_t result = esp_now_send(broadcastAddress, (const uint8_t *)&data, sizeof(data));
  if (result != ESP_OK) {
    Serial.printf("Error sending: %s\n", esp_err_to_name(result));
  }
}

void setup() {
  Serial.begin(9600);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);

  // Define pin modes for the LEDs
  pinMode(19, OUTPUT); // Green LED
  pinMode(18, OUTPUT); // Red LED

  // Ensure all LEDs are turned off at the start
  digitalWrite(19, LOW); //green
  digitalWrite(18, LOW); //red

  WiFi.mode(WIFI_AP_STA);  // Try changing to AP_STA mode
  WiFi.disconnect();  // Ensure the WiFi driver does not connect to an AP

  if (esp_now_init() != ESP_OK) 
  {
    Serial.println("ESP-NOW initialization failed");
    return;
  }
}

void loop() 
{
  distance = ultrasonic.read(); 
  myData.distance = distance;
  myData.readyToCharge = (distance <= 30 && distance >= 5);

  if (myData.readyToCharge != previousReadyToCharge) {
    lcd.clear();
    if (myData.readyToCharge) {
      lcd.setCursor(0, 0);
      Serial.print (distance);
      Serial.println (" cm");
      Serial.println("Ready to charge");
      lcd.print("Ready to charge");
      digitalWrite(18, LOW); //red off
      digitalWrite(19, HIGH); //green on
    } else if (distance > 30) {
      lcd.setCursor(0, 0);
      lcd.print("Not ready to charge.");
      Serial.println("Not ready to charge. Please adjust to right.");
      lcd.setCursor(0, 1);
      lcd.print("Please adjust to");
      lcd.setCursor(0, 2);
      lcd.print("the right.");
      digitalWrite(18, HIGH); //red on
      digitalWrite(19, LOW); //green off
    } else if (distance < 5) {
      lcd.setCursor(0, 0);
      Serial.println("Not ready to charge. Please adjust to the left.");
      lcd.print("Not ready to charge.");
      lcd.setCursor(0, 1);
      lcd.print("Please adjust to");
      lcd.setCursor(0, 2);
      lcd.print("the left.");
      digitalWrite(18, HIGH); //red on
      digitalWrite(19, LOW); //green off
    }
    previousReadyToCharge = myData.readyToCharge;
  }

  broadcast(myData);
  delay(2000);
}

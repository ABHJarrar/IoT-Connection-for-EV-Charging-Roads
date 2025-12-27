#include <esp_now.h>
#include <WiFi.h>

bool previousReadyToCharge = false;

// Structure to receive data
typedef struct struct_message {
    int distance;
    bool readyToCharge;
} struct_message;

// Create a struct_message called incomingData
struct_message incomingData;

// Callback when data is received
void OnDataRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
    memcpy(&incomingData, data, sizeof(incomingData));

    int distance = incomingData.distance;
    bool readyToCharge = incomingData.readyToCharge;

    if (readyToCharge != previousReadyToCharge) {
        Serial.print("Received distance: ");
        Serial.print(distance);
        Serial.println(" cm");

        if (readyToCharge) {
            Serial.println("Ready to charge");
        } else if (distance > 30) {
            Serial.println("Not ready to charge. Please adjust to the right.");
        } else if (distance < 5) {
            Serial.println("Not ready to charge. Please adjust to the left.");
        }
        previousReadyToCharge = readyToCharge;
    }
}

void setup() {
    // Initialize Serial Monitor
    Serial.begin(115200);

    // Set device as a Wi-Fi Station
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();  // Ensure the WiFi driver does not connect to an AP

    // Init ESP-NOW
    if (esp_now_init() != ESP_OK) {
        Serial.println("Error initializing ESP-NOW");
        return;
    }

    // Register for a callback function that will be called when data is received
    esp_now_register_recv_cb(OnDataRecv);
}

void loop() {
    // Nothing to do here, waiting for messages
}

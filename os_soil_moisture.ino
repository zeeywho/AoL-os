#include <Arduino.h>

/* =======================
   PIN CONFIGURATION
   ======================= */
#define SOIL_PIN        34   // Soil moisture sensor (ADC)
#define LED_PIN         2    // LED irrigation indicator
#define ERROR_LED_PIN   15   // LED sensor failure indicator

/* =======================
   THRESHOLD VALUE
   ======================= */
#define MOISTURE_THRESHOLD 2000

/* =====================================================
   SOAL NO. 4
   - Queue for task synchronization
   ===================================================== */
QueueHandle_t soilQueue;

/* =====================================================
   SOAL NO. 2
   - Periodic soil moisture sensor reading
   - Higher priority task
   SOAL NO. 4
   - Sensor failure handling
   - Sending data using Queue
   ===================================================== */
void soilSensorTask(void *pvParameters) {
  int sensorValue;

  while (1) {

    // Read soil moisture sensor (SOAL NO. 2)
    sensorValue = analogRead(SOIL_PIN);

    // Handle sensor failure (SOAL NO. 4)
    if (sensorValue < 0 || sensorValue > 4095) {
      digitalWrite(ERROR_LED_PIN, HIGH);
    } else {
      digitalWrite(ERROR_LED_PIN, LOW);

      // Send sensor data to LED task via Queue (SOAL NO. 4)
      xQueueSend(soilQueue, &sensorValue, portMAX_DELAY);
    }

    // Reduce reading frequency to save power (SOAL NO. 3)
    vTaskDelay(pdMS_TO_TICKS(5000)); // 5 seconds
  }
}

/* =====================================================
   SOAL NO. 2
   - LED control logic based on sensor data
   SOAL NO. 4
   - Receive data from Queue
   ===================================================== */
void ledControlTask(void *pvParameters) {
  int receivedValue;

  while (1) {

    // Receive data from sensor task (SOAL NO. 4)
    if (xQueueReceive(soilQueue, &receivedValue, portMAX_DELAY)) {

      // Turn LED ON/OFF based on moisture level (SOAL NO. 2)
      if (receivedValue < MOISTURE_THRESHOLD) {
        digitalWrite(LED_PIN, HIGH);   // Irrigation needed
      } else {
        digitalWrite(LED_PIN, LOW);    // Soil is moist
      }
    }
  }
}

/* =====================================================
   SOAL NO. 3
   - ESP32 low power feature
   ===================================================== */
void enterLowPowerMode() {
  esp_sleep_enable_timer_wakeup(10 * 1000000); // 10 seconds
  esp_light_sleep_start();
}

/* =======================
   SETUP FUNCTION
   ======================= */
void setup() {
  Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  pinMode(ERROR_LED_PIN, OUTPUT);
  pinMode(SOIL_PIN, INPUT);

  // Create Queue (SOAL NO. 4)
  soilQueue = xQueueCreate(5, sizeof(int));

  // Sensor Task with higher priority (SOAL NO. 2)
  xTaskCreatePinnedToCore(
    soilSensorTask,
    "Soil Sensor Task",
    2048,
    NULL,
    2,
    NULL,
    1
  );

  // LED Control Task with lower priority (SOAL NO. 2)
  xTaskCreatePinnedToCore(
    ledControlTask,
    "LED Control Task",
    2048,
    NULL,
    1,
    NULL,
    1
  );
}

/* =======================
   LOOP FUNCTION
   ======================= */
void loop() {
  // Empty – handled by FreeRTOS
}

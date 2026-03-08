#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "dht.c"
#include "lcd.c"
#include "wifi.c"
#include "ttmqXD.c" 

// ---------------------------------------------------------
// 🔥 กำหนดขาพินใหม่ให้ตรงกับสายไฟในรูปเป๊ะๆ 100% 🔥
// ---------------------------------------------------------
#define DHT_PIN 14   // เซนเซอร์อุณหภูมิ (สายสีเขียวต่อขา 14)
#define LDR_PIN 4    // เซนเซอร์แสง (สายสีเขียวต่อขา 4)
#define PIR_PIN 16   // เซนเซอร์ PIR (สายสีเขียวต่อขา 16)
#define BTN_PIN 12   // ปุ่มกด (สายสีเขียวต่อขา 12)
#define LED_PIN 15   // หลอด LED (สายสีเขียวต่อขา 15)
#define LCD_SDA 21
#define LCD_SCL 22

// ระบุ Port 1883 ไปเลย เพื่อแก้ปัญหา Error Hostname 202 ใน Wokwi
char *broker = "mqtt://broker.emqx.io:1883"; 
char *sub_topic = "UR/Button"; 

void app_main() {
  // 1. เชื่อมต่อ WiFi และ MQTT
  wifi_connect_init();
  wifi_connect_sta("Wokwi-GUEST", "", 10000);
  mqtt_init(broker, sub_topic);
  
  // 2. ตั้งค่า GPIO (โหดๆ ป้องกันขาลอย)
  gpio_config_t in_conf = {};
  in_conf.intr_type = GPIO_INTR_DISABLE;
  in_conf.mode = GPIO_MODE_INPUT;
  in_conf.pin_bit_mask = (1ULL << LDR_PIN) | (1ULL << PIR_PIN) | (1ULL << BTN_PIN);
  in_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
  in_conf.pull_up_en = GPIO_PULLUP_ENABLE; // เปิด Pull-up ให้ทุกตัวกันสวิง
  gpio_config(&in_conf);
  
  gpio_config_t out_conf = {};
  out_conf.intr_type = GPIO_INTR_DISABLE;
  out_conf.mode = GPIO_MODE_OUTPUT;
  out_conf.pin_bit_mask = (1ULL << LED_PIN);
  out_conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
  out_conf.pull_up_en = GPIO_PULLUP_DISABLE;
  gpio_config(&out_conf);

  // 3. เริ่มต้นจอ LCD และ DHT22
  dht_handle_t *p_dht = dth_init(DHT_PIN);
  lcdInit(LCD_SDA, LCD_SCL);
  
  // ตัวแปรเก็บสถานะระบบ
  bool is_auto_mode = true; 
  int led_state = 0;        
  int last_btn_state = 1;
  float temperature = 0.0;
  float humidity = 0.0;
  
  // ตัวจัดการเวลา (แยกทำงานจะได้ไม่หน่วงกัน)
  uint32_t last_lcd_update = 0;
  uint32_t last_dht_read = 0;
  uint32_t last_mqtt_publish = 0;

  // ปิดไฟเป็นค่าเริ่มต้น
  gpio_set_level(LED_PIN, 0);

  while (true) {
    // -----------------------------------------------------
    // ส่วนที่ 1: อ่านเซนเซอร์และปุ่มกด (รันตลอดเวลา)
    // -----------------------------------------------------
    int ldr_val = gpio_get_level(LDR_PIN);
    int pir_val = gpio_get_level(PIR_PIN);
    int btn_state = gpio_get_level(BTN_PIN);

    bool button_pressed = false;

    // ตรวจจับการกดปุ่ม (บอร์ด)
    if (btn_state == 0 && last_btn_state == 1) {
        button_pressed = true;
    }
    last_btn_state = btn_state;

    // ตรวจจับคำสั่งจาก MQTT
    if (mqtt_button == 1) {
        button_pressed = true;
        mqtt_button = 0; 
    }

    // -----------------------------------------------------
    // ส่วนที่ 2: ลอจิกปุ่มกดและโหมดการทำงาน
    // -----------------------------------------------------
    if (button_pressed) {
        is_auto_mode = !is_auto_mode;  // สลับโหมด
        led_state = !led_state;        // สลับไฟ (ตามตารางข้อ 7)
        gpio_set_level(LED_PIN, led_state);
    }

    // ลอจิกโหมด Auto (อัปเดตไฟแบบ Real-time ตามเซนเซอร์)
    if (is_auto_mode) {
        if (ldr_val == 1 && pir_val == 1) {
            led_state = 1;
        } else {
            led_state = 0;
        }
        gpio_set_level(LED_PIN, led_state);
    }

    // -----------------------------------------------------
    // ส่วนที่ 3: อ่านค่า DHT22 (ทุก 2.5 วินาที)
    // -----------------------------------------------------
    if (xTaskGetTickCount() - last_dht_read > pdMS_TO_TICKS(2500)) {
        if (dht_get_raw(p_dht) == DHT_OK) {
            temperature = dht_get_temperature(p_dht);
            humidity = dht_get_humidity(p_dht);
        }
        last_dht_read = xTaskGetTickCount();
    }

    // -----------------------------------------------------
    // ส่วนที่ 4: ส่งข้อมูลขึ้น Node-RED (ทุก 2.5 วินาที)
    // -----------------------------------------------------
    if (xTaskGetTickCount() - last_mqtt_publish > pdMS_TO_TICKS(2500)) {
        char tempStr[10], humStr[10], ldrStr[10], pirStr[10], modeStr[10];
        snprintf(tempStr, sizeof(tempStr), "%.1f", temperature);
        snprintf(humStr, sizeof(humStr), "%.1f", humidity);
        snprintf(ldrStr, sizeof(ldrStr), "%s", ldr_val ? "HIGH" : "LOW");
        snprintf(pirStr, sizeof(pirStr), "%s", pir_val ? "HIGH" : "LOW");
        snprintf(modeStr, sizeof(modeStr), "%s", is_auto_mode ? "auto" : "manual");

        // 🔥 แก้บั๊ก MQTT หลุด: เปลี่ยนใช้ QoS 0 (เลข 0 ตัวรองสุดท้าย) จะเสถียรสุดบน Wokwi
        esp_mqtt_client_publish(client, "UR/temp", tempStr, strlen(tempStr), 0, 0);
        esp_mqtt_client_publish(client, "UR/hum", humStr, strlen(humStr), 0, 0);
        esp_mqtt_client_publish(client, "UR/LDR", ldrStr, strlen(ldrStr), 0, 0);
        esp_mqtt_client_publish(client, "UR/PIR", pirStr, strlen(pirStr), 0, 0);
        esp_mqtt_client_publish(client, "UR/LED/mode", modeStr, strlen(modeStr), 0, 0);
        
        last_mqtt_publish = xTaskGetTickCount();
    }
    
    // -----------------------------------------------------
    // ส่วนที่ 5: อัปเดตจอ LCD (ทุก 0.5 วินาที)
    // -----------------------------------------------------
    if (xTaskGetTickCount() - last_lcd_update > pdMS_TO_TICKS(500)) {
        char line0[21], line1[21], line2[21], line3[21];
        snprintf(line0, sizeof(line0), "Temp: %.1f C        ", temperature);
        snprintf(line1, sizeof(line1), "Hum: %.1f %%        ", humidity);
        snprintf(line2, sizeof(line2), "LDR:%-4s PIR:%-4s", (ldr_val ? "HIGH" : "LOW "), (pir_val ? "HIGH" : "LOW "));
        snprintf(line3, sizeof(line3), "Mode:%-5s LED:%-3s", (is_auto_mode ? "Auto" : "Manu"), (led_state ? "ON " : "OFF"));

        lcdPrint(0, 0, line0);
        lcdPrint(1, 0, line1);
        lcdPrint(2, 0, line2);
        lcdPrint(3, 0, line3);
        
        last_lcd_update = xTaskGetTickCount();
    }

    // ประมวลผลลูปหลักไวๆ ให้ปุ่มกดทำงานลื่นไหล (หน่วงแค่ 50ms)
    vTaskDelay(50 / portTICK_PERIOD_MS);
  }
}
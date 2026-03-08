#include <stdio.h>
#include <string.h>
#include "esp_wifi.h"
#include "esp_netif.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"

static esp_netif_t *esp_netif;
static EventGroupHandle_t wifi_events;
static int CONNECTED = BIT0;
static int DISCONNECTED = BIT1;

void event_handler(void *event_handler_arg, esp_event_base_t event_base,
                   int32_t event_id, void *event_data)
{
  switch (event_id)
  {
  case WIFI_EVENT_STA_START:
    printf("WIFI_EVENT_STA_START\n");
    esp_wifi_connect();
    break;
  case WIFI_EVENT_STA_CONNECTED:
    printf("WIFI_EVENT_STA_CONNECTED\n");
    break;
  case WIFI_EVENT_STA_DISCONNECTED:
    printf("WIFI_EVENT_STA_DISCONNECTED\n");
    xEventGroupSetBits(wifi_events, DISCONNECTED);
    break;
  case IP_EVENT_STA_GOT_IP:
    printf("IP_EVENT_STA_GOT_IP\n");
    xEventGroupSetBits(wifi_events, CONNECTED);
    break;
  default:
    break;
  }
}

void wifi_connect_init(void){
  nvs_flash_init();
  esp_netif_init();
  esp_event_loop_create_default();
  wifi_init_config_t wifi_init_config = WIFI_INIT_CONFIG_DEFAULT();
  esp_wifi_init(&wifi_init_config);
  esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, event_handler, NULL);
  esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, event_handler, NULL);
  esp_wifi_set_storage(WIFI_STORAGE_RAM);
}

bool wifi_connect_sta(char *ssid, char *pass, int timeout){
  wifi_events = xEventGroupCreate();
  esp_netif = esp_netif_create_default_wifi_sta();
  esp_wifi_set_mode(WIFI_MODE_STA);

  wifi_config_t wifi_config = {};
  strncpy((char *)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid) - 1);
  strncpy((char *)wifi_config.sta.password, pass, sizeof(wifi_config.sta.password) - 1);
  esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
  esp_wifi_start();

  EventBits_t result = xEventGroupWaitBits(wifi_events, CONNECTED | DISCONNECTED, true, false, pdMS_TO_TICKS(timeout));
  if (result == CONNECTED){ return true; }
  else{ return false; } 
}
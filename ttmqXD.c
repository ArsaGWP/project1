#include <stdio.h>
#include "nvs_flash.h"
#include "mqtt_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>
#include "ttmqXD.h"
 
static esp_mqtt_client_handle_t client;
int mqtt_button = 0;
 
static void mqtt_event_handler(void *event_handler_arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;
 
    switch ((esp_mqtt_event_id_t)event_id)
    {
    case MQTT_EVENT_CONNECTED:
      printf("MQTT_EVENT_CONNECTED\n");
      esp_mqtt_client_subscribe(client,(char *)event_handler_arg,1);
      esp_mqtt_client_subscribe(client,"UR/Button",1);
      break;
 
    case MQTT_EVENT_DISCONNECTED:
      printf("MQTT_EVENT_DISCONNECTED\n");
      break;
 
    case MQTT_EVENT_SUBSCRIBED:
      printf("MQTT_EVENT_SUBSCRIBED\n");
      break;
 
    case MQTT_EVENT_UNSUBSCRIBED:
      printf("MQTT_EVENT_UNSUBSCRIBED\n");
      break;
 
    case MQTT_EVENT_PUBLISHED:
      printf("MQTT_EVENT_PUBLISHED\n");
      break;
 
    case MQTT_EVENT_DATA:
    {
      printf("MQTT_EVENT_DATA\n");
 
      char topic[event->topic_len + 1];
      char data[event->data_len + 1];
 
      memcpy(topic, event->topic, event->topic_len);
      topic[event->topic_len] = 0;
 
      memcpy(data, event->data, event->data_len);
      data[event->data_len] = 0;
 
      printf("topic: %s\n", topic);
      printf("message: %s\n", data);
 
      if(strcmp(topic,"UR/Button")==0)
      {
          mqtt_button = 1;
      }
    }
    break;
 
    case MQTT_EVENT_ERROR:
      printf("ERROR %s\n", strerror(event->error_handle->esp_transport_sock_errno));
      break;
 
    default:
      break;
    }
}
 
void mqtt_init(char *broker, char *topic){
  esp_mqtt_client_config_t esp_mqtt_client_config = {
    .broker.address.uri = broker
  };
 
  client = esp_mqtt_client_init(&esp_mqtt_client_config);
 
  esp_mqtt_client_register_event(client, ESP_EVENT_ANY_ID, mqtt_event_handler, (void *)topic);
 
  esp_mqtt_client_start(client);
}
typedef enum {
  DHT_OK,
  DHT_TIMEOUT,
  DHT_CHECKSUM_FAIL,
  DHT_NOT_READY,
} dht_state_t;
 
typedef struct {
  int gpio;
  uint64_t time;
  uint64_t buffer;
} dht_handle_t;
 
dht_handle_t* dth_init(int gpio);
dht_state_t dht_get_raw(dht_handle_t * dht);
float dht_get_temperature(dht_handle_t * dht);
float dht_get_humidity(dht_handle_t * dht);
 
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "driver/i2c.h"


#define I2C_MASTER_FREQ_HZ 100000     // Frequency
#define I2C_MASTER_NUM I2C_NUM_0      // I2C port number
#define SLAVE_ADDRESS 0x27            // I2C address of the Arduino UNO

SemaphoreHandle_t mutexBus;

void sendCommand4Bit(uint8_t command){
  uint8_t dataEN1 = ( command << 4 ) | 0x0C;
  uint8_t dataEN0 = ( command << 4 ) | 0x08;
  i2c_cmd_handle_t cmd = i2c_cmd_link_create();
  i2c_master_start(cmd);
  i2c_master_write_byte(cmd, (SLAVE_ADDRESS << 1) | I2C_MASTER_WRITE, true);
  i2c_master_write_byte(cmd, dataEN1, true);
  i2c_master_write_byte(cmd, dataEN0, true);
  i2c_master_stop(cmd);
  i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, pdMS_TO_TICKS(1000));
  i2c_cmd_link_delete(cmd);
}

void sendCommand8Bit(uint8_t command){
  uint8_t command_h = command & 0xF0;
  uint8_t command_l = command << 4;
  uint8_t command_hEN1 = command_h | 0x0C;
  uint8_t command_hEN0 = command_h | 0x08;
  uint8_t command_lEN1 = command_l | 0x0C;
  uint8_t command_lEN0 = command_l | 0x08;

  i2c_cmd_handle_t cmd = i2c_cmd_link_create();
  i2c_master_start(cmd);
  i2c_master_write_byte(cmd, (SLAVE_ADDRESS << 1) | I2C_MASTER_WRITE, true);
  i2c_master_write_byte(cmd, command_hEN1, true);
  i2c_master_write_byte(cmd, command_hEN0, true);
  i2c_master_write_byte(cmd, command_lEN1, true);
  i2c_master_write_byte(cmd, command_lEN0, true);
  i2c_master_stop(cmd);
  i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, pdMS_TO_TICKS(1000));
  i2c_cmd_link_delete(cmd);
}

void sendData8Bit(uint8_t data){
  uint8_t data_u = data & 0xF0;
  uint8_t data_l = (data & 0x0F) << 4;
  uint8_t data_uEN1 = data_u | 0x0D;
  uint8_t data_uEN0 = data_u | 0x09;
  uint8_t data_lEN1 = data_l | 0x0D;
  uint8_t data_lEN0 = data_l | 0x09;
  i2c_cmd_handle_t cmd = i2c_cmd_link_create();
  i2c_master_start(cmd);
  i2c_master_write_byte(cmd, (SLAVE_ADDRESS << 1) | I2C_MASTER_WRITE, true);
  i2c_master_write_byte(cmd, data_uEN1, true);
  i2c_master_write_byte(cmd, data_uEN0, true);
  i2c_master_write_byte(cmd, data_lEN1, true);
  i2c_master_write_byte(cmd, data_lEN0, true);
  i2c_master_stop(cmd);
  i2c_master_cmd_begin(I2C_MASTER_NUM, cmd, pdMS_TO_TICKS(1000));
  i2c_cmd_link_delete(cmd);
}

void lcdWriteScreen(char *str){
  while(*str){
    sendData8Bit(*str++);
  }
}

void lcdSetCur(int row, int col){
  uint8_t command = 0x00;
  switch (row){
    case 0:
      command = 0x80 + col;
      break;
    case 1:
      command = 0xC0 + col;
      break;
    case 2:
      command = 0x94 + col;
      break;
    case 3:
      command = 0xD4 + col;
      break;
  }
  sendCommand8Bit(command);
}

void lcdPrint(int row, int col, char *str){
  lcdSetCur(row,col);
  lcdWriteScreen(str);
}


void clearScreen(){
  sendCommand8Bit(0x01);
}

void lcdInit(int I2C_MASTER_SDA_IO, int I2C_MASTER_SCL_IO){
  mutexBus = xSemaphoreCreateMutex();
  i2c_config_t conf = {
    .mode = I2C_MODE_MASTER,
    .sda_io_num = I2C_MASTER_SDA_IO,
    .sda_pullup_en = GPIO_PULLUP_ENABLE,
    .scl_io_num = I2C_MASTER_SCL_IO,
    .scl_pullup_en = GPIO_PULLUP_ENABLE,
    .master.clk_speed = I2C_MASTER_FREQ_HZ,
  };
  ESP_ERROR_CHECK(i2c_param_config(I2C_MASTER_NUM, &conf));
  ESP_ERROR_CHECK(i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0));
  // Init command
  sendCommand4Bit(0x03);
  vTaskDelay(50/portTICK_PERIOD_MS);
  sendCommand4Bit(0x03);
  vTaskDelay(50/portTICK_PERIOD_MS);
  sendCommand4Bit(0x03);
  vTaskDelay(50/portTICK_PERIOD_MS);
  sendCommand4Bit(0x02);
  vTaskDelay(50/portTICK_PERIOD_MS);
  sendCommand8Bit(0x28);
  vTaskDelay(50/portTICK_PERIOD_MS);
  sendCommand8Bit(0x08);
  vTaskDelay(50/portTICK_PERIOD_MS);
  sendCommand8Bit(0x01);
  vTaskDelay(50/portTICK_PERIOD_MS);
  sendCommand8Bit(0x06);
  vTaskDelay(50/portTICK_PERIOD_MS);
  sendCommand8Bit(0x0C);
  vTaskDelay(50/portTICK_PERIOD_MS);
  clearScreen();
}


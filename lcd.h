void lcdWriteScreen(char *str);
void lcdSetCur(int row, int col);
void lcdPrint(int row, int col, char *str);
void lcdInit(int I2C_MASTER_SDA_IO, int I2C_MASTER_SCL_IO);
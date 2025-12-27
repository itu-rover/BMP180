/* BMP180.c */
#include "BPM180.h"
#include <math.h>

#define BMP180_ADDR (0x77 << 1) // I2C Adresi

I2C_HandleTypeDef *bmp_i2c; // I2C handle'ı burada tutacağız

// Kalibrasyon verilerini saklamak için değişkenler
short AC1, AC2, AC3, B1, B2, MB, MC, MD;
unsigned short AC4, AC5, AC6;

// Sensörün EEPROM'undan kalibrasyon katsayılarını okuyan fonksiyon
void BMP180_GetCalibration() {
	uint8_t calibBuff[22];
	HAL_I2C_Mem_Read(bmp_i2c, BMP180_ADDR, 0xAA, 1, calibBuff, 22, 1000);

	AC1 = (short)(calibBuff[0] << 8 | calibBuff[1]);
	AC2 = (short)(calibBuff[2] << 8 | calibBuff[3]);
	AC3 = (short)(calibBuff[4] << 8 | calibBuff[5]);
	AC4 = (unsigned short)(calibBuff[6] << 8 | calibBuff[7]);
	AC5 = (unsigned short)(calibBuff[8] << 8 | calibBuff[9]);
	AC6 = (unsigned short)(calibBuff[10] << 8 | calibBuff[11]);
	B1  = (short)(calibBuff[12] << 8 | calibBuff[13]);
	B2  = (short)(calibBuff[14] << 8 | calibBuff[15]);
	MB  = (short)(calibBuff[16] << 8 | calibBuff[17]);
	MC  = (short)(calibBuff[18] << 8 | calibBuff[19]);
	MD  = (short)(calibBuff[20] << 8 | calibBuff[21]);
}


void BMP180_Init(I2C_HandleTypeDef *handle) {
	bmp_i2c = handle;
	BMP180_GetCalibration();
}


void BMP180_Read(float *temperature, float *pressure) {
	long UT, UP, X1, X2, X3, B3, B5, B6;
	unsigned long B4, B7;
	uint8_t wData[1];
	uint8_t rData[3];

	// 1. ADIM: SICAKLIK OKU (UT)
	wData[0] = 0x2E;
	HAL_I2C_Mem_Write(bmp_i2c, BMP180_ADDR, 0xF4, 1, wData, 1, 1000);
	HAL_Delay(5); // Bekle
	HAL_I2C_Mem_Read(bmp_i2c, BMP180_ADDR, 0xF6, 1, rData, 2, 1000);
	UT = (rData[0] << 8) | rData[1];

	// 2. ADIM: BASINÇ OKU (UP) - Standart mod
	wData[0] = 0x34 | (1 << 6); // OSS = 1
	HAL_I2C_Mem_Write(bmp_i2c, BMP180_ADDR, 0xF4, 1, wData, 1, 1000);
	HAL_Delay(8); // Bekle
	HAL_I2C_Mem_Read(bmp_i2c, BMP180_ADDR, 0xF6, 1, rData, 3, 1000);
	UP = ((rData[0] << 16) | (rData[1] << 8) | rData[2]) >> (8 - 1);

	// 3. ADIM: MATEMATİKSEL HESAPLAMALAR (Burası Bosch Formülü)

	// Sıcaklık Hesabı
	X1 = (UT - (long)AC6) * (long)AC5 / 32768;
	X2 = ((long)MC * 2048) / (X1 + MD);
	B5 = X1 + X2;
	*temperature = (B5 + 8) / 16.0f / 10.0f; // Sonucu dereceye çevir

	// Basınç Hesabı
	B6 = B5 - 4000;
	X1 = (B2 * (B6 * B6 / 4096)) / 2048;
	X2 = (AC2 * B6) / 2048;
	X3 = X1 + X2;
	B3 = (((long)AC1 * 4 + X3) << 1) / 4;
	X1 = (AC3 * B6) / 8192;
	X2 = (B1 * (B6 * B6 / 4096)) / 65536;
	X3 = ((X1 + X2) + 2) / 4;
	B4 = (AC4 * (unsigned long)(X3 + 32768)) / 32768;
	B7 = ((unsigned long)UP - B3) * (50000 >> 1);

	long p;
	if (B7 < 0x80000000) {
		p = (B7 * 2) / B4;
	} else {
		p = (B7 / B4) * 2;
	}

	X1 = (p / 256) * (p / 256);
	X1 = (X1 * 3038) / 65536;
	X2 = (-7357 * p) / 65536;
	p = p + (X1 + X2 + 3791) / 16;

	*pressure = (float)p / 100000.0f;
}

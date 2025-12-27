/* BMP180.h */
#ifndef BMP180_H
#define BMP180_H

#include "stm32f3xx_hal.h"

/* Fonksiyon Tanımlamaları */
/* Sensörü başlatır ve kalibrasyon verilerini okur */
void BMP180_Init(I2C_HandleTypeDef *handle);

/* Sıcaklık ve Basınç değerini okur.
   Sonuçları parantez içine yazdığın değişkenlere kaydeder. */
void BMP180_Read(float *temperature, float *pressure);

#endif

#include "bme280.h"

static I2C_HandleTypeDef *bme_i2c;

static uint16_t dig_T1;
static int16_t  dig_T2, dig_T3;
static uint8_t  dig_H1, dig_H3;
static int16_t  dig_H2, dig_H4, dig_H5;
static int8_t   dig_H6;

static int32_t t_fine;

static void BME280_Write(uint8_t reg, uint8_t val)
{
    uint8_t buf[2] = {reg, val};
    HAL_I2C_Master_Transmit(bme_i2c, BME280_I2C_ADDR, buf, 2, HAL_MAX_DELAY);
}

static void BME280_ReadBytes(uint8_t reg, uint8_t *buf, uint8_t len)
{
    HAL_I2C_Master_Transmit(bme_i2c, BME280_I2C_ADDR, &reg, 1, HAL_MAX_DELAY);
    HAL_I2C_Master_Receive(bme_i2c, BME280_I2C_ADDR, buf, len, HAL_MAX_DELAY);
}

static void BME280_ReadCalibration(void)
{
    uint8_t buf[26];
    uint8_t hum[7];
    BME280_ReadBytes(0x88, buf, 26);
    dig_T1 = (buf[1] << 8) | buf[0];
    dig_T2 = (buf[3] << 8) | buf[2];
    dig_T3 = (buf[5] << 8) | buf[4];
    dig_H1 = buf[25];
    BME280_ReadBytes(0xE1, hum, 7);
    dig_H2 = (hum[1] << 8) | hum[0];
    dig_H3 = hum[2];
    dig_H4 = (hum[3] << 4) | (hum[4] & 0x0F);
    dig_H5 = (hum[5] << 4) | (hum[4] >> 4);
    dig_H6 = (int8_t)hum[6];
}

static float BME280_Compensate_T(int32_t adc_T)
{
    int32_t var1, var2;
    var1 = ((((adc_T >> 3) - ((int32_t)dig_T1 << 1))) *
           ((int32_t)dig_T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((int32_t)dig_T1)) *
            ((adc_T >> 4) - ((int32_t)dig_T1))) >> 12) *
            ((int32_t)dig_T3)) >> 14;
    t_fine = var1 + var2;
    return (t_fine * 5 + 128) / 256.0f / 100.0f;
}

static float BME280_Compensate_H(int32_t adc_H)
{
    int32_t v_x1;
    v_x1 = t_fine - 76800;
    v_x1 = (((((adc_H << 14) - (((int32_t)dig_H4) << 20) -
             (((int32_t)dig_H5) * v_x1)) + 16384) >> 15) *
           (((((((v_x1 * ((int32_t)dig_H6)) >> 10) *
           (((v_x1 * ((int32_t)dig_H3)) >> 11) + 32768)) >> 10) +
           2097152) * ((int32_t)dig_H2) + 8192) >> 14));
    v_x1 = v_x1 -
          (((((v_x1 >> 15) * (v_x1 >> 15)) >> 7) *
          ((int32_t)dig_H1)) >> 4);
    v_x1 = (v_x1 < 0 ? 0 : v_x1);
    v_x1 = (v_x1 > 419430400 ? 419430400 : v_x1);
    return (v_x1 >> 12) / 1024.0f;
}

HAL_StatusTypeDef BME280_Init(I2C_HandleTypeDef *hi2c)
{
    uint8_t id;
    bme_i2c = hi2c;
    BME280_ReadBytes(BME280_REG_ID, &id, 1);
    if (id != 0x60)
        return HAL_ERROR;
    BME280_ReadCalibration();
    BME280_Write(BME280_REG_CTRL_HUM, 0x01);
    BME280_Write(BME280_REG_CTRL_MEAS, 0x27);
    BME280_Write(BME280_REG_CONFIG, 0xA0);
    return HAL_OK;
}

HAL_StatusTypeDef BME280_Read(float *temperature, float *humidity)
{
    uint8_t buf[8];
    int32_t adc_T, adc_H;
    BME280_ReadBytes(BME280_REG_DATA, buf, 8);
    adc_T = (int32_t)(
        (buf[3] << 12) |
        (buf[4] << 4)  |
        (buf[5] >> 4)
    );
    adc_H = (int32_t)(
        (buf[6] << 8) |
         buf[7]
    );
    *temperature = BME280_Compensate_T(adc_T);
    *humidity    = BME280_Compensate_H(adc_H);
    return HAL_OK;
}

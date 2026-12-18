/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    adc.h
  * @brief   This file contains all the function prototypes for
  *          the adc.c file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __ADC_H__
#define __ADC_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

#include "sensing.h"

/* USER CODE END Includes */

extern ADC_HandleTypeDef hadc1;

/* USER CODE BEGIN Private defines */

enum AdcReading {
    ADC_READING_SENSE_5V = 0,
    ADC_READING_BSPS_FRONT,
    ADC_READING_BSPS_REAR,
    ADC_READING_BOTS,
    ADC_READING_BPPS,
    ADC_READING_APPS_3,
    ADC_READING_APPS_2,
    ADC_READING_APPS_1,
    ADC_READING_COUNT
};

/* USER CODE END Private defines */

void MX_ADC1_Init(void);

/* USER CODE BEGIN Prototypes */

/*! \brief adc module initialization function */
void adc_init(void);

/*!
 * \brief  reads the adc raw value
 * \param  reading value index to be extracted from adc buffer
 * \return uint16_t the value at the \p reading index of the adc buffer
 * */
uint16_t adc_read_raw(enum SensingChannel reading);

/*!
 * \brief  gets the name of the reading sensor as a string
 * \param  reading sensor to get the name
 * \return char* string corresponding to \p reading
 */
char *adc_get_reading_name(enum SensingChannel reading);

/*!
 * \brief  gets the name of the reading sensor as a string
 * \param  reading sensor to read the voltage
 * \return float voltage corresponding to \p reading
 */
float adc_read_voltage(enum SensingChannel reading);

/*! \brief update the apps throttle values */
void adc_update_apps(void);

/*! \brief update the brakes values */
void adc_update_brake(void);

/*! \brief update the bots values */
void adc_update_bots(void);

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __ADC_H__ */

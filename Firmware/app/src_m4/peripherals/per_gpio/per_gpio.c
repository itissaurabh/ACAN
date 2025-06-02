/*
 *@file
 *per_gpio.c

 *@path
 *CYT_ACANX_FW/app/src_m4/peripherals/per_gpio/per_gpio.c

 *@Created on
 *May 1, 2025

 *@Author
 *kiran.reddy

 *@Copyright
 *Copyright (c) Ather Energy Ltd.  All rights reserved.

 *@brief
 *This file implements initialization and control of GPIO pins involved in ACAN operation.
 *This includes status LEDs, user button and SD card detect pin.

*/

/*==============================================================================

                           INCLUDE FILES

==============================================================================*/

#include "per_gpio.h"

/* Standard includes */

/* ASDK includes */
#include "asdk_error.h"
#include "asdk_gpio.h"

/*==============================================================================

                      LOCAL DEFINITIONS AND TYPES : MACROS

==============================================================================*/

#define PER_GPIO_RED_LED_MCU_PIN        MCU_PIN_60
#define PER_GPIO_GREEN_LED_MCU_PIN      MCU_PIN_62

#define PER_GPIO_USER_BUTTON_MCU_PIN    MCU_PIN_64

#define PER_GPIO_SD_DETECT_MCU_PIN      MCU_PIN_35

/*==============================================================================

                      LOCAL DEFINITIONS AND TYPES : ENUMS

==============================================================================*/

/*==============================================================================

                    LOCAL DEFINITIONS AND TYPES : STRUCTURES

==============================================================================*/

/*==============================================================================

                            LOCAL FUNCTION PROTOTYPES

==============================================================================*/

/*==============================================================================

                        LOCAL AND EXTERNAL DEFINITIONS

==============================================================================*/

/* volatile global variables ***************** */

/* global variables ************************** */

/* static variables ************************** */

static asdk_gpio_config_t per_gpio_status_led_cfg = {
    .mcu_pin = PER_GPIO_RED_LED_MCU_PIN,
    .gpio_mode = ASDK_GPIO_MODE_OUTPUT,
    // .gpio_speed = ASDK_GPIO_SPEED_LOW_FREQ,
    .gpio_pull = ASDK_GPIO_PUSH_PULL,
    .gpio_init_state = ASDK_GPIO_STATE_HIGH,
};

static asdk_gpio_config_t per_gpio_user_button_cfg = {
    .mcu_pin = PER_GPIO_USER_BUTTON_MCU_PIN,
    .gpio_mode = ASDK_GPIO_MODE_INPUT,
    // .gpio_speed = ASDK_GPIO_SPEED_LOW_FREQ,
    .gpio_pull = ASDK_GPIO_HIGH_Z,
};

static asdk_gpio_config_t per_gpio_sd_detect_cfg = {
    .mcu_pin = PER_GPIO_SD_DETECT_MCU_PIN,
    .gpio_mode = ASDK_GPIO_MODE_INPUT,
    // .gpio_speed = ASDK_GPIO_SPEED_LOW_FREQ,
    .gpio_pull = ASDK_GPIO_HIGH_Z,
};

/*==============================================================================

                            LOCAL FUNCTION DEFINITIONS

==============================================================================*/

bool per_gpio_init(void)
{
    asdk_errorcode_t ret_value;

    /* Initialising red status led */
    per_gpio_status_led_cfg.mcu_pin = PER_GPIO_RED_LED_MCU_PIN;
    ret_value = asdk_gpio_init(&per_gpio_status_led_cfg);
    if(ret_value != ASDK_GPIO_SUCCESS)
    {
        return false;
    }

    /* Initialising green status led */
    per_gpio_status_led_cfg.mcu_pin = PER_GPIO_GREEN_LED_MCU_PIN;
    ret_value = asdk_gpio_init(&per_gpio_status_led_cfg);
    if(ret_value != ASDK_GPIO_SUCCESS)
    {
        return false;
    }

    /* Initialising input pin for user button */
    ret_value = asdk_gpio_init(&per_gpio_user_button_cfg);
    if(ret_value != ASDK_GPIO_SUCCESS)
    {
        return false;
    }

    /* Initialising input pin for sd card detect */
    ret_value = asdk_gpio_init(&per_gpio_sd_detect_cfg);
    if(ret_value != ASDK_GPIO_SUCCESS)
    {
        return false;
    }

    return true;
}

void per_gpio_set_status_led(status_led_t led)
{
    switch(led)
    {
        case RED_LED:
            asdk_gpio_output_set(PER_GPIO_RED_LED_MCU_PIN);
            break;
        
        case GREEN_LED:
            asdk_gpio_output_set(PER_GPIO_GREEN_LED_MCU_PIN);
            break;
    }
}

void per_gpio_clear_status_led(status_led_t led)
{
    switch(led)
    {
        case RED_LED:
            asdk_gpio_output_clear(PER_GPIO_RED_LED_MCU_PIN);
            break;
        
        case GREEN_LED:
            asdk_gpio_output_clear(PER_GPIO_GREEN_LED_MCU_PIN);
            break;
    }
}

void per_gpio_toggle_status_led(status_led_t led)
{
    switch(led)
    {
        case RED_LED:
            asdk_gpio_output_toggle(PER_GPIO_RED_LED_MCU_PIN);
            break;
        
        case GREEN_LED:
            asdk_gpio_output_toggle(PER_GPIO_GREEN_LED_MCU_PIN);
            break;
    }
}

uint8_t per_gpio_get_user_button_state(void)
{
    asdk_gpio_state_t state = ASDK_GPIO_STATE_INVALID;

    asdk_gpio_get_input_state(PER_GPIO_USER_BUTTON_MCU_PIN, &state);

    return state;
}

uint8_t per_gpio_get_sd_detect_state(void)
{
    asdk_gpio_state_t state = ASDK_GPIO_STATE_INVALID;

    asdk_gpio_get_input_state(PER_GPIO_SD_DETECT_MCU_PIN, &state);

    return state;
}

//////////////////////////////////////////////////////////////// Private Functions

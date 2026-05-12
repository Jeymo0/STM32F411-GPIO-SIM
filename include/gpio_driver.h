#ifndef GPIO_DRIVER_H
#define GPIO_DRIVER_H

#include <stdint.h>
#include "stm32f411xe.h"

/*Interface to manipulate gpio registers as expected on hardware*/

typedef enum{
    GPIO_MODE_INPUT = GPIO_MODER_INPUT,
    GPIO_MODE_OUTPUT = GPIO_MODER_OUTPUT,
    GPIO_MODE_AF = GPIO_MODER_AF,
    GPIO_MODE_ANALOGUE = GPIO_MODER_ANALOGUE
} GPIO_MODE_T;

typedef enum{
    GPIO_OTYPE_PP = GPIO_OTYPER_PP,
    GPIO_OTYPE_OD = GPIO_OTYPER_OD
} GPIO_OTYPE_T;

typedef enum{
    GPIO_SPEED_LOW = GPIO_OSPEEDR_LOW,
    GPIO_SPEED_MEDIUM = GPIO_OSPEEDR_MEDIUM,
    GPIO_SPEED_HIGH = GPIO_OSPEEDR_HIGH,
    GPIO_SPEED_VERY_HIGH = GPIO_OSPEEDR_VERY_HIGH
} GPIO_SPEED_T;

typedef enum{
    GPIO_PUPD_NONE = GPIO_PUPDR_NONE,
    GPIO_PUPD_PULLUP = GPIO_PUPDR_PULLUP,
    GPIO_PUPD_PULLDOWN = GPIO_PUPDR_PULLDOWN
} GPIO_PUPD_T;

typedef enum{
    GPIO_PIN_RESET = 0,
    GPIO_PIN_SET = 1
} GPIO_PINSTATE_T;

typedef enum{
    GPIO_OK = 0,    /* Completed Operation*/
    GPIO_ERR_NULL = 1,  /* Null pointer passed*/
    GPIO_ERR_PIN = 2,   /* Pin is out of range*/
    GPIO_ERR_MODE = 3,  /* Invalid mode*/
    GPIO_ERR_INPUT = 4  /*Attempted write to input-mode pin*/
} GPIO_STATUS_T;

/*
  GPIO_InitTypeDef — pin configuration structure
 
  Passed to GPIO_Init() to configure a pin. Groups all register fields
  that relate to a single pin's initial setup.
 */
typedef struct{
    uint8_t       pin;      /* Pin number 0–15, use GPIO_PIN_x defines */
    GPIO_MODE_T   mode;     /* Input / output / AF / analog            */
    GPIO_OTYPE_T  otype;    /* Push-pull or open-drain                 */
    GPIO_SPEED_T  speed;    /* Output slew rate                        */
    GPIO_PUPD_T   pupd;     /* Pull-up / pull-down / none              */
} GPIO_InitTypeDef;

/**
GPIO_INIT

Configures a GPIO pin by writing MODER, OTYPER, OSPEEDR, and PUPDR.
Needs to be called before any read/write operations.

Omits clock enable for the GPIO port via RCC

*@param gpio  Pointer to the GPIO port register struct (e.g. GPIOA)
*@param port  Port identifier for simulation logging (e.g. GPIO_PORT_A)
*@param init  Pointer to a populated GPIO_InitTypeDef config structure
*@return      GPIO_OK on success, GPIO_ERR_* on failure
*/
GPIO_STATUS_T GPIO_INIT(GPIO_TypeDef *gpio, GPIO_PORT_T port, const GPIO_InitTypeDef *init);

/**
 * GPIO_DeInit
 *
 * Resets all register fields for a single pin back to their reset values.
 * Does not affect other pins on the same port.
 *
 * @param gpio  Pointer to the GPIO port register struct
 * @param port  Port identifier for simulation logging
 * @param pin   Pin number (0–15)
 * @return      GPIO_OK on success, GPIO_ERR_* on failure
 */
GPIO_STATUS_T GPIO_DEINIT(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin);

/**
 * GPIO_WritePin
 *
 * Drives an output pin high or low using the BSRR register.
 *
 * Uses BSRR for atomicity — on real hardware this avoids a
 * read-modify-write race condition if an ISR fires mid-operation.
 * Pin must be configured as GPIO_MODE_OUTPUT first.
 *
 * @param gpio   Pointer to the GPIO port register struct
 * @param port   Port identifier for simulation logging
 * @param pin    Pin number (0–15)
 * @param state  GPIO_PIN_SET (high) or GPIO_PIN_RESET (low)
 * @return       GPIO_OK on success, GPIO_ERR_* on failure
 */
GPIO_STATUS_T GPIO_WRITEPIN(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin, GPIO_PINSTATE_T state);

/**
 * GPIO_ReadPin
 *
 * Reads the current logic level of a pin via the IDR register.
 *
 * Works for both input and output pins — reading an output pin
 * reflects the current driven state.
 *
 * @param gpio   Pointer to the GPIO port register struct
 * @param port   Port identifier for simulation logging
 * @param pin    Pin number (0–15)
 * @param state  Output parameter — populated with GPIO_PIN_SET or GPIO_PIN_RESET
 * @return       GPIO_OK on success, GPIO_ERR_* on failure
 */                            
GPIO_STATUS_T GPIO_READPIN(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin, GPIO_PINSTATE_T *state);

/**
 * GPIO_TogglePin
 *
 * Inverts the current output state of a pin.
 * Reads ODR to determine current state, then writes BSRR accordingly.
 * Pin must be configured as GPIO_MODE_OUTPUT first.
 *
 * @param gpio  Pointer to the GPIO port register struct
 * @param port  Port identifier for simulation logging
 * @param pin   Pin number (0–15)
 * @return      GPIO_OK on success, GPIO_ERR_* on failure
 */
GPIO_STATUS_T GPIO_TOGGLEPIN(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin);

/**
 * GPIO_LockPin
 *
 * Locks the configuration of a pin so it cannot be changed until
 * the next reset. Implements the LCKR lock sequence from the datasheet:
 *   write LCKK=1 + LCKy=1
 *   write LCKK=0 + LCKy=1
 *   write LCKK=1 + LCKy=1
 *   read  LCKR
 *   read  LCKR (LCKK should now read 1 — lock active)
 *
 * Reference: RM0383, Section 8.4.8
 *
 * @param gpio  Pointer to the GPIO port register struct
 * @param port  Port identifier for simulation logging
 * @param pin   Pin number (0–15)
 * @return      GPIO_OK on success, GPIO_ERR_* on failure
 */
GPIO_STATUS_T GPIO_LOCKPIN(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin);
#endif
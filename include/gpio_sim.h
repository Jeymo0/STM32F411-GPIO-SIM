#ifndef GPIO_SIM_H
#define GPIO_SIM_H
 
#include <stdint.h>
#include "stm32f411xe.h"
#include "gpio_driver.h"

extern GPIO_TypeDef sim_GPIOA;
extern GPIO_TypeDef sim_GPIOB;
extern GPIO_TypeDef sim_GPIOC;
extern GPIO_TypeDef sim_GPIOD;
extern GPIO_TypeDef sim_GPIOE;
extern GPIO_TypeDef sim_GPIOH;
 
/* Macros so driver call sites read naturally */
#define GPIOA   (&sim_GPIOA)
#define GPIOB   (&sim_GPIOB)
#define GPIOC   (&sim_GPIOC)
#define GPIOD   (&sim_GPIOD)
#define GPIOE   (&sim_GPIOE)
#define GPIOH   (&sim_GPIOH)

/*
GPIO_SIM_PINSTATE_T - internal simulation of pin state

*/

typedef struct{
    GPIO_MODE_T     mode;       /* Current pin mode (input/output/AF/analog) */
    GPIO_OTYPE_T    otype;      /* Output type (push-pull / open-drain)      */
    GPIO_SPEED_T    speed;      /* Output speed setting                      */
    GPIO_PUPD_T     pupd;       /* Pull-up / pull-down / none                */
    GPIO_PINSTATE_T state;      /* Current logical pin state (HIGH / LOW)    */
    uint8_t         locked;     /* 1 if pin configuration is locked          */
} GPIO_SIM_PINSTATE_T;

/* 
Simulation of all 16 GPIO pins*/

typedef struct{
    GPIO_SIM_PINSTATE_T PINS[GPIO_PIN_COUNT];

}GPIO_SIM_PORT_T;

/* 
GPIO_SIM_INIT

Initialise all simulated port instances to their hardware reset state

Sets all registers to the reset values as defined in RM0383 
*/
void GPIO_SIM_INIT(void);

/*
GPIO_SIM_PROCESSBSRR

Process to write to BSRR register and updates ODR and IDR.
Implements the hardware priority rule, giving BSy (set) takes priority over BRy (reset)

* @param gpio  Pointer to the GPIO port struct that was written
* @param port  Port identifier for logging
*/
void GPIO_SIM_PROCESSBSRR(GPIO_TypeDef *gpio, GPIO_PORT_T port);

/*
GPIO_SIM_PROCESS_ODR

Reflects the current ODR value into IDR for output-mode pins.

* @param gpio  Pointer to the GPIO port struct
* @param port  Port identifier for logging
*/
void GPIO_SIM_PROCESSODR(GPIO_TypeDef *gpio, GPIO_PORT_T port);

/*
GPIO_SIM_SETINPUT_PIN

Simuulate an en external signal driving an input pin h igh or low (physical voltage on pin).
Only valid for pins configured as GPIO_MODE_INPUT.

 * @param gpio   Pointer to the GPIO port struct
 * @param port   Port identifier for logging
 * @param pin    Pin number (0–15)
 * @param state  GPIO_PIN_SET or GPIO_PIN_RESET
*/
void GPIO_SIM_SETINPUT_PIN(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin, GPIO_PINSTATE_T state);

/*Logging API*/

/*
GPIO_SIM_LOGPINCONFIG

Outputs the full configuration of a pin after GPIO_Init is called.
Shows mode, output type, speed and pull up resistor setting.

 * @param port  Port identifier
 * @param pin   Pin number (0–15)
 * @param init  The init struct that was applied

 */
void GPIO_SIM_LOGPINCONFIG(GPIO_PORT_T port, uint8_t pin, const GPIO_InitTypeDef *init);

/*
GPIO_SIM_LOGPINSTATE

Prints the logical state of a pin after a write or toggle.

 * @param port   Port identifier
 * @param pin    Pin number (0–15)
 * @param state  Current pin state
*/
void GPIO_SIM_LOGPINSTATE(GPIO_PORT_T port, uint8_t pin, GPIO_PINSTATE_T state);

/*
GPIO_SIM_LOGBSRR

Logs an atomic set or reset operation through BSRR

 * @param port   Port identifier
 * @param pin    Pin number (0–15)
 * @param state  Resulting state after BSRR processed
*/
void GPIO_SIM_LOGBSRR(GPIO_PORT_T port, uint8_t pin, GPIO_PINSTATE_T state);

/*
GPIO_SIM_LOGLOCK

Logs the result of a pin lock sequence

 * @param port  Port identifier
 * @param pin   Pin number (0–15)
 */
void GPIO_SIM_LOGLOCK(GPIO_PORT_T port, uint8_t pin);

 /*
 GPIO_SIM_LOGDEINIT
 
 Logs a pin being reset to its default state.
 
* @param port  Port identifier
* @param pin   Pin number (0–15)
*/
void GPIO_SIM_LOGDEINIT(GPIO_PORT_T port, uint8_t pin);

 /*
 GPIO_SIM_DUMPPORT
 
 Prints register state of a port in hexadecimal
 
* @param gpio  Pointer to the GPIO port struct
* @param port  Port identifier
 */
void GPIO_SIM_DUMPPORT(GPIO_TypeDef *gpio, GPIO_PORT_T port);

 /*
 GPIO_SIM_GETPORTNAME
 
 Returns the name of a port as a string.
 * @param port  Port identifier
 * @return      Pointer to a string literal
 */
const char* GPIO_SIM_GETPORTNAME(GPIO_PORT_T port);
#endif
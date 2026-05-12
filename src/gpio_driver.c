#include "../include/gpio_sim.h"
#include "../include/gpio_driver.h"

/*Method controls 4 registers

Clear the bits belonging to this pin (using a mask)
Set the bits to the new value (by ORing the value into the position)
Read-modify-write pattern is used to not disturb other pin configurations within the same register

 Example for MODER, pin 5, mode = OUTPUT (0x01):
   mask     = 0x3 << (5*2) = 0x00000C00
   clear    = MODER & ~0x00000C00   (clears bits 11:10)
   set      = clear | (0x01 << 10)  (sets bit 10, clears bit 11)
*/
GPIO_STATUS_T GPIO_INIT (GPIO_TypeDef *gpio, GPIO_PORT_T port, const GPIO_InitTypeDef *init){

    if(gpio == NULL || init == NULL){
        return GPIO_ERR_PIN;
    }

    if(init->pin >= GPIO_PIN_COUNT) return GPIO_ERR_PIN;

    //MODER - set pin direction/function
    gpio->MODER &= ~GPIO_MODER_PIN_MASK(init->pin); //flip masked bits and & current MODER value to mask, clearing of previous bit
    gpio->MODER |= ((uint32_t)init->mode << GPIO_MODER_PIN_POS(init->pin));// set to 01

    //OTYPER - set output type (push-pull or open-drain)
    gpio->OTYPER &= ~(1U << init->pin);
    gpio->OTYPER |= ((uint32_t)init->otype << init->pin);

    //OSPEEDR - set output speed
    gpio->OSPEEDR &= ~GPIO_OSPEEDR_PIN_MASK(init->pin);
    gpio->OSPEEDR |= ((uint32_t)init->speed <<GPIO_OSPEEDR_PIN_POS(init->pin));

    //PUPDR - set pull up/ pull down
    gpio->PUPDR &= ~GPIO_PUPDR_PIN_MASK(init->pin);
    gpio->PUPDR |= ((uint32_t)init->pupd << GPIO_PUPDR_PIN_POS(init->pin));

    //Log the configuration via simulation layer
    GPIO_SIM_LOGPINCONFIG(port, init->pin, init);

    return GPIO_OK;
}

/*GPIO_DEINIT
Resets a pin's bits in all configuration registers back to 0.
*Not a hardware reset of values
*/
GPIO_STATUS_T GPIO_DEINIT(GPIO_TypeDef* gpio, GPIO_PORT_T port, uint8_t pin){

    if(gpio == NULL){
        return GPIO_ERR_NULL;
    }

    if(pin >= GPIO_PIN_COUNT) return GPIO_ERR_PIN;

    //clear pins in every register
    gpio->MODER &= ~GPIO_MODER_PIN_MASK(pin);
    gpio->OTYPER &= ~(1u << pin);
    gpio->OSPEEDR &= ~GPIO_OSPEEDR_PIN_MASK(pin);
    gpio->PUPDR &= ~GPIO_PUPDR_PIN_MASK(pin);
    gpio->ODR &= ~GPIO_ODR_PIN(pin);

    //clear AFR
    if(pin < 8U){
        gpio->AFRL &= ~GPIO_AFRL_PIN_MASK(pin);
    }else{
        gpio->AFRH &= ~GPIO_AFRH_PIN_MASK(pin);
    }

    GPIO_SIM_LOGDEINIT(port, pin);

    return GPIO_OK;
}

/*GPIO_WRITEPIN

Drives a pin high or low by writing to BSRR
*/
GPIO_STATUS_T GPIO_WRITEPIN(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin, GPIO_PINSTATE_T state){

    if(gpio == NULL){
        return GPIO_ERR_NULL;
    }

    if(pin >= GPIO_PIN_COUNT) return GPIO_ERR_PIN;

    //check pin is configured as output
    uint32_t mode = (gpio->MODER >> GPIO_MODER_PIN_POS(pin)) &0x3U;

    if(mode != GPIO_MODER_OUTPUT) return GPIO_ERR_INPUT;

    if(state == GPIO_PIN_SET){
        gpio->BSRR = GPIO_BSRR_SET(pin);
    }else{
        gpio->BSRR = GPIO_BSRR_RESET(pin);
    }

    //simulation
    GPIO_SIM_PROCESSBSRR(gpio, port);
    GPIO_SIM_LOGBSRR(port, pin, state);
    GPIO_SIM_LOGPINSTATE(port, pin, state);
 
    return GPIO_OK;
}

/*GPIO_READPIN
Read the current logical level of the pin from IDR
*/
GPIO_STATUS_T GPIO_READPIN(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin, GPIO_PINSTATE_T * state){

    if(gpio == NULL || state == NULL) return GPIO_ERR_NULL;
    if(pin >= GPIO_PIN_COUNT) return GPIO_ERR_PIN;

    *state = (gpio->IDR & GPIO_IDR_PIN(pin)) ? GPIO_PIN_SET: GPIO_PIN_RESET; //S

    //simulation
    GPIO_SIM_LOGPINSTATE(port, pin, *state);

    return GPIO_OK;

}

/*GPIO_TOGGLEPIN
Flips the current output state of a pin
*/
GPIO_STATUS_T GPIO_TOGGLEPIN(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin){
    if (gpio == NULL)          return GPIO_ERR_NULL;
    if (pin >= GPIO_PIN_COUNT) return GPIO_ERR_PIN;
 
    /* Check pin is configured as output */
    uint32_t mode = (gpio->MODER >> GPIO_MODER_PIN_POS(pin)) & 0x3U;
    if (mode != GPIO_MODER_OUTPUT)
        return GPIO_ERR_INPUT;
 
    /* Read current state from ODR and write the opposite to BSRR */
    GPIO_PINSTATE_T current = (gpio->ODR & GPIO_ODR_PIN(pin)) ? GPIO_PIN_SET : GPIO_PIN_RESET;
 
    GPIO_PINSTATE_T next = (current == GPIO_PIN_SET) ? GPIO_PIN_RESET : GPIO_PIN_SET;
 
    if (next == GPIO_PIN_SET){
        gpio->BSRR = GPIO_BSRR_SET(pin);
    }else{
        gpio->BSRR = GPIO_BSRR_RESET(pin);
    }
    
    //simulation
    GPIO_SIM_PROCESSBSRR(gpio, port);
    GPIO_SIM_LOGBSRR(port, pin, next);
    GPIO_SIM_LOGPINSTATE(port, pin, next);
 
    return GPIO_OK;
}

/*GPIO_LOCKPIN
Locks a pin's configuration using the LCKR key sequence from RM0383
*/
GPIO_STATUS_T GPIO_LOCKPIN(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin){
    if (gpio == NULL)          return GPIO_ERR_NULL;
    if (pin >= GPIO_PIN_COUNT) return GPIO_ERR_PIN;
 
    uint32_t lock_val = GPIO_LCKR_LCKK | GPIO_LCKR_PIN(pin);
 
    /* Lock sequence */
    gpio->LCKR = lock_val;              /* Step 1: LCKK=1, LCKy=1 */
    gpio->LCKR = GPIO_LCKR_PIN(pin);   /* Step 2: LCKK=0, LCKy=1 */
    gpio->LCKR = lock_val;              /* Step 3: LCKK=1, LCKy=1 */
    (void)gpio->LCKR;                  /* Step 4: read  (required) */
    (void)gpio->LCKR;                  /* Step 5: read  (confirm)  */
 

    gpio->LCKR = lock_val;
 
    GPIO_SIM_LOGLOCK(port, pin);
 
    return GPIO_OK;
}
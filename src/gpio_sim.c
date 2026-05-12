#include <stdio.h>
#include <string.h>
#include "../include/gpio_sim.h"


/*Simulation layer

Allocates the simulated GPIO port structs for memory-mapped hardware registers.
Implements the simulation engine - logic reacts to the register writes like hardware.*/

GPIO_TypeDef sim_GPIOA;
GPIO_TypeDef sim_GPIOB;
GPIO_TypeDef sim_GPIOC;
GPIO_TypeDef sim_GPIOD;
GPIO_TypeDef sim_GPIOE;
GPIO_TypeDef sim_GPIOH;

/*
GPIO_SIM_INIT

*/

void GPIO_SIM_INIT(void){
    //zero all registers
    memset(&sim_GPIOA, 0, sizeof(GPIO_TypeDef));
    memset(&sim_GPIOB, 0, sizeof(GPIO_TypeDef));
    memset(&sim_GPIOC, 0, sizeof(GPIO_TypeDef));
    memset(&sim_GPIOD, 0, sizeof(GPIO_TypeDef));
    memset(&sim_GPIOE, 0, sizeof(GPIO_TypeDef));
    memset(&sim_GPIOH, 0, sizeof(GPIO_TypeDef));

    //Apply reset values

    sim_GPIOA.MODER   = 0xA8000000UL; //PA15/PA14/PA13 = AF (debug), PA5 = AF 
    sim_GPIOA.OSPEEDR = 0x0C000000UL; // PA13 = high speed 
    sim_GPIOA.PUPDR   = 0x64000000UL; // PA15 pull-down, PA14 pull-up, PA13 pull-up 
 
    /* GPIOB */
    sim_GPIOB.MODER   = 0x00000280UL; // PB4/PB3 = AF 
    sim_GPIOB.OSPEEDR = 0x000000C0UL; // PB3 = high speed 
    sim_GPIOB.PUPDR   = 0x00000100UL; // PB4 = pull-up 

    printf("[GPIO SIM] Simulation initialised — all ports set to reset state\n\n");
 
}

const char *GPIO_SIM_GETPORTNAME(GPIO_PORT_T port){
    switch (port)
    {
        case GPIO_PORT_A: return "GPIOA";
        case GPIO_PORT_B: return "GPIOB";
        case GPIO_PORT_C: return "GPIOC";
        case GPIO_PORT_D: return "GPIOD";
        case GPIO_PORT_E: return "GPIOE";
        case GPIO_PORT_H: return "GPIOH";
        default:          return "GPIOUNK";
    }
}

void GPIO_SIM_PROCESSBSRR(GPIO_TypeDef *gpio, GPIO_PORT_T port){

    if(gpio == NULL) return;

    uint32_t set_bits = gpio->BSRR & 0x0000FFFFUL;         /* lower 16 bits = BS */
    uint32_t reset_bits = (gpio->BSRR >> 16U) & 0x0000FFFFUL; /* upper 16 bits = BR */
 
    /* Apply resets first, then sets — sets win on conflict */
    gpio->ODR &= ~reset_bits;
    gpio->ODR |=  set_bits;
 
    /* Reflect ODR into IDR for output pins */
    GPIO_SIM_PROCESSODR(gpio, port);
 
    /* Clear BSRR after processing — write-only on real hardware, always reads 0 */
    gpio->BSRR = 0x00000000UL;

}

void GPIO_SIM_PROCESSODR(GPIO_TypeDef *gpio, GPIO_PORT_T port){

    if (gpio == NULL) return;
 
    for (uint8_t pin = 0; pin < GPIO_PIN_COUNT; pin++)
    {
        /* Extract the 2-bit mode value for this pin from MODER */
        uint32_t mode = (gpio->MODER >> GPIO_MODER_PIN_POS(pin)) & 0x3U;
 
        if (mode == GPIO_MODER_OUTPUT)
        {
            /* For output pins: IDR mirrors ODR */
            if (gpio->ODR & GPIO_ODR_PIN(pin))
                gpio->IDR |=  GPIO_IDR_PIN(pin);  /* pin is high */
            else
                gpio->IDR &= ~GPIO_IDR_PIN(pin);  /* pin is low  */
        }
    }

}

void GPIO_SIM_SETINPUT_PIN(GPIO_TypeDef *gpio, GPIO_PORT_T port, uint8_t pin, GPIO_PINSTATE_T state){

    if (gpio == NULL || pin >= GPIO_PIN_COUNT) return;
 
    if (state == GPIO_PIN_SET)
        gpio->IDR |=  GPIO_IDR_PIN(pin);
    else
        gpio->IDR &= ~GPIO_IDR_PIN(pin);
 
    printf("[SIM INPUT] %s Pin %u: external signal -> %s\n", GPIO_SIM_GETPORTNAME(port), pin, state == GPIO_PIN_SET ? "HIGH" : "LOW");

}

/* Logging functions*/

static const char *mode_str(GPIO_MODE_T mode){
    switch (mode)
    {
        case GPIO_MODE_INPUT:   return "INPUT";
        case GPIO_MODE_OUTPUT:  return "OUTPUT";
        case GPIO_MODE_AF:      return "ALTERNATE FUNCTION";
        case GPIO_MODE_ANALOGUE:return "ANALOGUE";
        default:                return "UNKNOWN";
    }
}

static const char *speed_str(GPIO_SPEED_T speed){
    switch (speed)
    {
        case GPIO_SPEED_LOW:       return "LOW SPEED";
        case GPIO_SPEED_MEDIUM:    return "MEDIUM SPEED";
        case GPIO_SPEED_HIGH:      return "HIGH SPEED";
        case GPIO_SPEED_VERY_HIGH: return "VERY HIGH SPEED";
        default:                   return "UNKNOWN SPEED";
    }
}

static const char *pupd_str(GPIO_PUPD_T pupd)
{
    switch (pupd)
    {
        case GPIO_PUPD_NONE:     return "NO PULL";
        case GPIO_PUPD_PULLUP:   return "PULL-UP";
        case GPIO_PUPD_PULLDOWN: return "PULL-DOWN";
        default:                 return "UNKNOWN";
    }
}

static const char *otype_str(GPIO_OTYPE_T otype){
    return otype == GPIO_OTYPE_PP ? "PUSH-PULL" : "OPEN-DRAIN";
}

void GPIO_SIM_LOGPINCONFIG(GPIO_PORT_T port, uint8_t pin, const GPIO_InitTypeDef *init){

    printf("[GPIO SIM] %s Pin %u: configured as %s | %s | %s | %s\n", GPIO_SIM_GETPORTNAME(port), pin, mode_str(init->mode), otype_str(init->otype), speed_str(init->speed), pupd_str(init->pupd));

}

void GPIO_SIM_LOGPINSTATE(GPIO_PORT_T port, uint8_t pin, GPIO_PINSTATE_T state){
    printf("[GPIO SIM] %s Pin %u: STATE -> %s\n", GPIO_SIM_GETPORTNAME(port), pin, state == GPIO_PIN_SET ? "HIGH" : "LOW");
}

void GPIO_SIM_LOGBSRR(GPIO_PORT_T port, uint8_t pin, GPIO_PINSTATE_T state){

    printf("[BSRR]     %s Pin %u: ATOMIC %s\n", GPIO_SIM_GETPORTNAME(port), pin, state == GPIO_PIN_SET ? "SET" : "RESET");
}

void GPIO_SIM_LOGLOCK(GPIO_PORT_T port, uint8_t pin){

    printf("[LCKR]     %s Pin %u: LOCK SEQUENCE COMPLETE - configuration locked\n", GPIO_SIM_GETPORTNAME(port), pin);
}

void GPIO_SIM_LOGDEINIT(GPIO_PORT_T port, uint8_t pin){

    printf("[GPIO SIM] %s Pin %u: DeInit - registers reset to default\n", GPIO_SIM_GETPORTNAME(port), pin);
}

void GPIO_SIM_DUMPPORT(GPIO_TypeDef *gpio, GPIO_PORT_T port){
     
    if(gpio == NULL) return;

    printf("[GPIO SIM] %s Register Dump:\n", GPIO_SIM_GETPORTNAME(port));
    printf("  MODER:   0x%08X\n", (unsigned int)gpio->MODER);
    printf("  OTYPER:  0x%08X\n", (unsigned int)gpio->OTYPER);
    printf("  OSPEEDR: 0x%08X\n", (unsigned int)gpio->OSPEEDR);
    printf("  PUPDR:   0x%08X\n", (unsigned int)gpio->PUPDR);
    printf("  IDR:     0x%08X\n", (unsigned int)gpio->IDR);
    printf("  ODR:     0x%08X\n", (unsigned int)gpio->ODR);
    printf("  BSRR:    0x%08X\n", (unsigned int)gpio->BSRR);
    printf("  LCKR:    0x%08X\n", (unsigned int)gpio->LCKR);
    printf("  AFRL:    0x%08X\n", (unsigned int)gpio->AFRL);
    printf("  AFRH:    0x%08X\n\n", (unsigned int)gpio->AFRH);
}
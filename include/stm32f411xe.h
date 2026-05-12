
#ifndef STM32F411XE_H
#define STM32F411XE_H

#include <stdint.h>

/*
GPIO Register Structure

GPIO register definitions for STM32F411xE microcontroller based on section 8.4, RM0383 reference manual

*/

typedef struct{
    volatile uint32_t MODER;    /* Mode register                    offset: 0x00 */
    volatile uint32_t OTYPER;   /* Output type register             offset: 0x04 */
    volatile uint32_t OSPEEDR;  /* Output speed register            offset: 0x08 */
    volatile uint32_t PUPDR;    /* Pull-up/pull-down register       offset: 0x0C */
    volatile uint32_t IDR;      /* Input data register              offset: 0x10 */
    volatile uint32_t ODR;      /* Output data register             offset: 0x14 */
    volatile uint32_t BSRR;     /* Bit set/reset register           offset: 0x18 */
    volatile uint32_t LCKR;     /* Configuration lock register      offset: 0x1C */
    volatile uint32_t AFRL;     /* Alternate function register      offset: 0x20 */
    volatile uint32_t AFRH;     /* Alternating function register    offset 0x24*/
    
} GPIO_TypeDef;

/*
GPIO Base Addresses

Boundary addresses for peripherals based on section 2.3, Memory map

*/

#define GPIOA_BASE  0x40020000UL
#define GPIOB_BASE  0x40020400UL
#define GPIOC_BASE  0x40020800UL
#define GPIOD_BASE  0x40020C00UL
#define GPIOE_BASE  0x40021000UL
#define GPIOH_BASE  0x40021C00UL

/*
MODER - GPIO port mode register

Address offset: 0x00
Reset values:
• 0xA800 0000 for port A
• 0x0000 0280 for port B
• 0x0000 0000 for other ports

Bits 2y:2y+1 MODERy[1:0]: Port x configuration bits (y = 0..15)
These bits are written by software to configure the I/O direction mode.
00: Input (reset state)
01: General purpose output mode
10: Alternate function mode
11: Analogue mode
* Reference: RM0383, Section 8.4.1
*/

#define GPIO_MODER_INPUT 0x00u /* Input (reset mode)*/
#define GPIO_MODER_OUTPUT 0x01u /* General purpose output mode*/
#define GPIO_MODER_AF 0x02u /* Alternate function mode*/
#define GPIO_MODER_ANALOGUE 0x03u /* Analogue mode*/

#define GPIO_MODER_PIN_POS(pin)     ((pin) * 2U) /* Calculate bit positions from pin*/
#define GPIO_MODER_PIN_MASK(pin)    (0x3U << GPIO_MODER_PIN_POS(pin)) /* 2 bit mask to shift binary 0x3 into pin positions*/

/*
OTYPER - GPIO port output type register

Address offset: 0x04
Reset value: 0x0000 0000

Bits 31:16 Reserved, must be kept at reset value.
Bits 15:0 OTy: Port x configuration bits (y = 0..15)
These bits are written by software to configure the output type of the I/O port.
0: Output push-pull (reset state)
1: Output open-drain
* Reference: RM0383, Section 8.4.2
*/

#define GPIO_OTYPER_PP 0x00u /* Push-pull*/
#define GPIO_OTYPER_OD 0x01u /* Open-drain*/

/*
OSPEEDR - GPIO port output speed register

Address offset: 0x08
Reset values:
• 0x0C00 0000 for port A
• 0x0000 00C0 for port B
• 0x0000 0000 for other ports
    
Bits 2y:2y+1 OSPEEDRy[1:0]: Port x configuration bits (y = 0..15)
These bits are written by software to configure the I/O output speed.
00: Low speed
01: Medium speed
10: Fast speed
11: High speed
Note: Refer to the product datasheets for the values of OSPEEDRy bits versus VDD 
range and external load.
* Reference: RM0383, Section 8.4.3
*/

#define GPIO_OSPEEDR_LOW        0x00U
#define GPIO_OSPEEDR_MEDIUM     0x01U
#define GPIO_OSPEEDR_HIGH       0x02U
#define GPIO_OSPEEDR_VERY_HIGH  0x03U

#define GPIO_OSPEEDR_PIN_POS(pin)   ((pin) * 2U)
#define GPIO_OSPEEDR_PIN_MASK(pin)  (0x3U << GPIO_OSPEEDR_PIN_POS(pin))

/*
PUPDR - GPIO port pull-up/pull-down register

Address offset: 0x0C
Reset values:
• 0x6400 0000 for port A
• 0x0000 0100 for port B
• 0x0000 0000 for other ports
         
Bits 2y:2y+1 PUPDRy[1:0]: Port x configuration bits (y = 0..15)
These bits are written by software to configure the I/O pull-up or pull-down
00: No pull-up, pull-down
01: Pull-up
10: Pull-down
11: Reserved
* Reference: RM0383, Section 8.4.4

*/

#define GPIO_PUPDR_NONE     0x00U  
#define GPIO_PUPDR_PULLUP   0x01U   
#define GPIO_PUPDR_PULLDOWN 0x02U 

#define GPIO_PUPDR_PIN_POS(pin)     ((pin) * 2U)
#define GPIO_PUPDR_PIN_MASK(pin)    (0x3U << GPIO_PUPDR_PIN_POS(pin))

/*
IDR - GPIO port input data register

Bits 31:16 Reserved, must be kept at reset value.
Bits 15:0 IDRy: Port input data (y = 0..15)
These bits are read-only and can be accessed in word mode only. They contain the input 
value of the corresponding I/O port.
* Reference: RM0383, Section 8.4.5
*/

#define GPIO_IDR_PIN(pin)   (1U << (pin))   /*Mask to match bit position to pin position*/

/*
ODR - GPIO port output data register

Bits 31:16 Reserved, must be kept at reset value.
Bits 15:0 ODRy: Port output data (y = 0..15)
These bits can be read and written by software.
Note: For atomic bit set/reset, the ODR bits can be individually set and reset by writing to the 
GPIOx_BSRR register (x = A..E and H).
* Reference: RM0383, Section 8.4.6
*/

#define GPIO_ODR_PIN(pin)   (1U << (pin))

/*
BSRR - GPIO port bit set/reset register

Address offset: 0x18
Reset value: 0x0000 0000

Bits 31:16 BRy: Port x reset bit y (y = 0..15)
These bits are write-only and can be accessed in word, half-word or byte mode. A read to 
these bits returns the value 0x0000.
0: No action on the corresponding ODRx bit
1: Resets the corresponding ODRx bit
Note: If both BSx and BRx are set, BSx has priority.
Bits 15:0 BSy: Port x set bit y (y= 0..15)
These bits are write-only and can be accessed in word, half-word or byte mode. A read to 
these bits returns the value 0x0000.
0: No action on the corresponding ODRx bit
1: Sets the corresponding ODRx bit
* Reference: RM0383, Section 8.4.7
*/

#define GPIO_BSRR_SET(pin)      (1U << (pin))        
#define GPIO_BSRR_RESET(pin)    (1U << ((pin) + 16U)) 

/*
LCKR - GPIO port configuration lock register 

Address offset: 0x1C
Reset value: 0x0000 0000
Access: 32-bit word only, read/write register

Bits 31:17 Reserved, must be kept at reset value.
Bit 16 LCKK[16]: Lock key
This bit can be read any time. It can only be modified using the lock key write sequence.
0: Port configuration lock key not active
1: Port configuration lock key active. The GPIOx_LCKR register is locked until an MCU reset 
or a peripheral reset occurs.
LOCK key write sequence:
WR LCKR[16] = ‘1’ + LCKR[15:0]
WR LCKR[16] = ‘0’ + LCKR[15:0]
WR LCKR[16] = ‘1’ + LCKR[15:0]
RD LCKR
RD LCKR[16] = ‘1’ (this read operation is optional but it confirms that the lock is active)
Note: During the LOCK key write sequence, the value of LCK[15:0] must not change.
Any error in the lock sequence aborts the lock.
After the first lock sequence on any bit of the port, any read access on the LCKK bit 
returns ‘1’ until the next CPU reset.
Bits 15:0 LCKy: Port x lock bit y (y= 0..15)
These bits are read/write but can only be written when the LCKK bit is ‘0.
0: Port configuration not locked
1: Port configuration locked
* Reference: RM0383, Section 8.4.8
*/

#define GPIO_LCKR_LCKK          (1U << 16U)
#define GPIO_LCKR_PIN(pin)      (1U << (pin))

/*
* Reference: RM0383, Section 8.4.9 + Section 8.4.10
*/

/* AFRL - covers pins 0-7 */
#define GPIO_AFRL_PIN_POS(pin)      ((pin) * 4U)
#define GPIO_AFRL_PIN_MASK(pin)     (0xFU << GPIO_AFRL_PIN_POS(pin))

/* AFRH - covers pins 8-15, offset back to 0 within the register */
#define GPIO_AFRH_PIN_POS(pin)      (((pin) - 8U) * 4U)
#define GPIO_AFRH_PIN_MASK(pin)     (0xFU << GPIO_AFRH_PIN_POS(pin))

/* 
Pin number definitions
*/

#define GPIO_PIN_0   0U
#define GPIO_PIN_1   1U
#define GPIO_PIN_2   2U
#define GPIO_PIN_3   3U
#define GPIO_PIN_4   4U
#define GPIO_PIN_5   5U
#define GPIO_PIN_6   6U
#define GPIO_PIN_7   7U
#define GPIO_PIN_8   8U
#define GPIO_PIN_9   9U
#define GPIO_PIN_10  10U
#define GPIO_PIN_11  11U
#define GPIO_PIN_12  12U
#define GPIO_PIN_13  13U
#define GPIO_PIN_14  14U
#define GPIO_PIN_15  15U
 
#define GPIO_PIN_COUNT 16U

/*
Alternate function selection values
*/

#define GPIO_AF0    0x00U
#define GPIO_AF1    0x01U
#define GPIO_AF2    0x02U
#define GPIO_AF3    0x03U
#define GPIO_AF4    0x04U
#define GPIO_AF5    0x05U
#define GPIO_AF6    0x06U
#define GPIO_AF7    0x07U
#define GPIO_AF8    0x08U
#define GPIO_AF9    0x09U
#define GPIO_AF10   0x0AU
#define GPIO_AF11   0x0BU
#define GPIO_AF12   0x0CU
#define GPIO_AF13   0x0DU
#define GPIO_AF14   0x0EU
#define GPIO_AF15   0x0FU

/* 
Port identifiers
*/

typedef enum{
    GPIO_PORT_A = 0,
    GPIO_PORT_B,
    GPIO_PORT_C,
    GPIO_PORT_D,
    GPIO_PORT_E,
    GPIO_PORT_H
} GPIO_PORT_T;

#endif
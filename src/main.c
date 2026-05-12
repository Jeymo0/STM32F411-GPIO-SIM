#include <stdio.h>
#include "../include/gpio_sim.h"
#include "../include/gpio_driver.h"

int main(void){

    GPIO_SIM_INIT();

    printf("Configuring PA5 as output (onboard LED)\n");

    /*
    Configure PA5 ass a push pull output 
    
    On the Nucleo F411RE, the onboard LD2 LED is connected to PA5
    */
 
    GPIO_InitTypeDef led_config = {
        .pin   = GPIO_PIN_5,
        .mode  = GPIO_MODE_OUTPUT,
        .otype = GPIO_OTYPE_PP,
        .speed = GPIO_SPEED_LOW,
        .pupd  = GPIO_PUPD_NONE
    };
 
    GPIO_STATUS_T status = GPIO_INIT(GPIOA, GPIO_PORT_A, &led_config);
    if (status != GPIO_OK)
    {
        printf("[ERROR] GPIO_Init failed with status %d\n", status);
        return -1;
    }

    //Write the LED pin high and low
    printf("\nTurning LED on (PA5 HIGH)\n");
    GPIO_WRITEPIN(GPIOA, GPIO_PORT_A, GPIO_PIN_5, GPIO_PIN_SET);
 
    printf("\nTurning LED off (PA5 LOW)\n");
    GPIO_WRITEPIN(GPIOA, GPIO_PORT_A, GPIO_PIN_5, GPIO_PIN_RESET);

    //Toggle the pin
     printf("\nToggling PA5 (should go HIGH)\n");
    GPIO_TOGGLEPIN(GPIOA, GPIO_PORT_A, GPIO_PIN_5);
 
    printf("\nToggling PA5 again (should go LOW)\n");
    GPIO_TOGGLEPIN(GPIOA, GPIO_PORT_A, GPIO_PIN_5);

    /*Configure PC13 as input with pull up
      On the Nucleo F411RE the user button B1 is on PC13.
      It reads LOW when pressed (active low), so pull-up keeps the
      line HIGH when the button is not pressed.
    */

    printf("\nConfiguring PC13 as input with pull-up (user button)\n");
 
    GPIO_InitTypeDef button_config = {
        .pin   = GPIO_PIN_13,
        .mode  = GPIO_MODE_INPUT,
        .otype = GPIO_OTYPE_PP,     
        .speed = GPIO_SPEED_LOW,    
        .pupd  = GPIO_PUPD_PULLUP
    };
 
    GPIO_INIT(GPIOC, GPIO_PORT_C, &button_config);

    //Simulate the button being pressed
    printf("\nSimulating button not pressed (PC13 HIGH via pull-up)\n");
    GPIO_SIM_SETINPUT_PIN(GPIOC, GPIO_PORT_C, GPIO_PIN_13, GPIO_PIN_SET);
 
    GPIO_PINSTATE_T button_state;
    GPIO_READPIN(GPIOC, GPIO_PORT_C, GPIO_PIN_13, &button_state);
    printf("[FIRMWARE] Button read: %s\n", button_state == GPIO_PIN_SET ? "NOT PRESSED" : "PRESSED");
 
    printf("\nSimulating button pressed (PC13 LOW)\n");
    GPIO_SIM_SETINPUT_PIN(GPIOC, GPIO_PORT_C, GPIO_PIN_13, GPIO_PIN_RESET);
 
    GPIO_READPIN(GPIOC, GPIO_PORT_C, GPIO_PIN_13, &button_state);
    printf("[FIRMWARE] Button read: %s\n", button_state == GPIO_PIN_SET ? "NOT PRESSED" : "PRESSED");

    //Dump the raw register state of GPIOA
    printf("\nGPIOA Register Dump\n");
    GPIO_SIM_DUMPPORT(GPIOA, GPIO_PORT_A);

    //Lock PA5 configuration
    printf("Locking PA5 configuration\n");
    GPIO_LOCKPIN(GPIOA, GPIO_PORT_A, GPIO_PIN_5);

    //Test error handling
    printf("\nTesting error handling: write to input pin PC13\n");
    status = GPIO_WRITEPIN(GPIOC, GPIO_PORT_C, GPIO_PIN_13, GPIO_PIN_SET);
    if (status == GPIO_ERR_INPUT) printf("[ERROR HANDLING] Correctly rejected write to input-mode pin\n");

    //DEINIT PA5
    printf("\nDeInit PA5\n");
    GPIO_DEINIT(GPIOA, GPIO_PORT_A, GPIO_PIN_5);
 
    printf("\nGPIOA Register Dump after DeInit\n");
    GPIO_SIM_DUMPPORT(GPIOA, GPIO_PORT_A);
 
    printf("Simulation complete\n");
 
    return 0;
}
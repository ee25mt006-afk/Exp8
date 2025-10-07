#include <stdint.h>
#include "tm4c123gh6pm.h"

#define LOAD_VALUE 319   // For 50kHz with 16MHz system clock
volatile float duty = 50.0;  // Start with 50% duty cycle

void delay_ms(uint32_t ms) {
    for(uint32_t i = 0; i < (ms * 4000); i++);  // Simple delay
}

int main(void) {
    // 1. Enable clocks
    SYSCTL_RCGCTIMER_R |= (1 << 0);   // Timer0
    SYSCTL_RCGCGPIO_R |= (1 << 1);    // Port B for PWM output
    SYSCTL_RCGCGPIO_R |= (1 << 5);    // Port F for push buttons

    // 2. Configure PB6 for Timer0 CCP (PWM output)
    GPIO_PORTB_AFSEL_R |= (1 << 6);     // Alternate function
    GPIO_PORTB_PCTL_R &= ~0x0F000000;   // Clear PB6 bits
    GPIO_PORTB_PCTL_R |= 0x07000000;    // Select T0CCP0
    GPIO_PORTB_DEN_R  |= (1 << 6);      // Digital enable
    GPIO_PORTB_DIR_R  |= (1 << 6);      // Output

    // 3. Configure buttons PF4 (SW1) and PF0 (SW2)
    GPIO_PORTF_LOCK_R = 0x4C4F434B;     // Unlock PF0
    GPIO_PORTF_CR_R  |= 0x11;           // Allow changes to PF0, PF4
    GPIO_PORTF_DIR_R &= ~0x11;          // Input
    GPIO_PORTF_PUR_R |= 0x11;           // Pull-ups
    GPIO_PORTF_DEN_R |= 0x11;           // Digital enable

    // 4. Configure Timer0A for PWM mode
    TIMER0_CTL_R &= ~0x01;              // Disable Timer A
    TIMER0_CFG_R = 0x4;                 // 16-bit timer mode
    TIMER0_TAMR_R = 0x0A;               // PWM mode, periodic, down count
    TIMER0_TAILR_R = LOAD_VALUE;        // Load value for 50kHz
    TIMER0_TAMATCHR_R = LOAD_VALUE / 2; // 50% duty initially
    TIMER0_CTL_R |= 0x01;               // Enable Timer A

    while(1) {
        // Increase duty (SW1 - PF4)
        if((GPIO_PORTF_DATA_R & 0x10) == 0) {
            if(duty < 95) duty += 5;
            TIMER0_TAMATCHR_R = (uint32_t)(LOAD_VALUE * (1 - duty / 100.0));
            delay_ms(200);
        }

        // Decrease duty (SW2 - PF0)
        if((GPIO_PORTF_DATA_R & 0x01) == 0) {
            if(duty > 5) duty -= 5;
            TIMER0_TAMATCHR_R = (uint32_t)(LOAD_VALUE * (1 - duty / 100.0));
            delay_ms(200);
        }
    }
}


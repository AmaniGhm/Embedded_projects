/*
 * File:   main.c
 * Author: Loubar Lidia
 *
 * Created on June 14, 2024, 2:33 PM
 */

#include "xc.h"
#include "PWM_header.h"
#include <stdbool.h>

// Debounce delay in milliseconds
#define DEBOUNCE_DELAY 50

void delay_ms(unsigned int ms) {
    for (unsigned int i = 0; i < ms; i++) {
        for (volatile unsigned int j = 0; j < 1000; j++) {
            // Busy wait
        }
    }
}

int main(void) {
    
    ANSELA = ANSELB = ANSELC = ANSELD = ANSELE = ANSELG = 0x0000;

    PWM_configuration();
    bool state ;
    state = false;

    // Set the pin as input for the button and output for the LED
    TRISEbits.TRISE8 = 1; // Button input
    TRISAbits.TRISA0 = 0; // LED output
    LATAbits.LATA0 = 0;   // Set LED initially off

    // Initialize PWM outputs
    OC1R = 0;
    OC2R = 0;
    OC3R = 0;
    OC4R = 0;

    while (1) { // Main loop
        // Check if button is pressed
        if (PORTEbits.RE8 == 0) { 
            delay_ms(DEBOUNCE_DELAY); // Debounce delay
            if (PORTEbits.RE8 == 0) { // Check button again after delay
                // Toggle state
                state = !state;
                if (state) {
                   // Move forward
                    OC1R = 0;
                    OC2R = 7000;
                    OC3R = 0;
                    OC4R = 3000;
                    LATAbits.LATA0 = 1; // Turn on LED
                } else {
                    // Stop
                    OC1R = 0;
                    OC2R = 0;
                    OC3R = 0;
                    OC4R = 0;
                    LATAbits.LATA0 = 0; // Turn off LED
                }
                // Wait until the button is released
                while (PORTEbits.RE8 == 0);
            //}
        }
    }

   
}
    
     return 0;
}
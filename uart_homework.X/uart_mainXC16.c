/*
 * File:   uart_mainXC16.c
 * Author: manou
 *
 * Created on April 29, 2024, 3:34 PM
 */


#include "xc.h"
#include "uart_header.h"
#include <stdio.h>
#include <string.h>



int main(void) {
    char count_resp[4], ddl_resp[4]; // temporary variable to hold the transmitter
    int ddl_count = 0 , misse_ddl = 0;

    // All analog pins disabled
    ANSELA = ANSELB = ANSELC = ANSELD = ANSELE = ANSELG = 0x0000;

    TRISAbits.TRISA0 = 0; // Set the pin as output
    LATAbits.LATA0 = 0;  // LED1 Off   
    
    TRISGbits.TRISG9 = 0; // Set the pin as output
    LATGbits.LATG9 = 1;  // Turn on the LED2

    TRISEbits.TRISE8 = 1; // Set T1 push button as input
    TRISEbits.TRISE9 = 1; // Set T2 push button as input

    INTCON2bits.GIE = 1;     // Enable Global Interrupts
    
    UART1_intialization();  // Function to initialize the UART1 module
    
    tmr_setup_period(TIMER2, 10); // Blink LED2 inside the timer 2 interrupt
    while (1) {
        seven_sec_funct();
        if (LED2_blinking == 20 && LED2_on == true){ 
           LATGbits.LATG9 = !LATGbits.LATG9; // Toggle the pin state
           LED2_blinking = 0;
        }
        if (PORTEbits.RE9 == 0){ // If T2 is pressed send the number of characters received from uart
            sprintf(count_resp, "C=%d", tot_count);
            for (int i = 0; i < strlen(count_resp); i++)
            {
                U1TXREG = count_resp[i];
            }
        }
        if (PORTEbits.RE8 == 0){ // If T2 is pressed send the number of characters received from uart
            sprintf(ddl_resp, "D=%d", ddl_count);
            for (int i = 0; i < strlen(ddl_resp); i++)
            {
                U1TXREG = ddl_resp[i];
            }
        }
        if (int_count != main_count)
        {
            ddl_count = int_count - main_count; // The number missed deadlines of T2
        }
        
        tmr_wait_period(TIMER2);
    }
    return 0;
}

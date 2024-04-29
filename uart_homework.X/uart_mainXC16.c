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
    
    tmr_setup_period(TIMER2, 200); // Blink LED2 inside the timer 2 interrupt

    char count_resp[4], ddl_resp[4]; // temporary variable to hold the transmitter
    int ddl_count = 0;
    while (1) {
        seven_sec_funct();
        tmr_wait_ms(TIMER1, 200);

        if (IEC0bits.T2IE == 0 && IFS0bits.T2IF == 1){
            IFS0bits.T2IF == 0;
            ddl_count++; // The number missed deadlines of T2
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
    
        //tmr_wait_period(TIMER1);

    }
    return 0;
}

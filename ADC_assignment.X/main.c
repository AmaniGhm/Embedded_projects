/*
 * File:   main.c
 * Author: Loubar Lidia
 *
 * Created on June 1, 2024, 4:51 PM
 */

#include "xc.h"
#include "ADC_header.h"

int main(void) {

    //Configure ANSEL
    ANSELA = ANSELB = ANSELC = ANSELD = ANSELE = ANSELG = 0x0000;
    
    UART1_configuration();
    ADC1_configuration ();
    
    //IR enable signal 
    TRISBbits.TRISB9 = 1;
    TRISAbits.TRISA3 = 1;

    LATBbits.LATB9 = 1;
    LATAbits.LATA3 = 1;

    int IR_ADC = 0, Vbat_ADC = 0;
    double IR = 0, Vbat = 0;
    double  distance = 0;

    tmr_setup_period(TIMER1, 1);
    
    int x = 0;

    while (1) {
        
        AD1CON1bits.DONE = 0;
        while (!AD1CON1bits.DONE);
        Vbat_ADC = ADC1BUF0;
        IR_ADC = ADC1BUF1;
        Vbat = ((Vbat_ADC*3.3)/1023)*3;
        IR = (IR_ADC*3.3)/1023;
        distance = (2.34 - 4.74*IR + 4.06*pow(IR, 2) - 1.60*pow(IR, 3) + 0.24*pow(IR, 4))*100; //in cm
        char m[20];
        if (x % 1000 == 0) { //change to 100
            
           sprintf(m, "$MBATT, %.2f $MDIST %.2f",Vbat, distance);

            int i = 0;
            while (m[i] != '\0') {
                while (!U1STAbits.TRMT);
                U1TXREG = m[i];
                i++;
            }
            x = 0;
        }

        x++;
        tmr_wait_period(TIMER1);
    }



    return 0;
}




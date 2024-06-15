/*
 * File:   main.c
 * Author: Loubar Lidia
 *
 * Created on June 01, 2024, 2:11 PM
 */


#include <xc.h>
#include "group_16.h"

int main(void) {
    
    //parser initialization 
    pstate.state = STATE_DOLLAR;
    pstate.index_type = 0; 
    pstate.index_payload = 0;
    
    UART1_configuration();
    PWM_configuration();
    ADC1_configuration();
    pin_initialization();
    
    fifo_init(&fifo_buffer);
    char msg[30];

    // Initialize PWM outputs
    OC1R = 0;
    OC2R = 0;
    OC3R = 0;
    OC4R = 0;

    int IR_ADC = 0, Vbat_ADC = 0;
    double IR = 0, Vbat = 0;
    double distance = 0;

    

    int count_1s = 0;
    tmr_setup_period(TIMER1, 1); // 1KHz
    while (1) {

        AD1CON1bits.DONE = 0;
        while (!AD1CON1bits.DONE);
        Vbat_ADC = ADC1BUF0;
        IR_ADC = ADC1BUF1;
        Vbat = ((Vbat_ADC * 3.3) / 1024)*3;
        IR = (IR_ADC * 3.3) / 1023;
        distance = (2.34 - 4.74 * IR + 4.06 * pow(IR, 2) - 1.60 * pow(IR, 3) + 0.24 * pow(IR, 4))*100; //in cm

        if (count_1s % 1000 == 0) { 

            sprintf(msg, "$MBATT, %.2f*$MDIST, %.2f*", Vbat, distance);
            for (int i = 0; i < strlen(msg); i++)
                fifo_enqueue(&fifo_buffer, msg[i]);
            transmit = true;
            U1TXREG = fifo_dequeue(&fifo_buffer);
            count_1s = 0;
            LATAbits.LATA0 = !LATAbits.LATA0; // Turn off LED
            LATBbits.LATB8 = !LATBbits.LATB8;
            LATFbits.LATF1 = !LATFbits.LATF1;
        }

        if (state) {
            // Move forward
            OC1R = 0;
            OC2R = 7000;
            OC3R = 0;
            OC4R = 3000;

        } else {
            // Stop
            OC1R = 0;
            OC2R = 0;
            OC3R = 0;
            OC4R = 0;

        }

        tmr_wait_period(TIMER1);
        count_1s++;
    }


    return 0;
}

/*
 * File:   main.c
 * Author: Loubar Lidia
 *
 * Created on June 01, 2024, 2:11 PM
 */


#include <xc.h>
#include "group_16.h"

int main(void) {

    // PIn UART PWM ADC Configurations 
    pin_initialization();
    UART1_configuration();
    PWM_configuration();
    ADC1_configuration();

    // Initialize the buffer
    fifo_init(&transmit_fifo_buffer);
    fifo_init(&receive_fifo_buffer);

    char battery_msg[14], distance_msg[17];
    double IR = 0, Vbat = 0, distance = 0;
    int result, count_1s = 0, IR_ADC = 0, Vbat_ADC = 0, count_100ms = 0;
    bool command = false;

    // Parser initialization 
    pstate.state = STATE_DOLLAR;
    pstate.index_type = 0;
    pstate.index_payload = 0;

    tmr_setup_period(TIMER1, 1); // 1KHz

    while (1) {

        // ADC battery and sensor readings
        AD1CON1bits.DONE = 0;
        while (!AD1CON1bits.DONE);
        Vbat_ADC = ADC1BUF0;
        IR_ADC = ADC1BUF1;
        Vbat = ((Vbat_ADC * 3.3) / 1023) * 3;
        IR = (IR_ADC * 3.3) / 1023;
        distance = (2.34 - 4.74 * IR + 4.06 * pow(IR, 2) - 1.60 * pow(IR, 3) + 0.24 * pow(IR, 4))*100; //distance in cm

        if (count_100ms == 100) {

            sprintf(distance_msg, "$MDIST,%.2f*", distance);
            for (int i = 0; i < strlen(distance_msg); i++)
                fifo_enqueue(&transmit_fifo_buffer, distance_msg[i]);
            transmit = true;
            U1TXREG = fifo_dequeue(&transmit_fifo_buffer);
            count_100ms = 0;

        }

        if (count_1s == 1000) {

            LATAbits.LATA0 = !LATAbits.LATA0; // toggle LED
            sprintf(battery_msg, "$MBATT,%.2f*", Vbat);
            for (int i = 0; i < strlen(battery_msg); i++)
                fifo_enqueue(&transmit_fifo_buffer, battery_msg[i]);
            transmit = true;
            U1TXREG = fifo_dequeue(&transmit_fifo_buffer);

        }

        switch (state) {
            case INIT: // wait start

                // Initialize PWM outputs
                stop_motor();

                // LED blinking
                if (count_1s == 1000) {
                    LATBbits.LATB8 = !LATBbits.LATB8;
                    LATFbits.LATF1 = !LATFbits.LATF1;
                    count_1s = 0;
                }
                break;
            case EXECUTE:
                // Process the new message
                if (command) {
                    process_message(pstate.msg_type, pstate.msg_payload);
                    command = false;
                    *pstate.msg_type = '\0';
                    *pstate.msg_payload = '\0';
                }

                if (distance <= 20) {
                    // Stop the motors
                    stop_motor();
                    
                    //Turn On the brakes lights
                    LATFbits.LATF0 = 1;
                }else{
                    
                    // Turn Off the Brakes lights
                    LATFbits.LATF0 = 0;
                }

                break;
            case PARSE:

                // parse the command
                if (fifo_is_empty(&receive_fifo_buffer))
                    break;
                else {
                    result = parse_byte(&pstate, fifo_dequeue(&receive_fifo_buffer));
                    if (result == NEW_MESSAGE) {
                        command = true;
                        state = EXECUTE;
                    }

                    break;
                }

        }

        if (count_1s == 1000)
            count_1s = 0;

        count_1s++;
        count_100ms++;

        tmr_wait_period(TIMER1);
    }

    return 0;
}

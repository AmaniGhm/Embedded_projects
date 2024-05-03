/* Microchip Technology Inc. and its subsidiaries.  You may use this software 
 * and any derivatives exclusively with Microchip products. 
 * 
 * THIS SOFTWARE IS SUPPLIED BY MICROCHIP "AS IS".  NO WARRANTIES, WHETHER 
 * EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS SOFTWARE, INCLUDING ANY IMPLIED 
 * WARRANTIES OF NON-INFRINGEMENT, MERCHANTABILITY, AND FITNESS FOR A 
 * PARTICULAR PURPOSE, OR ITS INTERACTION WITH MICROCHIP PRODUCTS, COMBINATION 
 * WITH ANY OTHER PRODUCTS, OR USE IN ANY APPLICATION. 
 *
 * IN NO EVENT WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE, 
 * INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY KIND 
 * WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF MICROCHIP HAS 
 * BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE FORESEEABLE.  TO THE 
 * FULLEST EXTENT ALLOWED BY LAW, MICROCHIP'S TOTAL LIABILITY ON ALL CLAIMS 
 * IN ANY WAY RELATED TO THIS SOFTWARE WILL NOT EXCEED THE AMOUNT OF FEES, IF 
 * ANY, THAT YOU HAVE PAID DIRECTLY TO MICROCHIP FOR THIS SOFTWARE.
 *
 * MICROCHIP PROVIDES THIS SOFTWARE CONDITIONALLY UPON YOUR ACCEPTANCE OF THESE 
 * TERMS. 
 */

/* 
 * File:   
 * Author: 
 * Comments:
 * Revision history: 
 */

// This is a guard condition so that contents of this file are not included
// more than once.  
#ifndef XC_HEADER_TEMPLATE_H
#define	XC_HEADER_TEMPLATE_H

#include <xc.h> // include processor files - each processor file is guarded.  
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

// Constants
#define TIMER1 1
#define TIMER2 2

// prototypes
void tmr_setup_period(int timer, int ms); 
int tmr_wait_period(int timer); 
void seven_sec_funct();
void tmr_wait_ms(int timer, int ms);
void UART1_intialization();


char buffer[4];
int count = 0 , tot_count = 0 , LED2_blinking = 0, int_count = 0 , main_count = 0;
bool LED2_on = true; 

// UART 1 Interrupt handler (ISR)
void __attribute__((__interrupt__, __auto_psv__)) _U1RXInterrupt(){

    IFS0bits.U1RXIF = 0;

    buffer[count] = U1RXREG;
    tot_count++;
    count++;
    if (count == 3){
        count = 0;
        sprintf(buffer + strlen(buffer), "%c", '\0');

        if (strcmp(buffer, "LD1") == 0){

            LATAbits.LATA0 = !LATAbits.LATA0;

        } else if (strcmp(buffer, "LD2") == 0){

            LED2_on = !LED2_on;
        }
    }

    if (U1STAbits.OERR == 1){
        U1STAbits.OERR = 0;
    }

}

// Timer 2 Interrupt handler (ISR)
void __attribute__((__interrupt__, __auto_psv__)) _T2Interrupt(){
}

// UART 1 initialization
void UART1_intialization(){
    // UART Receiver pin remapping 
    TRISDbits.TRISD11 = 1; // RPI75 is the RD11 (RD11/RX receiver (input))
    RPINR18bits.U1RXR = 0x4B;// mapping the uart pin to remapable pin RPI75 (75 = 0x4B)

    IEC0bits.U1RXIE = 1; // uart1 receive interrupt enable 

    // UART Transmitter pin remapping
    TRISDbits.TRISD0 = 0; // RP64 is the RD0 (RD0/TX transmitter (output))
    RPOR0bits.RP64R = 1; // remapping pin RP64 as uart transmitter
    
    // Interrupt when a character is transferred to the Transmit Shift Register (this implies there is at
    // least one character open in the transmit buffer) (UTXISEL = 0b00)
    U1STAbits.UTXISEL1 = 0b0; 
    U1STAbits.UTXISEL0 = 0b0; 
    
    U1STAbits.URXISEL = 0b00; // Receive Interrupt Mode Selection bits (receive an interrupt for every character)
    U1BRG = 467.75; // Setting the Baudrate FCy / (16 * desired baud rate)
    U1MODEbits.UARTEN = 0b1; //Enabling the UART1
    U1STAbits.UTXEN = 0b1; // Enable the transmission
}

// supports values up to 200 millisecond / starts the timer
void tmr_setup_period(int timer, int ms){
    // Fcy = Fosc / 2 = 144000000 / 2 = 72000000 (number of clocks in one second) // the osc freq is 144MHZ
    long long temp_frq = ((float)ms / 1000.0) * 72000000;
    int scale = 1 , count = 0, prescaler = 0b00 ;
    while (temp_frq / scale >= 65535) {
    count++;
    // switch case for the scaler 
    switch (count) {
        case 1:
            prescaler = 0b01;
            scale = 8;
        case 2:
            prescaler = 0b10;  
            scale = 64;
        case 3:
            prescaler = 0b11;  
            scale = 256;
        default:
            break;
        }
    }
    
    // code to turn on and off
    if (timer == 1){
        TMR1 = 0; // reset timer counter
        PR1 = temp_frq / scale ; // (144 MHz / 2) * 0.2 / scale < 65535!
        T1CONbits.TCKPS = prescaler; // prescaler 1:256 
        T1CONbits.TON = 1; // starts the timer!
    } else if(timer == 2){
        //IEC0bits.T2IE = 1; // Enable the timer interrupt
        TMR2 = 0; // reset timer counter
        //PR2 = 56250; // (144 MHz / 2) / 16 / 10 < 65535!
        PR2 = temp_frq / scale ; // (144 MHz / 2) * 0.2 / scale < 65535!
        T2CONbits.TCKPS = prescaler; // prescaler 1:256 
        T2CONbits.TON = 1; // starts the timer!
    }
}

// uses the timer flag to wait until it has expired
int tmr_wait_period(int timer){
   
        while (1){
            if (timer == 1){
                if(IFS0bits.T1IF == 1){
                    IFS0bits.T1IF = 0;
                    return 0;
                }
            } else if (timer == 2){
                if(IFS0bits.T2IF == 1){
                    IFS0bits.T2IF = 0;
                    if (LED2_on == false){
                        LED2_blinking = 0;
                    } else{
                        LED2_blinking++;
                    }
                    return 0;
                }
            }
        }
}

// Timer function
void tmr_wait_ms(int timer, int ms){
    tmr_setup_period(timer, ms);
    tmr_wait_period(timer);
}

// Function that takes 7ms
void seven_sec_funct(){
    tmr_wait_ms(TIMER1,7);
}

#ifdef	__cplusplus
extern "C" {
#endif /* __cplusplus */

    // TODO If C++ is being used, regular C code needs function names to have C 
    // linkage so the functions can be used by the c code. 

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif	/* XC_HEADER_TEMPLATE_H */


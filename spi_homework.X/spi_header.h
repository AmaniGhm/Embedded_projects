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
void tmr_wait_period(int timer); 
void tmr_wait_ms(int timer, int ms);
void UART1_intialization();
void spi1_configuration();
int spi_write(unsigned int addr, int data);
int spi_read(unsigned int addr);
int* spi_read_two_reg(unsigned int addr);

// Variables
char buffer;
int Chip_ID = 0x00;

// UART 1 Receive Interrupt handler (ISR)
void __attribute__((__interrupt__, __auto_psv__)) _U1RXInterrupt(){

    IFS0bits.U1RXIF = 0;
    buffer = U1RXREG;
    
    if (buffer == 'I'){
    //    U1TXREG = Chip_ID;
    }

    if (U1STAbits.OERR == 1){
        U1STAbits.OERR = 0;
    }

}

 char msg[15] , count = 0;
 bool transmit = false;
 // UART 1 Transmit Interrupt handler (ISR)
 void __attribute__((__interrupt__, __auto_psv__)) _U1TXInterrupt()
 {
     IFS0bits.U1TXIF = 0;
     int i;
     if (transmit)
     {
         for (i = count; i < count+5; i++)
         {
            if (msg[i] == '\0')
                break;
            U1TXREG = msg[i];
         }
        if(count >= strlen(msg)){
            count = 0;
        }else{
            count += 4;
        }
     }
     else
     {
         // Do nothing 
     }

}

// Timer 2 Interrupt handler (ISR)
void __attribute__((__interrupt__, __auto_psv__)) _T2Interrupt(){
    IFS0bits.T2IF = 0; // reset interrupt flag
    LATGbits.LATG9 = !LATGbits.LATG9; // Toggle the pin state
}

// UART 1 initialization
void UART1_intialization(){
    // UART Receiver pin remapping 
    TRISDbits.TRISD11 = 1; // RPI75 is the RD11 (RD11/RX receiver (input))
    RPINR18bits.U1RXR = 0x4B;// mapping the uart pin to remapable pin RPI75 (75 = 0x4B)

    //IEC0bits.U1RXIE = 1; // uart1 receive interrupt enable 
    IEC0bits.U1TXIE = 1; // uart1 transmit interrupt enable 

    // UART Transmitter pin remapping
    TRISDbits.TRISD0 = 0; // RP64 is the RD0 (RD0/TX transmitter (output))
    RPOR0bits.RP64R = 1; // remapping pin RP64 as uart transmitter
    
    // Interrupt when a character is transferred to the Transmit Shift Register (this implies there is at
    // least one character open in the transmit buffer) (UTXISEL = 0b00)
    U1STAbits.UTXISEL1 = 0b0; 
    U1STAbits.UTXISEL0 = 0b1; 
    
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
        IEC0bits.T2IE = 1; // Enable the timer interrupt
        TMR2 = 0; // reset timer counter
        //PR2 = 56250; // (144 MHz / 2) / 16 / 10 < 65535!
        PR2 = temp_frq / scale ; // (144 MHz / 2) * 0.2 / scale < 65535!
        T2CONbits.TCKPS = prescaler; // prescaler 1:256 
        T2CONbits.TON = 1; // starts the timer!
    }
}

// uses the timer flag to wait until it has expired
void tmr_wait_period(int timer){
    while (1){
        if (timer == 1){
            if(IFS0bits.T1IF == 1){
            IFS0bits.T1IF = 0;
            break;
            }
        } else if (timer == 2){
            if(IFS0bits.T2IF == 1){
            IFS0bits.T2IF = 0;
            break;
            }
        }
    }
}

// Timer function
void tmr_wait_ms(int timer, int ms){
    tmr_setup_period(timer, ms);
    tmr_wait_period(timer);
}

// Reaturns the data read from the address "addr"
int spi_read(unsigned int addr){
    LATDbits.LATD6 = 0; // Enable the chip
    int trash, value_from_chip;
    while (SPI1STATbits.SPITBF == 1); // Transmission hasn't started yet
    SPI1BUF = addr | 0x80;       // Set the MSB to 1 to indicate a read operation
    while (SPI1STATbits.SPIRBF == 0); // No data to be read (Receive buffer empty)
    trash = SPI1BUF;
    while (SPI1STATbits.SPITBF == 1); // Transmission hasn't started yet
    SPI1BUF = 0x00; // clocking out zeros so that the chip can send the value
    while (SPI1STATbits.SPIRBF == 0); // No data to be read (Receive buffer empty)
    value_from_chip = SPI1BUF;
    //U1TXREG = value_from_chip;
    LATDbits.LATD6 = 1; // Enable the chip
    return value_from_chip;
}

int* spi_read_two_reg(unsigned int addr){
    LATDbits.LATD6 = 0; // Enable the chip
    int trash;
    signed int value_from_chip[3];
    while (SPI1STATbits.SPITBF == 1); // Transmission hasn't started yet
    SPI1BUF = addr | 0x80;       // Set the MSB to 1 to indicate a read operation
    while (SPI1STATbits.SPIRBF == 0); // No data to be read (Receive buffer empty)
    trash = SPI1BUF;
    while (SPI1STATbits.SPITBF == 1); // Transmission hasn't started yet
    SPI1BUF = 0x00; // clocking out zeros so that the chip can send the value of the first register
    while (SPI1STATbits.SPIRBF == 0); // No data to be read (Receive buffer empty)
    value_from_chip[0] = SPI1BUF;
    // U1TXREG = value_from_chip[0];
    while (SPI1STATbits.SPITBF == 1); // Transmission hasn't started yet
    SPI1BUF = 0x00; // clocking out zeros so that the chip can send the value of the second register
    while (SPI1STATbits.SPIRBF == 0); // No data to be read (Receive buffer empty)
    value_from_chip[1] = SPI1BUF;
    // U1TXREG = value_from_chip[1];
    LATDbits.LATD6 = 1; // disable the chip
    return value_from_chip;
}

// Write to address "addr" the data "data" 
int spi_write(unsigned int addr , int data){ 
    LATDbits.LATD6 = 0; // Enable the chip
    int trash;
    while (SPI1STATbits.SPITBF == 1); // Transmission hasn't started yet
    SPI1BUF = addr & 0x7F;      // Set the MSB to 0 to indicate a write operation
    while (SPI1STATbits.SPIRBF == 0); // No data to be read (Receive buffer empty)
    trash = SPI1BUF; // nothing to expect from the chip but the read is necessary to clear the buffer
    while (SPI1STATbits.SPITBF == 1); // Transmission hasn't started yet
    SPI1BUF = data; // Send the mode bits to set the chip to sleep mode
    while (SPI1STATbits.SPIRBF == 0); // No data to be read (Receive buffer empty)
    trash = SPI1BUF; // nothing to expect from the chip but the read is necessary to clear the buffer
    LATDbits.LATD6 = 1; // Enable the chip
    return 0;
}

// SPI initialization (Fcy = 72Mhz , The SPI clock is 281.25KHz)
void spi1_configuration(){
    // setting pins input and output
    TRISFbits.TRISF13 = 0;      // Set pin (RF13) as output (MOSI)
    TRISAbits.TRISA1 = 1;       // Set pin (RFA1) as input (MISO)
    TRISFbits.TRISF12 = 0;      // Set pin (RF12) as output (SCK clock)
    TRISBbits.TRISB3 = 0;       // Set pin (RB3) as output (CS chip select of the SPI)
    TRISBbits.TRISB4 = 0;       // Set pin (RB3) as output (CS chip select of the SPI)
    TRISDbits.TRISD6 = 0;       // Set pin (RB3) as output (CS chip select of the SPI magnetometer)

    LATBbits.LATB3 = 1;       // Set pin (RB3) as output (CS chip select of the SPI)
    LATBbits.LATB4 = 1;       // Set pin (RB3) as output (CS chip select of the SPI)
    LATDbits.LATD6 = 1;       // Set pin (RB3) as output (CS chip select of the SPI magnetometer)

    // remapping pins 
    RPINR20bits.SDI1R = 0b0010001;  // MISO (SDI1 : data input) (RPI17) 
    RPOR12bits.RP109R = 0b0000101;  // MOSI (SDO1 : data output) (RP109)
    RPOR11bits.RP108R = 0b0000110;  // SCK1 : clock output 

    SPI1CON1bits.MSTEN = 1;     // set the chip to master mode  
    SPI1CON1bits.MODE16 = 0;    // byte mode (8-bit)
    SPI1CON1bits.PPRE = 0b00;   // Primary prescaler 1:1 (0b00 for 64:1) 
    SPI1CON1bits.SPRE = 0b100;  // Secondary prescalar 8:1 (0b100 for 4:1)
    SPI1CON1bits.CKP = 1;   // Set the SPI clock to operate on falling edge 
    SPI1STATbits.SPIEN = 1; // Enable the SPI
}


// TODO Insert appropriate #include <>

// TODO Insert C++ class definitions if appropriate

// TODO Insert declarations

// Comment a function and leverage automatic documentation with slash star star
/**
    <p><b>Function prototype:</b></p>
  
    <p><b>Summary:</b></p>

    <p><b>Description:</b></p>

    <p><b>Precondition:</b></p>

    <p><b>Parameters:</b></p>

    <p><b>Returns:</b></p>

    <p><b>Example:</b></p>
    <code>
 
    </code>

    <p><b>Remarks:</b></p>
 */
// TODO Insert declarations or function prototypes (right here) to leverage 
// live documentation

#ifdef	__cplusplus
extern "C" {
#endif /* __cplusplus */

    // TODO If C++ is being used, regular C code needs function names to have C 
    // linkage so the functions can be used by the c code. 

#ifdef	__cplusplus
}
#endif /* __cplusplus */

#endif	/* XC_HEADER_TEMPLATE_H */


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
#include <math.h>
#include "parser.h"

// Constants
#define TIMER1 1
#define TIMER2 2
#define TIMER3 3
#define BUFFER_SIZE 130

#define INIT 0
#define EXECUTE 1
#define PARSE 2

#define STATE_DOLLAR  (1) // we discard everything until a dollar is found
#define STATE_TYPE    (2) // we are reading the type of msg until a comma is found
#define STATE_PAYLOAD (3) // we read the payload until an asterix is found
#define NEW_MESSAGE (1) // new message received and parsed completely
#define NO_MESSAGE (0) // no new messages


// Circular buffer structure

typedef struct {
    char buffer[BUFFER_SIZE];
    int head;
    int tail;
} CircularFifo;

CircularFifo transmit_fifo_buffer;

CircularFifo receive_fifo_buffer;


typedef struct { 
	int state;
	char msg_type[6]; // type is 5 chars + string terminator
	char msg_payload[100];  // assume payload cannot be longer than 100 chars
	int index_type;
	int index_payload;
} parser_state;

parser_state pstate;

// Variables
int star_count = 0;
bool transmit = false;
int state = INIT;



// prototypes

// supports values up to 200 millisecond / starts the timer
void tmr_setup_period(int timer, int ms);

// uses the timer flag to wait until it has expired
int tmr_wait_period(int timer);
void tmr_wait_ms(int timer, int ms);

// Initializaion of some pins 
void pin_initialization();

// UART 1 initialization
void UART1_configuration();
void ADC1_configuration();
void PWM_configuration();
void spi1_configuration();
int spi_write(unsigned int addr, int data);
int spi_read(unsigned int addr);
void spi_read_two_reg(uint8_t addr, int16_t *value_from_chip);
int compute_average(signed int* arr, int size);
void fifo_init(CircularFifo *fifo);
void fifo_enqueue(CircularFifo *fifo, char data);
char fifo_dequeue(CircularFifo *fifo);
bool fifo_is_full(CircularFifo *fifo);
bool fifo_is_empty(CircularFifo *fifo);
/*
Requires a pointer to a parser state, and the byte to process.
returns NEW_MESSAGE if a message has been successfully parsed.
The result can be found in msg_type and msg_payload.
Parsing another byte will override the contents of those arrays.
*/
int parse_byte(parser_state* ps, char byte);

/*
Takes a string as input, and converts it to an integer. Stops parsing when reaching
the end of string or a ","
the result is undefined if a wrong string is passed
*/
int extract_integer(const char* str);

/*
The function takes a string, and an index within the string, and returns the index where the next data can be found
Example: with the string "10,20,30", and i=0 it will return 3. With the same string and i=3, it will return 6.
*/  
int next_value(const char* msg, int i);

// process the command received by the user
void process_message(const char* msg_type, const char* msg_payload);

// Stop the Motors
void stop_motor();

/*  ISR  */

//Push button debounce interrupt
void __attribute__((__interrupt__, __auto_psv__)) _INT1Interrupt() {
    IFS1bits.INT1IF = 0;
    IEC0bits.T2IE = 1; //enable T2 interrupt
    tmr_setup_period(TIMER2, 10);
}

//Push button state switch ISR
void __attribute__((__interrupt__, __auto_psv__)) _T2Interrupt() {
    IFS0bits.T2IF = 0;
    IEC0bits.T2IE = 0;
    T2CONbits.TON = 0;
    // Check if button is pressed
    if (PORTEbits.RE8 == 1) {
        if (state == INIT){
            state = PARSE;
            LATGbits.LATG9 = 0;
        }
        else if(state == EXECUTE || state == PARSE){ 
            state = INIT;
            LATGbits.LATG9 = 1;
        }        
    }
    //T2CONbits.TON = 0;
    IEC1bits.INT1IE = 1;
   
}

void __attribute__((__interrupt__, __auto_psv__)) _T3Interrupt() {
    IFS0bits.T3IF = 0;

     // Stop
    stop_motor();
    
    // Change the state to parse
    //printf(" ISR ");
    state = PARSE;
    LATAbits.LATA0 = 0;
    //IEC0bits.T3IE = 0;// interrupt enable
    T3CONbits.TON = 0;
}

// UART 1 Transmit Interrupt handler (ISR)
void __attribute__((__interrupt__, __auto_psv__)) _U1TXInterrupt() {
    IFS0bits.U1TXIF = 0;
    char temp;
    if (transmit) {
        for (int i = 0; i < 4; i++) {
            temp = fifo_dequeue(&transmit_fifo_buffer);
            
            if (temp == '*') {
                U1TXREG = temp;
                transmit = false;
                break;
            }
            //if (temp == '\0') {
            //    transmit = false;
            //    break;
            //}
            
            U1TXREG = temp;
        }
    }
}


void __attribute__((__interrupt__, __auto_psv__)) _U1RXInterrupt() {
    IFS0bits.U1RXIF = 0;

    while (U1STAbits.URXDA) { // While data is available in the RX buffer
        char received_byte = U1RXREG; // Read the received byte
        
        // fill the command receive buffer
        fifo_enqueue(&receive_fifo_buffer, received_byte);
       
    }
   
}


/*  Function  */

int parse_byte(parser_state* ps, char byte) {
    switch (ps->state) {
        case STATE_DOLLAR:
            if (byte == '$') {
                ps->state = STATE_TYPE;
                ps->index_type = 0;
            }
            break;
        case STATE_TYPE:
            if (byte == ',') {
                ps->state = STATE_PAYLOAD;
                ps->msg_type[ps->index_type] = '\0';
                ps->index_payload = 0; // initialize properly the index
            } else if (ps->index_type == 6) { // error! 
                ps->state = STATE_DOLLAR;
                ps->index_type = 0;
			} else if (byte == '*') {
				ps->state = STATE_DOLLAR; // get ready for a new message
                ps->msg_type[ps->index_type] = '\0';
				ps->msg_payload[0] = '\0'; // no payload
                return NEW_MESSAGE;
            } else {
                ps->msg_type[ps->index_type] = byte; // ok!
                ps->index_type++; // increment for the next time;
            }
            break;
        case STATE_PAYLOAD:
            if (byte == '*') {
                ps->state = STATE_DOLLAR; // get ready for a new message
                ps->msg_payload[ps->index_payload] = '\0';
                return NEW_MESSAGE;
            } else if (ps->index_payload == 100) { // error
                ps->state = STATE_DOLLAR;
                ps->index_payload = 0;
            } else {
                ps->msg_payload[ps->index_payload] = byte; // ok!
                ps->index_payload++; // increment for the next time;
            }
            break;
    }
    return NO_MESSAGE;
}

int extract_integer(const char* str) {
	int i = 0, number = 0, sign = 1;
	
	if (str[i] == '-') {
		sign = -1;
		i++;
	}
	else if (str[i] == '+') {
		sign = 1;
		i++;
	}
	while (str[i] != ',' && str[i] != '\0') {
		number *= 10; // multiply the current number by 10;
		number += str[i] - '0'; // converting character to decimal number
		i++;
	}
	return sign*number;
}		

int next_value(const char* msg, int i) {
	while (msg[i] != ',' && msg[i] != '\0') { i++; }
	if (msg[i] == ',')
		i++;
	return i;
}

void process_message(const char* msg_type, const char* msg_payload) {
    //char msg[10];
    char ack_msg[10];
    //printf(" inside process message ");
    if (strcmp(msg_type, "PCCMD") == 0) {
        //printf(" after if ");
        // Acknowledge the command
        sprintf(ack_msg, "$MACK,1*");
        for (int i = 0; i < strlen(ack_msg); i++)
            fifo_enqueue(&transmit_fifo_buffer, ack_msg[i]);
        transmit = true;
        U1TXREG = fifo_dequeue(&transmit_fifo_buffer);
        
        int i = 0;
        int command = extract_integer(&msg_payload[i]);
        i = next_value(msg_payload, i);
        int duration = extract_integer(&msg_payload[i]);

        switch (command) {
            case 1:
                // Handle forward motion for 'duration' milliseconds
                OC1R = 0;
                OC2R = 5000;
                OC3R = 0;
                OC4R = 5000;
                //printf(" farward ");
                break;
            case 2:
                // Handle counterclockwise rotation for 'duration' milliseconds
                OC1R = 7000;
                OC2R = 0;
                OC3R = 0;
                OC4R = 7000;
                //printf(" clockwise ");
                break;
            case 3:
                // Handle clockwise rotation for 'duration' milliseconds
                OC1R = 0;
                OC2R = 7000;
                OC3R = 7000;
                OC4R = 0;
                //printf(" contre clockwise ");
                break;
            case 4:
                // Handle backward motion for 'duration' milliseconds
                OC1R = 5000;
                OC2R = 0;
                OC3R = 5000;
                OC4R = 0;
                //printf(" backward ");
                break;
            default:
                // Handle unknown command
                break;
        }
        
        tmr_setup_period(TIMER3, duration);
        
    }
}

void stop_motor(){
    
    OC1R = 0;
    OC2R = 0;
    OC3R = 0;
    OC4R = 0;
}

void pin_initialization() {
    // All analog pins disabled
    ANSELA = ANSELB = ANSELC = ANSELD = ANSELE = ANSELG = 0x0000;

    //IR enable signal 
    TRISBbits.TRISB9 = 1;
    TRISAbits.TRISA3 = 1;
    
    //set enable to 1
    LATBbits.LATB9 = 1;
    LATAbits.LATA3 = 1;

    
    // Set the pin as input for the button and output for the LED
    TRISEbits.TRISE8 = 1; // Button input
    TRISAbits.TRISA0 = 0; // LED output
    LATAbits.LATA0 = 1; // Set LED initially on
    
    //test led
    TRISGbits.TRISG9 = 0; // LED output
    LATGbits.LATG9 = 1; // Set LED initially on

    //Left Side Lights
    TRISBbits.TRISB8 = 0; // LED output
    LATBbits.LATB8 = 1; // Set LED initially on
    //Right Side Lights
    TRISFbits.TRISF1 = 0; // LED output
    LATFbits.LATF1 = 1; // Set LED initially on
    //Remapping INT1 to RE8
    RPINR0bits.INT1R = 0x58;
    INTCON2bits.GIE = 1;
    IFS1bits.INT1IF = 0;
    IEC1bits.INT1IE = 1;

}

void UART1_configuration() {
    // UART Receiver pin remapping 
    TRISDbits.TRISD11 = 1; // RPI75 is the RD11 (RD11/RX receiver (input))
    RPINR18bits.U1RXR = 0x4B; // mapping the uart pin to remapable pin RPI75 (75 = 0x4B)

    IEC0bits.U1TXIE = 1; // uart1 transmit interrupt enable 
    IEC0bits.U1RXIE = 1; // uart1 receive interrupt enable 
    // UART Transmitter pin remapping
    TRISDbits.TRISD0 = 0; // RP64 is the RD0 (RD0/TX transmitter (output))
    RPOR0bits.RP64R = 1; // remapping pin RP64 as uart transmitter

    // nterrupt when the last character is shifted out of the Transmit Shift Register; all transmit
    // operations are completed (UTXISEL = 0b01)
    U1STAbits.UTXISEL1 = 0b0;
    U1STAbits.UTXISEL0 = 0b1;

    U1STAbits.URXISEL = 0b00; // Receive Interrupt Mode Selection bits (receive an interrupt for every character)
    U1BRG = 467.75; // Setting the Baudrate FCy / (16 * desired baud rate)
    U1MODEbits.UARTEN = 0b1; //Enabling the UART1
    U1STAbits.UTXEN = 0b1; // Enable the transmission
}

void ADC1_configuration() {

    // Automatic sample and automatic conversion sequence 
    AD1CON1bits.ASAM = 1; // ADC Sample Control: Sampling begins immediately after conversion
    AD1CON1bits.SSRC = 0b111; // Internal Counter (SAMC) ends sampling and starts 
    
    AD1CON2bits.CSCNA = 1; //scan mode
    
    AD1CON2bits.CHPS = 00; // Select CH0 conversion 
    
    AD1CON2bits.SMPI = 1; // ADC interrupt is generated at the completion of every 2nd sample/conversion operation

    AD1CON3bits.SAMC = 16; //The sampling should last 16 Tad
    
    AD1CON3bits.ADCS = 8; // Tad = 8Tcy

    //Inputs to be scanned
    AD1CSSLbits.CSS11 = 1;
    AD1CSSLbits.CSS15 = 1;

    ANSELBbits.ANSB15 = 1;
    ANSELBbits.ANSB11 = 1;

    AD1CON1bits.ADON = 1;
    
    // Configuring Analog Port Pins
    TRISBbits.TRISB11 = 1;
    TRISBbits.TRISB15 = 1;
   
}

void PWM_configuration() {

    // clear all register for Output compare 1 2 3 and 4 (OC1, OC2, OC3, OC4)
    OC1CON1 = OC1CON2 = OC2CON1 = OC2CON2 = OC3CON1 = OC3CON2 = OC4CON1 = OC4CON2 = 0;

    //setting
    OC1CON1bits.OCTSEL = 7; // select input clock for the OC1 module
    OC1CON1bits.OCM = 0b110; // Edge-Aligned
    OC1CON2bits.SYNCSEL = 0x1F;

    //setting
    OC2CON1bits.OCTSEL = 7; // select input clock for the OC1 module
    OC2CON1bits.OCM = 0b110; // Edge-Aligned
    OC2CON2bits.SYNCSEL = 0x1F;

    //setting
    OC3CON1bits.OCTSEL = 7; // select input clock for the OC1 module
    OC3CON1bits.OCM = 0b110; // Edge-Aligned
    OC3CON2bits.SYNCSEL = 0x1F;

    //setting
    OC4CON1bits.OCTSEL = 7; // select input clock for the OC1 module
    OC4CON1bits.OCM = 0b110; // Edge-Aligned
    OC4CON2bits.SYNCSEL = 0x1F;

    // Remappe pins
    RPOR0bits.RP65R = 0b010000; // RD1 is RP65 tied to Output Compare 1 Output
    RPOR1bits.RP66R = 0b010001; // RD2 is RP66 tied to Output Compare 2 Output
    RPOR1bits.RP67R = 0b010010; // RD3 is RP67 tied to Output Compare 3 Output
    RPOR2bits.RP68R = 0b010011; // RD4 is RP68 tied to Output Compare 4 Output

    OC1RS = OC2RS = OC3RS = OC4RS = 7200; // number of TMR pulse for choose the frequency of 10kHz
    /* because Tpwm/Tcy = 7200 with Tpwm = 1/10kHz */
    
     // Stop
    OC1R = 0;
    OC2R = 0;
    OC3R = 0;
    OC4R = 0;
}

void tmr_setup_period(int timer, int ms) {
    // Fcy = Fosc / 2 = 144000000 / 2 = 72000000 (number of clocks in one second) // the osc freq is 144MHZ
    long long temp_frq = ((float) ms / 1000.0) * 72000000;
    int scale = 1, setup_count = 0, prescaler = 0b00;
    while (temp_frq / scale >= 65535) {
        setup_count++;
        // switch case for the scaler 
        switch (setup_count) {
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
    if (timer == 1) {
        TMR1 = 0; // reset timer counter
        PR1 = temp_frq / scale; // (144 MHz / 2) * 0.2 / scale < 65535!
        T1CONbits.TCKPS = prescaler; // prescaler 1:256 
        T1CONbits.TON = 1; // starts the timer!
    } else if (timer == 2) {
        TMR2 = 0; // reset timer counter
        PR2 = temp_frq / scale; // (144 MHz / 2) * 0.2 / scale < 65535!
        T2CONbits.TCKPS = prescaler; // prescaler 1:256  
        T2CONbits.TON = 1; // starts the timer!
    } else if (timer == 3) {
        TMR3 = 0; // reset timer counter
        PR3 = temp_frq / scale; // (144 MHz / 2) * 0.2 / scale < 65535!
        T3CONbits.TCKPS = prescaler;
        IEC0bits.T3IE = 1;// interrupt enable  
        T3CONbits.TON = 1; // starts the timer!
    }
}

int tmr_wait_period(int timer) {
    if (timer == 1) {
        if (IFS0bits.T1IF == 1) {
            IFS0bits.T1IF = 0;
            return 1;
        }
    } else if (timer == 2) {
        if (IFS0bits.T2IF == 1) {
            IFS0bits.T2IF = 0;
            return 1;
        }
    } else if (timer == 3) {
        if (IFS0bits.T3IF == 1) {
            IFS0bits.T3IF = 0;
            return 1;
        }
    }
    while (1) {
        if (timer == 1) {
            if (IFS0bits.T1IF == 1) {
                IFS0bits.T1IF = 0;
                break;
            }
        } else if (timer == 2) {
            if (IFS0bits.T2IF == 1) {
                IFS0bits.T2IF = 0;
                break;
            }
        } else if (timer == 3) {
            if (IFS0bits.T3IF == 1) {
                IFS0bits.T3IF = 0;
                break;
            }
        }
    }
    return 0;
}

void tmr_wait_ms(int timer, int ms) {
    tmr_setup_period(timer, ms);
    tmr_wait_period(timer);
}

void fifo_init(CircularFifo *fifo) {
    fifo->head = 0;
    fifo->tail = 0;
}

/*void fifo_enqueue(CircularFifo *fifo, char data) {
    char msg[10];
    if (!fifo_is_full(fifo)) {
        fifo->buffer[fifo->head] = data;
        fifo->head = (fifo->head + 1) % BUFFER_SIZE;
    } else {

        // buffer is full
        sprintf(msg, "$MACK,0*");
        for (int i = 0; i < strlen(msg); i++)
            fifo_enqueue(&transmit_fifo_buffer, msg[i]);
        transmit = true;
        U1TXREG = fifo_dequeue(&transmit_fifo_buffer);
    }
}

char fifo_dequeue(CircularFifo *fifo) {
    
    if (fifo->head != fifo->tail) {  // Check if buffer is not empty
        char data = fifo->buffer[fifo->tail];
        fifo->buffer[fifo->tail] = '\0';
        fifo->tail = (fifo->tail + 1) % BUFFER_SIZE;
        return data;
    } else {
        // Handle the case when the buffer is empty, e.g., return a special value, log an error, etc.
        // For this example, we'll return a null character.
        //printf("Error: Buffer empty");
        //return '\0';
        return ;
    }
}*/

void fifo_enqueue(CircularFifo *fifo, char data) {
    fifo->buffer[fifo->head] = data;
    fifo->head = (fifo->head + 1) % BUFFER_SIZE;
}

char fifo_dequeue(CircularFifo *fifo) {
    char data = fifo->buffer[fifo->tail];
    fifo->tail = (fifo->tail + 1) % BUFFER_SIZE;
    return data;
}

bool fifo_is_full(CircularFifo *fifo) {
    return ((fifo->head + 1) % BUFFER_SIZE) == fifo->tail;
}

bool fifo_is_empty(CircularFifo *fifo) {
    return fifo->head == fifo->tail;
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


/*
 * File:   spi_mainXC16.c
 * Author: manou
 *
 * Created on May 1, 2024, 12:00 PM
 */


#include "xc.h"
#include "spi_header.h"

int main(void) {
    // All analog pins disabled
    ANSELA = ANSELB = ANSELC = ANSELD = ANSELE = ANSELG = 0x0000;

    TRISGbits.TRISG9 = 0; // Set the pin as output
    LATGbits.LATG9 = 1;  // Turn on the LED2

    TRISEbits.TRISE8 = 1; // Set T1 push button as input
    TRISEbits.TRISE9 = 1; // Set T2 push button as input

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

    INTCON2bits.GIE = 1;     // Enable Global Interrupts

    UART1_intialization();  // Uart 1 configuration
    spi1_configuration();    // SPI 1 configuration

    tmr_setup_period(TIMER2, 200); // blink the LED to know that the chip is alive

    int ret;
    // Read the CHIP ID
    ret = spi_write(0x4B, 0x01); // send 1 to 0x4B register to get the chip out of suspension mode
    tmr_wait_ms(TIMER1, 1); // wait for a 1 ms for the chip to switch from suspension mode to sleep mode
    Chip_ID = spi_read(0x40);          // Get the Chip ID from register (0x40)
    ret = spi_write(0x4C, 0b00000000); // Change the device from sleep to normal mode
    char msg[15];
    
    while (1)
    {
        if (PORTEbits.RE8 == 0){ // Prass T1 to get the X coordinates from the magnetometer
            while(PORTEbits.RE8 != 1);
            // for continuous reading better do this inside the while loop
            int *pntr = spi_read_two_reg(0x42); // LSB part of the x_axis data is in 0x42 | MSB part of the x_axis data is in 0x43 
            int x_axis_data[3];
            for (int i = 0; i < 2; i++) {
                x_axis_data[i] = *(pntr + i);
            }
            signed int MSB = (x_axis_data[1] & 0xFF) << 8, LSB = x_axis_data[0] & 0xF8 , result, x_axis_value, result_msb;
            result = MSB | LSB; // or the MSB and LSB bits in one ineteger
            x_axis_value = result / 8; // shift to the right with 3 

            if (x_axis_value & 0x1000) { // checking if bit12 is set (negative number) 
                x_axis_value = ~x_axis_value;
                // U1TXREG = x_axis_value;
                x_axis_value &= 0x7F;
                x_axis_value++;
                // U1TXREG = x_axis_value;
                sprintf(msg, "$MAGX=-%d*",x_axis_value);

            }else {
                sprintf(msg, "$MAGX=%d*",x_axis_value);
            }
            for (int i = 0; i < strlen(msg); i++)
            {
                if (U1STAbits.TRMT == 0) // check if the transmit shift register has an ongoing transmission
                    tmr_wait_ms(TIMER1,1); // wait for Transmit shift register to finnish the transmition in progress 
                U1TXREG = msg[i];
            }
            U1STAbits.UTXEN = 0b1; // Enable the transmission
        }

        if (PORTEbits.RE9 == 0){ // Press T2 to get the CHIP ID from the magnetometer
            while(PORTEbits.RE9 != 1);
                sprintf(msg, "ID=%x", Chip_ID);
                for (int i = 0; i < strlen(msg); i++)
                    {
                        U1TXREG = msg[i];
                    }
        }
    }

    return 0;
}

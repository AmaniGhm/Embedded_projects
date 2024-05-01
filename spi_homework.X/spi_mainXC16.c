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

    // setting pins input and output
    TRISFbits.TRISF13 = 0;      // Set pin (RF13) as output (MOSI)
    TRISAbits.TRISA1 = 0;       // Set pin (RFA1) as input (MISO)
    TRISFbits.TRISF12 = 1;      // Set pin (RF12) as output (SCK clock)
    TRISBbits.TRISB3 = 0;       // Set pin (RB3) as output (CS chip select of the SPI)
    TRISDbits.TRISD6 = 0;       // Set pin (RB3) as output (CS chip select of the SPI magnetometer)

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
    ret = spi_write(0x4C, 0b00000110); // Change the device from normal to sleep mode
    Chip_ID = spi_read(0x40);          // Get the Chip ID
    ret = spi_write(0x4C, 0b00000000); // Change the device from sleep to normal mode

    while(1){
        tmr_wait_ms(TIMER1, 200);
        // Chip_ID = spi_read(0x40);
    }

    return 0;
}

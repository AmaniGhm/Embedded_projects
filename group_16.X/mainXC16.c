/*
 * File:   mainXC16.c
 * Author: manou
 *
 * Created on May 7, 2024, 4:55 PM
 */

#include "xc.h"
#include "groupe_16_header.h"

int main(void) {
    // Variables 
    int x_axis_data[3], y_axis_data[3], z_axis_data[3], count_4 = 0, count_20 = 0, readings = 0, ret, misse_ddl = 0;
    signed int result, MSB, LSB, x_axis_value, y_axis_value, z_axis_value, x_axis_array[5], y_axis_array[5], z_axis_array[5];
    double angle_deg;

    // Initialization
    pin_initialization();
    UART1_configuration();
    spi1_configuration();

    // Setting the magnetometer to normal mode
    ret = spi_write(0x4B, 0x01); // send 1 to 0x4B register to get the chip out of suspension mode
    tmr_wait_ms(TIMER1, 2); // wait for a 1 ms for the chip to switch from suspension mode to sleep mode
    ret = spi_write(0x4C, 0b00110000); // Change the device from sleep to normal mode and set data rate bits to 25Hz
    
    tmr_setup_period(TIMER2, 10);
    while (1)
    {
        algorithm();

        if (count_4 == 4 && readings < 5) {

            count_4 = 0;
            spi_read_two_reg(0x42, x_axis_data); // LSB part of the x_axis data is in 0x42 | MSB part of the x_axis data is in 0x43 
            spi_read_two_reg(0x44, y_axis_data); // LSB part of the x_axis data is in 0x44 | MSB part of the x_axis data is in 0x45 
            spi_read_two_reg(0x46, z_axis_data); // LSB part of the x_axis data is in 0x46 | MSB part of the x_axis data is in 0x46

            MSB = (x_axis_data[1] & 0xFF) << 8, LSB = x_axis_data[0] & 0xF8;
            result = MSB | LSB; // or the MSB and LSB bits in one integer
            x_axis_value = result / 8; // shift to the right with 3
            x_axis_array[readings] = x_axis_value;
            MSB = (y_axis_data[1] & 0xFF) << 8, LSB = y_axis_data[0] & 0xF8;
            result = MSB | LSB; // or the MSB and LSB bits in one integer
            y_axis_value = result / 8; // shift to the right with 3
            y_axis_array[readings] = y_axis_value;
            MSB = (z_axis_data[1] & 0xFF) << 8, LSB = z_axis_data[0] & 0xFE;
            result = MSB | LSB; // or the MSB and LSB bits in one integer
            z_axis_value = result / 2; // shift to the right with 1
            z_axis_array[readings] = z_axis_value;

            readings++;
        } else if (readings == 5) {
            
            x_axis_value = compute_average(x_axis_array, 5); // average value of x axis values
            y_axis_value = compute_average(y_axis_array, 5); // average value of y axis values
            z_axis_value = compute_average(z_axis_array, 5); // average value of z axis values
            angle_deg = atan2(y_axis_value, x_axis_value) * (180.0 / M_PI); // atan2 returns angle in radians
            readings = 0;
            count_4 = 0;
            
        }
        
        if(count_20 == 20){

            count_20 = 0;
            // this is the first critical region
            sprintf(msg, "MAG,%d,%d,%d*", x_axis_value,y_axis_value,z_axis_value);
            // first critical region end
            transmit = true;
            U1TXREG = '$';

            //while (transmit == true); // the second transition won't happen until the first message is fully transmitter
            // this is causing the 
            // this is the second critical region
            //sprintf(msg, "YAW,%d*", angle_deg);
            // second critical region end
            // transmit = true;
            // U1TXREG = '$';
            
        }

        if (misse_ddl != 0) { // If T1 is pressed send the number of missed deadlines of 10s timer
            LATAbits.LATA0 = 1;  // Turn on the LED1
        }

        misse_ddl += tmr_wait_period(TIMER2);
        count_4++;
        count_20++;
    }

    return 0;
}

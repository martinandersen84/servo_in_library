////////////////////////////////////////////////////////////////////////////////
////              Example: print the servo pulse width over RS232            ////
////                                                                          ////
//// Prints the width of the servo pulses received on the INT pin (RA2 on     ////
//// this PIC), in microseconds, at 9600 baud. Prints "no signal" while the   ////
//// signal is missing.                                                       ////
////                                                                          ////
//// Adjust the PIC, fuses, clock and pins to match your board.               ////
////////////////////////////////////////////////////////////////////////////////

#include <16F1829.h>
#fuses INTRC_IO, NOWDT, PUT, NOMCLR, NOLVP
#use delay(internal=32MHz)
#use rs232(UART1, baud=9600)

#include "../../servo_in.c"

void main(void)
{
   int8 pulses = 0;

   setup_adc_ports(NO_ANALOGS);       // the INT pin must be a digital input

   ServoInInit();
   enable_interrupts(GLOBAL);

   while(TRUE)
   {
      if(!ServoInPresent())
      {
         printf("no signal\r\n");
         delay_ms(500);
      }
      else if(ServoInReady())
      {
         int16 us = ServoInGet();

         if(++pulses >= 10)           // one line every 10 pulses (200 ms)
         {
            pulses = 0;
            printf("%lu us\r\n", us);
         }
      }
   }
}

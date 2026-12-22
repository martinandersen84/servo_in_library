////////////////////////////////////////////////////////////////////////////////
////                               servo_in.c                                ////
////                                                                          ////
//// Servo signal receiver. See servo_in.h for configuration and the API.    ////
////                                                                          ////
//// Typical use:                                                             ////
////     #include "servo_in.c"                                                ////
////     ...                                                                  ////
////     ServoInInit();                                                       ////
////     enable_interrupts(GLOBAL);                                           ////
////     while(TRUE)                                                          ////
////     {                                                                    ////
////        if(!ServoInPresent())      // no signal: output off               ////
////           ...                                                            ////
////        else if(ServoInReady())    // new pulse                           ////
////           us = ServoInGet();                                             ////
////     }                                                                    ////
////////////////////////////////////////////////////////////////////////////////

#include "servo_in.h"

/* ext_int_edge() is always called with the interrupt number: without it, CCS
 * 5.118 writes the rising edge to the wrong register on PIC18. */

/* The edge goes first, so that a Timer0 overflow does not delay its reading. */
#priority EXT, TIMER0

void ServoInInit(void)
{
   servo_in_high    = 0;
   servo_in_needed  = SERVO_IN_VALID;
   servo_in_fails   = SERVO_IN_MAX_FAILS;
   servo_in_falling = FALSE;
   servo_in_new     = FALSE;

   setup_timer_0(SERVO_IN_T0_MODE | SERVO_IN_T0_SLOW);
   ext_int_edge(0, L_TO_H);
   clear_interrupt(INT_EXT);
   enable_interrupts(INT_TIMER0);
   enable_interrupts(INT_EXT);
}

int1 ServoInPresent(void)
{
   return (servo_in_needed == 0);
}

int1 ServoInReady(void)
{
   return servo_in_new;
}

int16 ServoInGet(void)
{
   int16 us;

   disable_interrupts(INT_EXT);       // the ISR must not change it half-read
   us = servo_in_width;
   servo_in_new = FALSE;
   enable_interrupts(INT_EXT);

   return us;
}

/* A slow Timer0 overflow without edges or an invalid pulse: after
 * SERVO_IN_MAX_FAILS in a row the signal is lost. */
#inline
void servo_in_fail(void)
{
   if(--servo_in_fails == 0)
   {
      servo_in_fails  = SERVO_IN_MAX_FAILS;
      servo_in_needed = SERVO_IN_VALID;
   }
}

#INT_TIMER0
void servo_in_timer_isr(void)
{
   if(!servo_in_falling)              // LOW: slow overflow, no pulses
      servo_in_fail();
   else if(servo_in_high != 0xFF)     // HIGH: high byte of the pulse width
      servo_in_high++;
   else                               // HIGH for 65 ms: not a servo signal
      servo_in_needed = SERVO_IN_VALID;
}

/* Edge on the INT pin: the rising edge starts the count, the falling edge
 * reads it. If an edge is missed (glitches of a few us), the reception
 * synchronizes again by itself with the next pulse, whose measurement is wrong
 * and nearly always out of range. */
#INT_EXT
void servo_in_edge_isr(void)
{
   int16 us;
   int8  low;

   low = get_timer0();

   if(!servo_in_falling)
   {
      setup_timer_0(SERVO_IN_T0_MODE | SERVO_IN_T0_FAST);
      set_timer0(SERVO_IN_OFFSET);
      clear_interrupt(INT_TIMER0);
      servo_in_high = 0;
      ext_int_edge(0, H_TO_L);
      servo_in_falling = TRUE;
      return;
   }

   /* Timer0 overflowed but its interrupt has not been served yet. */
   if(interrupt_active(INT_TIMER0) && !bit_test(low, 7) && servo_in_high != 0xFF)
      servo_in_high++;
   us = make16(servo_in_high, low);

   setup_timer_0(SERVO_IN_T0_MODE | SERVO_IN_T0_SLOW);
   set_timer0(0);
   clear_interrupt(INT_TIMER0);
   ext_int_edge(0, L_TO_H);
   servo_in_falling = FALSE;

   if(us >= SERVO_IN_MIN_US && us <= SERVO_IN_MAX_US)
   {
      servo_in_width = us;
      servo_in_fails = SERVO_IN_MAX_FAILS;

      if(servo_in_needed != 0)
         servo_in_needed--;
      if(servo_in_needed == 0)
         servo_in_new = TRUE;
   }
   else if(servo_in_needed != 0)      // invalid while acquiring: start again
      servo_in_needed = SERVO_IN_VALID;
   else
      servo_in_fail();
}

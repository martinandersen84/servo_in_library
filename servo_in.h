////////////////////////////////////////////////////////////////////////////////
////                               servo_in.h                                ////
////                                                                          ////
//// Servo signal RECEIVER for the CCS C compiler (PIC10F3xx, PIC12F1,        ////
//// PIC16F1 and any PIC with an INT pin and Timer0).                         ////
////                                                                          ////
//// It measures the HIGH time of a standard servo signal (0.5 - 2.5 ms every ////
//// 20 ms) and returns it in MICROSECONDS. It also tells whether the signal  ////
//// is present, so the application can switch its output off when it is      ////
//// lost. What to do with the value is up to the main program.               ////
////                                                                          ////
//// Peripherals used: INT external interrupt pin and Timer0.                 ////
////                                                                          ////
//// To GENERATE servo signals see servo_library:                             ////
////   https://github.com/martinandersen84/servo_library                      ////
////                                                                          ////
//// Author: Martin Andersen / ideaalab (http://www.ideaalab.com)             ////
//// License: MIT (see LICENSE)                                               ////
////////////////////////////////////////////////////////////////////////////////

#ifndef _SERVO_IN_H
#define _SERVO_IN_H

/* ---------------------------------------------------------------------------
 * Configuration
 * Override any of these with a #define BEFORE #include "servo_in.c"
 * ------------------------------------------------------------------------- */

#ifndef SERVO_IN_MIN_US
 #define SERVO_IN_MIN_US      300     // shorter pulses are ignored (us)
#endif

#ifndef SERVO_IN_MAX_US
 #define SERVO_IN_MAX_US      2700    // longer pulses are ignored (us)
#endif

#ifndef SERVO_IN_VALID
 #define SERVO_IN_VALID       3       // valid pulses in a row needed to accept
#endif                                // the signal (1..255)

#ifndef SERVO_IN_TIMEOUT_MS
 #define SERVO_IN_TIMEOUT_MS  100     // ms without pulses before the signal is
#endif                                // considered lost (20..2000)

/* ---------------------------------------------------------------------------
 * Timer0 has two speeds:
 *  - Pulse HIGH: 1 us per count, to measure it.
 *  - Pulse LOW : slow, only for the timeout. This way no Timer0 interrupt is
 *    likely to be running when the next rising edge arrives, which would delay
 *    its detection and make the measurement jitter.
 * ------------------------------------------------------------------------- */
#if getenv("CLOCK") == 4000000
 #define SERVO_IN_T0_FAST     T0_DIV_1
 #define SERVO_IN_T0_SLOW     T0_DIV_64
 #define SERVO_IN_SLOW_US     16384   // Timer0 overflow period while LOW (us)
#elif getenv("CLOCK") == 8000000
 #define SERVO_IN_T0_FAST     T0_DIV_2
 #define SERVO_IN_T0_SLOW     T0_DIV_128
 #define SERVO_IN_SLOW_US     16384
#elif getenv("CLOCK") == 16000000
 #define SERVO_IN_T0_FAST     T0_DIV_4
 #define SERVO_IN_T0_SLOW     T0_DIV_256
 #define SERVO_IN_SLOW_US     16384
#elif getenv("CLOCK") == 32000000
 #define SERVO_IN_T0_FAST     T0_DIV_8
 #define SERVO_IN_T0_SLOW     T0_DIV_256
 #define SERVO_IN_SLOW_US     8192
#else
 #error "servo_in: the clock must be 4, 8, 16 or 32 MHz"
#endif

/* The count starts about 12 instruction cycles after the rising edge is
 * detected: Timer0 starts from this value to compensate for it (us). */
#define SERVO_IN_OFFSET       (48000000 / getenv("CLOCK"))

/* Failures in a row (slow overflows or invalid pulses) that mean "lost". */
#define SERVO_IN_MAX_FAILS    (((int32)SERVO_IN_TIMEOUT_MS * 1000 + SERVO_IN_SLOW_US/2) / SERVO_IN_SLOW_US)

/* ---------------------------------------------------------------------------
 * Global state (CCS single-translation-unit convention: defined in the header)
 * ------------------------------------------------------------------------- */
int8  servo_in_high;                  // fast overflows since the rising edge
int8  servo_in_needed;                // valid pulses still needed (0 = present)
int8  servo_in_fails;                 // failures left before the signal is lost
int16 servo_in_width;                 // last valid pulse (us)
int1  servo_in_falling;               // TRUE while waiting for the falling edge
int1  servo_in_new;                   // TRUE if servo_in_width was not read yet

/* ---------------------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------------------- */

/* Set up Timer0 and the INT pin and start receiving. The INT pin must be a
 * digital input. GLOBAL interrupts must be enabled separately in main(). */
void ServoInInit(void);

/* TRUE while the signal is being received. FALSE until SERVO_IN_VALID valid
 * pulses arrive in a row, and after SERVO_IN_TIMEOUT_MS without pulses or the
 * equivalent number of invalid pulses in a row (6 with the default 100 ms). */
int1 ServoInPresent(void);

/* TRUE if there is a new pulse that has not been read with ServoInGet(). */
int1 ServoInReady(void);

/* Width of the last valid pulse, in microseconds. */
int16 ServoInGet(void);

#endif  /* _SERVO_IN_H */

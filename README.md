# Servo signal receiver library for CCS C (PIC)

Reads a standard **servo signal** (0.5–2.5 ms pulse every 20 ms) with a PIC and
gives your program the pulse width in **microseconds**, plus whether the signal
is present. What you do with it — PWM, relay, LEDs, another servo — is up to the
main program.

It is small enough for a **PIC10F322** (512 words of flash). To *generate* servo
signals, see [servo_library](https://github.com/martinandersen84/servo_library).

- **Author:** Martin Andersen / [ideaalab](http://www.ideaalab.com)
- **Compiler:** [CCS C](https://www.ccsinfo.com/) (PCM and PCH)
- **Version:** 0.2 — tested in simulation only, see [Status](#status)

## How it works

- The rising edge on the **INT** pin starts Timer0 at 1 µs per count; the falling
  edge reads it.
- While the signal is low, Timer0 runs slowly and only serves as timeout. This
  way its interrupt does not get in the way of the next rising edge, and the
  same pulse always gives the same reading.
- Pulses outside 300–2700 µs are ignored.
- The signal is accepted after 3 valid pulses in a row and considered lost after
  about 100 ms without pulses, or 3 invalid pulses in a row at 50 Hz (4 at
  32 MHz).

## Peripheral usage

| Peripheral | Used for |
|---|---|
| `INT_EXT` (INT pin) | Both edges of the signal |
| Timer0 and its interrupt | Pulse width and timeout |

The clock must be 4, 8, 16 or 32 MHz. 16 MHz or more is recommended.

## Configuration

Define any of these **before** `#include "servo_in.c"`:

| Macro | Default | Meaning |
|---|---|---|
| `SERVO_IN_MIN_US` | `300` | Shorter pulses are ignored (µs) |
| `SERVO_IN_MAX_US` | `2700` | Longer pulses are ignored (µs) |
| `SERVO_IN_VALID` | `3` | Valid pulses in a row needed to accept the signal |
| `SERVO_IN_TIMEOUT_MS` | `100` | Time without pulses before the signal is lost (30–2000 ms, in steps of 16 ms; 8 ms at 32 MHz) |

## API

```c
void  ServoInInit(void);      // set up Timer0 and INT, start receiving
int1  ServoInPresent(void);   // TRUE while the signal is being received
int1  ServoInReady(void);     // TRUE if there is a new pulse to read
int16 ServoInGet(void);       // width of the last valid pulse (us)
```

## Quick start

```c
#include <10F322.h>
#fuses INTRC, NOWDT, PUT, NOMCLR, NOLVP
#use delay(internal=16MHz)

#include "servo_in.c"

void main(void)
{
   int16 us;

   setup_adc_ports(NO_ANALOGS);      // the INT pin must be a digital input

   ServoInInit();
   enable_interrupts(GLOBAL);

   while(TRUE)
   {
      if(!ServoInPresent())
         output_low(PIN_A0);         // no signal: output off
      else if(ServoInReady())
      {
         us = ServoInGet();
         output_bit(PIN_A0, us > 1500);
      }
   }
}
```

Example: [`examples/print_width`](examples/print_width/print_width.c) prints the
pulse width over RS232 (PIC16F1829).

## Accuracy

Measured in simulation on a PIC10F322 at 16 MHz: within 1 µs for about 95 % of
the widths, and at most 9 µs off when the pulse ends just as Timer0 overflows
(every 256 µs). The error is constant for a given width. It grows at lower
clocks: up to 17 µs at 8 MHz and 40 µs at 4 MHz.

The error of the internal oscillator (a few percent, depending on the part and
the temperature) adds to this, so leave some margin at both ends of the travel.

## Notes

- CCS allows one handler per interrupt: your program cannot have its own
  `#INT_EXT` or `#INT_TIMER0`.
- Other interrupts delay the reading of the edges. Keep them short.
- The library sets `#priority EXT, TIMER0`.

## Status

**v0.2.** Tested in simulation only; it has **not been tested on real hardware
yet**:

- PIC10F322 (4, 8 and 16 MHz), PIC12F1840 (4 to 32 MHz), PIC16F1829 and
  PIC16F15244 (32 MHz): accuracy, signal loss and invalid pulses.
- PIC16F18855 and PIC18F24K50 (32 MHz): a few widths, in the MPLAB X simulator.

It also compiles without warnings for PIC16F887 and PIC18F26K42.

### Changes in 0.2

- PIC18 and the PIC16F1 with the new Timer0 (PIC16F152xx, PIC16F188xx) never
  received the signal: Timer0 was left in 16 bits.
- `SERVO_IN_TIMEOUT_MS` must be 30 or more. With 20 the signal was always lost.
- Values out of range in `SERVO_IN_VALID` and `SERVO_IN_TIMEOUT_MS` give a
  compiler error.

## License

[MIT](LICENSE)

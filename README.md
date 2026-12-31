# Embedded RTOS and Bare-Metal Systems (TI MSPM0)

Course work from CMPE 146 at San Jose State University, fall 2025. Team of two: Jonathon Fleming and Andy Neidhart.

All of it runs in C on a TI MSPM0G3507, an ARM Cortex-M0+ microcontroller. Early labs work bare-metal with TI DriverLib and direct register access. The last lab runs FreeRTOS tasks through the POSIX thread API.

## Bare-metal labs

GPIO three ways. The same LED controlled through DriverLib calls, through direct port register addresses with a bit mask, and through a bit-band alias address computed for the single LED bit.

Timers and CRC32. A 32-bit timer timestamps button presses to measure how long the button was held. The same timer benchmarks CRC32 over one data set three ways. Software took 24,000 us. The hardware CRC peripheral took 1,450 us, about 16.6x faster, with the same result. Feeding the peripheral with DMA took 968 us. A block-size sweep showed DMA losing on small blocks because of setup cost, breaking even near 32 bytes, and winning by about 1.9x at 8 to 10 KB.

Capacitive touch. A software oscillator toggles a pin between pull-up and pull-down. A finger on the pin adds capacitance and slows the cycle, so the frequency drops. Measured samples sat near 879 kHz untouched and fell to about 210 kHz with a finger on the pin. A timer interrupt would do this job with less CPU time. The lab report says so.

ADC temperature sensing. Raw ADC codes near 1906 to 1916 with a 1.4 V reference, converted to millivolts and then to temperature, rising when a finger warms the sensor.

## FreeRTOS labs

Semaphore blink. One task sleeps for a second and posts a semaphore. A second task blocks on the semaphore and toggles an LED for each post. Task start order is not guaranteed, so posts can pile up before the LED task runs and cause rapid blinking at startup. Draining the semaphore with sem_trywait before starting fixes it.

Synchronized RGB. Three LED tasks run the same function with different pin settings and share one semaphore. A timing task picks a random rate from 1 to 10 Hz each cycle and posts three times per edge, once for each LED, so all three toggle together.

Master-worker factorial. Three tasks split 165! into ranges of 55: 1 to 55, 56 to 110, and 111 to 165. Task 0 computes its own range, then waits on a counting semaphore for the other two tasks to post when they finish. It multiplies the three partial results and prints 165! = 5.423911e+295. The partials are double precision, so the result shows task coordination. It is not exact big-integer arithmetic.

## Files

- `semaphore_blink.c` - binary semaphore blink tasks
- `rgb_sync.c` - three LED tasks on one shared semaphore
- `master_worker_165.c` - master-worker 165! across three tasks

The C files came from the Lab 8 report appendix. They need the course FreeRTOS and DriverLib setup for the MSPM0 to build. The bare-metal lab code lives in the lab reports and is not in this repo.

## Tools

C, TI DriverLib, Code Composer Studio, FreeRTOS with POSIX threads

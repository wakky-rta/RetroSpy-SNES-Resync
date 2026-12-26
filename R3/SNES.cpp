// SNES.cpp - RetroSpy v6.11, Nano ATmega328P resynchronizing receiver R3
// Original author: Christopher "Zoggins" Mallery <zoggins@retro-spy.com>
// Copyright (c) 2020 RetroSpy Technologies
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.

#include "SNES.h"
#include <avr/io.h>
#include <avr/interrupt.h>

#if !defined(ARDUINO_AVR_NANO) || !defined(__AVR_ATmega328P__) || F_CPU != 16000000UL
#error "This experimental SNES receiver is for Arduino Nano ATmega328P 16 MHz only."
#endif
#ifdef MODE_2WIRE_SNES
#error "This receiver requires the original three-wire SNES wiring."
#endif

namespace {
constexpr uint8_t LatchMask = _BV(PD3);
constexpr uint8_t DataMask = _BV(PD4);
constexpr uint16_t TimeoutTicks = 50000; // 25 ms at 2 MHz
// Mouse-only deadline, measured from the start of the LATCH pulse.
// The 5 ms deadline targets Mario & Wario. Test other games separately.
constexpr uint16_t MouseDeadlineTicks = 10000; // 5 ms at 2 MHz

// Timer1 is dedicated to the capture timeout in this Nano/SNES-only build.
inline void startTimeout() {
    TCCR1A = 0;
    TCCR1B = 0;
    TIMSK1 = 0;
    TCNT1 = 0;
    OCR1A = TimeoutTicks;
    TIFR1 = _BV(OCF1A);
    TCCR1B = _BV(CS11);
}
inline bool timedOut() { return (TIFR1 & _BV(OCF1A)) != 0; }

// Sample CLOCK in short, unrolled bursts (one PIND sample every 3 CPU
// cycles in the uninterrupted part of a burst). Check LATCH and the timer
// between bursts; check the sampled LATCH on each accepted edge. This keeps
// the same frame boundary and timeout policy as R1 while reducing the blind
// interval in the fast, software-clocked mouse payload.
static inline __attribute__((always_inline)) bool capture16(uint8_t* dst) {
    uint8_t remaining = 16;
    uint8_t sample;
    asm volatile(
        // Wait until CLOCK is high; do not count a low level twice.
        "1: .rept 4\n\t"
        "in %[sample], %[port]\n\t"
        "sbrc %[sample], %[clock]\n\t"
        "rjmp 2f\n\t"
        ".endr\n\t"
        "sbic %[port], %[latch]\n\t"
        "rjmp 4f\n\t"
        ".rept 4\n\t"
        "in %[sample], %[port]\n\t"
        "sbrc %[sample], %[clock]\n\t"
        "rjmp 2f\n\t"
        ".endr\n\t"
        "sbic %[flags], %[flagbit]\n\t"
        "rjmp 4f\n\t"
        "rjmp 1b\n\t"
        // CLOCK high observed; now look for falling edge.
        "2: sbrc %[sample], %[latch]\n\t"
        "rjmp 4f\n\t"
        "5: .rept 4\n\t"
        "in %[sample], %[port]\n\t"
        "sbrs %[sample], %[clock]\n\t"
        "rjmp 3f\n\t"
        ".endr\n\t"
        "sbic %[port], %[latch]\n\t"
        "rjmp 4f\n\t"
        ".rept 4\n\t"
        "in %[sample], %[port]\n\t"
        "sbrs %[sample], %[clock]\n\t"
        "rjmp 3f\n\t"
        ".endr\n\t"
        "sbic %[flags], %[flagbit]\n\t"
        "rjmp 4f\n\t"
        "rjmp 5b\n\t"
        // Store the very same port sample used to detect CLOCK low.
        "3: sbrc %[sample], %[latch]\n\t"
        "rjmp 4f\n\t"
        "st %a[dst]+, %[sample]\n\t"
        "dec %[remaining]\n\t"
        "breq 4f\n\t"
        "rjmp 1b\n\t"
        "4:\n\t"
        : [dst] "+&e" (dst), [remaining] "+&r" (remaining),
          [sample] "=&r" (sample)
        : [port] "I" (_SFR_IO_ADDR(PIND)), [latch] "I" (PD3),
          [clock] "I" (PD6), [flags] "I" (_SFR_IO_ADDR(TIFR1)),
          [flagbit] "I" (OCF1A)
        : "cc", "memory"
    );
    return remaining == 0;
}
}

void SNESSpy::setup1() {}

void SNESSpy::loop() {
    loop1();
    if (sendRequest) {
        sendBytes = bytesToReturn;
        memcpy(sendData, rawData, SNES_BITCOUNT_EXT);
        sendRequest = false;
#ifdef DEBUG
        debugSerial();
#else
        writeSerial();
#endif
        T_DELAY(5);
    }
}

void SNESSpy::loop1() {
    while (sendRequest) {}
    updateState();
    sendRequest = true;
}

void SNESSpy::writeSerial() { sendRawData(sendData, 0, sendBytes); }
void SNESSpy::debugSerial() { sendRawDataDebug(sendData, 0, sendBytes); }

void SNESSpy::updateState() {
    for (;;) {
        // Keep interrupts enabled while waiting for a LATCH to start.
        // If an incomplete read ended at the next LATCH, reuse that LATCH.
        while (!(PIND & LatchMask)) {}
        const uint8_t savedSREG = SREG;
        noInterrupts();
        startTimeout();
        while (PIND & LatchMask) {
            if (timedOut()) break;
        }
        if (timedOut() || !capture16(rawData)) {
            SREG = savedSREG;
            continue;
        }

        // Preserve v6.11's header checks and extended-packet detection.
        const bool b0 = !(rawData[0] & DataMask);
        const bool b13 = !(rawData[13] & DataMask);
        const bool b15 = !(rawData[15] & DataMask);
        if (b0 && b15) {
            SREG = savedSREG;
            continue;
        }
        const bool extended = b15 || b13;
        // Only the SNES mouse uses the short deadline. Do not alter the
        // existing NTT Data controller path. Validate the fixed mouse header
        // before allowing a 16-bit fallback (bits 0..7 and 12..14 are zero).
        bool mouseHeader = b15;
        if (mouseHeader) {
            for (uint8_t i = 0; i < 8; ++i) {
                if (!(rawData[i] & DataMask)) mouseHeader = false;
            }
            for (uint8_t i = 12; i < 15; ++i) {
                if (!(rawData[i] & DataMask)) mouseHeader = false;
            }
        }

        bool completeExtended = false;
        if (extended) {
            if (mouseHeader) {
                // Timer1 already runs from LATCH. Arm a shorter absolute
                // deadline before the software-clocked movement section.
                OCR1A = MouseDeadlineTicks;
                if (TCNT1 >= MouseDeadlineTicks) {
                    SREG = savedSREG;
                    continue;
                }
            }
            completeExtended = capture16(rawData + SNES_BITCOUNT);
            if (!completeExtended) {
                // Publish the genuine header only on the short timeout.
                // If a new LATCH interrupted capture, retain R2's resync
                // behavior rather than sending during the next frame.
                if (!mouseHeader || !timedOut() || (PIND & LatchMask)) {
                    SREG = savedSREG;
                    continue;
                }
                // Any partially captured movement bytes are ignored.
                // Never pad with zeroes or duplicate previous movement.
            }
        }
        SREG = savedSREG;
        bytesToReturn = completeExtended ? SNES_BITCOUNT_EXT : SNES_BITCOUNT;
        for (uint8_t i = 0; i < bytesToReturn; ++i) {
            rawData[i] = !(rawData[i] & DataMask);
        }
        return;
    }
}

const char* SNESSpy::startupMsg() { return "SNES"; }

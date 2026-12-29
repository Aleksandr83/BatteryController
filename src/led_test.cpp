/**
 * Pin-sweep hardware tester — deliberately NO FreeRTOS.
 *
 * WHY THIS EXISTS
 * The wiring note says "PD5 (pin 9) -> R16 103 (10 kOhm) -> D9 anode -> GND",
 * but that is self-contradictory: Arduino D9 is PB1 (ATmega328P pin 14),
 * while PD5 is Arduino D5 (pin 11).  "Pin 9" / "D9" is most likely the LED's
 * position designator on the schematic, not the MCU pin.  Guessing wrong is
 * exactly how a working LED ends up looking dead, so this firmware removes
 * the guesswork: it drives EVERY candidate output pin HIGH, one at a time,
 * ~0.8 s each, forever.  Watch the board — the LED lights up during the
 * segment of its pin.  That is the real LED pin.
 *
 * SWEEP ORDER (position -> pin).  Count the segments from the start of a
 * cycle; the cycle repeats every ~18 s:
 *    1: PD5  = Arduino D5    (the stated pin)
 *    2: PB1  = Arduino D9    (OC1A — the "D9"/"pin 9" hint)
 *    3: PB5  = Arduino D13   (classic Arduino onboard LED)
 *    4: PD2  = D2         5: PD3 = D3        6: PD4 = D4
 *    7: PD6  = D6         8: PD7 = D7        9: PB0 = D8
 *   10: PB2  = D10       11: PB3 = D11      12: PB4 = D12
 *   13: PC0  = A0       14: PC1 = A1        15: PC2 = A2
 *   16: PC3  = A3       17: PC4 = A4        18: PC5 = A5
 * (PD0/PD1 = D0/D1 are skipped: they are the UART RX/TX lines.)
 *
 * Build / flash:   make ledtest
 * Restore the app: make flash
 *
 * READING THE RESULT
 *   LED lights during segment N  -> the LED is on position N of the list
 *       above.  Tell me the number and the application will be pointed at
 *       the right pin.
 *   LED is steadily lit between segments and only goes dark during one
 *       segment -> the LED is active-LOW (tied to VCC through R16); the
 *       segment where it goes dark is its pin.  Tell me that too.
 *   LED stays dark during ALL 18 segments -> no software can fix this:
 *       check R16 (10 kOhm gives only ~0.2 mA — nearly invisible), the
 *       polarity of D9, solder joints and supply.  Measure the pin itself
 *       with a multimeter: it must show ~5 V during its 0.8 s segment.
 *
 * With R16 = 10 kOhm even these steady 0.8 s segments are dim.  Look in a
 * dark room or through a phone camera (it sees IR/dim light better than the
 * eye).  Replacing R16 with 330 R .. 1 kOhm makes everything clearly visible.
 */

#include <avr/io.h>
#include <avr/wdt.h>
#include <util/delay.h>
#include <stdint.h>

struct PinDef {
    volatile uint8_t *ddr;
    volatile uint8_t *port;
    uint8_t bit;
};

/* Order matters: position in this array = position the user counts. */
static const PinDef xSweep[] = {
    { &DDRD, &PORTD, 5 },   /*  1: PD5 = D5   (the stated pin)         */
    { &DDRB, &PORTB, 1 },   /*  2: PB1 = D9   (OC1A, "D9" hint)        */
    { &DDRB, &PORTB, 5 },   /*  3: PB5 = D13  (classic Arduino LED)    */
    { &DDRD, &PORTD, 2 },   /*  4: PD2 = D2                            */
    { &DDRD, &PORTD, 3 },   /*  5: PD3 = D3                            */
    { &DDRD, &PORTD, 4 },   /*  6: PD4 = D4                            */
    { &DDRD, &PORTD, 6 },   /*  7: PD6 = D6                            */
    { &DDRD, &PORTD, 7 },   /*  8: PD7 = D7                            */
    { &DDRB, &PORTB, 0 },   /*  9: PB0 = D8                            */
    { &DDRB, &PORTB, 2 },   /* 10: PB2 = D10                           */
    { &DDRB, &PORTB, 3 },   /* 11: PB3 = D11                           */
    { &DDRB, &PORTB, 4 },   /* 12: PB4 = D12                           */
    { &DDRC, &PORTC, 0 },   /* 13: PC0 = A0                            */
    { &DDRC, &PORTC, 1 },   /* 14: PC1 = A1                            */
    { &DDRC, &PORTC, 2 },   /* 15: PC2 = A2                            */
    { &DDRC, &PORTC, 3 },   /* 16: PC3 = A3                            */
    { &DDRC, &PORTC, 4 },   /* 17: PC4 = A4                            */
    { &DDRC, &PORTC, 5 },   /* 18: PC5 = A5                            */
};

int main( void )
{
    const uint8_t xCount = ( uint8_t )( sizeof( xSweep ) / sizeof( xSweep[ 0 ] ) );
    uint8_t i;

    wdt_disable();

    /* All sweep pins become outputs and start LOW (LED off). */
    for( i = 0; i < xCount; i++ ) {
        *( xSweep[ i ].ddr )  |=  ( 1 << xSweep[ i ].bit );
        *( xSweep[ i ].port ) &= ~( 1 << xSweep[ i ].bit );
    }

    for( ;; ) {
        for( i = 0; i < xCount; i++ ) {
            *( xSweep[ i ].port ) |=  ( 1 << xSweep[ i ].bit );  /* on  */
            _delay_ms( 800 );

            *( xSweep[ i ].port ) &= ~( 1 << xSweep[ i ].bit ); /* off */
            _delay_ms( 200 );
        }
    }
}

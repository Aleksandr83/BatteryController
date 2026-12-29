/**
 * FreeRTOS example for ATmega328P — C++
 *
 * Two tasks toggle the SAME LED (PD5) with different intervals, so the pin
 * really changes state.  Task parameters are passed through static config
 * structs — no integer/pointer punning.
 *
 * What the LED says (PD5 -> R16 10k -> D9 -> GND, the LED lights on HIGH):
 *   irregular blink (200 ms / 350 ms intervals) = scheduler is running
 *   slow ~1 Hz blink (0.5 s on / 0.5 s off)     = fatal hook was called:
 *                                                 stack overflow, malloc
 *                                                 failure or configASSERT
 *   permanently OFF                             = main() never ran / hung
 *                                                 before the first toggle
 *
 * NOTE: with R16 = 10 kOhm every pattern here is very dim (~0.2 mA) — a
 * blinking LED can look exactly like a dead one.  Replace R16 with
 * 330 R .. 1 kOhm to see anything clearly.  Run `make ledtest` first to
 * confirm which pin the LED is really on (the "PD5 / pin 9 / D9" wiring
 * note is self-contradictory: Arduino D9 is PB1, PD5 is Arduino D5).
 */

#include <avr/io.h>
#include <avr/wdt.h>
#include <stdint.h>

/* FreeRTOS headers — all C, wrapped with extern "C". */
#include "FreeRTOS.h"
#include "task.h"

/*-----------------------------------------------------------
 * LED configuration — PD5 (ATmega328P pin 9)
 * Hardware: PD5 -> R16 (10 kOhm) -> D9 anode -> GND, therefore the LED is
 * active-HIGH: writing 1 lights it.  (10 kOhm gives only ~0.2 mA, so the
 * LED is very dim — that is a hardware issue, see the audit report.)
 *----------------------------------------------------------*/
#define LED_PIN         5
#define LED_PORT        PORTD
#define LED_DDR         DDRD

#define LED_TOGGLE()    ( LED_PORT ^= ( 1 << LED_PIN ) )

/*-----------------------------------------------------------
 * Fatal-error indicator.
 * No function calls and no FreeRTOS services: on a stack overflow the stack
 * is already corrupted.  The compiled countdown loop is 28 cycles per iteration
 * (verified in the disassembly), so 280000 iterations = 280000 * 28 / 16 MHz
 * = ~490 ms per half period: a slow ~1 Hz blink.  The previous ~30 ms (18 Hz)
 * version was invisible through the 10 kOhm resistor and looked exactly like
 * a dead LED.  A slow regular blink is also distinguishable from the
 * irregular 200 ms / 350 ms task blinking.
 *----------------------------------------------------------*/
#define FATAL_FLASH()                                       \
    do {                                                    \
        asm volatile ( "cli" ::: "memory" );                \
        for( ;; ) {                                         \
            LED_TOGGLE();                                   \
            volatile uint32_t xFlicker = 280000UL;          \
            while( xFlicker-- ) { }                         \
        }                                                   \
    } while( 0 )

/*-----------------------------------------------------------
 * Hooks.
 * vApplicationStackOverflowHook() is required by configCHECK_FOR_STACK_OVERFLOW = 2,
 * vApplicationMallocFailedHook() by configUSE_MALLOC_FAILED_HOOK = 1.
 *----------------------------------------------------------*/
void vApplicationStackOverflowHook( TaskHandle_t xTask, char *pcTaskName ) {
    ( void ) xTask;
    ( void ) pcTaskName;
    FATAL_FLASH();
}

void vApplicationMallocFailedHook( void ) {
    FATAL_FLASH();
}

/* Called by configASSERT() inside the FreeRTOS kernel (FreeRTOSConfig.h). */
extern "C" void vAssertCalled( void ) {
    FATAL_FLASH();
}

/*-----------------------------------------------------------
 * Task settings
 *----------------------------------------------------------*/
struct LedConfig {
    uint8_t pin;         /* LED output to toggle                */
    uint16_t intervalMs; /* time between two toggles, in ms     */
};

static void prvLEDTask( void *pvParameters );

/* Two tasks, one pin, two different intervals: the pin really changes state.
 * Two tasks with the SAME interval would cancel each other's toggles. */
static const LedConfig xLED1 = { LED_PIN, 200 };
static const LedConfig xLED2 = { LED_PIN, 350 };

/*-----------------------------------------------------------
 * Setup
 *----------------------------------------------------------*/
static void setup() {
    LED_DDR  |= ( 1 << LED_PIN );
    LED_PORT &= ~( 1 << LED_PIN );   /* LED off: the LED lights on HIGH */
    wdt_disable();
}

/*-----------------------------------------------------------
 * Blink helper
 *----------------------------------------------------------*/
static void blinkLED( uint8_t pin, uint16_t intervalMs ) {
    LED_PORT ^= ( 1 << pin );
    vTaskDelay( ( TickType_t ) ( intervalMs / portTICK_PERIOD_MS ) );
}

/*-----------------------------------------------------------
 * LED task: period comes from pvParameters, so one function serves both tasks
 *----------------------------------------------------------*/
static void prvLEDTask( void *pvParameters ) {
    const LedConfig *pxConfig = ( const LedConfig * ) pvParameters;

    for( ;; ) {
        blinkLED( pxConfig->pin, pxConfig->intervalMs );
    }
}

/*-----------------------------------------------------------
 * Arduino-style loop — runs after vTaskStartScheduler()
 * (never actually reached, but kept for familiarity)
 *----------------------------------------------------------*/
void loop() {
    /* Never reached — FreeRTOS scheduler never returns. */
}

/*-----------------------------------------------------------
 * main — entry point
 *----------------------------------------------------------*/
int main( void ) {
    setup();

    /* On this AVR port a "stack size" is BYTES, not words: the stack type is
     * uint8_t and portBYTE_ALIGNMENT is 1, so configMINIMAL_STACK_SIZE = 200
     * really means 200 bytes.  A task frame + ISR context needs ~140 bytes,
     * 90 was not enough.
     * Heap budget: 3 tasks x ( 200 bytes stack + 52 bytes TCB ) = 756 of
     * configTOTAL_HEAP_SIZE = 1024. */
    if( xTaskCreate( prvLEDTask, "LED1", configMINIMAL_STACK_SIZE, ( void * ) &xLED1, 2, NULL ) != pdPASS ) {
        FATAL_FLASH();    /* out of heap */
    }

    if( xTaskCreate( prvLEDTask, "LED2", configMINIMAL_STACK_SIZE, ( void * ) &xLED2, 1, NULL ) != pdPASS ) {
        FATAL_FLASH();    /* out of heap */
    }

    /* Start the scheduler — never returns. */
    vTaskStartScheduler();

    /* If we get here, there was not enough heap for the idle task. */
    FATAL_FLASH();

    return 0;  /* unreachable */
}

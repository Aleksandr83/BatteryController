#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/*-----------------------------------------------------------
 * ATmega328P FreeRTOS Configuration
 * Optimized for 2KB SRAM
 *----------------------------------------------------------*/

/* Clock frequency in Hz. Change this if using external crystal. */
#define configCPU_CLOCK_HZ                      ( ( unsigned long ) 16000000UL )

/* Tick rate in Hz. */
#define configTICK_RATE_HZ                      ( ( TickType_t ) 1000 )

/* Features. */
#define configUSE_PREEMPTION                    1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 0
#define configUSE_TICKLESS_IDLE                 0
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configUSE_DAEMON_TASK_STARTUP_HOOK      0
#define configUSE_MALLOC_FAILED_HOOK            1   /* vApplicationMallocFailedHook() in src/main.cpp */
#define configCHECK_FOR_STACK_OVERFLOW          2   /* Stack overflow detection */
#define configUSE_QUEUE_SETS                    0
#define configUSE_TIME_SLICING                  1
#define configUSE_NEWLIB_REENTRANT              0

/* Memory allocation. */
#define configSUPPORT_STATIC_ALLOCATION         0
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configTOTAL_HEAP_SIZE                   ( ( size_t ) ( 1024 ) )  /* 1 KB — balance SRAM.
                                                                          * Budget: idle + 2 LED tasks =
                                                                          * 3 x ( 200 B stack + 52 B TCB )
                                                                          * = 756 B of 1023 usable. */

/* Task API. */
#define INCLUDE_vTaskDelay            1
#define INCLUDE_vTaskDelayUntil       1
#define INCLUDE_vTaskSuspend          1
#define INCLUDE_vTaskCleanUpResources 0
#define configMAX_PRIORITIES          ( 7 )
#define configMINIMAL_STACK_SIZE      ( ( unsigned short ) 200 )  /* BYTES on the AVR port, not words! */
#define configMAX_TASK_NAME_LEN         ( 16 )
#define configUSE_16_BIT_TICKS          0
#define configUSE_MUTEXES               1
#define configUSE_RECURSIVE_MUTEXES     1
#define configUSE_COUNTING_SEMAPHORES   1
#define configTASK_NOTIFICATION_ARRAY_ENTRIES 1

/* Timers — disabled to save SRAM (timer task uses ~140 bytes stack + queue). */
#define configUSE_TIMERS                0
#define configTIMER_TASK_PRIORITY       ( 0 )
#define configTIMER_QUEUE_LENGTH        ( 0 )
#define configTIMER_TASK_STACK_DEPTH    ( 0 )

/* Event and message buffers. */
#define configUSE_APPLICATION_TASK_TAG      0
#define configUSE_TRACE_FACILITY            0
#define configUSE_STATS_FORMATTING_FUNCTIONS 0

/* Critical section. */
#define configENABLE_BACKWARD_COMPATIBILITY 1

/* Assertions.  portDISABLE_INTERRUPTS() comes from portmacro.h, so it is
 * available in every kernel .c file; vAssertCalled() is implemented in
 * src/main.cpp and flashes the LED very fast (~30 ms) so that an assertion
 * failure is visible instead of being a silent hang. */
#ifdef __cplusplus
    extern "C" {
#endif
    void vAssertCalled( void );
#ifdef __cplusplus
    }
#endif

#define configASSERT( x )    do { if( ( x ) == 0 ) { portDISABLE_INTERRUPTS(); vAssertCalled(); } } while( 0 )

#endif /* FREERTOS_CONFIG_H */

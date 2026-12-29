# =============================================================
# Makefile for ATmega328P + FreeRTOS (C++)
# =============================================================

MCU        = atmega328p
F_CPU      = 16000000
BAUD       = 115200

# Toolchain
CXX        = avr-g++
CC         = avr-gcc
AS         = avr-as
AR         = avr-ar
SIZE       = avr-size
OBJCOPY    = avr-objcopy
OBJDUMP    = avr-objdump

# Paths
FREERTOS_DIR   = FreeRTOS
SRC_DIR        = src

# Flags — C++17, AVR target
CXXFLAGS  = -std=c++17 -mmcu=$(MCU) -DF_CPU=$(F_CPU) -DBAUD=$(BAUD) \
            -Wall -Wextra -Wno-unused-parameter -fdata-sections -ffunction-sections \
            -fno-exceptions -fno-rtti -fno-threadsafe-statics \
            -Os -g2

CFLAGS    = -std=gnu11 -mmcu=$(MCU) -DF_CPU=$(F_CPU) -DBAUD=$(BAUD) \
            -Wall -Wextra -Wno-unused-parameter -fdata-sections -ffunction-sections \
            -Os -g2

ASFLAGS   = -mmcu=$(MCU) -x assembler-with-cpp

# Linker flags
LDFLAGS   = -mmcu=$(MCU) -Wl,--gc-sections

# Include paths
INCDIR    = -I$(SRC_DIR) -I$(FREERTOS_DIR)/include -I$(FREERTOS_DIR)/portable

# Source files
CXX_SRCS  = $(SRC_DIR)/main.cpp
C_SRCS    = $(FREERTOS_DIR)/source/queue.c \
            $(FREERTOS_DIR)/source/tasks.c \
            $(FREERTOS_DIR)/source/list.c \
            $(FREERTOS_DIR)/portable/port.c \
            $(FREERTOS_DIR)/portable/heap_1.c

# Object files (flat structure in build/)
CXX_OBJS  = build/main.cpp.o
C_OBJS    = build/queue.o build/tasks.o build/list.o build/croutine.o \
            build/event_groups.o build/timers.o build/stream_buffer.o \
            build/port.o build/heap_1.o
OBJS      = $(CXX_OBJS) $(C_OBJS)

# Targets
TARGET    = build/battery_controller

.PHONY: all clean size dump flash verify fuses ledtest

all: $(TARGET).elf $(TARGET).hex $(TARGET).size

build:
	mkdir -p $@

# Explicit C++ rule
build/main.cpp.o: $(SRC_DIR)/main.cpp | build
	$(CXX) $(CXXFLAGS) $(INCDIR) -c $< -o $@

# Explicit C rules
build/queue.o: $(FREERTOS_DIR)/source/queue.c | build
	$(CC) $(CFLAGS) $(INCDIR) -c $< -o $@

build/tasks.o: $(FREERTOS_DIR)/source/tasks.c | build
	$(CC) $(CFLAGS) $(INCDIR) -c $< -o $@

build/list.o: $(FREERTOS_DIR)/source/list.c | build
	$(CC) $(CFLAGS) $(INCDIR) -c $< -o $@

build/croutine.o: $(FREERTOS_DIR)/source/croutine.c | build
	$(CC) $(CFLAGS) $(INCDIR) -c $< -o $@

build/event_groups.o: $(FREERTOS_DIR)/source/event_groups.c | build
	$(CC) $(CFLAGS) $(INCDIR) -c $< -o $@

build/timers.o: $(FREERTOS_DIR)/source/timers.c | build
	$(CC) $(CFLAGS) $(INCDIR) -c $< -o $@

build/stream_buffer.o: $(FREERTOS_DIR)/source/stream_buffer.c | build
	$(CC) $(CFLAGS) $(INCDIR) -c $< -o $@

build/port.o: $(FREERTOS_DIR)/portable/port.c | build
	$(CC) $(CFLAGS) $(INCDIR) -c $< -o $@

build/heap_1.o: $(FREERTOS_DIR)/portable/heap_1.c | build
	$(CC) $(CFLAGS) $(INCDIR) -c $< -o $@

# Linking
$(TARGET).elf: $(OBJS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^ -lm

# Output formats
$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -R .eeprom -O ihex $< $@

$(TARGET).eep: $(TARGET).elf
	$(OBJCOPY) -j .eeprom --set-section-flags=.eeprom="alloc,load" \
	   --change-section-lma .eeprom=0 -O ihex $< $@

$(TARGET).size: $(TARGET).elf
	$(SIZE) --mcu=$(MCU) --format=avr $<

# Flash via avrdude (adjust programmer as needed)
# Common programmers: avrisp2, usbasp, arduino
PROGRAMMER ?= usbasp
PORT       ?= /dev/ttyUSB0
BAUD_AVR   ?= 115200

# Serial programmers ("arduino" as ISP) need -P/-b; USB ones (usbasp, avrisp2)
# must NOT get a -P, otherwise avrdude cannot open the "port".
ifeq ($(PROGRAMMER),arduino)
AVRDUDE     = avrdude -c $(PROGRAMMER) -p m328p -P $(PORT) -b $(BAUD_AVR)
else
AVRDUDE     = avrdude -c $(PROGRAMMER) -p m328p
endif

flash: $(TARGET).hex
	$(AVRDUDE) -U flash:w:$(TARGET).hex:i

# Read the whole flash back and compare it with the .hex we wrote.
#   "Verify successful"  -> the program really is in the chip: look for an
#                           electrical/optical cause (R16 = 10 kOhm!).
#   "verify FAILED"      -> erase succeeded but the write did not: the chip is
#                           running blank/garbage flash, run `make flash` again.
verify: $(TARGET).hex
	$(AVRDUDE) -U flash:v:$(TARGET).hex:i

# Read the fuse + lock bytes.  This Makefile never programmed and never read
# them, so the real clock source of the board is still unknown to us.
#   lfuse = 0xFF -> CKSEL=1111 (external full-swing crystal) and CKDIV8 off
#                   => the core really runs at F_CPU = 16 MHz.
#   lfuse bit7 = 0 (0x7F, 0x62, ...) -> CKDIV8 is on: the core runs at F_CPU/8,
#                   so every vTaskDelay and the 1 kHz tick become 8x slower.
fuses:
	$(AVRDUDE) -U lfuse:r:build/lfuse.hex:h -U hfuse:r:build/hfuse.hex:h \
	           -U efuse:r:build/efuse.hex:h -U lock:r:build/lock.hex:h
	@for m in lfuse hfuse efuse lock; do \
	    printf "%-6s " $$m; sed -n '1p' build/$$m.hex; done
	@echo "expected for a 16 MHz ATmega328P: lfuse 0xFF  hfuse 0xDA  efuse 0x05  lock 0x3F"

# Pin-sweep hardware tester (no FreeRTOS at all): drives every candidate pin
# HIGH one at a time, 0.8 s each, forever, in this order:
#   PD5(D5), PB1(D9), PB5(D13), PD2, PD3, PD4, PD6, PD7, PB0(D8),
#   PB2(D10), PB3(D11), PB4(D12), PC0..PC5(A0..A5).
# Watch which segment lights the LED — that is the real LED pin.  If no
# segment lights it, the fault is on the board (R16 = 10 kOhm, D9 polarity,
# solder joints, supply), not in the software.
# Note: this overwrites the application - restore it afterwards with `make flash`.
build/led_test.elf: $(SRC_DIR)/led_test.cpp | build
	$(CXX) $(CXXFLAGS) -o $@ $<

build/led_test.hex: build/led_test.elf
	$(OBJCOPY) -R .eeprom -O ihex $< $@

ledtest: build/led_test.hex
	$(AVRDUDE) -U flash:w:build/led_test.hex:i

dump: $(TARGET).elf
	$(OBJDUMP) -S $<

clean:
	rm -rf build

size: $(TARGET).size

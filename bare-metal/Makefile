# Makefile for ATmega328P Bare-Metal Experiment

# MCU configuration

MCU = atmega328p
F_CPU = 16000000UL

# Toolchain

CC = avr-gcc
OBJCOPY = avr-objcopy
SIZE = avr-size

# Compiler flags

CFLAGS = -mmcu=$(MCU) 
-DF_CPU=$(F_CPU) 
-Os 
-Wall 
-Wextra 
-ffunction-sections 
-fdata-sections

# Linker flags

LDFLAGS = -mmcu=$(MCU) 
-Wl,--gc-sections

# Source files

SRC = main.c

# Output files

TARGET = main
ELF = $(TARGET).elf
HEX = $(TARGET).hex

# Default target

all: $(HEX) size

# Compile and link

$(ELF): $(SRC)
$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

# Convert ELF to Intel HEX

$(HEX): $(ELF)
$(OBJCOPY) -O ihex -R .eeprom $< $@

# Display memory usage

size: $(ELF)
$(SIZE) -C --mcu=$(MCU) $(ELF)

# Clean generated files

clean:
rm -f $(ELF) $(HEX)

.PHONY: all size clean

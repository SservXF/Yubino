WARNINGS := -Wall -Wextra -Wpedantic -Wshadow -Wpointer-arith -Wcast-align \
            -Wwrite-strings -Wmissing-prototypes -Wmissing-declarations \
            -Wredundant-decls -Wnested-externs -Winline -Wno-long-long \
            -Wstrict-prototypes -Wno-array-bounds

CFLAGS := -Os -DF_CPU=16000000UL -mmcu=atmega328p -IuECC $(WARNINGS)

# Fichier source C à compiler (modifiable à la commande)
SRC := $(wildcard *.c) $(wildcard uECC/*.c)
OBJS := $(SRC:.c=.o)
TARGET ?= program

all: $(TARGET).hex

upload: $(TARGET).hex
	avrdude -v -patmega328p -carduino -PCOM5 -b115200 -D -Uflash:w:$^

$(TARGET).hex: $(TARGET).elf
	avr-objcopy -O ihex -R .eeprom $^ $@

$(TARGET).elf: $(OBJS)
	avr-gcc $(CFLAGS) -o $@ $^

%.o: %.c
	avr-gcc $(CFLAGS) -c $< -o $@

clean:
	rm -f *.elf *.hex *.o

.PHONY: all upload clean
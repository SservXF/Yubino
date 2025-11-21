WARNINGS := -Wall -Wextra -pedantic -Wshadow -Wpointer-arith -Wcast-align \
            -Wwrite-strings -Wmissing-prototypes -Wmissing-declarations \
            -Wredundant-decls -Wnested-externs -Winline -Wno-long-long \
            -Wstrict-prototypes -Wno-array-bounds

CFLAGS := -Os -DF_CPU=16000000UL -mmcu=atmega328p $(WARNINGS)

# Fichier source C à compiler (modifiable à la commande)
SRC ?= main.c
TARGET ?= program

all: $(TARGET).hex

upload: $(TARGET).hex
	avrdude -v -patmega328p -carduino -PCOM5 -b115200 -D -Uflash:w:$^

$(TARGET).hex: $(TARGET).elf
	avr-objcopy -O ihex $^ $@

$(TARGET).elf: $(SRC)
	avr-gcc $(CFLAGS) -o $@ $<

clean:
	rm -f *.elf *.hex

.PHONY: all upload clean
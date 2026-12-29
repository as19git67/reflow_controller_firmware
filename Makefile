# Build without Atmel Studio (macOS/Linux), same options as the Release configuration
# in reflow_controller_firmware.cproj. Needs avr-gcc and avr-libc.
SRC   := reflow_controller_firmware/src
BUILD := build
NAME  := $(BUILD)/reflow_controller_firmware

BOARD_INC := $(SRC)/ASF/common/boards
UTILS_INC := $(SRC)/ASF/mega/utils
INCLUDES  := $(BOARD_INC)/user_board $(BOARD_INC) $(UTILS_INC)/preprocessor $(UTILS_INC) \
             $(SRC)/ASF/common/utils $(SRC) $(SRC)/config

CFLAGS  := -mmcu=atmega32 -Os -std=gnu99 -Wall -DNDEBUG -DBOARD=USER_BOARD \
           -fdata-sections -ffunction-sections -fpack-struct -fshort-enums \
           -fno-strict-aliasing -Werror-implicit-function-declaration -mrelax \
           $(addprefix -I,$(INCLUDES))
LDFLAGS := -Wl,--gc-sections -Wl,--relax -Wl,-u,vfprintf -lprintf_flt -lm

SOURCES := $(wildcard $(SRC)/*.c) $(BOARD_INC)/user_board/init.c
HEADERS := $(wildcard $(SRC)/*.h $(SRC)/config/*.h)

$(NAME).hex: $(NAME).elf
	avr-objcopy -O ihex -R .eeprom $< $@
	avr-size $<

$(NAME).elf: $(SOURCES) $(HEADERS) Makefile
	mkdir -p $(BUILD)
	avr-gcc $(CFLAGS) $(SOURCES) -o $@ $(LDFLAGS)

clean:
	rm -rf $(BUILD)

.PHONY: clean

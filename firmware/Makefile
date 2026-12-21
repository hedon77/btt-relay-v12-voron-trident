# SDCC / STC15W201S (mcs51)
CC := sdcc
CFLAGS := -mmcs51 --model-small --opt-code-size --code-size 1024 --iram-size 256
BUILD := build
TARGET := $(BUILD)/firmware

.PHONY: all clean

all: $(TARGET).ihx $(TARGET).bin

$(BUILD):
	mkdir -p $(BUILD)

$(TARGET).ihx: main.c | $(BUILD)
	$(CC) $(CFLAGS) -o $@ $<

$(TARGET).bin: $(TARGET).ihx
	makebin -p $< $@

clean:
	rm -rf $(BUILD)

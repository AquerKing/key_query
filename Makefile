# 交叉编译工具链前缀（根据你的环境修改）
CROSS_COMPILE ?= arm-linux-
CC = $(CROSS_COMPILE)gnueabi-gcc
LD = $(CROSS_COMPILE)gnueabi-ld
OBJCOPY = $(CROSS_COMPILE)gnueabi-objcopy
OBJDUMP = $(CROSS_COMPILE)gnueabi-objdump

TARGET = key_query
OBJS = start.o core.o devices.o main.o work.o
LDS = link.lds

CFLAGS = -Wall -Wextra -march=armv6 -marm -mno-thumb-interwork -nostdlib -ffreestanding -O2
ASFLAGS = $(CFLAGS)
LDFLAGS = -T $(LDS) -nostdlib

all: $(TARGET).bin

$(TARGET).elf: $(OBJS)
	$(LD) $(LDFLAGS) -o $@ $^

%.o: %.S
	$(CC) $(ASFLAGS) -c -o $@ $<

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@
	$(OBJDUMP) -D $< > $(TARGET)_elf.dis

clean:
	rm -f $(OBJS) $(TARGET).elf $(TARGET).bin $(TARGET)_elf.dis

.PHONY: all clean
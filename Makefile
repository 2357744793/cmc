PROJECT = cmc
CMSIS_HOME = ./third-party/CMSIS_6/CMSIS
UCOS_HOME = ./third-party/uC-OS3
UCCPU_HOME = ./third-party/uC-CPU
UCLIB_HOME = ./third-party/uC-LIB
LIGHT_HOME = ./third-party/light
NEWLIB_HOME = /lib/arm-none-eabi
CC = arm-none-eabi-gcc
LD = arm-none-eabi-ld

CONF_HEADERS = \
ucosiii/cpu_cfg.h \
ucosiii/lib_cfg.h \
ucosiii/os_app_hooks.h \
ucosiii/os_cfg_app.h \
ucosiii/os_cfg.h \
app/app_cfg.h \
app/debugging.h

ASM_SOURCES = \
$(UCOS_HOME)/Ports/ARM-Cortex-M/ARMv6-M/GNU/os_cpu_a.s \
$(UCCPU_HOME)/ARM-Cortex-M/ARMv6-M/GNU/cpu_a.s

SOURCES = \
$(UCOS_HOME)/Source/os_cfg_app.c \
$(UCOS_HOME)/Source/os_core.c \
$(UCOS_HOME)/Source/os_dbg.c \
$(UCOS_HOME)/Source/os_flag.c \
$(UCOS_HOME)/Source/os_mem.c \
$(UCOS_HOME)/Source/os_msg.c \
$(UCOS_HOME)/Source/os_mutex.c \
$(UCOS_HOME)/Source/os_prio.c \
$(UCOS_HOME)/Source/os_q.c \
$(UCOS_HOME)/Source/os_sem.c \
$(UCOS_HOME)/Source/os_stat.c \
$(UCOS_HOME)/Source/os_task.c \
$(UCOS_HOME)/Source/os_tick.c \
$(UCOS_HOME)/Source/os_time.c \
$(UCOS_HOME)/Source/os_tmr.c \
$(UCOS_HOME)/Source/os_var.c \
$(UCOS_HOME)/Ports/ARM-Cortex-M/ARMv6-M/os_cpu_c.c \
$(UCCPU_HOME)/cpu_core.c \
$(UCCPU_HOME)/ARM-Cortex-M/ARMv6-M/cpu_c.c \
$(LIGHT_HOME)/src/hash.c \
$(LIGHT_HOME)/src/closure.c \
$(LIGHT_HOME)/src/hash_table.c \
$(LIGHT_HOME)/src/list.c \
$(LIGHT_HOME)/src/memgr.c \
$(LIGHT_HOME)/src/array.c \
$(LIGHT_HOME)/src/deque.c \
mcu/interrupts_hc32l19x.c \
mcu/startup_hc32l196.c \
mcu/system_hc32l19x.c \
driver/src/adc.c \
driver/src/adt.c \
driver/src/aes.c \
driver/src/bgr.c \
driver/src/bt.c \
driver/src/crc.c \
driver/src/dac.c \
driver/src/ddl.c \
driver/src/debug.c \
driver/src/dmac.c \
driver/src/flash.c \
driver/src/gpio.c \
driver/src/i2c.c \
driver/src/lcd.c \
driver/src/lpm.c \
driver/src/lptim.c \
driver/src/lpuart.c \
driver/src/lvd.c \
driver/src/opa.c \
driver/src/pca.c \
driver/src/pcnt.c \
driver/src/ram.c \
driver/src/reset.c \
driver/src/rtc.c \
driver/src/spi.c \
driver/src/sysctrl.c \
driver/src/timer3.c \
driver/src/trim.c \
driver/src/trng.c \
driver/src/uart.c \
driver/src/vc.c \
driver/src/wdt.c \
ucosiii/os_app_hooks.c \
app/uart_.c \
app/AT24C512.c \
app/PCF8563.c \
app/CS1237.c \
app/syscalls.c \
app/UartPrinter.c \
app/datetime.c \
app/dimen.c \
app/store.c \
app/screen.c \
app/testdata.c \
app/test.c \
app/show_dimen.c \
app/fs_report.c \
app/summary.c \
app/machine.c \
app/vocabulary.c \
app/UartPrintTest.c\
app/UART_screen.c\
app/main.c

.SUFFIXES:
.SUFFIXES: .c .s .o
.c.o:
	$(CC) $(CFLAGS) -c -o $@ $<

.s.o:
	$(CC) $(CFLAGS) -c -o $@ $<

# compiler flags
CFLAGS = -g -O2 -Wall
# segmentalize function and data
# CFLAGS += -ffunction-sections -fdata-sections
# architecture specific
CFLAGS += -mlittle-endian -mthumb -mcpu=cortex-m0plus
# include directories
CFLAGS += -I$(NEWLIB_HOME)/include
CFLAGS += -I$(CMSIS_HOME)/Core/Include
CFLAGS += -I$(UCOS_HOME)/Source -I$(UCOS_HOME)/Ports/ARM-Cortex-M/ARMv6-M/GNU
CFLAGS += -I$(UCCPU_HOME) -I$(UCCPU_HOME)/ARM-Cortex-M/ARMv6-M/GNU
CFLAGS += -I$(UCLIB_HOME)
CFLAGS += -I$(LIGHT_HOME)/include
CFLAGS += -Imcu -Idriver/inc -I$(CMSIS_HOME)/Core/Include -Iapp -Iucosiii
# linker script
CFLAGS += -Thc32l196_gcc.ld
# delete unused sections
# CFLAGS += -Wl,--gc-sections # -Wl,--print-gc-sections
# generate map file
CFLAGS += -Xlinker -Map=$(PROJECT).map

OBJECTS = $(SOURCES:.c=.o) $(ASM_SOURCES:.s=.o)

all: $(PROJECT).elf

app/vocabulary.c app/vocabulary.h: genvocab.py
	python genvocab.py

app/widget.c app/widget.h: genwidget.py
	python genwidget.py

regen:
	python genvocab.py
	python genwidget.py

$(OBJECTS): $(CONF_HEADERS)

$(PROJECT).elf: $(OBJECTS)
	$(CC) $(CFLAGS) $^ -lm -o $@

clean:
	rm -f $(OBJECTS) $(PROJECT).elf $(PROJECT).map

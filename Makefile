# 檔案路徑： my_rtos_project/Makefile
# 1. 指定交叉編譯器與晶片架構
CC = arm-none-eabi-gcc
MACH = cortex-m3

# 2. 編譯與連結參數 (-T mps2_m3.ld 是告訴編譯器記憶體該怎麼配置)
CFLAGS = -c -mcpu=$(MACH) -mthumb -O0 -g -Wall
LDFLAGS = -mcpu=$(MACH) -mthumb -T mps2_m3.ld -specs=nosys.specs -specs=nano.specs -nostartfiles

# 3. 指定 Header files 的路徑
INCLUDES = -I./config \
           -I./rtos/include \
           -I./rtos/portable/GCC/ARM_CM3

# 4. 指定要編譯哪些 C 語言檔案
SRCS = src/main.c \
       src/startup_gcc.c \
       rtos/list.c \
       rtos/queue.c \
       rtos/tasks.c \
       rtos/timers.c \
       rtos/portable/MemMang/heap_4.c \
       rtos/portable/GCC/ARM_CM3/port.c

# 將 SRCS 裡的 .c 副檔名替換成 .o
OBJS = $(SRCS:.c=.o)

# 最終輸出的執行檔名稱
TARGET = rtos_app.elf

# 5. 編譯規則
all: $(TARGET)

$(TARGET): $(OBJS)
	@echo "Linking..."
	$(CC) $(LDFLAGS) -o $@ $^
	@echo "Build Complete: $@"

%.o: %.c
	@echo "Compiling $<"
	$(CC) $(CFLAGS) $(INCLUDES) -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET)
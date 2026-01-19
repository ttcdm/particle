CC=gcc
CFLAGS := -Wall -Wextra -pedantic -O3 -Ofast -march=native -fopenmp
LDFLAGS := -Lraylib/lib -lraylib -lm
INCLUDE := -Iraylib/include -Iinclude

# LDLIBS := -lraylib -lm -ldl -lpthread -lX11


SRC_DIR := src
OBJ_DIR := obj
SRC := $(wildcard $(SRC_DIR)/*.c)
OBJ := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRC))

TARGET := particle


.PHONY: all clean

run: $(TARGET)
	LD_LIBRARY_PATH="raylib/lib" __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia DRI_PRIME=1 ./$(TARGET)

run-debug: $(TARGET)
	LD_LIBRARY_PATH="raylib/lib" __NV_PRIME_RENDER_OFFLOAD=1 __GLX_VENDOR_LIBRARY_NAME=nvidia DRI_PRIME=1 gdb ./$(TARGET)
#figure out how to use --args with it as well or something along those lines

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) $(LDFLAGS) -o $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	mkdir -p $(OBJ_DIR)
	$(CC) $(CFLAGS) $(INCLUDE) -c $< -o $@


clean:
	rm -rf $(OBJ_DIR)
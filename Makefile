# --- Compiler Configuration ---
CC = gcc
CFLAGS = -O2 -Wall -Wextra -Iinc -D_GNU_SOURCE #-DLOG

# --- Linker Libraries ---
LIBS = -lpthread -lrt

# --- Output Binary Filename ---
TARGET = synchronome_exec

# --- Automatically Find All Source and Object Files ---
SRCS = $(wildcard src/*.c)
OBJS = $(patsubst src/%.c, %.o, $(SRCS))

# --- Primary Build Target Rule ---
all: create_frames_dir $(TARGET)
	@echo "Build successful! Run with: sudo ./$(TARGET)"

# --- Linking Step ---
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS) $(LIBS)

# --- Simple Pattern Rule for Compiling Object Files ---
%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

# --- Automatic Output Frames Directory Creation ---
create_frames_dir:
	@echo "Configuring real-time execution target frames directory..."
	mkdir -p frames

# --- Workspace Clean Target Rule ---
clean:
	@echo "Cleaning up object files and flushing frames directory..."
	rm -f $(TARGET) *.o
	rm -rf frames/*.pgm

.PHONY: all clean create_frames_dir

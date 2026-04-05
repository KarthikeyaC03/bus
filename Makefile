# ─────────────────────────────────────────────────────────────────────────
# Makefile — Bus Tracking & Booking System
# ─────────────────────────────────────────────────────────────────────────
# Usage:
#   make           → build the executable
#   make clean     → remove objects and binary
#   make run       → build and run
#   make debug     → build with debug symbols and AddressSanitizer
# ─────────────────────────────────────────────────────────────────────────

CC      = gcc
CFLAGS  = -Wall -Wextra -Wpedantic -std=c99
LDFLAGS = -lm

TARGET  = bus_system

SRCS    = main.c \
          bus_manager.c \
          booking.c \
          tracking.c \
          priority_queue.c \
          cancel_list.c \
          maps_sim.c \
          utils.c

OBJS    = $(SRCS:.c=.o)
HEADERS = bus_system.h

# ── Default target ────────────────────────────────────────────
all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "Build complete → ./$(TARGET)"

# ── Compile each .c to .o ─────────────────────────────────────
%.o: %.c $(HEADERS)
	$(CC) $(CFLAGS) -c -o $@ $<

# ── Debug build ───────────────────────────────────────────────
debug: CFLAGS += -g -O0 -fsanitize=address,undefined
debug: LDFLAGS += -fsanitize=address,undefined
debug: $(TARGET)
	@echo "Debug build complete."

# ── Run ───────────────────────────────────────────────────────
run: $(TARGET)
	./$(TARGET)

# ── Clean ─────────────────────────────────────────────────────
clean:
	rm -f $(OBJS) $(TARGET) *.dat
	@echo "Cleaned."

.PHONY: all debug run clean

# Variables
CC = clang
CFLAGS = -Wall -Wextra -g -lm -O3
TARGET = enigma
# Phony targets to protect against files named 'all' or 'clean'
.PHONY: all clean test

# Default target
all: $(TARGET)
build: $(BUILD)

# Rule to compile the executable
$(TARGET): main.c plugboard.c rotors.c encrypt.c settings.c solver.c \
           plugboard.h rotors.h encrypt.h settings.h solver.h
	$(CC) -O3 $(CFLAGS) -o $(TARGET) main.c plugboard.c rotors.c encrypt.c settings.c solver.c

# Run regression tests
test: $(TARGET)
	./tests/run_tests.sh

# Rule to clean up build files
clean:
	rm -f $(TARGET)

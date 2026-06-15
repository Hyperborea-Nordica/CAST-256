# Makefile for CAST-256 CLI utility (Windows)
#
# Supports both MinGW (GCC) and MSVC compilers
# For MinGW: make
# For MSVC:  nmake -f Makefile.msvc (or use this makefile with minor adjustments)

# Compiler settings
CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c99
LDFLAGS = 
TARGET = cast256.exe

# Source files
SOURCES = main.c cast.c
HEADERS = std_defs.h
OBJECTS = $(SOURCES:.c=.o)

# Default target
all: $(TARGET)

# Build executable
$(TARGET): $(OBJECTS)
	@echo.
	@echo ════════════════════════════════════════════════════════════
	@echo   Linking $(TARGET)...
	@echo ════════════════════════════════════════════════════════════
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS)
	@echo.
	@echo ════════════════════════════════════════════════════════════
	@echo   Build successful! Executable: $(TARGET)
	@echo ════════════════════════════════════════════════════════════
	@echo.

# Compile C files
%.o: %.c $(HEADERS)
	@echo Compiling $<...
	$(CC) $(CFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	@echo Cleaning build artifacts...
	@if exist *.o del /Q *.o
	@if exist $(TARGET) del /Q $(TARGET)
	@echo Clean complete!

# Install (copy to a bin directory if desired)
install: $(TARGET)
	@echo Installing $(TARGET)...
	@if not exist bin mkdir bin
	@copy $(TARGET) bin\
	@echo Installation complete!

# Run the program with help
test: $(TARGET)
	@echo.
	@echo Testing $(TARGET)...
	@echo.
	@.\$(TARGET) --help

# Create a test file and encrypt/decrypt it
demo: $(TARGET)
	@echo.
	@echo ════════════════════════════════════════════════════════════
	@echo   Running CAST-256 Demo
	@echo ════════════════════════════════════════════════════════════
	@echo.
	@echo Creating test file...
	@echo This is a test file for CAST-256 encryption. > test_input.txt
	@echo Шифрование работает правильно! >> test_input.txt
	@echo.
	@echo Encrypting with password...
	@.\$(TARGET) -e -i test_input.txt -o test_encrypted.bin -p MySecretPassword123
	@echo.
	@echo Decrypting...
	@.\$(TARGET) -d -i test_encrypted.bin -o test_output.txt -p MySecretPassword123
	@echo.
	@echo Comparing files...
	@fc /B test_input.txt test_output.txt
	@echo.
	@echo ════════════════════════════════════════════════════════════
	@echo   Demo complete!
	@echo ════════════════════════════════════════════════════════════
	@echo.

# Help target
help:
	@echo.
	@echo ════════════════════════════════════════════════════════════
	@echo   CAST-256 Makefile Help
	@echo ════════════════════════════════════════════════════════════
	@echo.
	@echo Available targets:
	@echo   make          - Build the executable
	@echo   make clean    - Remove build artifacts
	@echo   make install  - Install to bin directory
	@echo   make test     - Run program with --help
	@echo   make demo     - Run encryption/decryption demo
	@echo   make help     - Show this help message
	@echo.
	@echo Compiler options:
	@echo   CC=gcc        - Use GCC (MinGW) [default]
	@echo   CC=cl         - Use MSVC (adjust CFLAGS as needed)
	@echo.
	@echo Example:
	@echo   mingw32-make
	@echo   mingw32-make demo
	@echo.
	@echo ════════════════════════════════════════════════════════════
	@echo.

.PHONY: all clean install test demo help


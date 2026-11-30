# Compiler settings
CC = gcc
CFLAGS = -O2 -Wall -Wextra -std=c2x -D_DEFAULT_SOURCE -Wno-missing-braces -MMD -MP

# Directories
SRC_DIR = src
INCLUDE_DIR = include
BUILD_DIR = build
BIN_DIR = bin

# Include and library flags
INCLUDE_PATHS = -I$(INCLUDE_DIR)
LDFLAGS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11

# Source files
SOURCES = $(wildcard $(SRC_DIR)/*.c)
OBJECTS = $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SOURCES))
DEPS = $(OBJECTS:.o=.d)

# Target executable
TARGET = $(BIN_DIR)/game

# Default target
all: directories $(TARGET)

# Create necessary directories
directories:
	@mkdir -p $(BUILD_DIR) $(BIN_DIR)

# Build executable
$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS)
	@echo Build complete!

# Compile source files
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) -c $< -o $@ $(CFLAGS) $(INCLUDE_PATHS)

# Run the application
run: all
	./$(TARGET)

# Clean build files
clean:
	rm -rf $(BUILD_DIR) $(BIN_DIR)
	@echo Cleaned build files

# Rebuild everything
rebuild: clean all

-include $(DEPS)

CC = gcc
CFLAGS = -Wall -Wextra -Isrc -pedantic
TARGET = allocator
TARGET_DEBUG = allocator_debug
SRC = src/main.c

.PHONY: all clean debug

all: $(TARGET) $(TARGET_DEBUG)

debug: $(TARGET_DEBUG)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $<

$(TARGET_DEBUG): $(SRC)
	$(CC) $(CFLAGS) -g -DDEBUG -o $@ $<

clean:
	rm -f $(TARGET) $(TARGET_DEBUG)
	rm -rf $(TARGET_DEBUG).dSYM

CC      := gcc
CFLAGS  := -std=gnu11 -Wall -Wextra -g -Iinclude $(shell pkg-config --cflags gtk+-3.0)
LDLIBS  := $(shell pkg-config --libs gtk+-3.0)
TARGET  := recyclage

SRC_CORE := $(wildcard src/core/*.c)
SRC_UI   := $(wildcard src/ui/*.c)
SRC      := src/main.c $(SRC_CORE) $(SRC_UI)
OBJ      := $(SRC:src/%.c=build/%.o)

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@ $(LDLIBS)

build/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@


run: $(TARGET)
	./$(TARGET)

clean:
	rm -rf build $(TARGET)

.PHONY: all run clean

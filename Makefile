CC      ?= cc
CFLAGS  ?= -O2
CFLAGS  += -std=c11 -Wall -Wextra -Wpedantic -Iinclude -D_POSIX_C_SOURCE=200809L
BUILD   := build
SRC     := $(wildcard src/*.c) $(wildcard cli/*.c)
OBJ     := $(patsubst %.c,$(BUILD)/%.o,$(SRC))
BIN     := $(BUILD)/fatlink

PREFIX  ?= /usr/local

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(LDFLAGS) -o $@ $^

$(BUILD)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

install: $(BIN)
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 755 $(BIN) $(DESTDIR)$(PREFIX)/bin/

clean:
	rm -rf $(BUILD)

-include $(OBJ:.o=.d)
.PHONY: all clean install

.PHONY: gui
gui: $(BUILD)/fatlink-gui

$(BUILD)/fatlink-gui: gui/main.c $(wildcard src/*.c)
	@mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $$(pkg-config --cflags gtk+-3.0) -o $@ gui/main.c $(wildcard src/*.c) $$(pkg-config --libs gtk+-3.0)

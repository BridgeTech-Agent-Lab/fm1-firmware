CC = gcc
CPPFLAGS += -I.
CFLAGS ?= -O2
CHECK_FLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -ffp-contract=off
BUILD ?= build
CORE = framework/instrument.c products/boaro/boaro.c
HEADERS = framework/instrument.h products/boaro/boaro.h

.PHONY: all test probe sanitize
.DELETE_ON_ERROR:

all: $(BUILD)/boaro-probe

$(BUILD):
	mkdir -p $@

$(BUILD)/boaro-probe: tools/boaro_probe.c $(CORE) $(HEADERS) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CHECK_FLAGS) $(LDFLAGS) tools/boaro_probe.c $(CORE) $(LDLIBS) -lm -o $@

$(BUILD)/host-tests: tests/host/test_main.c $(CORE) $(HEADERS) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CHECK_FLAGS) $(LDFLAGS) tests/host/test_main.c $(CORE) $(LDLIBS) -lm -o $@

test: $(BUILD)/host-tests
	$(BUILD)/host-tests

probe: $(BUILD)/boaro-probe.wav

$(BUILD)/boaro-probe.wav: $(BUILD)/boaro-probe
	$< > $@

sanitize:
	$(MAKE) BUILD="$(BUILD)/sanitized" CFLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all" test probe

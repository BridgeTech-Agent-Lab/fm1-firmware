CC = gcc
CPPFLAGS += -I.
CFLAGS ?= -O2
CHECK_FLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror -ffp-contract=off
BUILD ?= build
CORE = framework/instrument.c products/boaro/boaro.c products/boaro/controls.c
HEADERS = framework/instrument.h products/boaro/boaro.h

.PHONY: all test probe panel test-panel sanitize
.DELETE_ON_ERROR:

all: $(BUILD)/boaro-probe

$(BUILD):
	mkdir -p $@

$(BUILD)/boaro-probe: tools/boaro_probe.c $(CORE) $(HEADERS) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CHECK_FLAGS) $(LDFLAGS) tools/boaro_probe.c $(CORE) $(LDLIBS) -lm -o $@

$(BUILD)/host-tests: tests/host/test_main.c $(CORE) $(HEADERS) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CHECK_FLAGS) $(LDFLAGS) tests/host/test_main.c $(CORE) $(LDLIBS) -lm -o $@

$(BUILD)/minimal-voice-tests: tests/host/test_minimal_voice.c $(CORE) $(HEADERS) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CHECK_FLAGS) $(LDFLAGS) tests/host/test_minimal_voice.c $(CORE) $(LDLIBS) -lm -o $@

$(BUILD)/phase2-tests: tests/host/test_phase2.c $(CORE) $(HEADERS) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(CHECK_FLAGS) $(LDFLAGS) tests/host/test_phase2.c $(CORE) $(LDLIBS) -lm -o $@

test: $(BUILD)/host-tests $(BUILD)/minimal-voice-tests $(BUILD)/phase2-tests $(BUILD)/boaro-probe
	$(BUILD)/host-tests
	$(BUILD)/minimal-voice-tests
	$(BUILD)/phase2-tests
	python3 tests/host/test_score.py $(BUILD)/boaro-probe
	python3 -B tests/host/test_panel.py $(BUILD)/boaro-probe

panel: $(BUILD)/boaro-probe
	python3 -B tools/boaro_panel.py $<

test-panel: $(BUILD)/boaro-probe
	python3 -B tests/host/test_panel.py $< --require-display

probe: $(BUILD)/boaro-probe.wav

$(BUILD)/boaro-probe.wav: $(BUILD)/boaro-probe
	$< > $@

sanitize:
	$(MAKE) BUILD="$(BUILD)/sanitized" CFLAGS="-O1 -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all" test probe

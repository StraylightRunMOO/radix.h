CC ?= cc
STD ?= c11
BUILD ?= build
CPPFLAGS += -Iinclude
CFLAGS ?= -O3
WARN = -std=$(STD) -pedantic -Wall -Wextra -Werror
LDLIBS += -lm
IMPL = tests/implementation.c
HEADER = include/radix.h

.PHONY: all test examples bench clean regenerate
all: test examples
$(BUILD):
	mkdir -p $@
$(BUILD)/test_radix: tests/test_radix.c $(IMPL) $(HEADER) include/radix_units.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) tests/test_radix.c $(IMPL) $(LDFLAGS) $(LDLIBS) -o $@
$(BUILD)/abi: tests/test_abi.c $(IMPL) $(HEADER) third_party/numberwang/number_abi.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) tests/test_abi.c $(IMPL) $(LDFLAGS) $(LDLIBS) -o $@
$(BUILD)/complex: examples/complex.c $(IMPL) $(HEADER) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) examples/complex.c $(IMPL) $(LDFLAGS) $(LDLIBS) -o $@
$(BUILD)/lexer: examples/lexer.c $(IMPL) $(HEADER) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) examples/lexer.c $(IMPL) $(LDFLAGS) $(LDLIBS) -o $@
$(BUILD)/fixed: examples/fixed.c $(IMPL) $(HEADER) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) examples/fixed.c $(IMPL) $(LDFLAGS) $(LDLIBS) -o $@
$(BUILD)/bench: bench/bench_radix.c $(IMPL) $(HEADER) | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) bench/bench_radix.c $(IMPL) $(LDFLAGS) $(LDLIBS) -o $@
$(BUILD)/wide: tests/test_wide.c $(IMPL) $(HEADER) include/radix_wide.h include/radix_batch.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARN) tests/test_wide.c $(IMPL) $(LDFLAGS) $(LDLIBS) -o $@
test: $(BUILD)/test_radix $(BUILD)/abi $(BUILD)/wide
	$(BUILD)/wide
	$(BUILD)/test_radix
	$(BUILD)/abi
examples: $(BUILD)/lexer $(BUILD)/fixed $(BUILD)/complex
	$(BUILD)/lexer
	$(BUILD)/fixed
	$(BUILD)/complex
bench: $(BUILD)/bench
	$(BUILD)/bench
regenerate:
	python3 tools/amalgamate.py
clean:
	rm -rf $(BUILD)

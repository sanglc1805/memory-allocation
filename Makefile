CC := gcc
CPPFLAGS := -Iinclude
CFLAGS := -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wstrict-prototypes -g
LDFLAGS :=
TARGET := memory_simulator
TEST_TARGET := build/test_memory_manager
COMPREHENSIVE_TEST_TARGET := build/test_comprehensive

SOURCES := $(wildcard src/*.c)
OBJECTS := $(SOURCES:src/%.c=build/%.o)

.PHONY: all clean run test

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(CFLAGS) $(LDFLAGS) $(OBJECTS) -o $@

build/%.o: src/%.c
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(OBJECTS:.o=.d)

run: $(TARGET)
	./$(TARGET)

$(TEST_TARGET): tests/test_memory_manager.c $(filter-out src/main.c,$(SOURCES))
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ -o $@

$(COMPREHENSIVE_TEST_TARGET): tests/test_comprehensive.c $(filter-out src/main.c,$(SOURCES))
	@mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $^ -o $@

test:
	sh tests/run_all_tests.sh

clean:
	rm -rf build $(TARGET)

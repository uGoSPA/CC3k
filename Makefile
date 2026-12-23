CXX = clang++
CPPFLAGS += -Isrc
CXXFLAGS = -std=c++14 -O2 -g -Wall -Wextra -Werror=vla

LIB_SOURCES := $(wildcard src/core/*.cc src/actors/*.cc src/items/*.cc src/world/*.cc src/io/*.cc src/game/*.cc)
LIB_OBJECTS := $(patsubst src/%.cc,build/src/%.o,$(LIB_SOURCES))
MAIN_OBJECT := build/src/main.o

TEST_SOURCES := $(wildcard tests/*.cc)
TEST_OBJECTS := $(patsubst tests/%.cc,build/tests/%.o,$(TEST_SOURCES))
TEST_BIN := build/cc3k_tests

COV_CXX ?= g++
COV_DIR := build/coverage
COV_FLAGS := -std=c++14 -O0 -g --coverage -Wall -Wextra -Werror=vla
COV_LIB_OBJECTS := $(patsubst src/%.cc,$(COV_DIR)/src/%.o,$(LIB_SOURCES))
COV_TEST_OBJECTS := $(patsubst tests/%.cc,$(COV_DIR)/tests/%.o,$(TEST_SOURCES))
COV_BIN := $(COV_DIR)/cc3k_tests

DEPENDS := $(LIB_OBJECTS:.o=.d) $(MAIN_OBJECT:.o=.d) $(TEST_OBJECTS:.o=.d)

.PHONY: all test coverage clean format bear
all: cc3k

cc3k: $(MAIN_OBJECT) $(LIB_OBJECTS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(TEST_BIN): $(TEST_OBJECTS) $(LIB_OBJECTS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

test: $(TEST_BIN)
	./$(TEST_BIN)

$(COV_BIN): $(COV_TEST_OBJECTS) $(COV_LIB_OBJECTS)
	$(COV_CXX) $(COV_FLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

$(COV_DIR)/src/%.o: src/%.cc
	mkdir -p $(@D)
	$(COV_CXX) $(CPPFLAGS) $(COV_FLAGS) -c $< -o $@

$(COV_DIR)/tests/%.o: tests/%.cc
	mkdir -p $(@D)
	$(COV_CXX) $(CPPFLAGS) -Itests $(COV_FLAGS) -c $< -o $@

coverage:
	$(RM) -r $(COV_DIR)
	$(MAKE) $(COV_BIN)
	./$(COV_BIN)
	@python3 tests/coverage_report.py $(COV_LIB_OBJECTS) $(COV_TEST_OBJECTS)

build/src/%.o: src/%.cc
	mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

build/tests/%.o: tests/%.cc
	mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) -Itests $(CXXFLAGS) -MMD -MP -c $< -o $@

clean:
	$(RM) -r build cc3k

format:
	clang-format -i $(LIB_SOURCES) src/main.cc $(TEST_SOURCES) $(wildcard src/*/*.h tests/*.h)

bear:
	bear -- $(MAKE) -B all $(TEST_BIN)

-include $(DEPENDS)

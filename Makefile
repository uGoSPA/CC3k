CXX = clang++
CPPFLAGS += -Isrc/actors -Isrc/items -Isrc/world
CXXFLAGS = -std=c++14 -g -Wall -Werror=vla
SOURCES := $(wildcard src/*.cc src/actors/*.cc src/items/*.cc src/world/*.cc)
OBJECTS := $(patsubst src/%.cc,build/%.o,$(SOURCES))
DEPENDS := $(OBJECTS:.o=.d)

.PHONY: all clean format
all: cc3k

cc3k: $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $^ $(LDLIBS)

build/%.o: src/%.cc
	mkdir -p $(@D)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -MMD -MP -c $< -o $@

clean:
	$(RM) $(OBJECTS) $(DEPENDS) cc3k

format:
	clang-format -i $(SOURCES) $(wildcard src/*.h src/*/*.h)

-include $(DEPENDS)

CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2
CPPFLAGS ?= -Icore/include
BUILD_DIR ?= build-host
CORE_SRC := core/src/controller.cpp core/src/json.cpp core/src/pid.cpp

.PHONY: all test clean

all: $(BUILD_DIR)/agis-core-test $(BUILD_DIR)/agis-host-sim

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/agis-core-test: $(CORE_SRC) test_core.cpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $^ -o $@

$(BUILD_DIR)/agis-host-sim: $(CORE_SRC) host/main.cpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $^ -o $@

test: all
	./$(BUILD_DIR)/agis-core-test

clean:
	rm -rf $(BUILD_DIR)

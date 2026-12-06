CXX ?= clang++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS ?= -Iinclude
HEADERS := $(shell find include -name '*.hpp')

.PHONY: all test clean

all: build/test_simulation build/test_motors build/test_power build/test_emulation build/test_peripherals build/test_drivers build/test_scenarios build/test_core build/test_motion build/test_protection build/test_state build/test_config

build/test_simulation: tests/test_simulation.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_motors: tests/test_motors.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_power: tests/test_power.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_emulation: tests/test_emulation.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_peripherals: tests/test_peripherals.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_drivers: tests/test_drivers.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_scenarios: tests/test_scenarios.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_core: tests/test_core.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_motion: tests/test_motion.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_protection: tests/test_protection.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_state: tests/test_state.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_config: tests/test_config.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

test: all
	./build/test_simulation
	./build/test_motors
	./build/test_power
	./build/test_emulation
	./build/test_peripherals
	./build/test_drivers
	./build/test_scenarios
	./build/test_core
	./build/test_motion
	./build/test_protection
	./build/test_state
	./build/test_config

clean:
	rm -rf build

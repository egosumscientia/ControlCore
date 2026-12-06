CXX ?= clang++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS ?= -Iinclude

.PHONY: all test clean

all: build/test_simulation

build/test_simulation: tests/test_simulation.cpp $(wildcard include/controlcore/sim/*.hpp)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

test: build/test_simulation
	./build/test_simulation

clean:
	rm -rf build

CXX ?= clang++
CXXFLAGS ?= -std=c++20 -O2 -Wall -Wextra -Wpedantic
PYTHON ?= python3
CPPFLAGS ?= -Iinclude
HEADERS := $(shell find include -name '*.hpp')
PG_INCLUDEDIR := $(shell pg_config --includedir 2>/dev/null)
PG_LIBDIR := $(shell pg_config --libdir 2>/dev/null)

.PHONY: all test test-postgres clean b20-extension test-api test-ui test-postgres-api test-b21 test-opcua-secure start restart status stop bench-runtime bench-sfc-l2 bench-mtpa test-sfc-runtime

all: build/test_simulation build/test_motors build/test_power build/test_emulation build/test_peripherals build/test_drivers build/test_scenarios build/test_core build/test_motion build/test_protection build/test_state build/test_config build/test_diagnostics build/test_communication build/test_control build/test_protocols build/test_platform build/test_family_runtime build/test_firmware build/test_integration_link build/test_robustness build/test_input_robustness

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

build/test_config: tests/test_config.cpp $(HEADERS) tests/support/control_rig.hpp
	@mkdir -p build
	$(CXX) $(CPPFLAGS) -Itests $(CXXFLAGS) $< -o $@

build/test_diagnostics: tests/test_diagnostics.cpp $(HEADERS) tests/support/control_rig.hpp
	@mkdir -p build
	$(CXX) $(CPPFLAGS) -Itests $(CXXFLAGS) $< -o $@

build/test_communication: tests/test_communication.cpp $(HEADERS) tests/support/control_rig.hpp
	@mkdir -p build
	$(CXX) $(CPPFLAGS) -Itests $(CXXFLAGS) $< -o $@

build/test_control: tests/test_control.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_protocols: tests/test_protocols.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_platform: tests/test_platform.cpp $(HEADERS) tests/support/family_fixtures.hpp
	@mkdir -p build
	$(CXX) $(CPPFLAGS) -Itests $(CXXFLAGS) $< -o $@

build/test_family_runtime: tests/test_family_runtime.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_firmware: tests/test_firmware.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_integration_link: tests/test_integration_link.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_robustness: tests/test_robustness.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_input_robustness: tests/test_input_robustness.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/bench_runtime_cycle: tests/bench_runtime_cycle.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/bench_sfc_l2: tests/bench_sfc_l2.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

build/test_sfc_runtime: tests/test_sfc_runtime.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

bench-runtime: build/bench_runtime_cycle
	./build/bench_runtime_cycle 1000000

bench-sfc-l2: build/bench_sfc_l2
	./build/bench_sfc_l2 1000000

build/bench_mtpa: tests/bench_mtpa.cpp $(HEADERS)
	@mkdir -p build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $< -o $@

bench-mtpa: build/bench_mtpa
	./build/bench_mtpa

test-sfc-runtime: build/test_sfc_runtime
	./build/test_sfc_runtime

build/test_postgres: tests/test_postgres.cpp $(HEADERS) tests/support/libpq_session.hpp
	@mkdir -p build
	$(CXX) $(CPPFLAGS) -Itests -I$(PG_INCLUDEDIR) $(CXXFLAGS) $< -o $@ -L$(PG_LIBDIR) -lpq

test-postgres: build/test_postgres
	./tests/run_postgres_test.sh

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
	./build/test_diagnostics
	./build/test_communication
	./build/test_control
	./build/test_protocols
	./build/test_platform
	./build/test_family_runtime
	./build/test_firmware
	./build/test_integration_link
	./build/test_robustness
	./build/test_input_robustness
	@if command -v pg_config >/dev/null 2>&1; then $(MAKE) test-postgres; else echo "test-postgres skipped: pg_config not found"; fi

b20-extension:
	PYTHON=$(PYTHON) ./api/build_extension.sh

test-api:
	PYTHONPATH=api $(PYTHON) -m pytest -q api/tests/test_api.py

test-opcua-secure:
	PYTHONPATH=. $(PYTHON) -m pytest -q api/tests/test_opcua_secure.py

test-ui:
	cd ui && npm test

test-postgres-api:
	PYTHON=$(PYTHON) ./api/run_postgres_test.sh

test-b21:
	PYTHON=$(PYTHON) ./validation/run_b21.sh

start:
	./scripts/controlcore.sh start

restart:
	./scripts/controlcore.sh restart

status:
	./scripts/controlcore.sh status

stop:
	./scripts/controlcore.sh stop

clean:
	rm -rf build

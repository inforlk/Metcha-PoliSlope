# Plugin independiente Metcha PoliSlope.
# Si no defines RACK_DIR, se busca el Rack SDK en ../Rack-SDK
RACK_DIR ?= ../Rack-SDK

SOURCES += $(wildcard src/*.cpp)

DISTRIBUTABLES += $(wildcard res/*.svg) $(wildcard res/components/*.svg)
DISTRIBUTABLES += $(wildcard LICENSE*)

include $(RACK_DIR)/plugin.mk

# Pruebas del motor sin abrir Rack: make test
test: tests/test_poli.cpp src/PoliEngine.hpp
	$(CXX) -std=c++11 -O2 tests/test_poli.cpp -o tests/test_poli -lm
	./tests/test_poli
.PHONY: test

# Medida de CPU del motor (flags de Rack): make bench
bench: tests/bench_poli.cpp src/PoliEngine.hpp
	$(CXX) -std=c++11 -O3 -march=nehalem -funsafe-math-optimizations tests/bench_poli.cpp -o tests/bench_poli -lm
	./tests/bench_poli
.PHONY: bench

# Ejemplos de audio (WAV) sin Rack: make demo
demo: tests/render_demo.cpp src/PoliEngine.hpp
	$(CXX) -std=c++11 -O2 tests/render_demo.cpp -o tests/render_demo -lm
	mkdir -p demos
	./tests/render_demo demos
.PHONY: demo

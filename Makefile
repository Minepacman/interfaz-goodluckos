# Compilacion cruzada para la consola (ARMv7 hard-float, Cortex-A7).
# Dentro del contenedor (ver README.md):  make
CXX      := arm-linux-gnueabihf-g++
CXXFLAGS ?= -O2 -mcpu=cortex-a7 -mfpu=neon-vfpv4 -mfloat-abi=hard
CXXFLAGS += -std=c++17 -Wall -Wextra -pthread
LDLIBS   := -lSDL2 -lSDL2_image -lSDL2_ttf -lpthread
SRC      := $(wildcard src/*.cpp)
OBJ      := $(SRC:src/%.cpp=build/%.o)

build/interfaz: $(OBJ)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJ) $(LDLIBS)
	arm-linux-gnueabihf-strip $@ 2>/dev/null || strip $@

build/%.o: src/%.cpp src/base.h
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -c -o $@ $<

clean:
	rm -rf build

.PHONY: clean

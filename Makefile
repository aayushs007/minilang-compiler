CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra

.PHONY: all build test clean

all: build

build:
	$(CXX) $(CXXFLAGS) -o minilang src/main.cpp

test: build
	bash tests/run_tests.sh

clean:
	rm -f minilang

CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Isrc

.PHONY: all test demo clean

all: bin/dataforge bin/test_dataforge

bin:
	mkdir -p bin

bin/dataforge: src/main.cpp | bin
	$(CXX) $(CXXFLAGS) src/main.cpp -o bin/dataforge

bin/test_dataforge: tests/test_dataforge.cpp | bin
	$(CXX) $(CXXFLAGS) tests/test_dataforge.cpp -o bin/test_dataforge

test: bin/test_dataforge
	./bin/test_dataforge

demo: bin/dataforge
	./bin/dataforge --demo data/stocks_market.csv

clean:
	rm -rf bin


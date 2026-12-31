CXX ?= g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
LIB = $(filter-out src/main.cpp,$(wildcard src/*.cpp))

testpilot: $(wildcard src/*.cpp src/*.hpp)
	$(CXX) $(CXXFLAGS) src/*.cpp -o testpilot

test: $(wildcard src/*.cpp src/*.hpp tests/*.cpp)
	$(CXX) $(CXXFLAGS) $(LIB) tests/test_app.cpp -o run_tests
	./run_tests

clean:
	rm -f testpilot run_tests report.html

.PHONY: test clean

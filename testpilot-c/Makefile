CC ?= gcc
CFLAGS = -std=c11 -Wall -Wextra -O2
LIB = $(filter-out src/main.c,$(wildcard src/*.c))

testpilot: $(wildcard src/*.c src/*.h)
	$(CC) $(CFLAGS) src/*.c -o testpilot

test: $(wildcard src/*.c src/*.h tests/*.c)
	$(CC) $(CFLAGS) $(LIB) tests/test_app.c -o run_tests
	./run_tests

clean:
	rm -f testpilot run_tests report.html

.PHONY: test clean

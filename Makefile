CC      := gcc
CC      := g++
CFLAGS  := -O2 -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L -fopenmp
CXXFLAGS := -O3 -march=native -Wall -Wextra -std=c++17 -fopenmp
LDFLAGS := -lm

.PHONY: all task1 task2 task3 clean

all: task1 task2 task3

task1: task1/calculate_pi.c
	$(CC) $(CFLAGS) $^ -o task1/calculate_pi $(LDFLAGS)

task2: task2/convex_hull.c
	$(CC) $(CFLAGS) $^ -o task2/convex_hull $(LDFLAGS)

task3: task3/dirichlet.cpp
	$(CXX) $(CXXFLAGS) $^ -o task3/dirichlet $(LDFLAGS)

clean:
	rm -f task1/calculate_pi task2/convex_hull task3/dirichlet
	rm -f *.csv task3/*.csv

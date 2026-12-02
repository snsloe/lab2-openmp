CC      := gcc
CFLAGS  := -O2 -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L -fopenmp
LDFLAGS := -lm

.PHONY: all task1 task2 clean

all: task1 task2

task1: task1/calculate_pi.c
	$(CC) $(CFLAGS) $^ -o task1/calculate_pi $(LDFLAGS)

task2: task2/convex_hull.c
	$(CC) $(CFLAGS) $^ -o task2/convex_hull $(LDFLAGS)

clean:
	rm -f task1/calculate_pi task2/convex_hull

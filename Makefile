CC      := gcc
CXX     := g++

# ВАЖНО: Сначала определяем пути к MKL
MKL_INC := -I$(MKLROOT)/include
MKL_LIB := -L$(MKLROOT)/lib/intel64 -lmkl_rt -lpthread -lm -ldl

# Теперь используем их в флагах
CFLAGS   := -O3 -march=native -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L -fopenmp $(MKL_INC)
CXXFLAGS := -O3 -march=native -Wall -Wextra -std=c++17 -fopenmp $(MKL_INC)

# Флаги линковки: OpenMP + MKL
LDFLAGS  := -fopenmp $(MKL_LIB)

.PHONY: all task1 task2 task3 task4 clean

all: task1 task2 task3 task4

task1: task1/calculate_pi.c
	$(CC) $(CFLAGS) $^ -o task1/calculate_pi $(LDFLAGS)

task2: task2/convex_hull.c
	$(CC) $(CFLAGS) $^ -o task2/convex_hull $(LDFLAGS)

task3: task3/dirichlet.cpp
	$(CXX) $(CXXFLAGS) $^ -o task3/dirichlet $(LDFLAGS)

task4: task4/monte_carlo.cpp
	$(CXX) $(CXXFLAGS) $^ -o task4/monte_carlo $(LDFLAGS)

clean:
	rm -f task1/calculate_pi task2/convex_hull task3/dirichlet task4/monte_carlo
	rm -f *.csv task3/*.csv task4/*.csv
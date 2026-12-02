#include <stdio.h>
#include <stdlib.h>
#include <omp.h>

int main(int argc, char** argv) {
    if (argc != 3) {
        fprintf(stderr, "Неверное количество аргументов.\n");
        return 1;
    }

    char* end_threads;
    char* end_n;
    long thread_count_value = strtol(argv[1], &end_threads, 10);
    long long N = strtoll(argv[2], &end_n, 10);

    if (*end_threads != '\0' || thread_count_value <= 0 || *end_n != '\0' || N <= 0) {
        fprintf(stderr, "Ошибка во входных параметрах\n");
        return 1;
    }

    int thread_count = (int) thread_count_value;
    long long hits = 0;

    double start = omp_get_wtime();

    #pragma omp parallel num_threads(thread_count) reduction(+:hits)
    {
        unsigned int seed = omp_get_thread_num() * 1234567u + 1u;

        #pragma omp for
        for (long long i = 0; i < N; ++i) {
            double x = 2.0 * rand_r(&seed) / RAND_MAX - 1.0;
            double y = 2.0 * rand_r(&seed) / RAND_MAX - 1.0;

            if (x * x + y * y <= 1.0) hits += 1;
        }
    }

    double finish = omp_get_wtime();

    double pi = 4.0 * (double) hits / (double) N;

    printf("N = %lld, hits = %lld\n", N, hits);
    printf("pi ~ %.10f (ошибка ~ %.2e)\n", pi, pi - 3.141592653589793);
    fprintf(stderr, "Время: %lf\n", finish - start);

    return 0;
}
#include <iostream>
#include <vector>
#include <cmath>
#include <omp.h>
#include <fstream>
#include <string>
#include <algorithm>
#include <cstdlib>

struct Params {
    int N; // кол-во отрезков по оси (узлов N+1)
    double h; // шаг сетки h = 1/N
    double c; // температура на краях
    double eps; // используется для остановки при max_diff < eps
    int max_iter;
    int B; // узлы, блок=BxB
};

// плотность источников тепла f(x,y)
double f(double x, double y) {
    (void)x; (void)y; 
    // равномерный источник:
    return 1.0;
    //источник в центре:
    // return exp(-100*((x-0.5)*(x-0.5)+(y-0.5)*(y-0.5)));
}

// создаём сетку нулейтпо кол-ву узлов
void InitGrid(std::vector<double>& u, const Params& p) {
    int n = p.N + 1;
    u.assign(n*n, 0.0);
    // граничные условия Дирихле:
    for (int i = 0; i < n; ++i) {
        u[i*n + 0] = p.c;
        u[i*n + (n-1)] = p.c;
        u[0*n + i] = p.c;
        u[(n-1)*n + i] = p.c;
    }
}

// последовательная версия, метод Гаусса-Зейделя, нет блоков
void SolveSequential(std::vector<double>& u, const Params& p, int& actual_iter) {
    int n = p.N + 1;
    double h2 = p.h * p.h;
    actual_iter = 0;

    for (int iter = 0; iter < p.max_iter; ++iter) {
        actual_iter = iter + 1;
        double max_diff = 0.0;

        for (int i = 1; i < n - 1; ++i) {
            int row_prev = (i-1)*n;
            int row_cur = i*n;
            int row_next = (i+1)*n;
            for (int j = 1; j < n - 1; ++j) {
                double old = u[row_cur + j];
                double new_val = 0.25 * (u[row_prev + j] + u[row_next + j] + u[row_cur + j-1] + u[row_cur + j+1] - h2 * f(i * p.h, j * p.h));
                u[row_cur + j] = new_val;
                max_diff = std::max(max_diff, std::fabs(new_val - old));
            }
        }
        if (max_diff < p.eps) break;
    }
}

// параллельная версия, волновая схема, блочное
void SolveParallelWaveBlock(std::vector<double>& u, const Params& p, int& actual_iter) {
    int n = p.N + 1;
    int nb = (n + p.B - 1) / p.B; // число блоков по оси
    double h2 = p.h * p.h;
    actual_iter = 0;

    for (int iter = 0; iter < p.max_iter; ++iter) {
        actual_iter = iter + 1;
        double max_diff = 0.0;

        // цикл по диагоналям блоков s = bi + bj
        for (int s = 0; s <= 2 * (nb - 1); ++s) {
            double local_max = 0.0;
            // через приватную копиию уходим от возможной гонки
            #pragma omp parallel for reduction(max:local_max) schedule(dynamic) 
            for (int bi = std::max(0, s - (nb - 1));
                 bi <= std::min(nb - 1, s); ++bi) {
                int bj = s - bi;
                int i0 = bi * p.B;
                int i1 = std::min(i0 + p.B, n);
                int j0 = bj * p.B;
                int j1 = std::min(j0 + p.B, n);

                // последовательный Гаусс-Зейдель внутри блока
                for (int i = std::max(1, i0); i < std::min(i1, n - 1); ++i) {
                    int row_prev = (i-1) * n;
                    int row_cur = i * n;
                    int row_next = (i+1) * n;
                    for (int j = std::max(1, j0); j < std::min(j1, n - 1); ++j) {
                        double old = u[row_cur + j];
                        double new_val = 0.25 * (u[row_prev + j] + u[row_next + j] + u[row_cur + j-1] + u[row_cur + j+1] - h2 * f(i * p.h, j * p.h));
                        u[row_cur + j] = new_val;
                        local_max = std::max(local_max, std::fabs(new_val - old));
                    }
                }
            }
            max_diff = std::max(max_diff, local_max);
        }
        if (max_diff < p.eps) break;
    }
}

// параллельная версия, волновая схема, не блочное
// (для сравнения с блочным вар-ом)
void SolveParallelWaveNodes(std::vector<double>& u, const Params& p, int& actual_iter) {
    int n  = p.N + 1;
    double h2 = p.h * p.h;
    actual_iter = 0;

    for (int iter = 0; iter < p.max_iter; ++iter) {
        actual_iter = iter + 1;
        double max_diff = 0.0;

        // цикл по антидиагонали по узлам s = i + j
        // диапазон от 2 до 2*(n-2)
        for (int s = 2; s <= 2 * (n - 2); ++s) {
            double local_max = 0.0;

            int i_start = std::max(1, s - (n - 2));
            int i_end   = std::min(n - 2, s - 1);

            #pragma omp parallel for reduction(max:local_max) schedule(dynamic)
            for (int i = i_start; i <= i_end; ++i) {
                int j   = s - i;
                int idx = i * n + j;
                double old = u[idx];
                double new_val = 0.25 * (
                    u[(i-1) * n + j] + u[(i+1) * n + j]
                  + u[ i    * n + j-1] + u[ i    * n + j+1]
                  - h2 * f(i * p.h, j * p.h));
                u[idx] = new_val;
                local_max = std::max(local_max, std::fabs(new_val - old));
            }
            max_diff = std::max(max_diff, local_max);
        }
        if (max_diff < p.eps) break;
    }
}

// вывод резов в CSV
void Output(const std::vector<double>& u, const Params& p, const std::string& filename) {
    std::ofstream out(filename);
    int n = p.N + 1;
    out << "x,y,u\n";
    out.precision(10);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            out << i * p.h << "," << j * p.h << "," << u[i * n + j] << "\n";
    out.close();
}

int main(int argc, char** argv) {
    Params p;
    p.N = 100;
    p.c = 0.0;
    p.eps = 1e-6;
    p.max_iter = 100000;
    p.B = 16;

    if (argc > 1) p.N = std::atoi(argv[1]);
    if (argc > 2) p.B = std::atoi(argv[2]);
    bool save_csv = (argc > 3 && std::string(argv[3]) == "save");
    p.h = 1.0 / p.N;

    int n = p.N + 1;
    std::cout << "N=" << p.N << " B=" << p.B << " h=" << p.h << " threads=" << omp_get_max_threads() << "\n";

    // последовательная версия (Гаусс-Зейдель):
    std::vector<double> u_seq(n * n, 0.0);
    InitGrid(u_seq, p);
    int iter_seq = 0;
    double t1 = omp_get_wtime();
    SolveSequential(u_seq, p, iter_seq);
    double t2 = omp_get_wtime();
    double T_seq = t2 - t1;

    // параллельная версия (волновая) без блоков:
    std::vector<double> u_wave(n * n, 0.0);
    InitGrid(u_wave, p);
    int iter_wave = 0;
    double t3 = omp_get_wtime();
    SolveParallelWaveNodes(u_wave, p, iter_wave);
    double t4 = omp_get_wtime();
    double T_wave = t4 - t3;

    // параллельная версия (волновая) по блокам:
    std::vector<double> u_block(n * n, 0.0);
    InitGrid(u_block, p);
    int iter_block = 0;
    double t5 = omp_get_wtime();
    SolveParallelWaveBlock(u_block, p, iter_block);
    double t6 = omp_get_wtime();
    double T_block = t6 - t5;

    // проверка корректности по значению max_diff
    double diff_wave = 0.0, diff_block = 0.0;
    for (int k = 0; k < n * n; ++k) {
        diff_wave  = std::max(diff_wave, std::fabs(u_seq[k] - u_wave[k]));
        diff_block = std::max(diff_block, std::fabs(u_seq[k] - u_block[k]));
    }
    // сводим результаты
    std::cout << "Sequential: " << T_seq   << " s, iters=" << iter_seq   << "\n";
    std::cout << "WaveNodes:  " << T_wave  << " s, iters=" << iter_wave  << "\n";
    std::cout << "WaveBlocks: " << T_block << " s, iters=" << iter_block << "\n";
    std::cout << "Speedup_wave_nodes:  " << T_seq / T_wave  << "\n";
    std::cout << "Speedup_wave_blocks: " << T_seq / T_block << "\n";
    std::cout << "Diff_seq_vs_wave:  " << diff_wave  << "\n";
    std::cout << "Diff_seq_vs_block: " << diff_block << "\n";

    if (save_csv) {
        Output(u_seq,   p, "result_seq.csv");
        Output(u_block, p, "result_block.csv");
    }
    /*
    Output(u_seq, p, "result_seq.csv");
    Output(u_par, p, "result_par.csv");*/
    return 0;
}
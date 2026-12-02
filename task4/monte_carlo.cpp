#include <iostream>
#include <cmath>
#include <omp.h>
#include <fstream>
#include <iomanip>
#include <algorithm>
#include <mkl.h> // Intel MKL (VSL - Vector Statistical Library)

// параметры модели Блэка-Шоулса
const double S0 = 100.0;    // старт цена акции
const double K = 100.0;     // цена исполнения
const double r = 0.05;      // процентная ставка (5%)
const double sigma = 0.2;   // волатильность (20%)
const double T = 1.0;       // время до экспирации (1 год)

// функция стандартного нормального распределения
double norm_cdf(double x) {
    return 0.5 * std::erfc(-x / std::sqrt(2.0));
}

// аналитическое решение (эталон решение по Блэку-Шоулсу)
double blackScholes() {
    double d1 = (std::log(S0 / K) + (r + sigma * sigma / 2.0) * T) / (sigma * std::sqrt(T));
    double d2 = d1 - sigma * std::sqrt(T);
    return S0 * norm_cdf(d1) - K * std::exp(-r * T) * norm_cdf(d2);
}

// вычисление Монте-Карло
double monteCarlo(int N, int brng_type, int num_threads) {
    double sum = 0.0;
    
    // устанавливаем потоки
    omp_set_num_threads(num_threads);

    #pragma omp parallel reduction(+:sum)
    {
        int tid = omp_get_thread_num();
        int nthreads = omp_get_num_threads();
        
        // свой независимый поток случайных чисел для каждого thread
        VSLStreamStatePtr stream;
        vslNewStream(&stream, brng_type, 777 + tid); 

        // пропускаем куски, чтобы потоки не брали одинаковые числа
        int local_N = N / nthreads;
        vslSkipAheadStream(stream, local_N * tid);

        // буфер для случ чисел (для скорости генерим пачками)
        int batch_size = 1000;
        double* z = new double[batch_size];
        double local_sum = 0.0;

        int remaining = local_N;
        while (remaining > 0) {
            int current_batch = std::min(remaining, batch_size);
            
            // генерируем нормально распределенные числа N(0,1)
            vdRngGaussian(VSL_RNG_METHOD_GAUSSIAN_ICDF, stream, current_batch, z, 0.0, 1.0);

            for (int i = 0; i < current_batch; ++i) {
                // цена акции в T-момент
                double ST = S0 * std::exp((r - sigma * sigma / 2.0) * T + sigma * std::sqrt(T) * z[i]);
                // выплата по колл-опциону
                double payoff = std::max(ST - K, 0.0);
                local_sum += payoff;
            }
            remaining -= current_batch;
        }

        delete[] z;
        vslDeleteStream(&stream);
        sum += local_sum;
    }
    // дисконтирование и усреднение
    return std::exp(-r * T) * (sum / N);
}

int main() {
    double bs_price = blackScholes();
    std::cout << "Аналитическое решение (Блэк-Шоулс): " << bs_price << "\n\n";

    int Ns[] = {10000, 100000, 1000000};
    int threads_arr[] = {1, 2, 4, 8};

    // CSV для графиков (пишем в него время и точность)
    std::ofstream out("task4_results.csv");
    out << "N,Threads,Type,Time,Result,Error\n";

    for (int N : Ns) {
        for (int threads : threads_arr) {
            std::cout << "--- N = " << N << ", threads = " << threads << " ---\n";

            // псевдослучайные (MCG59)
            double t1 = omp_get_wtime();
            double res_mcg = monteCarlo(N, VSL_BRNG_MCG59, threads);
            double t2 = omp_get_wtime();
            double err_mcg = std::abs(res_mcg - bs_price);
            
            std::cout << "MCG59 : " << std::fixed << std::setprecision(4) << res_mcg << " (err=" << err_mcg << ", time=" << (t2-t1) << "s)\n";
            out << N << "," << threads << ",MCG59," << (t2-t1) << "," << res_mcg << "," << err_mcg << "\n";

            // квазислучайные (Соболь)
            double t3 = omp_get_wtime();
            double res_sobol = monteCarlo(N, VSL_BRNG_SOBOL, threads);
            double t4 = omp_get_wtime();
            double err_sobol = std::abs(res_sobol - bs_price);
            
            std::cout << "Sobol : " << std::fixed << std::setprecision(4) << res_sobol << " (err=" << err_sobol << ", time=" << (t4-t3) << "s)\n";
            out << N << "," << threads << ",Sobol," << (t4-t3) << "," << res_sobol << "," << err_sobol << "\n";
        }
    }

    out.close();
    std::cout << "\nРезультаты сохранены в файл task4_results.csv\n";
    return 0;
}
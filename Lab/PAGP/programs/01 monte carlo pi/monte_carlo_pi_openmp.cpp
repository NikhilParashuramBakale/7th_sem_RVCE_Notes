// Program 1a: Monte Carlo algorithm for PI calculation (OpenMP)
#include <iostream>
#include <cstdlib>
#include <omp.h>
#include <ctime>

using namespace std;

// Portable rand_r for Windows/MinGW: thread-safe per-thread random numbers
#if defined(_WIN32) && !defined(rand_r)
static inline int rand_r(unsigned int *seed) {
    unsigned int next = *seed;
    next = next * 1103515245 + 12345;
    *seed = next;
    return (int)((next / 65536) % 32768);
}
#endif

int main() {
    int n, count = 0;

    cout << "Enter the number of intervals: ";
    cin >> n;

    srand(time(NULL));

    double t = omp_get_wtime();

    #pragma omp parallel
    {
        unsigned int seed = time(NULL) + omp_get_thread_num();

        #pragma omp for reduction(+:count)
        for (int i = 0; i < n; i++) {
            double x = (double)rand_r(&seed) / RAND_MAX;
            double y = (double)rand_r(&seed) / RAND_MAX;

            if (x*x + y*y <= 1.0)
                count++;
        }
    }

    t = omp_get_wtime() - t;

    double pi = 4.0 * count / n;

    cout << "Number of threads: " << omp_get_max_threads() << endl;
    cout << "Number of intervals: " << n << endl;
    cout << "Estimated value of PI: " << pi << endl;
    cout << "Time taken: " << t << " seconds" << endl;

    return 0;
}

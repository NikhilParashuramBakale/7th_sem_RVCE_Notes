#!/usr/bin/env bash
# Build all PAGP lab programs that compile with the current toolchain.
# Run from Git Bash, from the PAGP folder:  ./build_and_run.sh
set -e
cd "$(dirname "$0")"
mkdir -p bin

echo "-> [1a] Monte Carlo PI (OpenMP)"
g++ -O2 -fopenmp -Wall "programs/01 monte carlo pi/monte_carlo_pi_openmp.cpp" -o bin/pi_omp.exe

echo "-> [2]  Matrix Multiplication (OpenMP)"
g++ -O2 -fopenmp -Wall "programs/02 matrix multiplication/matrix_multiply_omp.cpp" -o bin/matmul.exe

echo "-> [3]  Sieve of Eratosthenes (OpenMP)"
g++ -O2 -fopenmp -Wall "programs/03 sieve of eratosthenes/sieve_omp.cpp" -o bin/sieve.exe

echo "-> [5]  Word Search (OpenMP)"
gcc -O2 -fopenmp -Wall "programs/05 word search/word_search_omp.c" -o bin/wordsearch.exe

echo "-> [7]  2D Jacobi (OpenACC, gcc CPU fallback)"
gcc -O2 -fopenmp -fopenacc -Wall "programs/07 jacobi openacc/jacobi_2d_acc.c" -o bin/jacobi_acc.exe

echo ""
echo "Built successfully -> bin/"
echo "Rerun with ./run_demo.sh to see each program in action."

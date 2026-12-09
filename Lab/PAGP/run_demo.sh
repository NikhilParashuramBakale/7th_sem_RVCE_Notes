#!/usr/bin/env bash
# Compiles (if needed) and runs every program with sample inputs, so you can
# capture outputs for your lab record. Run from the PAGP folder: ./run_demo.sh
cd "$(dirname "$0")"

echo "=============================================="
echo "[1a] Monte Carlo PI (OpenMP) - 1,000,000 points"
echo "=============================================="
echo "1000000" | ./bin/pi_omp.exe

echo ""
echo "=============================================="
echo "[2]  Matrix multiplication 3x3, 4 threads"
echo "=============================================="
printf "3\n4\n" | ./bin/matmul.exe

echo ""
echo "=============================================="
echo "[3]  Sieve of Eratosthenes N=1,000,000, 4 threads"
echo "=============================================="
printf "1000000\n4\n" | ./bin/sieve.exe

echo ""
echo "=============================================="
echo "[5]  Word search on programs/05 word search/sample_text.txt"
echo "=============================================="
( cd "programs/05 word search" && printf "sample_text.txt\n4\n" | ../../bin/wordsearch.exe )

echo ""
echo "=============================================="
echo "[7]  2D Jacobi (OpenACC fallback)"
echo "=============================================="
./bin/jacobi_acc.exe

# Program 6 (MPI) is only run once MS-MPI is installed. See README.md.
# Program 4 (image) is only run once libgd is installed. See README.md.

# Makefile for PAGP lab programs (Windows / MinGW g++ + CUDA toolkit)
#
# Usage (from Git Bash, in the PAGP folder):
#   make            -> builds all OpenMP programs (1a,2,3,5) into bin/
#   make image      -> builds program 4 (needs libgd)
#   make mpi        -> builds MPI programs 1b,6 (needs MS-MPI installed)
#   make acc        -> builds program 7 with gcc OpenACC fallback (CPU)
#   make run1 run2  ... see README.md

CXX      = g++
CXXFLAGS = -O2 -fopenmp -Wall
CC       = gcc
CCFLAGS  = -O2 -fopenmp -fopenacc -Wall

# MS-MPI install paths (after installing msmpisetup.exe + msmpisdk.exe)
MSMPI_INC = "C:/Program Files/Microsoft SDKs/MPI/Include"
MSMPI_LIB = "C:/Program Files/Microsoft SDKs/MPI/Lib/x64"
MPICXXFLAGS = -I$(MSMPI_INC)
MPILDFLAGS  = -L$(MSMPI_LIB) -lmsmpi

BIN = bin

OPENMP_TARGETS = $(BIN)/pi_omp.exe $(BIN)/matmul.exe $(BIN)/sieve.exe $(BIN)/wordsearch.exe

all: $(OPENMP_TARGETS)

$(BIN):
	@mkdir -p $(BIN)

$(BIN)/pi_omp.exe: "programs/01 monte carlo pi/monte_carlo_pi_openmp.cpp" | $(BIN)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BIN)/matmul.exe: "programs/02 matrix multiplication/matrix_multiply_omp.cpp" | $(BIN)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BIN)/sieve.exe: "programs/03 sieve of eratosthenes/sieve_omp.cpp" | $(BIN)
	$(CXX) $(CXXFLAGS) $< -o $@

$(BIN)/wordsearch.exe: "programs/05 word search/word_search_omp.c" | $(BIN)
	$(CC) $(CXXFLAGS) $< -o $@

# Program 4 requires libgd (see README.md)
image: | $(BIN)
	$(CXX) $(CXXFLAGS) "programs/04 black and white image/image_grayscale_omp.cpp" -o $(BIN)/image.exe -lgd

# MPI programs (requires MS-MPI, see README.md)
mpi: | $(BIN)
	$(CXX) $(CXXFLAGS) $(MPICXXFLAGS) "programs/01 monte carlo pi/monte_carlo_pi_mpi.cpp" -o $(BIN)/pi_mpi.exe $(MPILDFLAGS)
	$(CC)  $(CXXFLAGS) $(MPICXXFLAGS) "programs/06 mpi message passing/mpi_message_passing.c"        -o $(BIN)/msg_passing.exe $(MPILDFLAGS)

# OpenACC program - gcc CPU fallback (real GPU offload needs NVIDIA HPC SDK)
acc: | $(BIN)
	$(CC) $(CCFLAGS) "programs/07 jacobi openacc/jacobi_2d_acc.c" -o $(BIN)/jacobi_acc.exe

clean:
	rm -rf $(BIN)

.PHONY: all image mpi acc clean

CC = gcc
NVCC = /usr/local/cuda-13.1/bin/nvcc

all: teste_sha256 serial openmp cuda

teste_sha256: teste_sha256.c sha256.h
	$(CC) -O3 teste_sha256.c -o teste_sha256

serial: serial.c sha256.h regras.h leitura.h
	$(CC) -O3 serial.c -o serial

openmp: openmp.c sha256.h regras.h leitura.h
	$(CC) -O3 -fopenmp openmp.c -o openmp

# O nvcc precisa do g++-15 e de -U_GNU_SOURCE por causa do gcc/glibc novo do Fedora
cuda: cuda.cu sha256.h regras.h leitura.h
	$(NVCC) -O3 -ccbin g++-15 -U_GNU_SOURCE -arch=sm_89 cuda.cu -o cuda

clean:
	rm -f teste_sha256 serial openmp cuda

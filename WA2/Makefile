# Compiladores
CC       := gcc
NVCC     := nvcc
<<<<<<< HEAD
SYCLXX   := dpcpp 
=======
SYCLXX   := dpcpp  # usa clang++ com backend CUDA
>>>>>>> 9d0fb27c93cb398ee196da3e1bf68b743261617c

# Flags
CFLAGS   := -Wall -Wextra -g -O2 -ftree-vectorize -ffast-math -fopenmp
NVFLAGS  := -O3 -arch=sm_70
SYCLFLAGS := -fsycl -O2 -fsycl-targets=spir64_x86_64,nvptx64-nvidia-cuda

# Diretórios
SRCDIR := src
BINDIR := bin

# Fontes individuais
SPARSE_SRC      := $(SRCDIR)/sparse.c
SPARSECSR_SRC   := $(SRCDIR)/sparseCSR.c
SPARSECSC_SRC   := $(SRCDIR)/sparseCSC.c
SPARSECUDA_SRC  := $(SRCDIR)/sparseCUDA.cu
SPARSESYCL_SRC  := $(SRCDIR)/sparseSYCL.cpp

# Binários
SPARSE_BIN      := $(BINDIR)/sparse
SPARSECSR_BIN   := $(BINDIR)/sparseCSR
SPARSECSC_BIN   := $(BINDIR)/sparseCSC
SPARSECUDA_BIN  := $(BINDIR)/sparseCUDA
SPARSESYCL_BIN  := $(BINDIR)/sparseSYCL

.PHONY: all clean sparse sparseCSR sparseCSC sparseCUDA sparseSYCL

all: $(SPARSE_BIN) $(SPARSECSR_BIN) $(SPARSECSC_BIN) $(SPARSECUDA_BIN) $(SPARSESYCL_BIN)

bin:
	mkdir -p $(BINDIR)

# Regras individuais
sparse: $(SPARSE_BIN)
sparseCSR: $(SPARSECSR_BIN)
sparseCSC: $(SPARSECSC_BIN)
sparseCUDA: $(SPARSECUDA_BIN)
sparseSYCL: $(SPARSESYCL_BIN)

$(SPARSE_BIN): $(SPARSE_SRC) | bin
	$(CC) $(CFLAGS) -o $@ $<

$(SPARSECSR_BIN): $(SPARSECSR_SRC) | bin
	$(CC) $(CFLAGS) -o $@ $<

$(SPARSECSC_BIN): $(SPARSECSC_SRC) | bin
	$(CC) $(CFLAGS) -o $@ $<

$(SPARSECUDA_BIN): $(SPARSECUDA_SRC) | bin
	$(NVCC) $(NVFLAGS) -o $@ $<

$(SPARSESYCL_BIN): $(SPARSESYCL_SRC) | bin
	$(SYCLXX) $(SYCLFLAGS) -o $@ $<

clean:
	rm -rf $(BINDIR)

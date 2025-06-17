#!/bin/sh
#SBATCH --nodes=1
#SBATCH --exclusive
#SBATCH --time=03:00:00
#SBATCH --partition=normal-arm
#SBATCH --account=f202500001hpcvlabepicurea

module load GCC/13.3.0
source /share/apps-x86/ohpc/pub/apps/intel/oneapi/setvars.sh

make clean
make sparseCSR

#!/bin/bash

# Nome do executável a testar
PROGRAM=bin/sparseCSR # ou ./sparse_aos

# Lista de valores de threads a testar
for threads in 1 2 3 4 8 16 32 48
do
    echo "=============================="
    echo "OMP_NUM_THREADS = $threads"
    export OMP_NUM_THREADS=$threads

    # Executa e mede com perf
    perf stat -a $PROGRAM
done
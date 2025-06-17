#!/bin/sh
#SBATCH --nodes=1
#SBATCH --exclusive
#SBATCH --time=03:00:00
#SBATCH --partition=normal-x86
#SBATCH --account=f202500001hpcvlabepicurex
#SBATCH --output=output_%j.txt
#SBATCH --error=error_%j.txt

module load GCC/13.3.0
source /share/apps-x86/ohpc/pub/apps/intel/oneapi/setvars.sh

make clean
make sparseCSR

perf stat -e fp_ret_sse_avx_ops.all,cache-misses,cache-references bin/sparseCSR
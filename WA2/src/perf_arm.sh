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

perf stat -e fp_sp_scale_ops_spec,fp_dp_scale_ops_spec,bus_read_total_mem,bus_write_total_mem bin/sparseCSR
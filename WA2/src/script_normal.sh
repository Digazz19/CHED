#!/bin/sh
#SBATCH --nodes=1
#SBATCH --exclusive
#SBATCH --time=03:00:00
#SBATCH --partition=normal-a100-40
#SBATCH --account=f202500001hpcvlabepicureg

module load GCC/12.3.0
module load CUDA/12.4.0

make clean
make sparseCUDA

time ./bin/sparseCUDA

nsys profile -o sparseCUDA_report ./bin/sparseCUDA
nsys stats sparseCUDA_report.nsys-rep
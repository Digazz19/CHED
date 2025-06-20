#!/bin/bash
#SBATCH --job-name=advisor_roofline_CSR
#SBATCH --nodes=1
#SBATCH --exclusive
#SBATCH --time=03:00:00
#SBATCH --partition=normal-x86
#SBATCH --account=f202500001hpcvlabepicurex
#SBATCH --output=advisor_%j.out
#SBATCH --error=advisor_%j.err

module load GCC/13.3.0
source /share/apps-x86/ohpc/pub/apps/intel/oneapi/setvars.sh

rm -rf bin
mkdir -p bin

make clean
make sparseCSR

advisor --collect=roofline --project-dir=./adv_roofline_CSR -- ./bin/sparseCSR
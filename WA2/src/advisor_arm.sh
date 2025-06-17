#!/bin/bash
#SBATCH --job-name=advisor_roofline_arm
#SBATCH --nodes=1
#SBATCH --exclusive
#SBATCH --time=01:00:00
#SBATCH --partition=normal-arm
#SBATCH --account=f202500001hpcvlabepicurea
#SBATCH --output=advisor_arm_%j.out
#SBATCH --error=advisor_arm_%j.err

# Load compiler and Intel Advisor environment
module load GCC/13.3.0
source /share/apps-x86/ohpc/pub/apps/intel/oneapi/setvars.sh

# Prepare build directory
rm -rf bin
mkdir -p bin

# Compile with debug and optimization flags (adjust source if needed)
make clean
make sparseCSR

# Run Intel Advisor Roofline collection
advisor --collect=roofline --project-dir=./adv_roofline_arm -- ./bin/sparseCSR

# Optionally, generate an HTML report for offline viewing
advisor --report=roofline --project-dir=./adv_roofline_arm --report-output=./roofline_arm.html
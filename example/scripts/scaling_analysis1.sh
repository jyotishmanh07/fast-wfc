#!/bin/bash
#SBATCH -J wfc
#SBATCH -o ./%x.%j.%N.out
#SBATCH -D ./
#SBATCH --get-user-env
#SBATCH --clusters=serial
#SBATCH --nodes=1
#SBATCH --cpus-per-task=28
#SBATCH --mail-type=end
#SBATCH --mail-user=<EMAIL>
#SBATCH --export=ALL
#SBATCH --time=00:30:00


MAX_THREADS=56

echo "SCALING ANALYSIS TILESET 0"
echo "threads,size100,size200,size300,size400"

for ((threads=1; threads<=MAX_THREADS; threads++))
do
    export OMP_NUM_THREADS=$threads
    # Print the result to the CSV file
    echo "$threads,$(./wfc_omp_benchmarks 100 100 0 1 0),$(./wfc_omp_benchmarks 200 200 0 1 0),$(./wfc_omp_benchmarks 300 300 0 1 0),$(./wfc_omp_benchmarks 400 400 0 1 0)"
done

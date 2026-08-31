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
#SBATCH --time=01:00:00

echo "TILESET 1"
echo "threads,size100,size200,size300,size400"
echo "1,$(./wfc_benchmarks 100 100 1 8 0),$(./wfc_benchmarks 200 200 1 8 0),$(./wfc_benchmarks 300 300 1 8 0),$(./wfc_benchmarks 400 400 1 8 0)"


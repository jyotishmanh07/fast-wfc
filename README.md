# fast-wfc (omp/entropy)

This branch optimizes the `get_min_entropy()` function with OpenMP.

# Build

You first need to build the wfc library. For that go into the root of the project and execute the following commands:

```
cmake .
make
```

After that the library can be used in applications. In our case, you want to use the example program.

```
cd example/ 
cmake .
make
```

The program can be called with the following arguments:

```
./wfc_omp_benchmarks <width:int> <height:int> <tileset:{0,1}> <seed:int> <print:{0,1}>
./wfc_omp_benchmarks 10 10 0 0 1
```

or you can call our benchmarks scripts with

```
./scripts/scaling_analysis1.sh
./scripts/scaling_analysis2.sh
```

# Changes

- Modified `src/lib/wave.cpp: get_min_entropy()`: Uses openmp to calculate the minimal entropy on multiple threads.

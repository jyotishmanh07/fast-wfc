# fast-wfc (omp/propagate)

This branch tries to optimize the propagate function without omp tasks.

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

- Modified `src/include/wave.hpp`: Add list of mutexes to the attributes of Wave.
- Modified `src/include/wave.cpp`: replace queue with map for storing jobs. 
- Modified `src/lib/propagator.cpp: propagate()`: Add openmp regions for parallel processing of jobs

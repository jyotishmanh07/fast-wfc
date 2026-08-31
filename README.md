# fast-wfc (master)

This is the base implementation of the fast-wfc implementation from https://github.com/math-fehr/fast-wfc 

We only adapted the build process to work on the Linux-Cluster. This branch does not contain any optimizations. To access the MPI and OpenMP modified versions please checkout the specific branches.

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
./wfc_benchmarks <width:int> <height:int> <tileset:{0,1}> <seed:int> <print:{0,1}>
./wfc_benchmarks 10 10 0 0 1
```

or you can call our benchmarks scripts with

```
./scripts/tileset1
./scripts/tileset2
```

# Changes

- Changed build scripts
- Replace examples with our own examples

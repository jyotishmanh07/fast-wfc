# fast-wfc (mpi)

This is the implementation related to the MPI section of our report, in which we try to partition the wave.  

The code should build but throw a runtime error when executed.

# Build

You first need to build the wfc library. For that go into the root of the project and execute the following commands:

```
CC=mpicc CXX=mpicc cmake .
make
```

After that the library can be used in applications. In our case, you want to use the example program.

```
cd example/ 
CC=mpicc CXX=mpicc cmake .
make
mpiexec -n <N> ./wfc_demo_mpi
```

Note that the program does not work. Building it should work but executing it will result in a runtime error.


# Changes

We refactored major parts of the code. So we state only the most significant changes:
- Added `src/include/mpi_node.hpp`: Contains MPI node information and custom MPI types. 
- Modified `src/lib/wave.cpp: get_min_entropy()`: Calculates local minimal entropy and reduces it then over all nodes.
- Modified `src/lib/propagator.cpp`: Implemented distributed propagate (at least try to). Added a bunch of new private functions for that. 
- Modified `src/lib/wfc.cpp: observe()`: Adapt function to use new return typ of `get_min_entropy` and only propagates on the correct node.

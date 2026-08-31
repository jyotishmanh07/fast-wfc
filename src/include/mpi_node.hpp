
#ifndef FASTWFC_MPI_NODE_HPP
#define FASTWFC_MPI_NODE_HPP

#include <mpi.h>
#include <array>

class Node {
public:
    MPI_Comm comm;
    unsigned int rank;
    unsigned int seed;
    unsigned int grid_width;
    unsigned int grid_height;
    unsigned int global_offset_x;
    unsigned int global_offset_y;
    unsigned int global_width;
    unsigned int global_height;
    unsigned int local_width;
    unsigned int local_height;
    MPI_Datatype MPI_ENTRO_MIN_PAIR;
    MPI_Op MPI_ENTRO_MIN_OP;
};

struct ENTRO_MIN_PAIR {
    int location;
    int node;
    double value;
};

#endif //FASTWFC_MPI_NODE_HPP

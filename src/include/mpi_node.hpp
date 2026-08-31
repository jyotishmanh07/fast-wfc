
#ifndef FASTWFC_MPI_NODE_HPP
#define FASTWFC_MPI_NODE_HPP

#include <mpi.h>
#include <array>

class Node {
	public:
    MPI_Comm comm;
    bool root;
    unsigned int rank;
    unsigned int seed;
    unsigned int grid_x;
    unsigned int grid_y;
    unsigned int grid_width;
    unsigned int grid_height;
    unsigned int size;
    unsigned int global_offset_x;
    unsigned int global_offset_y;
    unsigned int global_width;
    unsigned int global_height;
    unsigned int local_width;
    unsigned int local_height;
    int up;
    int down;
    int left;
    int right;
    MPI_Datatype MPI_ENTRO_MIN_PAIR;
    MPI_Op MPI_ENTRO_MIN_OP;
    MPI_Request root_request;
    MPI_Request job_request;
    bool init_reqs;
};

const int PROP_ROOT_TAG = 1;
const int PROP_JOB_TAG = 2;

const int PROP_ROOT_REGISTER_TY = 0;
const int PROP_ROOT_DONE_TY = 1;
const int PROP_JOB_EXIT = 0;
const int PROP_JOB_DATA = 1;

using PROP_JOB_ARRAY= std::array<int, 4>; //message_type, x, y, pattern

struct PROP_ROOT_STRUCT {
    int message_type;
    int node;
    int version;
};

struct PROP_JOB_STRUCT {
    int message_type;
    int x;
    int y;
    int pattern;
    int direction;
};

struct ENTRO_MIN_PAIR {
	int location;
	int node;
	double value;
};

#endif //FASTWFC_MPI_NODE_HPP

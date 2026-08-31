#include "wfc.hpp"
#include <cmath>
#include <iostream>
#include <string>
#include "utils/mpi_datastructures.hpp"

namespace {
    /**
     * Normalize a vector so the sum of its elements is equal to 1.0f
     */
    std::vector<double> &normalize(std::vector<double> &v) {
        double sum_weights = 0.0;
        for (double weight: v) {
            sum_weights += weight;
        }

        double inv_sum_weights = 1.0 / sum_weights;
        for (double &weight: v) {
            weight *= inv_sum_weights;
        }

        return v;
    }
}


Array2D<unsigned> WFC::wave_to_output() const noexcept {
    Array2D<unsigned> output_patterns(wave.height, wave.width);
    for (unsigned i = 0; i < wave.size; i++) {
        for (unsigned k = 0; k < nb_patterns; k++) {
            if (wave.get(i, k)) {
                output_patterns.data[i] = k;
            }
        }
    }
    return output_patterns;
}

WFC::WFC(bool periodic_output, int seed,
         std::vector<double> patterns_frequencies,
         Propagator::PropagatorState propagator, Node mpi_node)
noexcept
        : gen(seed), mpi_node(mpi_node), patterns_frequencies(normalize(patterns_frequencies)),
          wave(patterns_frequencies, mpi_node),
          propagator(periodic_output, propagator, mpi_node),
          nb_patterns(propagator.size()) {
}

WFC::~WFC() {
    free_types(mpi_node);
    MPI_Comm_free(&mpi_node.comm);
}

std::pair<bool, Array2D<unsigned>> WFC::run() noexcept {
    while (true) {

        // Define the value of an undefined cell.
        //TODO: Do at all nodes at once
        ObserveStatus result = observe();

        // Check if the algorithm has terminated.
        if (result == failure) {
            return std::make_pair(false, Array2D<unsigned>(0,0));
        } else if (result == success) {
            return std::make_pair(true, wave_to_output());
	}
        // Propagate the information.
        propagator.propagate(wave, last_picked_node);
    }
}


WFC::ObserveStatus WFC::observe() noexcept {
    // Get the cell with lowest entropy.
    ENTRO_MIN_PAIR argmin = wave.get_min_entropy(gen);
    last_picked_node = argmin.node;
    // If there is a contradiction, the algorithm has failed.
    if (argmin.location == -2) {
        return failure;
    }

    // If the lowest entropy is 0, then the algorithm has succeeded and
    // finished.
    if (argmin.location == -1) {
        //wave_to_output(); //TODO: ???
        return success;
    }

    unsigned y = argmin.location / mpi_node.global_width;
    unsigned x = argmin.location % mpi_node.global_width;
    // Only the node with argmin should do that
    if(x >= mpi_node.global_offset_x && x < mpi_node.global_offset_x + wave.width
        && y >= mpi_node.global_offset_y && y < mpi_node.global_offset_y + wave.height) {
        // Choose an element according to the pattern distribution
        double s = 0;
        for (unsigned k = 0; k < nb_patterns; k++) {
            s += wave.get(argmin.location, k) ? patterns_frequencies[k] : 0;
        }

        // TODO: Use hash based on state location and seed
        std::uniform_real_distribution<> dis(0, s);
        double random_value = dis(gen);
        size_t chosen_value = nb_patterns - 1;

        for (unsigned k = 0; k < nb_patterns; k++) {
            random_value -= wave.get(argmin.location, k) ? patterns_frequencies[k] : 0;
            if (random_value <= 0) {
                chosen_value = k;
                break;
            }
        }

        // And define the cell with the pattern.
        for (unsigned k = 0; k < nb_patterns; k++) {
            if (wave.get(argmin.location, k) != (k == chosen_value)) {
 		propagator.add_to_propagator(y, x, k);
                wave.set(argmin.location, k, false);
            }
        }
    }

    return to_continue;
}

void min(void *in, void *inout, int *len, MPI_Datatype *dptr) {
    ENTRO_MIN_PAIR *inData = (ENTRO_MIN_PAIR *)in;
    ENTRO_MIN_PAIR *inoutData = (ENTRO_MIN_PAIR *)inout;

    for (int i = 0; i < *len; i++) {
        if(inData[i].value < inoutData[i].value) {
            inoutData[i].value = inData[i].value;
            inoutData[i].location = inData[i].location;
            inoutData[i].node = inData[i].node;
        } else if(inData[i].value == inoutData[i].value && inData[i].location < inoutData[i].location) {
            inoutData[i].location = inData[i].location;
            inoutData[i].node = inData[i].node;
        }
    }
}

void init_types(Node& mpi_node) {
    MPI_Datatype types[3] = {MPI_INT, MPI_INT, MPI_DOUBLE};
    int blocklengths[3] = {1, 1, 1};

    struct ENTRO_MIN_PAIR dummy;
    MPI_Aint base_address;

    MPI_Get_address(&dummy, &base_address);

    MPI_Aint offsets[3];
    MPI_Get_address(&dummy.location, &offsets[0]);
    MPI_Get_address(&dummy.node, &offsets[1]);
    MPI_Get_address(&dummy.value, &offsets[2]);
    offsets[0] = MPI_Aint_diff(offsets[0], base_address);
    offsets[1] = MPI_Aint_diff(offsets[1], base_address);
    offsets[2] = MPI_Aint_diff(offsets[2], base_address);

    MPI_Type_create_struct(3, blocklengths, offsets, types, &mpi_node.MPI_ENTRO_MIN_PAIR);
    MPI_Type_commit(&mpi_node.MPI_ENTRO_MIN_PAIR);
    MPI_Op_create(&min, true, &mpi_node.MPI_ENTRO_MIN_OP);
}

void free_types(Node& mpi_node) {
    MPI_Type_free(&mpi_node.MPI_ENTRO_MIN_PAIR);
    MPI_Op_free(&mpi_node.MPI_ENTRO_MIN_OP);
}

Node setup_node(bool periodic_output, int seed, unsigned global_wave_height, unsigned global_wave_width) {
    Node mpi_node{};
    mpi_node.init_reqs = false;

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    double max_side_len = sqrt(size);
    int x_size = 1;
    int y_size = size;
    for (int i = 2; i < max_side_len; ++i) {
        if (size % i == 0) {
            x_size = i;
            y_size = size / i;
        }
    }

    int dims[] = {x_size, y_size};
    int periods[] = {periodic_output, periodic_output};
    MPI_Comm comm;
    MPI_Cart_create(MPI_COMM_WORLD, 2, dims, periods, true, &comm);
    mpi_node.comm = comm;

    int cords[2];
    MPI_Cart_coords(mpi_node.comm, rank, 2, cords);
    mpi_node.root = (rank == 0);
    mpi_node.seed = seed;
    mpi_node.rank = rank;
    mpi_node.grid_x = cords[0];
    mpi_node.grid_y = cords[1];
    mpi_node.grid_height = y_size;
    mpi_node.grid_width = x_size;
    mpi_node.size = size;

    // Setup Wave

    unsigned int global_offset_x, global_offset_y;
    unsigned int wave_height, wave_width;
    if (global_wave_height % mpi_node.grid_height == 0) {
        wave_height = global_wave_height / mpi_node.grid_height;
        global_offset_y = wave_height * mpi_node.grid_y;
    } else {
        unsigned int s = (global_wave_height / mpi_node.grid_height) + 1;
        wave_height = std::min(s, global_wave_height - (mpi_node.grid_y * s));
        global_offset_y = s * mpi_node.grid_y;
    }

    if (global_wave_width % mpi_node.grid_width == 0) {
        wave_width = global_wave_width / mpi_node.grid_width;
        global_offset_x = wave_width * mpi_node.grid_x;
    } else {
        unsigned int s = (global_wave_width / mpi_node.grid_width) + 1;
        wave_width = std::min(s, global_wave_width - (mpi_node.grid_x * s));
        global_offset_x = s * mpi_node.grid_x;
    }
    mpi_node.global_offset_x = global_offset_x;
    mpi_node.global_offset_y = global_offset_y;
    mpi_node.global_height = global_wave_height;
    mpi_node.global_width = global_wave_width;
    mpi_node.local_height = wave_height;
    mpi_node.local_width = wave_width;

    int coords[2];
    int n_rank;
    if(global_offset_x > 0) {
        coords[0] = periodic_output ? (mpi_node.grid_x - 1 + mpi_node.grid_width) % mpi_node.grid_width : mpi_node.grid_x - 1;
        coords[1] = mpi_node.grid_y;
        MPI_Cart_rank(mpi_node.comm, coords, &n_rank);
        mpi_node.left = n_rank;
    } else {
        mpi_node.left = -1;
    }
    if(global_offset_x < mpi_node.grid_width - 1) {
        coords[0] = periodic_output ? (mpi_node.grid_x + 1 + mpi_node.grid_width) % mpi_node.grid_width : mpi_node.grid_x + 1;
        coords[1] = mpi_node.grid_y;
        MPI_Cart_rank(mpi_node.comm, coords, &n_rank);
        mpi_node.right = n_rank;
    } else {
        mpi_node.right = -1;
    }
    if(global_offset_y > 0) {
        coords[0] = mpi_node.grid_x;
        coords[1] = periodic_output ? (mpi_node.grid_y - 1 + mpi_node.grid_height) % mpi_node.grid_height : mpi_node.grid_y - 1;
        MPI_Cart_rank(mpi_node.comm, coords, &n_rank);
        mpi_node.up = n_rank;
    } else {
        mpi_node.up = -1;
    }
    if(global_offset_y < mpi_node.grid_height - 1) {
        coords[0] = mpi_node.grid_x;
        coords[1] = periodic_output ? (mpi_node.grid_y + 1 + mpi_node.grid_height) % mpi_node.grid_height : mpi_node.grid_y + 1;
        MPI_Cart_rank(mpi_node.comm, coords, &n_rank);
        mpi_node.down = n_rank;
    } else {
        mpi_node.down = -1;
    }
    init_types(mpi_node);
    return mpi_node;
}


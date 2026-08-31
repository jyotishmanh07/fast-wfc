#include <chrono>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include "time.h"

#include "tiling_wfc.hpp"
#include "utils/array3D.hpp"
#include "utils/array2D.hpp"
#include "wfc.hpp"
#include <unordered_set>
#include <vector>
#include <tuple>
#include <utility>
#include <mpi.h>

int main(int argc, char **argv) {
    std::cout << "start" << std::endl;
    MPI_Init(&argc, &argv);
    unsigned width = 10;
    unsigned height = 10;
    bool periodic_output = false;
    int seed = 1;

    std::vector<Tile<unsigned>> tiles{};
    for(unsigned i{0}; i < 4; ++i) {
	tiles.push_back({Array2D<unsigned>(1,1,i), Symmetry::X, 1.0});
    }

    std::vector<std::tuple<unsigned, unsigned, unsigned, unsigned>> neighbors{};
    neighbors.push_back(std::make_tuple(0, 0, 1, 0));
    neighbors.push_back(std::make_tuple(1, 0, 2, 0));
    neighbors.push_back(std::make_tuple(2, 0, 2, 0));
    neighbors.push_back(std::make_tuple(2, 0, 3, 0));
    neighbors.push_back(std::make_tuple(3, 0, 0, 0));
    std::cout << "create wfc" << std::endl; 
    TilingWFC<unsigned> wfc(tiles, neighbors, height, width, {periodic_output}, seed);
    std::cout << "start solving" << std::endl;
    std::pair<bool, Array2D<unsigned>> result = wfc.run();
    std::cout << "end solving" << std::endl;
    if(result.first) {
        std::cout << "worked" << std::endl;
    } else {
	std::cout << "failed" << std::endl;
    }
    MPI_Finalize();
}

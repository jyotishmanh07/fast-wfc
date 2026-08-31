#include <chrono>
#include <fstream>
#include <iostream>
#include <stdlib.h>
#include "time.h"

#include "tiling_wfc.hpp"
#include "utils/array2D.hpp"
#include <vector>
#include <tuple>

std::pair<std::vector<Tile<unsigned>>, std::vector<std::tuple<unsigned, unsigned, unsigned, unsigned>>> tileset0() {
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
    return {std::move(tiles), std::move(neighbors)};
}

std::pair<std::vector<Tile<unsigned>>, std::vector<std::tuple<unsigned, unsigned, unsigned, unsigned>>> tileset1() {
    std::vector<Tile<unsigned>> tiles{};
    for(unsigned i{0}; i < 4; ++i) {
        tiles.push_back({Array2D<unsigned>(1,1,i), Symmetry::X, 1.0});
    }
    tiles.push_back({Array2D<unsigned>(1,1,0), Symmetry::L, 0.5}); //0bend
    tiles.push_back({Array2D<unsigned>(1,1,1), Symmetry::L, 0.5}); //1corner
    tiles.push_back({Array2D<unsigned>(1,1,2), Symmetry::I, 1.0}); //2corridor
    tiles.push_back({Array2D<unsigned>(1,1,3), Symmetry::T, 0.5}); // 3door
    tiles.push_back({Array2D<unsigned>(1,1,4), Symmetry::X, 1.0}); // 4empty
    tiles.push_back({Array2D<unsigned>(1,1,5), Symmetry::T, 2.0}); // 5side
    tiles.push_back({Array2D<unsigned>(1,1,6), Symmetry::T, 0.5}); // 6t
    tiles.push_back({Array2D<unsigned>(1,1,7), Symmetry::L, 0.25}); // 7turn
    tiles.push_back({Array2D<unsigned>(1,1,8), Symmetry::X, 1.0}); // 8wall

    std::vector<std::tuple<unsigned, unsigned, unsigned, unsigned>> neighbors{};

    neighbors.push_back(std::make_tuple(1, 1, 1, 0));
    neighbors.push_back(std::make_tuple(1, 2, 1, 1));
    neighbors.push_back(std::make_tuple(1, 0, 3, 0));
    neighbors.push_back(std::make_tuple(1, 1, 5, 1));
    neighbors.push_back(std::make_tuple(1, 1, 5, 1));
    neighbors.push_back(std::make_tuple(1, 1, 7, 1));
    neighbors.push_back(std::make_tuple(1, 1, 7, 0));
    neighbors.push_back(std::make_tuple(8, 0, 1, 0));
    neighbors.push_back(std::make_tuple(8, 0, 1, 0));
    neighbors.push_back(std::make_tuple(2, 1, 2, 1));
    neighbors.push_back(std::make_tuple(2, 0, 3, 3));
    neighbors.push_back(std::make_tuple(2, 0, 5, 1));
    neighbors.push_back(std::make_tuple(2, 1, 6, 0));
    neighbors.push_back(std::make_tuple(2, 1, 6, 3));
    neighbors.push_back(std::make_tuple(2, 1, 7, 1));
    neighbors.push_back(std::make_tuple(2, 0, 8, 0));
    neighbors.push_back(std::make_tuple(3, 1, 3, 3));
    neighbors.push_back(std::make_tuple(3, 3, 4, 0));
    neighbors.push_back(std::make_tuple(3, 0, 5, 2));
    neighbors.push_back(std::make_tuple(3, 1, 6, 0));
    neighbors.push_back(std::make_tuple(3, 1, 6, 3));
    neighbors.push_back(std::make_tuple(3, 1, 7, 1));
    neighbors.push_back(std::make_tuple(4, 0, 4, 0));
    neighbors.push_back(std::make_tuple(4, 0, 5, 3));
    neighbors.push_back(std::make_tuple(5, 0, 5, 0));
    neighbors.push_back(std::make_tuple(5, 3, 5, 1));
    neighbors.push_back(std::make_tuple(5, 3, 6, 1));
    neighbors.push_back(std::make_tuple(5, 3, 7, 0));
    neighbors.push_back(std::make_tuple(5, 3, 8, 0));
    neighbors.push_back(std::make_tuple(6, 0, 6, 2));
    neighbors.push_back(std::make_tuple(6, 0, 7, 1));
    neighbors.push_back(std::make_tuple(6, 3, 8, 0));
    neighbors.push_back(std::make_tuple(7, 0, 7, 2));
    neighbors.push_back(std::make_tuple(7, 1, 8, 0));
    neighbors.push_back(std::make_tuple(8, 0, 8, 0));
    neighbors.push_back(std::make_tuple(0, 0, 0, 1));
    neighbors.push_back(std::make_tuple(1, 0, 0, 2));
    neighbors.push_back(std::make_tuple(3, 0, 0, 2));
    neighbors.push_back(std::make_tuple(4, 0, 0, 0));
    neighbors.push_back(std::make_tuple(5, 0, 0, 1));

    return {std::move(tiles), std::move(neighbors)};
}

int main(int argc, char **argv) {
    //MPI_Init(&argc, &argv);
    unsigned width = 20;
    unsigned height = 20;
    bool periodic_output = false;
    int seed = 1;
    int print = 0;
    int tileset = 0;
    if(argc == 1) {
        printf("%s <width:int> <height:int> <tileset:{0,1}> <seed:int> <print:{0,1}>\n", argv[0]);
        return 1;
    }
    if(argc > 1) {
        width = atoi(argv[1]);
    }
    if(argc > 2) {
        height = atoi(argv[2]);
    }
    if(argc > 3) {
        tileset = atoi(argv[3]);
    }
    if(argc > 4) {
        seed = atoi(argv[4]);
    }
    if(argc > 5) {
        print = atoi(argv[5]);
    }

    std::vector<Tile<unsigned>> tiles;
    std::vector<std::tuple<unsigned, unsigned, unsigned, unsigned>> neighbors;
    switch(tileset) {
        case 0:
            std::tie(tiles, neighbors) = tileset0();
            break;
        case 1:
            std::tie(tiles, neighbors) = tileset1();
            break;
        default:
            std::tie(tiles, neighbors) = tileset0();
            break;
    }

    TilingWFC<unsigned> wfc(tiles, neighbors, height, width, {periodic_output}, seed);
    std::chrono::steady_clock::time_point begin = std::chrono::steady_clock::now();
    auto result = wfc.run();
    std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();
    auto time = std::chrono::duration_cast<std::chrono::milliseconds> (end - begin).count();

    std::cout << time << std::endl;
    if(result) {
        if(print) {
            for(int r{0}; r < result->height; ++r) {
                for(int c{0}; c < result->width; ++c) {
                    std::cout << std::to_string(result->get(c, r)) << " ";
                }
                std::cout << std::endl;
            }
        }
    } else {
	std::cout << "failed" << std::endl;
    }
    // MPI_Finalize();
}
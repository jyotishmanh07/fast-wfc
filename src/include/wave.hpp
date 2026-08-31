#pragma once
#ifndef FAST_WFC_WAVE_HPP_
#define FAST_WFC_WAVE_HPP_

#include "utils/array2D.hpp"
#include "mpi_node.hpp"
#include <random>
#include <vector>
#include <tuple>
#include <iostream>
#include <string>

/**
 * Struct containing the values needed to compute the entropy of all the cells.
 * This struct is updated every time the wave is changed.
 * p'(pattern) is equal to patterns_frequencies[pattern] if wave.get(cell,
 * pattern) is set to true, otherwise 0.
 */
struct EntropyMemoisation {
    std::vector<double> plogp_sum; // The sum of p'(pattern) * log(p'(pattern)).
    std::vector<double> sum;       // The sum of p'(pattern).
    std::vector<double> log_sum;   // The log of sum.
    std::vector<unsigned> nb_patterns; // The number of patterns present
    std::vector<double> entropy;       // The entropy of the cell.
};

/**
 * Contains the pattern possibilities in every cell.
 * Also contains information about cell entropy.
 */
class Wave {
private:
    /**
     * The patterns frequencies p given to wfc.
     */
    const std::vector<double> patterns_frequencies;

    /**
     * The precomputation of p * log(p).
     */
    const std::vector<double> plogp_patterns_frequencies;

    /**
     * The precomputation of min (p * log(p)) / 2.
     * This is used to define the maximum value of the noise.
     */
    const double min_abs_half_plogp;

    /**
     * The memoisation of important values for the computation of entropy.
     */
    EntropyMemoisation memoisation;

    /**
     * This value is set to true if there is a contradiction in the wave (all
     * elements set to false in a cell).
     */
    bool is_impossible;

    /**
     * The number of distinct patterns.
     */
    const size_t nb_patterns;

    /**
     * The actual wave. data.get(index, pattern) is equal to 0 if the pattern can
     * be placed in the cell index.
     */
    Array2D<uint8_t> data;

    Node mpi_node;

public:
  /**
   * The size of the wave.
   */
  const unsigned width;
  const unsigned height;
  const unsigned size;

  /**
   * Initialize the wave with every cell being able to have every pattern.
   */
  Wave(const std::vector<double> &patterns_frequencies, Node mpi_node) noexcept;

    /**
     * Return true if pattern can be placed in cell index.
     */
    bool get(unsigned index_g, unsigned pattern) const noexcept {
        auto index = convert_global_index(index_g);
        return data.get(index, pattern);
    }

    /**
     * Return true if pattern can be placed in cell (i,j)
     */
    bool get(unsigned i, unsigned j, unsigned pattern) const noexcept {
        std::tie(i, j) = convert_global_coords(i, j);	
        return get(i * width + j, pattern);
    }

    /**
     * Set the value of pattern in cell index.
     */
    void set(unsigned index, unsigned pattern, bool value) noexcept;

    /**
     * Set the value of pattern in cell (i,j).
     */
    void set(unsigned i, unsigned j, unsigned pattern, bool value) noexcept {
	std::tie(i, j) = convert_global_coords(i, j);
        set(i * width + j, pattern, value);
    }

    unsigned int convert_global_index(unsigned i) const noexcept {
        unsigned x = i / mpi_node.global_width;
        unsigned y = i % mpi_node.global_width;
        assert(x > mpi_node.global_offset_x);
        assert(y > mpi_node.global_offset_y);
        x -= mpi_node.global_offset_x;
        y -= mpi_node.global_offset_y;
        return x * width + y;
    }

    unsigned int convert_to_global_index(unsigned i) const noexcept {
        unsigned x = i / mpi_node.local_width;
        unsigned y = i % mpi_node.local_width;
        x += mpi_node.global_offset_x;
        y += mpi_node.global_offset_y;
        return x * mpi_node.global_width + y;
    }

    std::pair<unsigned, unsigned> convert_global_coords(unsigned i, unsigned j) const noexcept {
        assert(i > mpi_node.global_offset_x);
        assert(j > mpi_node.global_offset_y);
        i -= mpi_node.global_offset_x;
        j -= mpi_node.global_offset_y;
        return {i, j};
    }

    /**
     * Return the index of the cell with lowest entropy different of 0.
     * If there is a contradiction in the wave, return -2.
     * If every cell is decided, return -1.
     */
    ENTRO_MIN_PAIR get_min_entropy(std::minstd_rand &gen) const noexcept;

    void print_data() {
	for(int i{0}; i < data.width; ++i) {
	    for(int j{0}; j < data.height; ++j) {
		    std::cout << std::to_string(data.get(j, i)) << " ";
	    }
	    std::cout << std::endl;
	}
	std::cout << std::endl;
    }

    void print_data2() {
        for (int r{0}; r < height; ++r) {
            for (int c{0}; c < width; ++c) {
                int pats = 0;
                for (int j{0}; j < nb_patterns; ++j) {
                    if (get(r, c, j)) {
                        pats++;
                    }
                }
                std::cout << std::to_string(pats) << " ";
            }
            std::cout << std::endl;
        }
        std::cout << std::endl;
    }

};

#endif // FAST_WFC_WAVE_HPP_

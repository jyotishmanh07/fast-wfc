#include "propagator.hpp"
#include "wave.hpp"
#include <mutex>
#include <condition_variable>
#include <omp.h>
#include <iostream>

void Propagator::init_compatible() noexcept {
    std::array<int, 4> value;
    // We compute the number of pattern compatible in all directions.
    for (unsigned y = 0; y < wave_height; y++) {
        for (unsigned x = 0; x < wave_width; x++) {
            for (unsigned pattern = 0; pattern < patterns_size; pattern++) {
                for (int direction = 0; direction < 4; direction++) {
                    value[direction] = static_cast<unsigned>(propagator_state[pattern][get_opposite_direction(direction)].size());
                }
                compatible.get(y, x, pattern) = value;
            }
        }
    }
}

void Propagator::propagate(Wave &wave) {
    std::condition_variable cv;

#pragma omp parallel
    {
        std::unique_lock lock{propagating_mutex};
        std::vector<std::tuple<unsigned, unsigned, unsigned>> jobs;
        // We propagate every element while there is element to propagate.
        // The outer loop keeps this thread running until the propagation is completely done.
        // We have a conditional variable at the end of this loop, in case this thread needs to idle.
        while (true) {
            if(!propagating.empty()) {
                //find job
                int index = -1;

                for(auto &[k, v]: propagating) {
                    jobs = std::move(v);
                    propagating.erase(k);
                    break;
                }
                active_threads += 1;
                lock.unlock();

                for(auto const& [y1, x1, pattern]: jobs) {
                    // We propagate the information in all 4 directions.
                    for (unsigned direction = 0; direction < 4; direction++) {

                        // We get the next cell in the direction direction.
                        int dx = directions_x[direction];
                        int dy = directions_y[direction];
                        int x2, y2;
                        if (periodic_output) {
                            x2 = ((int)x1 + dx + (int)wave.width) % wave.width;
                            y2 = ((int)y1 + dy + (int)wave.height) % wave.height;
                        } else {
                            x2 = x1 + dx;
                            y2 = y1 + dy;
                            if (x2 < 0 || x2 >= (int)wave.width) {
                                continue;
                            }
                            if (y2 < 0 || y2 >= (int)wave.height) {
                                continue;
                            }
                        }

                        // The index of the second cell, and the patterns compatible
                        unsigned i2 = x2 + y2 * wave.width;
                        if(i2 >= wave.mutexes.size()) {
                            throw std::runtime_error{std::to_string(i2)};
                        }
                        std::unique_lock l{wave.mutexes[i2]};

                        const std::vector<unsigned> &patterns =
                                propagator_state[pattern][direction];

                        // For every pattern that could be placed in that cell without being in
                        // contradiction with pattern1
                        for (auto it = patterns.begin(), it_end = patterns.end(); it < it_end;
                             ++it) {

                            // We decrease the number of compatible patterns in the opposite
                            // direction If the pattern was discarded from the wave, the element
                            // is still negative, which is not a problem
                            std::array<int, 4> &value = compatible.get(y2, x2, *it);
                            value[direction]--;

                            // If the element was set to 0 with this operation, we need to remove
                            // the pattern from the wave, and propagate the information
                            if (value[direction] == 0) {
                                add_to_propagator(y2, x2, *it);
                                wave.set(i2, *it, false);
                                cv.notify_one();
                            }
                        }
                    }
                }
                lock.lock();
                active_threads -= 1;
            } else {
                if(active_threads == 0) {
                    cv.notify_all();
                    //lock.unlock();
                    break;
                } else {
                    cv.wait(lock, [&]{ return !propagating.empty() || active_threads == 0; });
                }
            }
        }
    }

    #pragma omp barrier
    {
        return;
    };
}

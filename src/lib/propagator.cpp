#include "propagator.hpp"
#include "wave.hpp"
#include <iostream>

void Propagator::init_compatible() noexcept {
    std::array<int, 4> value;
    // We compute the number of pattern compatible in all directions.
    for (unsigned y = 0; y < wave_height; y++) {
        for (unsigned x = 0; x < wave_width; x++) {
            for (unsigned pattern = 0; pattern < patterns_size; pattern++) {
                for (int direction = 0; direction < 4; direction++) {
                    value[direction] =
                            static_cast<unsigned>(propagator_state[pattern][get_opposite_direction(direction)]
                                    .size());
                }
                compatible.get(y, x, pattern) = value;
            }
        }
    }
}

void Propagator::add_location_to_propagator(Wave &wave, unsigned y, unsigned x, unsigned pattern, unsigned direction) noexcept {
    // The index of the second cell, and the patterns compatible
    unsigned i2 = x + y * wave.width;
    const std::vector<unsigned> &patterns =
            propagator_state[pattern][direction];

    // For every pattern that could be placed in that cell without being in
    // contradiction with pattern1
    for (auto it = patterns.begin(), it_end = patterns.end(); it < it_end;
         ++it) {

        // We decrease the number of compatible patterns in the opposite
        // direction If the pattern was discarded from the wave, the element
        // is still negative, which is not a problem
        std::array<int, 4> &value = compatible.get(y, x, *it);
        value[direction]--;

        // If the element was set to 0 with this operation, we need to remove
        // the pattern from the wave, and propagate the information
        if (value[direction] == 0) {
            add_to_propagator(y, x, *it);
            wave.set(i2, *it, false);
        }
    }
}

void Propagator::propagate_inner(Wave &wave, std::vector<MPI_Request>& reqs) noexcept {
    // We propagate every element while there is element to propagate.
    PROP_ROOT_STRUCT root_call{};
    MPI_Request root_req{};
    PROP_JOB_STRUCT job{};
    MPI_Request req{};
    while (propagating.size() != 0) {

        // The cell and pattern that has been set to false.
        unsigned y1, x1, pattern;
        std::tie(y1, x1, pattern) = propagating.back();
        propagating.pop_back();

        // We propagate the information in all 4 directions.
        for (unsigned direction = 0; direction < 4; direction++) {

            // We get the next cell in the direction direction.
            int dx = directions_x[direction];
            int dy = directions_y[direction];
            int x2 = x1 + dx;
            int y2 = y1 + dy;

            int neighbor{-1};
	    bool outside = false;
            if(x2 < mpi_node.global_offset_x) {
                neighbor = mpi_node.left;
		outside = true;
            } else if(y2 < mpi_node.global_offset_y) {
                neighbor = mpi_node.up;
		outside = true;
            } else if(x2 >= mpi_node.global_offset_x + wave_width) {
                neighbor = mpi_node.right;
		outside = true;
            } else if(y2 >= mpi_node.global_offset_y + wave_height) {
                neighbor = mpi_node.down;
		outside = true;
            }

            if(outside) {
                if(neighbor >= 0) {
			root_call.message_type = PROP_ROOT_REGISTER_TY;
                	root_call.node = neighbor;
                	MPI_Isend(&job, 3, MPI_INT, 0, PROP_ROOT_TAG, mpi_node.comm, &root_req);
                	reqs.push_back(root_req);

                	job.message_type = PROP_JOB_DATA;
                	job.x = (x2 + (int) mpi_node.global_width) % (int) mpi_node.global_width;
                	job.y = (y2 + (int) mpi_node.global_height) % (int) mpi_node.global_height;
                	job.pattern = pattern;
                	job.direction = direction;
                	MPI_Isend(&job, 5, MPI_INT, neighbor, PROP_JOB_TAG, mpi_node.comm, &req);
                	reqs.push_back(req);
		}
            } else {
                add_location_to_propagator(wave, y2, x2, pattern, direction);
            }
        }
    }
}

void Propagator::propagate_root(Wave &wave, unsigned init_node) noexcept {
    std::vector<unsigned> active_versions(mpi_node.size, 0);
    std::vector<unsigned> ack_versions(mpi_node.size, 0);
    ack_versions[init_node] = 1;
    PROP_JOB_STRUCT send_job{};
    PROP_JOB_STRUCT job{};
    PROP_ROOT_STRUCT root_notification{};

    int flag;
    bool running = true;
    if(!mpi_node.init_reqs) {
	mpi_node.init_reqs = true;
    	MPI_Irecv(&root_notification, 3, MPI_INT, MPI_ANY_SOURCE, PROP_ROOT_TAG, mpi_node.comm, &mpi_node.root_request);
    	MPI_Irecv(&job, 5, MPI_INT, MPI_ANY_SOURCE, PROP_JOB_TAG, mpi_node.comm, &mpi_node.job_request);
    }
    while (running) {
        bool change = false;
        do {
	    flag = false;
            change = false;
	    // Check for new job registration and acknowledgements
	    MPI_Test(&mpi_node.root_request, &flag, MPI_STATUS_IGNORE);
            if (flag) {
                if (root_notification.message_type == PROP_ROOT_REGISTER_TY) {
                    active_versions[root_notification.node] += 1;
                } else {
                    ack_versions[root_notification.node] += 1;
                }
                change = true;
                MPI_Irecv(&root_notification, 3, MPI_INT, MPI_ANY_SOURCE, PROP_ROOT_TAG, mpi_node.comm, &mpi_node.root_request);
            }
            // Check for new jobs.
	    flag = false;
            MPI_Test(&mpi_node.job_request, &flag, MPI_STATUS_IGNORE);
            if (flag) {
                if (job.message_type == PROP_JOB_EXIT) {
                    running = false;
                    break;
                } else {
                    ack_versions[0]++;
                    add_location_to_propagator(wave, job.y, job.x, job.pattern, job.direction);
                }
                change = true;
                MPI_Irecv(&job, 5, MPI_INT, MPI_ANY_SOURCE, PROP_JOB_TAG, mpi_node.comm, &mpi_node.job_request);
            }
        } while(change);
        // Check if everyone is done and send stop.
        bool stop_exe = true;
        for (unsigned i{0}; i < active_versions.size(); ++i) {
	    if (active_versions[i] != ack_versions[i]) {
                stop_exe = false;
                break;
            }
        }
        if (stop_exe) {
            send_job.message_type = PROP_JOB_EXIT;
            std::vector<MPI_Request> requests{};
            for (int i{1}; i < mpi_node.size; ++i) {
                MPI_Request req;
                MPI_Isend(&send_job, 5, MPI_INT, i, PROP_JOB_TAG, mpi_node.comm, &req);
                requests.push_back(req);
            }
            MPI_Waitall(requests.size(), requests.data(), MPI_STATUSES_IGNORE);
            break;
        }

        std::vector<MPI_Request> reqs{};
        propagate_inner(wave, reqs);
        active_versions[0] = ack_versions[0];
    }
}


void Propagator::propagate_normal(Wave &wave) noexcept {
    unsigned active_version = 0, ack_version = 0;
    MPI_Request job_request{};
    MPI_Request root_request{};
    PROP_JOB_STRUCT job{};
    bool running = true;
    int flag;

    PROP_ROOT_STRUCT send_ack{};

    if(!mpi_node.init_reqs) {
	    mpi_node.init_reqs = true;
    	MPI_Irecv(&job, 5, MPI_INT, MPI_ANY_SOURCE, PROP_JOB_TAG, mpi_node.comm, &mpi_node.job_request);
        MPI_Irecv(&job, 5, MPI_INT, MPI_ANY_SOURCE, PROP_JOB_TAG, mpi_node.comm, &mpi_node.job_request);
    }
    while (running) {
        //
        // Accept all new jobs
        //

        // We expect at least one new job or a stop message.
        // So we wait in a blocking fashion.
        MPI_Wait(&mpi_node.job_request, MPI_STATUS_IGNORE);
        if (job.message_type == PROP_JOB_EXIT) {
            running = false;
            break;
        } else {
            ack_version++;
            add_location_to_propagator(wave, job.y, job.x, job.pattern, job.direction);
        }

        // After receiving at least one message, we still check for other jobs.
        // But since they are optional we continue with the execution if there are none.
        while (true) {
            MPI_Test(&mpi_node.job_request, &flag, MPI_STATUS_IGNORE);
            if (flag) {
                if (job.message_type == PROP_JOB_EXIT) {
                    running = false;
                    break;
                } else {
                    ack_version++;
                    add_location_to_propagator(wave, job.y, job.x, job.pattern, job.direction);
                }
                MPI_Irecv(&job, 5, MPI_INT, MPI_ANY_SOURCE, PROP_JOB_TAG, mpi_node.comm, &mpi_node.job_request);
            } else {
                break;
            }
        }
        std::vector<MPI_Request> reqs{};
        propagate_inner(wave, reqs);
        active_version = ack_version;
        MPI_Waitall(reqs.size(), reqs.data(), MPI_STATUS_IGNORE);

        send_ack.message_type = PROP_ROOT_DONE_TY;
        send_ack.node = mpi_node.rank;
        send_ack.version = active_version;
        MPI_Isend(&send_ack, 3, MPI_INT, 0, PROP_ROOT_TAG, mpi_node.comm, &mpi_node.root_request);
    }
}


void Propagator::propagate(Wave &wave, unsigned init_node) noexcept {
    if(mpi_node.root) {
        propagate_root(wave, init_node);
    } else {
        propagate_normal(wave);
    }
}

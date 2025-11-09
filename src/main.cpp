#include <mpi.h>
#include <omp.h>
#include <iostream>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h> // gethostname()
#include <algorithm>
#include <cmath>
#include <vector>
#include <chrono>
#include "grid.hpp"
#include "io.hpp"
#include "simulation.hpp"

double compute_stable_dt(double dx, double dy, double u_max, double v_max, double diffusivity) {
    double dt_adv = std::min(dx / std::max(u_max, 1e-6), dy / std::max(v_max, 1e-6));
    double dt_diff = 0.25 * std::min(dx * dx, dy * dy) / std::max(diffusivity, 1e-9);
    return std::min(dt_adv, dt_diff) * 0.5;
}

int main(int argc, char** argv) {
    MPI_Init(&argc, &argv);
    int rank=0, size=1;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    char hostname[128];
    gethostname(hostname, sizeof(hostname));

    // ----- config -----
    int Nx = 2000, Ny = 2000;
    int Tsteps = 500;
    double dx = 0.05, dy = 0.05;
    int save_every = 50;        // reduce I/O frequency
    int progress_every = 10;    // output progress every N steps (rank0)
    // ------------------

    Grid grid(Nx, Ny, dx, dy);

    if (rank == 0) {
        mkdir("data", 0777);
        mkdir("data/temp_steps", 0777);
        mkdir("data/rain_steps", 0777);
        std::cout << "[Rank 0][" << hostname << "] Output directories ready\n";
    }
    MPI_Barrier(MPI_COMM_WORLD);

    // --- load on rank 0 only ---
    double t_io_start = MPI_Wtime();
    if (rank == 0) {
        std::cout << "[Rank 0] Loading CSV data: data/weather_data_2000x2000.csv ...\n";
        auto data = read_csv("data/weather_data_2000x2000.csv");
        if ((int)data.size() < Nx * Ny) {
            std::cerr << "[Rank 0] WARNING: CSV rows (" << data.size()
                      << ") < Nx*Ny (" << (Nx*Ny) << ")\n";
        }
        size_t maxrows = std::min((size_t)Nx*(size_t)Ny, data.size());
        for (size_t r = 0; r < maxrows; ++r) {
            int i = r / Ny;
            int j = r % Ny;
            int k = grid.idx(i,j);
            grid.T[k] = data[r][0];
            grid.q[k] = data[r][1];
            grid.u[k] = data[r][2];
            grid.v[k] = data[r][3];
        }
        std::cout << "[Rank 0] Initial data loaded (" << Nx << "x" << Ny << ")\n";
    }
    // broadcast small arrays (full grid) to all ranks
    MPI_Bcast(grid.T.data(), Nx * Ny, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Bcast(grid.q.data(), Nx * Ny, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Bcast(grid.u.data(), Nx * Ny, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Bcast(grid.v.data(), Nx * Ny, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    double t_io_end = MPI_Wtime();
    if (rank == 0) std::cout << "⏱ I/O load time: " << (t_io_end - t_io_start) << " s\n";

    // compute stable timestep
    double u_max = *std::max_element(grid.u.begin(), grid.u.end());
    double v_max = *std::max_element(grid.v.begin(), grid.v.end());
    double diffusivity = 1e-4;
    double dt = compute_stable_dt(dx, dy, u_max, v_max, diffusivity);
    if (rank == 0) std::cout << "[Rank 0] Computed stable dt = " << dt << " s\n";

    // domain decomposition (row-wise)
    int rows_per_rank = Nx / size;
    int start_row = rank * rows_per_rank;
    int end_row = (rank == size - 1) ? Nx : (start_row + rows_per_rank);

    if (rank == 0) {
        std::cout << "[Rank 0] Running with Nx=" << Nx << " Ny=" << Ny
                  << " ranks=" << size << " rows_per_rank=" << rows_per_rank << "\n";
        std::cout << "[Advice] Set OMP_NUM_THREADS to a reasonable value (e.g. number of physical cores per host).\n";
    }
    std::cout << "[Rank " << rank << "][" << hostname << "] handling rows "
              << start_row << " - " << (end_row-1) << "\n";

    // We'll use per-thread private buffers. We'll allocate them lazily inside the parallel region
    // to match each thread's block size but reuse them between timesteps if possible using thread_local storage.

    double t_start = MPI_Wtime();

    for (int t = 0; t < Tsteps; ++t) {
        #pragma omp parallel
        {
            thread_local std::vector<double> Tpriv;
            thread_local std::vector<double> qpriv;

            #pragma omp for schedule(static)
            for (int i = start_row; i < end_row; ++i) {
                int h = 1;  // process one row at a time
                int local_start = i;
                int local_end = i + 1;

                size_t needed = (size_t)h * (size_t)Ny;
                if (Tpriv.size() != needed) Tpriv.assign(needed, 0.0);
                if (qpriv.size() != needed) qpriv.assign(needed, 0.0);

                update_weather_segment(grid, local_start, local_end, dt, Tpriv, qpriv);
            }

            #pragma omp master
            {
                if (t % progress_every == 0) {
                    std::cout << "[Rank " << rank << "][" << hostname
                            << "] step " << t
                            << " (threads=" << omp_get_num_threads() << ")\n";
                }
            }
        } // end parallel region


        // Rank 0 saves occasionally. This write may take time for large CSVs; that's expected.
        if (rank == 0 && (t % save_every == 0)) {
            std::ostringstream temp_fname, rain_fname;
            temp_fname << "data/temp_steps/temp_step_" << t << ".csv";
            rain_fname << "data/rain_steps/rain_step_" << t << ".csv";
            // use your export_csv overload that accepts grid dimensions if you have it:
            export_csv(temp_fname.str(), grid.T, Nx, Ny);
            export_csv(rain_fname.str(), grid.R, Nx, Ny);
            std::cout << "[Rank 0] Saved timestep " << t << "\n";
        }

        // No MPI_Barrier here: ranks proceed independently. If you need strict sync for debug,
        // re-enable MPI_Barrier() here (but it will kill scalability).
    } // end time loop

    double t_end = MPI_Wtime();
    double elapsed = t_end - t_start;
    double max_elapsed = 0.0;
    MPI_Reduce(&elapsed, &max_elapsed, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    if (rank == 0) {
        export_csv("data/temperature_final.csv", grid.T, Nx, Ny);
        export_csv("data/rainfall_final.csv", grid.R, Nx, Ny);
        std::cout << "✅ Simulation complete\n";
        std::cout << "⏱ Total wall time (max across ranks): " << max_elapsed << " s\n";
    }

    MPI_Finalize();
    return 0;
}

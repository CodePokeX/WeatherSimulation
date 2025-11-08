#include <mpi.h>
#include <omp.h>
#include <iostream>
#include <sstream>
#include <sys/stat.h>
#include <unistd.h> // for gethostname()
#include "grid.hpp"
#include "io.hpp"
#include "simulation.hpp"

int main(int argc,char** argv){
    MPI_Init(&argc,&argv);
    int rank,size;
    MPI_Comm_rank(MPI_COMM_WORLD,&rank);
    MPI_Comm_size(MPI_COMM_WORLD,&size);

    char hostname[128];
    gethostname(hostname, sizeof(hostname));

    int Nx=100, Ny=100, Tsteps=50;
    double dt=0.1, dx=1.0, dy=1.0;
    Grid grid(Nx,Ny,dx,dy);

    if(rank==0){ 
        mkdir("data/temp_steps",0777); 
        mkdir("data/rain_steps",0777); 
        std::cout << "[Rank 0][" << hostname << "] Created output directories\n";
    }
    MPI_Barrier(MPI_COMM_WORLD);

    if(rank==0){
        std::cout << "[Rank 0][" << hostname << "] Reading weather_data.csv...\n";
        auto data = read_csv("data/weather_data.csv");
        for(int i=0;i<Nx;i++){
            for(int j=0;j<Ny;j++){
                int k = grid.idx(i,j);
                grid.T[k] = data[i*Ny+j][0];
                grid.q[k] = data[i*Ny+j][1];
                grid.u[k] = data[i*Ny+j][2];
                grid.v[k] = data[i*Ny+j][3];
            }
        }
        std::cout << "[Rank 0][" << hostname << "] Initial data loaded into grid\n";
    }

    MPI_Bcast(grid.T.data(), Nx*Ny, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Bcast(grid.q.data(), Nx*Ny, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Bcast(grid.u.data(), Nx*Ny, MPI_DOUBLE, 0, MPI_COMM_WORLD);
    MPI_Bcast(grid.v.data(), Nx*Ny, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    int rows_per_proc = Nx/size;
    int start_row = rank*rows_per_proc;
    int end_row = (rank==size-1)?Nx:start_row+rows_per_proc;

    for(int t=0;t<Tsteps;t++){
        #pragma omp parallel
        {
            int nthreads = omp_get_num_threads();
            int tid = omp_get_thread_num();
            int local_rows = (rows_per_proc + nthreads -1)/nthreads;
            int local_start = start_row + tid*local_rows;
            int local_end = std::min(local_start+local_rows,end_row);

            // Log thread work range
            #pragma omp critical
            std::cout << "[Rank " << rank << "][" << hostname << "] "
                      << "Thread " << tid << " updating rows " 
                      << local_start << " to " << local_end-1 << " at timestep " << t << "\n";

            update_weather(grid,local_start,local_end,dt);
        }

        if(rank==0){
            std::ostringstream temp_fname, rain_fname;
            temp_fname << "data/temp_steps/temp_step_" << t << ".csv";
            rain_fname << "data/rain_steps/rain_step_" << t << ".csv";
            export_csv(grid,temp_fname.str(),grid.T);
            export_csv(grid,rain_fname.str(),grid.R);
            std::cout << "[Rank 0][" << hostname << "] Saved timestep " << t 
                      << " CSVs: " << temp_fname.str() << " and " << rain_fname.str() << "\n";
        }
        MPI_Barrier(MPI_COMM_WORLD);
    }

    if(rank==0){
        export_csv(grid,"data/temperature_final.csv",grid.T);
        export_csv(grid,"data/rainfall_final.csv",grid.R);
        std::cout<<"[Rank 0][" << hostname << "] ✅ Simulation complete\n";
    }

    MPI_Finalize();
    return 0;
}

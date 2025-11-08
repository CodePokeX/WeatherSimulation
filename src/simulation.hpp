#pragma once
#include "grid.hpp"
#include <vector>
#include <algorithm>

double q_sat(double T){ return 0.01 + 0.0002*(T-20.0); }

void update_weather(Grid &grid,int start_row,int end_row,double dt){
    int Nx=grid.Nx, Ny=grid.Ny;
    std::vector<double> Tnext = grid.T;
    std::vector<double> qnext = grid.q;
    double kappa = 0.1;

    for(int i=start_row;i<end_row;i++){
        for(int j=1;j<Ny-1;j++){
            int k=grid.idx(i,j);

            double dTdx = (grid.T[std::min(i+1,Nx-1)*Ny+j]-grid.T[std::max(i-1,0)*Ny+j])/(2*grid.dx);
            double dTdy = (grid.T[i*Ny+std::min(j+1,Ny-1)]-grid.T[i*Ny+std::max(j-1,0)])/(2*grid.dy);
            double adv = -(grid.u[k]*dTdx + grid.v[k]*dTdy);

            double lap = grid.T[std::min(i+1,Nx-1)*Ny+j]+grid.T[std::max(i-1,0)*Ny+j]+
                         grid.T[i*Ny+std::min(j+1,Ny-1)]+grid.T[i*Ny+std::max(j-1,0)]-
                         4*grid.T[k];

            Tnext[k] = grid.T[k] + dt*(adv + kappa*lap);

            double dqdx = (grid.q[std::min(i+1,Nx-1)*Ny+j]-grid.q[std::max(i-1,0)*Ny+j])/(2*grid.dx);
            double dqdy = (grid.q[i*Ny+std::min(j+1,Ny-1)]-grid.q[i*Ny+std::max(j-1,0)])/(2*grid.dy);
            qnext[k] = grid.q[k] - dt*(grid.u[k]*dqdx + grid.v[k]*dqdy);

            if(qnext[k] > q_sat(Tnext[k])){
                double excess = qnext[k]-q_sat(Tnext[k]);
                grid.R[k] += excess;
                qnext[k] = q_sat(Tnext[k]);
            }
        }
    }

    std::copy(Tnext.begin()+start_row*Ny,Tnext.begin()+end_row*Ny,grid.T.begin()+start_row*Ny);
    std::copy(qnext.begin()+start_row*Ny,qnext.begin()+end_row*Ny,grid.q.begin()+start_row*Ny);
}

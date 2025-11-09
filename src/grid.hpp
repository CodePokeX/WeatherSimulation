#pragma once
#include <vector>

struct Grid {
    int Nx, Ny;
    double dx, dy;
    std::vector<double> T, q, R, u, v;

    Grid(int nx, int ny, double dx_, double dy_)
        : Nx(nx), Ny(ny), dx(dx_), dy(dy_) {
        T.assign(Nx * Ny, 300.0);
        q.assign(Nx * Ny, 0.01);
        R.assign(Nx * Ny, 0.0);
        u.assign(Nx * Ny, 1.0);
        v.assign(Nx * Ny, 0.5);
    }

    inline int idx(int i, int j) const { return i * Ny + j; }
};

#pragma once
#include "grid.hpp"
#include <vector>
#include <algorithm>
#include <cmath>
#include <limits>
#include <iostream>

// simple saturation function (adjust baseline if needed)
inline double q_sat(double T){ return 0.01 + 0.0002*(T - 273.15); }

// Update a block of rows [local_start, local_end) using per-thread working buffers.
// Tpriv and qpriv must be pre-sized to (local_end - local_start) * Ny.
inline void update_weather_segment(Grid &grid,
                                   int local_start, int local_end,
                                   double dt,
                                   std::vector<double> &Tpriv,
                                   std::vector<double> &qpriv)
{
    const int Nx = grid.Nx;
    const int Ny = grid.Ny;
    const double dx = grid.dx;
    const double dy = grid.dy;
    const double kappa = 0.1;

    // local block height
    int h = local_end - local_start;
    if (h <= 0) return;

    // ensure priv buffers are correct size
    size_t needed = (size_t)h * (size_t)Ny;
    if (Tpriv.size() != needed) Tpriv.assign(needed, 0.0);
    if (qpriv.size() != needed) qpriv.assign(needed, 0.0);

    // copy current values into priv buffers (only block)
    for (int ii = 0; ii < h; ++ii){
        int i = local_start + ii;
        int base = i * Ny;
        size_t off = (size_t)ii * (size_t)Ny;
        for (int j = 0; j < Ny; ++j){
            size_t idx = off + j;
            Tpriv[idx] = grid.T[base + j];
            qpriv[idx] = grid.q[base + j];
        }
    }

    // helper for safe finite fallback
    auto safe_finite = [](double x, double fallback)->double{
        return std::isfinite(x) ? x : fallback;
    };

    // compute updates for block
    for (int ii = 0; ii < h; ++ii){
        int i = local_start + ii;
        int base = i * Ny;
        size_t off = (size_t)ii * (size_t)Ny;

        int ip = (i + 1 < Nx) ? (i + 1) : (Nx - 1);
        int im = (i - 1 >= 0) ? (i - 1) : 0;

        for (int j = 0; j < Ny; ++j){
            int jp = (j + 1 < Ny) ? (j + 1) : (Ny - 1);
            int jm = (j - 1 >= 0) ? (j - 1) : 0;

            int k = base + j;
            size_t loc = off + j;

            double T_c = grid.T[k];
            double u_c = grid.u[k];
            double v_c = grid.v[k];
            double q_c = grid.q[k];

            // central differences (clamped neighbors)
            double dTdx = (grid.T[ip*Ny + j] - grid.T[im*Ny + j]) / (2.0 * dx);
            double dTdy = (grid.T[i*Ny + jp] - grid.T[i*Ny + jm]) / (2.0 * dy);
            double adv = -(u_c * dTdx + v_c * dTdy);

            // Laplacian scaled by dx^2
            double lap = (grid.T[ip*Ny + j] + grid.T[im*Ny + j]
                         + grid.T[i*Ny + jp] + grid.T[i*Ny + jm]
                         - 4.0 * T_c) / (dx * dx);

            double T_new = T_c + dt * (adv + kappa * lap);

            // moisture advection
            double dqdx = (grid.q[ip*Ny + j] - grid.q[im*Ny + j]) / (2.0 * dx);
            double dqdy = (grid.q[i*Ny + jp] - grid.q[i*Ny + jm]) / (2.0 * dy);
            double q_new = q_c - dt * (u_c * dqdx + v_c * dqdy);

            // numeric safety
            if (!std::isfinite(T_new)) T_new = safe_finite(T_new, T_c);
            if (!std::isfinite(q_new)) q_new = safe_finite(q_new, q_c);

            // condensation/rain
            double qsat = q_sat(T_new);
            if (q_new > qsat) {
                double excess = q_new - qsat;
                if (std::isfinite(excess) && excess > 0.0) {
                    // accumulate to grid.R (safe - different threads write disjoint k)
                    grid.R[k] += excess;
                }
                q_new = qsat;
            }

            Tpriv[loc] = T_new;
            qpriv[loc] = q_new;
        }
    }

    // copy updated block back to grid arrays (block-level copy)
    for (int ii = 0; ii < h; ++ii){
        int i = local_start + ii;
        int base = i * Ny;
        size_t off2 = (size_t)ii * (size_t)Ny;
        for (int j = 0; j < Ny; ++j){
            size_t loc = off2 + j;
            double Tv = Tpriv[loc];
            double qv = qpriv[loc];
            // clamp/fallback physical bounds before storing
            if (!std::isfinite(Tv)) Tv = 300.0;
            if (!std::isfinite(qv)) qv = 0.01;
            Tv = std::clamp(Tv, 180.0, 330.0);
            qv = std::clamp(qv, 0.0, 0.05);
            grid.T[base + j] = Tv;
            grid.q[base + j] = qv;
        }
    }
}

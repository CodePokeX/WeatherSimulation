#pragma once
#include "grid.hpp"
#include <vector>
#include <fstream>
#include <sstream>
#include <string>
#include <iostream>
#include <stdexcept>

void export_csv(const Grid &grid,const std::string &filename,const std::vector<double> &data){
    std::ofstream fout(filename);
    if(!fout.is_open()){ std::cerr<<"Cannot open "<<filename<<std::endl; return; }
    for(int i=0;i<grid.Nx;i++){
        for(int j=0;j<grid.Ny;j++){
            fout<<data[grid.idx(i,j)];
            if(j<grid.Ny-1) fout<<",";
        }
        fout<<"\n";
    }
}

std::vector<std::vector<double>> read_csv(const std::string &filename){
    std::ifstream fin(filename);
    if(!fin.is_open()) throw std::runtime_error("Cannot open CSV: "+filename);

    std::vector<std::vector<double>> data;
    std::string line;

    // --- Skip the header line ---
    std::getline(fin, line);

    while(std::getline(fin, line)){
        if(line.empty()) continue;
        std::stringstream ss(line);
        std::string token;
        std::vector<double> row;
        while(std::getline(ss, token, ',')){
            row.push_back(std::stod(token));  // convert string to double
        }
        data.push_back(row);
    }
    return data;
}

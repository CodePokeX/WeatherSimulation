#pragma once
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <iostream>
#include <iomanip>

// Read CSV with header or without. Returns vector< vector<double> >
inline std::vector<std::vector<double>> read_csv(const std::string &filename){
    std::ifstream fin(filename);
    if(!fin.is_open()) throw std::runtime_error("Cannot open CSV: "+filename);
    std::vector<std::vector<double>> data;
    std::string line;

    // If file has header line (text), skip it safely
    if(std::getline(fin, line)){
        // simple heuristic: if line contains non-numeric (letters) treat as header and skip
        bool header = false;
        for(char c: line){
            if(std::isalpha((unsigned char)c)){ header = true; break;}
        }
        if(!header){
            // first line was data -> process it
            std::stringstream ss(line);
            std::string token;
            std::vector<double> row;
            while(std::getline(ss, token, ',')){
                if(token.size()){
                    row.push_back(std::stod(token));
                }
            }
            if(!row.empty()) data.push_back(row);
        }
    }
    // now read remaining lines
    while(std::getline(fin, line)){
        if(line.empty()) continue;
        std::stringstream ss(line);
        std::string token;
        std::vector<double> row;
        while(std::getline(ss, token, ',')){
            if(token.size()){
                row.push_back(std::stod(token));
            }
        }
        if(!row.empty()) data.push_back(row);
    }
    return data;
}

inline void export_csv(const std::string &fname, const std::vector<double> &arr, int Nx, int Ny){
    std::ofstream fout(fname);
    fout<<std::fixed<<std::setprecision(6);
    for(int i=0;i<Nx;i++){
        for(int j=0;j<Ny;j++){
            fout << arr[i*Ny + j];
            if(j < Ny-1) fout << ",";
        }
        fout << "\n";
    }
    fout.close();
}

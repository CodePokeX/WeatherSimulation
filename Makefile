CXX = mpicxx
CXXFLAGS = -O3 -fopenmp -std=c++17
SRC = src/main.cpp
OUT = build/weather_sim

all:
	$(CXX) $(CXXFLAGS) $(SRC) -o $(OUT)

clean:
	rm -f $(OUT)

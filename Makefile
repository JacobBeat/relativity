CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -O2
LIBS := -lGLEW -lglfw -lGL

.PHONY: all clean

all: main

main: main.o shader.o 4vec.o
	$(CXX) main.o shader.o 4vec.o -o main $(LIBS)

main.o: main.cpp 4vec.hpp camera.hpp shader.hpp
	$(CXX) $(CXXFLAGS) -c main.cpp -o main.o

shader.o: shader.cpp shader.hpp
	$(CXX) $(CXXFLAGS) -c shader.cpp -o shader.o

4vec.o: 4vec.cpp 4vec.hpp
	$(CXX) $(CXXFLAGS) -c 4vec.cpp -o 4vec.o

clean:
	rm -f main main.o shader.o 4vec.o 3vec.o

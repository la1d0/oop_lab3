CXX = g++
CXXFLAGS = -std=c++20 -Ifuncs/headers -Wall -Wextra -g
SOURCES = $(wildcard funcs/*.cpp)
HEADERS = $(wildcard funcs/headers/*.h)

all: game

game: main.cpp $(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) main.cpp $(SOURCES) -o game

clean:
	rm -rf build game save.txt

.PHONY: all clean
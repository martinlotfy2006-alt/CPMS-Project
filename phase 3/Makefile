# Optional: build from a terminal with "make" (Code::Blocks users can ignore this and open CPMS.cbp)
CXX ?= g++
CXXFLAGS = -std=c++17 -Wall -IIntegration -IPerson1 -IPerson2/include -IPerson3 -IPerson4 -IPerson5
SRC = main.cpp Integration/App.cpp $(wildcard Person1/*.cpp) $(wildcard Person2/src/*.cpp) $(wildcard Person3/*.cpp)
cpms: $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o cpms

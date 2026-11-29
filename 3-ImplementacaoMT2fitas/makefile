CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra
TARGET = simulador
SRCS = fita.cpp main.cpp

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET)

run: $(TARGET)
	./$(TARGET)


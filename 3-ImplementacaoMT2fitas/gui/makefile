CXX = g++
CXXFLAGS = -std=c++20 -Wall -Wextra -fPIC $(shell pkg-config --cflags Qt6Widgets)
LIBS = $(shell pkg-config --libs Qt6Widgets)
TARGET = simulador_gui
SRCS = main_gui.cpp parser.cpp ../fita.cpp

all:
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LIBS)

clean:
	rm -f $(TARGET) $(TARGET).exe

run: all
	./$(TARGET)

.PHONY: all clean run

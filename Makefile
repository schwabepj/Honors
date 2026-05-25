CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic
TARGET = honors
SOURCES = main.cpp parser.cpp

$(TARGET): $(SOURCES) parser.h
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

.PHONY: clean
clean:
	rm -f $(TARGET)

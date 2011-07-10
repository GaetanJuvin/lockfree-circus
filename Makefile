# ©2011-2015 Gaetan Juvin

CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2 -pthread  # Changed from -O3 to -O2 for benchmarks
TARGET = test_circus_queue
SOURCE = test_circus_queue.cpp

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCE)

clean:
	rm -f $(TARGET)

test: $(TARGET)
	./$(TARGET)

.PHONY: all clean test

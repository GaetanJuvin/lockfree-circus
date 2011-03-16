CXX = g++
CXXFLAGS = -std=c++11 -Wall -Wextra -O2 -pthread
LDFLAGS = -pthread
TARGET = benchmarks
SOURCE = benchmarks.cpp

all: $(TARGET)

$(TARGET): $(SOURCE)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SOURCE) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET) > benchmarks.log 2>&1

extract: run
	python extract_graph_data.py benchmarks.log

clean:
	rm -f $(TARGET) benchmarks.log *.csv

.PHONY: all run extract clean

CXX = c++
CXXFLAGS = -std=c++17 -O0 -Wall -Wextra

OPENCV_CFLAGS := $(shell pkg-config --cflags opencv4)
OPENCV_LIBS   := $(shell pkg-config --libs opencv4)

lab4: lab4.cpp
	$(CXX) $(CXXFLAGS) $(OPENCV_CFLAGS) $^ -o $@ $(OPENCV_LIBS)

clean:
	rm -f lab4

.PHONY: clean

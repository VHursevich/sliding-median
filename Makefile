CXXFLAGS = -Wall -Wextra -pedantic -std=c++17 -O2

sliding-median: filter.cpp gate.hpp histogram.hpp
	$(CXX) $(CXXFLAGS) filter.cpp -o $@

check: test.cpp median.hpp
	$(CXX) $(CXXFLAGS) test.cpp -o $@

.PHONY: test demo
test: check sliding-median
	./check
	python3 test_gate.py

demo: sliding-median
	./sliding-median < pump.csv

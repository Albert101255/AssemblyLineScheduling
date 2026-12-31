CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Wshadow -Iinclude
TARGET := assembly_scheduler
TEST_TARGET := test_runner

CORE_SRCS := src/Order.cpp \
             src/ArrayQueue.cpp \
             src/LinkedQueue.cpp \
             src/Scheduler.cpp \
             src/CSVHandler.cpp \
             src/Benchmark.cpp

MAIN_SRC := src/main.cpp
TEST_SRC := tests/test_runner.cpp

.PHONY: all clean test benchmark plot run

all: $(TARGET)

$(TARGET): $(CORE_SRCS) $(MAIN_SRC)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(TEST_TARGET): $(CORE_SRCS) $(TEST_SRC)
	$(CXX) $(CXXFLAGS) -o $@ $^

test: $(TEST_TARGET)
	./$(TEST_TARGET)

benchmark: $(TARGET)
	mkdir -p reports
	./$(TARGET) --benchmark

plot: reports/benchmark_results.csv
	python3 scripts/plot_benchmark.py

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(TEST_TARGET)

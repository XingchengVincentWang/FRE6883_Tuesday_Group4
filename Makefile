CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS = -Isrc/part1 -Isrc/part2 -Isrc/part3 -Isrc/part4 -isystem third_party/onnxruntime/include
CPPFLAGS += -DSECTOR_FILE='"data/holdings/iShares-Russell-3000-ETF_fund.csv"'
LIBS = -lcurl -Lthird_party/onnxruntime/lib -lonnxruntime -Wl,-rpath,'$$ORIGIN/third_party/onnxruntime/lib'

PART1 = $(wildcard src/part1/*.cpp)
PART2 = $(wildcard src/part2/*.cpp)
PART3 = $(wildcard src/part3/*.cpp)
PART4 = $(wildcard src/part4/*.cpp)
HEADERS = $(wildcard src/part1/*.h src/part2/*.h src/part3/*.h src/part4/*.h)

.PHONY: all setup clean TestMenuSmoke submission-check submission
all: FinalProject

FinalProject: $(PART1) $(PART2) $(PART3) $(PART4) $(HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) $(PART1) $(PART2) $(PART3) $(PART4) $(LIBS) -o $@

TestMarket: tests/part2/TestMarket.cpp $(PART2) src/part1/Stock.cpp $(HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) tests/part2/TestMarket.cpp $(PART2) src/part1/Stock.cpp $(LIBS) -o $@

Part1Demo: tests/part1/Part1Demo.cpp $(PART1) $(HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) tests/part1/Part1Demo.cpp $(PART1) -o $@

TestCalculations: tests/part3/test_calculations.cpp $(PART3) $(HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) tests/part3/test_calculations.cpp $(PART3) -o $@

TestBootstrap: tests/part3/test_bootstrap.cpp $(PART3) $(HEADERS) Makefile
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) tests/part3/test_bootstrap.cpp $(PART3) -o $@

TestMenuSmoke: FinalProject tests/part4/test_menu_smoke.sh
	bash tests/part4/test_menu_smoke.sh

submission-check:
	python3 tools/package_submission.py --check

submission:
	python3 tools/package_submission.py

setup:
	bash setup_onnxruntime.sh third_party/onnxruntime

clean:
	$(RM) FinalProject TestMarket Part1Demo TestCalculations TestBootstrap *.o test_token.txt

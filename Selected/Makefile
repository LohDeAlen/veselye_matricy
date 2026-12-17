CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
SOURCES = demo.cpp selected.cpp ../postroenie.cpp ../dialog.cpp ../konsol.cpp ../matrichka.cpp ../prosmotr.cpp ../lu.cpp

selected: $(SOURCES) ../matrichka.h ../dialog.h ../konsol.h ../lu.h
	$(CXX) $(CXXFLAGS) -std=c++17 $(SOURCES) -o $@

check: check.cpp selected.cpp ../matrichka.h
	$(CXX) $(CXXFLAGS) -std=c++17 check.cpp selected.cpp -o $@
	./check
.PHONY: check

CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic

SOURCES := main.cpp dialog.cpp konsol.cpp matrichka.cpp postroenie.cpp prosmotr.cpp
HEADERS := dialog.h konsol.h matrichka.h

.PHONY: all clean
all: matrix

matrix: $(SOURCES) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 $(LDFLAGS) $(SOURCES) $(LDLIBS) -o $@

clean:
	$(RM) matrix

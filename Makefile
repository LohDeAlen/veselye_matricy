# выбираем компилятор и предупреждения для сборки
CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic

# если поменяется исходник или заголовок, пересобираем программу
SOURCES := main.cpp dialog.cpp konsol.cpp matrichka.cpp postroenie.cpp prosmotr.cpp
HEADERS := dialog.h konsol.h matrichka.h

.PHONY: all clean
all: matrix

matrix: $(SOURCES) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 $(LDFLAGS) $(SOURCES) $(LDLIBS) -o $@

# команда make clean убирает собранный файл
clean:
	$(RM) matrix

# компилятор и предупреждения для сборки
CXX ?= g++
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic

# при изменении любого из этих файлов нужна новая сборка
SOURCES := main.cpp dialog.cpp konsol.cpp matrichka.cpp postroenie.cpp operacii.cpp lu.cpp prosmotr.cpp zapis.cpp
HEADERS := dialog.h konsol.h matrichka.h lu.h

# цели all и clean срабатывают даже при одноимённых файлах
.PHONY: all clean
all: matrix

# компилятор собирает все исходники в одну программу на c++17
matrix: $(SOURCES) $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 $(LDFLAGS) $(SOURCES) $(LDLIBS) -o $@

# команда make clean убирает собранный файл
clean:
	$(RM) matrix

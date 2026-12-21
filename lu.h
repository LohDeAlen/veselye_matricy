#ifndef LU_H
#define LU_H

#include "matrichka.h"  // матрица, её записи и коды ошибок
#include <chrono>  // отметка старта для ограничения времени расчёта
#include <vector>  // массивы с разной длиной для разреженных столбцов и рабочих данных

// временные данные ф5. в самих слотах их нет
struct ElementLU
{
    int nomer;
    double x;
};

// у нижнего треугольника на диагонали единицы. тут только диагональ верхнего
struct StolbecLU
{
    double diagonal = 0;
    std::vector<ElementLU> niz;
    std::vector<ElementLU> verh;
};

// одно разложение на много запросов строк обратной
struct Razlozhenie
{
    std::vector<StolbecLU> stolbcy;
    // nomer даёт новый номер по старому а porjadok наоборот
    std::vector<int> nomer;
    std::vector<int> porjadok;
    // rab — рабочий столбец. metka отличает его строки от следов прошлого шага
    std::vector<double> rab;
    std::vector<int> metka;
    std::vector<int> ostalos;
    std::chrono::steady_clock::time_point start;
    // проверка клавиатуры только для ф5. у просмотра и записи свои команды
    bool otmena = false;
    std::chrono::steady_clock::time_point opros{};
};

// из lu.cpp — разложение и решение для одной строки
void razlozhitLU(const Matrichka& m, Razlozhenie& lu);
void strokaObratnoi(Razlozhenie& lu, int i, std::vector<Zapisulka>& stroka);

// эта версия просмотра из prosmotr.cpp умеет работать с готовым разложением
void pokazhiKrasotu(const Matrichka& m, const Okoshko& okno, Razlozhenie& lu);

// из lu.cpp — текст ошибки по её коду
Verdikt oshibkaLU(Nastroenie kod);

#endif

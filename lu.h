#ifndef LU_H
#define LU_H

#include "matrichka.h"
#include <chrono>
#include <vector>

// временные данные для решения систем, в слотах их нет
struct ElementLU
{
    int nomer;
    double x;
};

struct StolbecLU
{
    double diagonal = 0;
    std::vector<ElementLU> niz;
    std::vector<ElementLU> verh;
};

struct Razlozhenie
{
    std::vector<StolbecLU> stolbcy;
    // nomer переводит исходный номер строки в новый, porjadok делает обратное
    std::vector<int> nomer;
    std::vector<int> porjadok;
    std::vector<double> rab;
    std::vector<int> metka;
    std::vector<int> ostalos;
    std::chrono::steady_clock::time_point start;
};

void razlozhitLU(const Matrichka& m, Razlozhenie& lu);
void strokaObratnoi(Razlozhenie& lu, int i, std::vector<Zapisulka>& stroka);
void pokazhiKrasotu(const Matrichka& m, const Okoshko& okno, Razlozhenie& lu);
Verdikt oshibkaLU(Nastroenie kod);

#endif

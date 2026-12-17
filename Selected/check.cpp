#include "../matrichka.h"  // записи для тестовой матрицы
#include <cmath>  // отклонение по модулю через fabs
#include <iostream>  // результат проверки

using namespace std;

// расчёт из selected.cpp
void vyborochno(const Matrichka& m, double otvet[][Okoshko::MAX_STOLBCOV]);

// у единичной плюс матрица из единиц обратная известна по формуле
// строки вдобавок переставлены по кругу на три места
static bool proverka(int n)
{
    Zapisulka* z = new Zapisulka[n * n];
    Matrichka m = {n, n, 0, n * n, Obychnaya, z};
    // от нулевой строки до последней включая неполный блок
    for (int i = 0; i < n; i++)
    {
        // на всей ширине единицы и одна двойка со сдвигом
        for (int j = 0; j < n; j++)
        {
            float x = 1;
            if ((i + 3) % n == j)
                x = 2;
            z[m.skolko++] = {i + 1, j + 1, x};
        }
    }
    double otvet[10][8] = {};
    try
    {
        vyborochno(m, otvet);
    }
    catch (...)
    {
        delete[] z;
        return false;
    }
    delete[] z;
    // все десять строк от начала окна до конца
    for (int i = 0; i < 10; i++)
    {
        // от первого столбца до восьмого. ошибка даже в одной ячейке это провал
        for (int j = 0; j < 8; j++)
        {
            double x = -1.0 / (n + 1);
            if (i == (j + 3) % n)
                x++;
            if (fabs(otvet[i][j] - x) > 1e-10)
                return false;
        }
    }
    return true;
}

// дополнительно у нулевой матрицы обратной быть не должно
int main()
{
    if (!proverka(10) || !proverka(59) || !proverka(251))
        return 1;
    Matrichka m = {10, 10, 0, 0, Obychnaya, nullptr};
    double otvet[10][8] = {};
    try
    {
        vyborochno(m, otvet);
    }
    catch (Nastroenie kod)
    {
        if (kod == Vyrozhdena)
        {
            cout << "OK\n";
            return 0;
        }
    }
    return 1;
}

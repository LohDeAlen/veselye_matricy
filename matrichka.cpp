#include "matrichka.h"  // устройство матрицы и общий предел числа записей

// для ф1–ф3 годится меньший из двух пределов. десятая часть ячеек или 200 млн
int limitZapisei(int strok, int stolbcov)
{
    // при 100000 на 100000 уже 10 миллиардов ячеек. отсюда 1LL до умножения
    long long vsego = 1LL * strok * stolbcov;
    long long limit = vsego / 10;

    if (limit > MAX_ZAPISEI)
        return MAX_ZAPISEI;

    return static_cast<int>(limit);
}

// после delete[] в описании матрицы не должно остаться старого адреса
void otpuskaemNaVolyu(Matrichka& m)
{
    delete[] m.zapisulki;
    m = {};
}

// переезд без копии массива. если адреса совпали то переезжать некуда
void pereezzhaem(Matrichka& otkuda, Matrichka& kuda)
{
    if (&otkuda == &kuda)
        return;

    // очистка старого содержимого через otpuskaemNaVolyu отсюда же
    otpuskaemNaVolyu(kuda);

    // у массива один хозяин. иначе на выходе два delete[] на один адрес
    kuda = otkuda;
    otkuda = {};
}

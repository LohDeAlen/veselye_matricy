#include "matrichka.h"

int limitZapisei(int strok, int stolbcov)
{
    // в самой большой матрице 10 миллиардов ячеек
    long long vsego = 1LL * strok * stolbcov;
    long long limit = vsego / 10;

    if (limit > MAX_ZAPISEI)
        return MAX_ZAPISEI;

    return static_cast<int>(limit);
}

void otpuskaemNaVolyu(Matrichka& m)
{
    delete[] m.zapisulki;
    m = {};
}

void pereezzhaem(Matrichka& otkuda, Matrichka& kuda)
{
    if (&otkuda == &kuda)
        return;

    otpuskaemNaVolyu(kuda);

    // передаем указатель и убираем его из старой матрицы
    kuda = otkuda;
    otkuda = {};
}

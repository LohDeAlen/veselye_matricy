#include "matrichka.h"
#include <algorithm>

using namespace std;

int limitZapisei(int strok, int stolbcov)
{
    return min(1LL * MAX_ZAPISEI, 1LL * strok * stolbcov / 10);
}

void otpuskaemNaVolyu(Matrichka& m)
{
    delete[] m.zapisulki;
    m = {};
}

// Передача массива другому дескриптору без копирования записей.
void pereezzhaem(Matrichka& otkuda, Matrichka& kuda)
{
    if (&otkuda != &kuda)
    {
        otpuskaemNaVolyu(kuda);
        kuda = otkuda;
        otkuda = {};
    }
}

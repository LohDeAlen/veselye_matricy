#include "matrichka.h"
#include <algorithm>

using namespace std;

// берём меньший предел из 10 процентов от всех ячеек и 10 миллионов записей
int limitZapisei(int strok, int stolbcov)
{
    return min(1LL * MAX_ZAPISEI, 1LL * strok * stolbcov / 10);
}

// освобождаем массив записей и сбрасываем поля матрицы
void otpuskaemNaVolyu(Matrichka& m)
{
    delete[] m.zapisulki;
    m = {};
}

// отдаём уже готовый массив новой матрице, копируем только поля дескриптора
void pereezzhaem(Matrichka& otkuda, Matrichka& kuda)
{
    if (&otkuda != &kuda)
    {
        otpuskaemNaVolyu(kuda);
        kuda = otkuda;
        otkuda = {};
    }
}

#include "matrichka.h" // тип матрицы и общий предел числа записей
#include <algorithm>  // min выбирает более строгий лимит

using namespace std;

// берём меньший предел из 10 процентов от всех ячеек и 10 миллионов записей
int limitZapisei(int strok, int stolbcov)
{
    // считаем в long long, потому что произведение размеров может превысить int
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
    // если это одна и та же матрица, оставляем её как есть
    if (&otkuda != &kuda)
    {
        // освобождаем прежний массив получателя перед переносом нового
        otpuskaemNaVolyu(kuda);
        kuda = otkuda;
        otkuda = {};
    }
}

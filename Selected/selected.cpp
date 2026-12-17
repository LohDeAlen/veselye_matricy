#include "../matrichka.h"  // матрица и готовые функции генерации и вывода
#include <algorithm>  // swap_ranges для перестановки строк и min для края блока
#include <chrono>  // ограничение времени обращения
#include <cmath>  // fabs для главного элемента и isfinite для проверки ответа
#include <limits>  // точность double и граница float
#include <new>  // bad_alloc если массив не влез в память

using namespace std;

const int vysota = Okoshko::MAX_STROK;
const int shirina = Okoshko::MAX_STOLBCOV;
const int blok = 48;
using Chasy = chrono::steady_clock;

// слева неизвестные с 11-й по последнюю. справа те десять что нужны на экране
// после них ещё восемь столбцов единичной матрицы для правых частей
static void zapolnit(const Matrichka& m, double* a, int shag)
{
    int n = m.strok;
    // от первой записи до последней. в пустых местах уже нули после new
    for (int t = 0; t < m.skolko; t++)
    {
        const Zapisulka& z = m.zapisulki[t];
        int j = z.stolbec - 1 - vysota;
        if (j < 0)
            j += n;
        a[1LL * (z.stroka - 1) * shag + j] = z.znachenie;
    }

    // от нуля до семи. каждая единица отвечает за свой столбец обратной
    for (int i = 0; i < shirina; i++)
        a[1LL * i * shag + n + i] = 1;
}

// один и тот же кусок строки нужен много раз. так у него есть шанс пожить в кеше
static void vychest(double* stroka, const double* vedushaya, double koef, int ot, int doKuda)
{
    if (koef == 0)
        return;
    // от первой нужной позиции до правой границы без неё
    for (int j = ot; j < doKuda; j++)
        stroka[j] -= koef * vedushaya[j];
}

// прямой ход внутри полосы столбцов. ниже диагонали пока нужны коэффициенты исключения
static void polosa(double* a, int n, int shag, int l, int r)
{
    // от левого края полосы до r - 1. без главного элемента дальше нельзя
    for (int k = l; k < r; k++)
    {
        double* v = a + 1LL * k * shag;
        double* gl = v;
        // от следующей строки до низа. годится любая строка даже за границей блока
        for (int i = k + 1; i < n; i++)
        {
            double* s = a + 1LL * i * shag;
            if (fabs(s[k]) > fabs(gl[k]))
                gl = s;
        }
        if (!isfinite(gl[k]) || fabs(gl[k]) <= numeric_limits<double>::epsilon() * n)
            throw Vyrozhdena;
        if (gl != v)
            swap_ranges(v, v + shag, gl);

        // все строки под ведущей до последней. пока только столбцы этой полосы
        for (int i = k + 1; i < n; i++)
        {
            double* s = a + 1LL * i * shag;
            s[k] /= v[k];
            vychest(s, v, s[k], k + 1, r);
        }
    }
}

// справа от полосы тот же прямой ход но уже кусками по 192 числа
static void obnovit(double* a, int n, int shag, int l, int r)
{
    // от первой ведущей строки блока до последней внутри него
    for (int i = l; i < r; i++)
    {
        double* s = a + 1LL * i * shag;
        // только предыдущие ведущие строки этой полосы до i - 1
        for (int k = l; k < i; k++)
            vychest(s, a + 1LL * k * shag, s[k], r, shag);
    }

    // от правого края полосы до конца всех восьми правых частей
    for (int j = r; j < shag; j += 192)
    {
        int kon = min(j + 192, shag);
        // от первой строки под блоком до низа матрицы
        for (int i = r; i < n; i++)
        {
            double* s = a + 1LL * i * shag;
            // вклад всех ведущих строк от l до r - 1 в этот кусок
            for (int k = l; k < r; k++)
                vychest(s, a + 1LL * k * shag, s[k], j, kon);
        }
    }
}

// после исключения остальных неизвестных внизу дополнение шура и восемь правых частей
// на выходе только верхний левый угол обратной. остальные строки нам тут ни к чему
void vyborochno(const Matrichka& m, double otvet[][shirina])
{
    int n = m.strok;
    if (n < vysota || n > MAX_RAZMER || n != m.stolbcov || m.vid != Obychnaya)
        throw RazmeryNeTe;
    int shag = n + shirina;
    int granica = n - vysota;
    Chasy::time_point start = Chasy::now();
    double* a = new double[1LL * n * shag]();
    try
    {
        zapolnit(m, a, shag);
        // от первой полосы до последней. отдельная полоса на нужные десять неизвестных
        for (int l = 0; l < n; )
        {
            int r = min(l + blok, n);
            if (l < granica)
                r = min(r, granica);
            polosa(a, n, shag, l, r);
            obnovit(a, n, shag, l, r);
            if (Chasy::now() - start >= chrono::minutes(5))
                throw Zasidelis;
            l = r;
        }

        // обратный ход с самого низа ровно до границы окна. выше уже не надо
        for (int i = n - 1; i >= granica; i--)
        {
            const double* s = a + 1LL * i * shag;
            // от первой правой части до восьмой включительно
            for (int j = 0; j < shirina; j++)
            {
                double x = s[n + j];
                // от соседней неизвестной справа до последней. все они уже известны
                for (int k = i + 1; k < n; k++)
                    x -= s[k] * otvet[k - granica][j];
                x /= s[i];
                if (!isfinite(x) || fabs(x) > numeric_limits<float>::max())
                    throw Perepolnenie;
                otvet[i - granica][j] = x;
            }
        }
    }
    catch (...)
    {
        delete[] a;
        throw;
    }
    delete[] a;
}

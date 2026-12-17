#include "matrichka.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <new>

using namespace std;

Verdikt proveritOperandy(const Matrichka& x, const Matrichka& y, Fokus fokus)
{
    if (x.strok == 0 || y.strok == 0)
        return {PolkaPusta, 0, "Сначала заполните оба слота."};
    if (x.vid != Obychnaya || y.vid != Obychnaya)
        return {NuzhnaObychnaya, 0, "Для операции нужны обычные матрицы."};

    if (fokus == Umnozhit)
    {
        if (x.stolbcov != y.strok)
            return {RazmeryNeTe, 0, "Число столбцов X должно совпадать с числом строк Y."};
    }
    else if (fokus == Plyus || fokus == Minus)
    {
        if (x.strok != y.strok || x.stolbcov != y.stolbcov)
            return {RazmeryNeTe, 0, "Для сложения и вычитания размеры должны совпадать."};
    }
    else
        return {ChushVvel, 0, "Неизвестная операция."};

    return {Otlichno, 0, ""};
}

// записи строки i лежат от nach[i] до nach[i + 1] без правой границы
static void nachalaStrok(const Matrichka& y, long long* nach)
{
    long long pos = 0;
    for (int i = 1; i <= y.strok; i++)
    {
        nach[i] = pos;
        while (pos < y.skolko && y.zapisulki[pos].stroka == i)
            pos++;
    }
    nach[y.strok + 1] = pos;
}

long long skolkoUmnozhenii(const Matrichka& x, const Matrichka& y)
{
    if (x.stolbcov != y.strok || x.skolko == 0 || y.skolko == 0)
        return 0;

    long long* nach = new long long[y.strok + 2];
    nachalaStrok(y, nach);

    // каждому x[i,k] соответствует целая строка k второй матрицы
    long long kol = 0;
    for (long long i = 0; i < x.skolko; i++)
    {
        int k = x.zapisulki[i].stolbec;
        kol += nach[k + 1] - nach[k];
    }
    delete[] nach;
    return kol;
}

static void proveritVremya(chrono::steady_clock::time_point start)
{
    if (chrono::steady_clock::now() - start >= chrono::minutes(5))
        throw Zasidelis;
}

// добавляем только окончательное значение элемента
static void dopisat(Matrichka& m, int i, int j, double x)
{
    if (!isfinite(x) || fabs(x) > numeric_limits<float>::max())
        throw Perepolnenie;

    float a = static_cast<float>(x);
    if (fabs(a) < EPS)
        return;
    // при подсчете запоминаем только число ненулевых элементов
    if (m.zapisulki == nullptr)
    {
        m.skolko++;
        return;
    }
    if (m.skolko >= m.vmestimost)
        throw NeVlezaet;

    long long pos = m.skolko;
    m.zapisulki[pos].stroka = i;
    m.zapisulki[pos].stolbec = j;
    m.zapisulki[pos].znachenie = a;
    m.skolko++;
}

static void slozhitIliVychest(const Matrichka& x, const Matrichka& y, Fokus fokus,
                             Matrichka& m, chrono::steady_clock::time_point start)
{
    long long i = 0, j = 0;
    long long shag = 0;
    int znak = 1;
    if (fokus == Minus)
        znak = -1;

    // идем по двум массивам, совпавшие координаты обрабатываем вместе
    while (i < x.skolko || j < y.skolko)
    {
        if (shag % 4096 == 0)
            proveritVremya(start);
        shag++;

        if (j == y.skolko || (i < x.skolko && ranshe(x.zapisulki[i], y.zapisulki[j])))
        {
            const Zapisulka& a = x.zapisulki[i];
            dopisat(m, a.stroka, a.stolbec, a.znachenie);
            i++;
        }
        else if (i == x.skolko || ranshe(y.zapisulki[j], x.zapisulki[i]))
        {
            const Zapisulka& b = y.zapisulki[j];
            dopisat(m, b.stroka, b.stolbec, znak * b.znachenie);
            j++;
        }
        else
        {
            const Zapisulka& a = x.zapisulki[i];
            const Zapisulka& b = y.zapisulki[j];
            double sum = a.znachenie;
            sum += znak * b.znachenie;
            dopisat(m, a.stroka, a.stolbec, sum);
            i++;
            j++;
        }
    }
}

static void umnozhitStroki(const Matrichka& x, const Matrichka& y, Matrichka& m,
                           chrono::steady_clock::time_point start)
{
    long long* nach = nullptr;
    int* stolbcy = nullptr;
    int* metka = nullptr;
    double* sum = nullptr;

    try
    {
        nach = new long long[y.strok + 2];
        nachalaStrok(y, nach);
        stolbcy = new int[y.stolbcov];
        metka = new int[y.stolbcov + 1]();
        sum = new double[y.stolbcov + 1]();

        long long pos = 0;
        while (pos < x.skolko)
        {
            proveritVremya(start);
            int i = x.zapisulki[pos].stroka;
            int kol = 0;

            // умножаем x[i,k] только на ненулевые y[k,j]
            while (pos < x.skolko && x.zapisulki[pos].stroka == i)
            {
                int k = x.zapisulki[pos].stolbec;
                double a = x.zapisulki[pos].znachenie;
                for (long long t = nach[k]; t < nach[k + 1]; t++)
                {
                    if (t % 4096 == 0)
                        proveritVremya(start);

                    int j = y.zapisulki[t].stolbec;
                    // метка хранит номер строки, даже если сумма стала нулем
                    if (metka[j] != i)
                    {
                        metka[j] = i;
                        sum[j] = 0;
                        stolbcy[kol] = j;
                        kol++;
                    }
                    sum[j] += a * y.zapisulki[t].znachenie;
                }
                pos++;
            }

            // перебираем только те столбцы, где были произведения
            sort(stolbcy, stolbcy + kol);
            for (int t = 0; t < kol; t++)
            {
                int j = stolbcy[t];
                dopisat(m, i, j, sum[j]);
            }
        }
    }
    catch (...)
    {
        delete[] nach;
        delete[] stolbcy;
        delete[] metka;
        delete[] sum;
        throw;
    }

    delete[] nach;
    delete[] stolbcy;
    delete[] metka;
    delete[] sum;
}

Verdikt kolduemArifmetiku(const Matrichka& x, const Matrichka& y, Fokus fokus, Matrichka& r)
{
    Verdikt v = proveritOperandy(x, y, fokus);
    if (v.nastroenie != Otlichno)
        return v;

    // r может быть одним из операндов
    Matrichka temp = {};
    temp.strok = x.strok;
    temp.stolbcov = y.stolbcov;
    temp.vid = Obychnaya;

    try
    {
        chrono::steady_clock::time_point start = chrono::steady_clock::now();
        long long granica = x.skolko + y.skolko;
        if (fokus == Umnozhit)
            granica = skolkoUmnozhenii(x, y);

        long long vsego = 1LL * temp.strok * temp.stolbcov;
        if (granica > vsego)
            granica = vsego;

        // для небольших задач сразу хватает верхней оценки
        if (granica <= 1000000)
        {
            temp.vmestimost = granica;
            temp.zapisulki = vydelitZapisi(granica);
        }

        // для большого результата сначала считаем k, затем выделяем ровно k мест
        for (int prohod = 1; prohod <= 2 && granica > 0; prohod++)
        {
            if (fokus == Umnozhit)
                umnozhitStroki(x, y, temp, start);
            else
                slozhitIliVychest(x, y, fokus, temp, start);

            proveritVremya(start);
            if (temp.zapisulki != nullptr || temp.skolko == 0)
                break;

            temp.vmestimost = temp.skolko;
            temp.zapisulki = vydelitZapisi(temp.skolko);
            temp.skolko = 0;
        }
        if (temp.skolko == 0)
        {
            delete[] temp.zapisulki;
            temp.zapisulki = nullptr;
            temp.vmestimost = 0;
        }
        proveritVremya(start);
    }
    catch (Nastroenie kod)
    {
        otpuskaemNaVolyu(temp);
        if (kod == Perepolnenie)
            return {kod, 0, "Значение результата выходит за диапазон float."};
        if (kod == NeVlezaet)
            return {kod, 0, "Число записей превышает размер результата."};
        return {kod, 0, "Превышен лимит 5 минут."};
    }
    catch (const bad_alloc&)
    {
        otpuskaemNaVolyu(temp);
        return {PamyatKonchilas, 0, "Недостаточно памяти для результата."};
    }
    catch (...)
    {
        otpuskaemNaVolyu(temp);
        throw;
    }

    pereezzhaem(temp, r);
    return v;
}

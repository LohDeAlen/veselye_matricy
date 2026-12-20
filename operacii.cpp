#include "matrichka.h"  // матрицы, действия ф4 и ranshe для сравнения координат
#include <algorithm>  // sort для номеров столбцов готовой строки
#include <chrono>  // время от старта операции до очередной проверки
#include <cmath>  // isfinite для проверки результата и fabs для его модуля
#include <limits>  // максимальное значение float перед переходом от double
#include <new>  // bad_alloc если не хватило памяти под массивы

using namespace std;

// ф4 из main.cpp. для произведения важны внутренние размеры а для суммы оба размера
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

// начало строки i это nach[i]. конец прямо перед nach[i + 1]
static void nachalaStrok(const Matrichka& y, long long* nach)
{
    long long pos = 0;
    // от первой строки y до последней даже если в некоторых нет записей
    for (int i = 1; i <= y.strok; i++)
    {
        nach[i] = pos;

        // с текущего pos до другой строки или конца массива. у пустой строки обе границы равны
        while (pos < y.skolko && y.zapisulki[pos].stroka == i)
            pos++;
    }
    // за последней строкой тоже нужна граница
    nach[y.strok + 1] = pos;
}

// оценка для меню ф4. одно произведение на каждую пару x[i,k] и y[k,j]
long long skolkoUmnozhenii(const Matrichka& x, const Matrichka& y)
{
    if (x.stolbcov != y.strok || x.skolko == 0 || y.skolko == 0)
        return 0;

    long long* nach = new long long[y.strok + 2];
    // nachalaStrok из этого же файла даёт границы без повторного поиска
    nachalaStrok(y, nach);

    long long kol = 0;
    // от первой записи x до последней. вклад каждой это длина строки k в y
    for (long long i = 0; i < x.skolko; i++)
    {
        int k = x.zapisulki[i].stolbec;
        kol += nach[k + 1] - nach[k];
    }
    delete[] nach;
    return kol;
}

// местный таймер ф4. через пять минут выход к обработчику в kolduemArifmetiku
static void proveritVremya(chrono::steady_clock::time_point start)
{
    if (chrono::steady_clock::now() - start >= chrono::minutes(5))
        throw Zasidelis;
}

// общее место для готового элемента суммы разности и произведения
static void dopisat(Matrichka& m, int i, int j, double x)
{
    if (!isfinite(x) || fabs(x) > numeric_limits<float>::max())
        throw Perepolnenie;

    float a = static_cast<float>(x);
    // маленькие слагаемые вместе могут дать нормальное число. порог только для итога
    if (fabs(a) < EPS)
        return;
    // первый проход без массива. важны только ненулевые итоги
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


// два отсортированных массива. i указывает в x а j в y
static void slozhitIliVychest(const Matrichka& x, const Matrichka& y, Fokus fokus,
                             Matrichka& m, chrono::steady_clock::time_point start)
{
    long long i = 0, j = 0;
    long long shag = 0;
    int znak = 1;
    if (fokus == Minus)
        znak = -1;

    // с двух нулевых индексов пока хоть в одном массиве есть записи
    while (i < x.skolko || j < y.skolko)
    {
        if (shag % 4096 == 0)
            proveritVremya(start);
        shag++;

        // ranshe из matrichka.h. если эта координата только у x то у y там ноль
        if (j == y.skolko || (i < x.skolko && ranshe(x.zapisulki[i], y.zapisulki[j])))
        {
            const Zapisulka& a = x.zapisulki[i];
            dopisat(m, a.stroka, a.stolbec, a.znachenie);
            i++;
        }
        // если только у y то знак зависит от действия
        else if (i == x.skolko || ranshe(y.zapisulki[j], x.zapisulki[i]))
        {
            const Zapisulka& b = y.zapisulki[j];
            dopisat(m, b.stroka, b.stolbec, znak * b.znachenie);
            j++;
        }
        else
        {
            // одинаковое место у обоих. один итог в местную dopisat и шаг сразу в двух массивах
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

// строка результата это сумма строк y с коэффициентами из строки x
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
        // границы из местной nachalaStrok. остальные три массива на одну строку ответа
        nachalaStrok(y, nach);
        stolbcy = new int[y.stolbcov];
        metka = new int[y.stolbcov + 1]();
        sum = new double[y.stolbcov + 1]();

        long long pos = 0;
        // от pos равного нулю до конца записей x. один круг на непустую строку
        while (pos < x.skolko)
        {
            proveritVremya(start);
            int i = x.zapisulki[pos].stroka;
            int kol = 0;

            // с первой записи строки i пока номер тот же и массив x ещё не кончился
            while (pos < x.skolko && x.zapisulki[pos].stroka == i)
            {
                int k = x.zapisulki[pos].stolbec;
                double a = x.zapisulki[pos].znachenie;

                // от начала строки k в y до начала следующей без правой границы
                for (long long t = nach[k]; t < nach[k + 1]; t++)
                {
                    if (t % 4096 == 0)
                        proveritVremya(start);

                    int j = y.zapisulki[t].stolbec;
                    // метка i значит столбец уже был в этой строке даже если сумма опять ноль
                    if (metka[j] != i)
                    {
                        metka[j] = i;
                        sum[j] = 0;
                        stolbcy[kol] = j;
                        kol++;
                    }
                    // очередное слагаемое для ячейки i,j это x[i,k] на y[k,j]
                    sum[j] += a * y.zapisulki[t].znachenie;
                }
                pos++;
            }

            // sort из algorithm нужен только для столбцов где были слагаемые
            sort(stolbcy, stolbcy + kol);

            // от нуля до kol - 1 по этим столбцам. нулевые итоги отсеет dopisat
            for (int t = 0; t < kol; t++)
            {
                int j = stolbcy[t];
                dopisat(m, i, j, sum[j]);
            }
        }
    }
    // при ошибке все четыре массива больше не нужны. сама ошибка дальше в ф4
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


// вход в ф4 из main.cpp. обе ветки расчёта выше в operacii.cpp
Verdikt kolduemArifmetiku(const Matrichka& x, const Matrichka& y, Fokus fokus, Matrichka& r)
{
    Verdikt v = proveritOperandy(x, y, fokus);
    if (v.nastroenie != Otlichno)
        return v;

    // результат пока отдельно. вдруг r ещё нужен как один из исходных слотов
    Matrichka temp = {};
    temp.strok = x.strok;
    temp.stolbcov = y.stolbcov;
    temp.vid = Obychnaya;

    try
    {
        chrono::steady_clock::time_point start = chrono::steady_clock::now();
        long long granica = x.skolko + y.skolko;
        long long vremenno = 0;
        if (fokus == Umnozhit)
        {
            granica = skolkoUmnozhenii(x, y);
            // границы строк плюс столбцы метки и суммы из umnozhitStroki
            vremenno = (y.strok + 2LL) * sizeof(long long);
            vremenno += (2LL * y.stolbcov + 1) * sizeof(int);
            vremenno += (y.stolbcov + 1LL) * sizeof(double);
            if (granica > 0)
                proveritPamyat(vremenno);
        }

        long long vsego = 1LL * temp.strok * temp.stolbcov;
        if (granica > vsego)
            granica = vsego;

        // маленький результат обычно помещается сразу. если тесно тоже нужен точный подсчёт
        if (granica <= 1000000)
        {
            try
            {
                temp.zapisulki = vydelitZapisi(granica, vremenno);
                temp.vmestimost = granica;
            }
            catch (const bad_alloc&)
            {
                // например у x минус x вообще ни одной записи
                temp.vmestimost = 0;
            }
        }

        // до двух проходов при ненулевой оценке. второй только если первый дал число без массива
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
            temp.zapisulki = vydelitZapisi(temp.skolko, vremenno);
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
        // otpuskaemNaVolyu из matrichka.cpp освобождает только неудачный результат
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

    // pereezzhaem из matrichka.cpp меняет содержимое r после всех проверок
    pereezzhaem(temp, r);
    return v;
}

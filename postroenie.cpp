#include "matrichka.h"
#include "dialog.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <new>
#include <unordered_set>
#include <vector>

using namespace std;

static bool razmerVNorme(int x)
{
    return x >= 1 && x <= MAX_RAZMER;
}

static void proveritVremya(chrono::steady_clock::time_point start)
{
    chrono::steady_clock::duration proshlo = chrono::steady_clock::now() - start;
    if (proshlo >= chrono::minutes(5))
        throw Zasidelis;
}

static Verdikt zavershit(Matrichka& m, int n, int p, int k, int vmestimost, Zapisulka*& zapisi)
{
    // заменяем старую матрицу только после успешного построения
    Matrichka novaya = {};
    novaya.strok = n;
    novaya.stolbcov = p;
    novaya.skolko = k;
    novaya.vmestimost = vmestimost;
    novaya.vid = Obychnaya;
    novaya.zapisulki = zapisi;

    pereezzhaem(novaya, m);
    zapisi = nullptr;
    return {Otlichno, 0, {}};
}

// ввод с клавиатуры
Verdikt nabivaemRuchkami(Matrichka& m)
{
    Zapisulka* zapisi = nullptr;
    try
    {
        int n = celoe("Число строк: ", 1, MAX_RAZMER);
        int p = celoe("Число столбцов: ", 1, MAX_RAZMER);
        int limit = limitZapisei(n, p);
        int k = 0, vmestimost = 0, predStr = 0;
        while (k < limit && predStr < n)
        {
            int i = celoe("Строка (0 — закончить): ", 0, n);
            if (i == 0)
                break;
            if (i <= predStr)
            {
                cout << "Номер строки должен быть больше " << predStr << ".\n";
                continue;
            }
            predStr = i;
            int pred = 0;
            while (k < limit)
            {
                string otvet = vopros("Столбец и значение (0 — следующая строка): ");
                size_t pos = 0;
                int j = 0;
                bool verno = celoePole(otvet, pos, j);
                if (j != 0 && (j <= pred || j > p))
                    verno = false;
                if (!verno)
                {
                    cout << "Проверьте номер и порядок столбцов.\n";
                    continue;
                }
                if (j == 0)
                {
                    if (konecStroki(otvet, pos))
                        break;
                    cout << "Для перехода введите только 0.\n";
                    continue;
                }
                string ostatok = otvet.substr(pos);
                double x = 0;
                while (true)
                {
                    if (chislo(ostatok, x) && fabs(x) <= numeric_limits<float>::max())
                        break;
                    ostatok = vopros("Введите конечное значение выбранного элемента: ");
                }

                pred = j;
                float a = static_cast<float>(x);
                if (fabs(a) < EPS)
                    continue;
                if (k == vmestimost)
                {
                    // увеличиваем массив вдвое, пока хватает лимита
                    int razm = 2 * vmestimost;
                    if (razm == 0)
                        razm = 1;
                    if (razm > limit)
                        razm = limit;

                    Zapisulka* temp = new Zapisulka[razm];
                    for (int t = 0; t < k; t++)
                    {
                        temp[t] = zapisi[t];
                    }

                    delete[] zapisi;
                    zapisi = temp;
                    vmestimost = razm;
                }

                zapisi[k].stroka = i;
                zapisi[k].stolbec = j;
                zapisi[k].znachenie = a;
                k++;
            }
        }
        if (k == limit)
            cout << "Достигнут предел числа ненулевых элементов.\n";
        return zavershit(m, n, p, k, vmestimost, zapisi);
    }
    catch (Komanda komanda)
    {
        delete[] zapisi;
        if (komanda == Vyhod)
            throw;
        return {Peredumal, 0, "Ввод отменён."};
    }
    catch (const bad_alloc&)
    {
        delete[] zapisi;
        return {PamyatKonchilas, 0, "Недостаточно памяти для ввода."};
    }
    catch (...)
    {
        delete[] zapisi;
        throw;
    }
}

struct StrokaFaila
{
    Zapisulka zapis;
    int nomer;
};

// для одинаковых координат сохраняем порядок строк файла
static bool ransheVFaile(const StrokaFaila& a, const StrokaFaila& b)
{
    if (a.zapis.stroka != b.zapis.stroka)
        return a.zapis.stroka < b.zapis.stroka;
    if (a.zapis.stolbec != b.zapis.stolbec)
        return a.zapis.stolbec < b.zapis.stolbec;
    return a.nomer < b.nomer;
}

// загрузка матрицы
Verdikt tyanemIzFaila(const string& put, Matrichka& m)
{
    int nomer = 0;
    Zapisulka* zapisi = nullptr;
    try
    {
        chrono::steady_clock::time_point start = chrono::steady_clock::now();
        filesystem::path imya = filesystem::u8path(put);
        ifstream f(imya);
        if (!f)
            return {FailNeOtkrylsya, 0, "Не удалось открыть файл."};
        string s;
        int n = 0, p = 0, k = 0;
        vector<StrokaFaila> stroki;
        while (getline(f, s))
        {
            nomer++;
            proveritVremya(start);
            size_t nach = s.find_first_not_of(" \t\r");
            if (nach == string::npos || s[nach] == '#')
                continue;
            size_t pos = nach;

            // первая строка с данными содержит размеры и число записей
            if (n == 0)
            {
                bool verno = celoePole(s, pos, n);
                if (verno)
                    verno = razdelitel(s, pos);
                if (verno)
                    verno = celoePole(s, pos, p);

                if (verno)
                    verno = razdelitel(s, pos);
                if (verno)
                    verno = celoePole(s, pos, k);

                if (verno)
                    verno = konecStroki(s, pos);
                if (!razmerVNorme(n) || !razmerVNorme(p))
                    verno = false;
                if (!verno || k < 0)
                    return {FailKrivoi, nomer, "Ошибка заголовка n m k."};
                if (k > MAX_ZAPISEI)
                    return {NeVlezaet, nomer, "Превышен предел 10 000 000 записей."};
                long long vsego = 1LL * n * p;
                if (10LL * k > vsego)
                    return {NeRazrezhennaya, nomer, "По заголовку плотность больше 10 %."};
                stroki.reserve(k);
                continue;
            }

            if (stroki.size() == static_cast<size_t>(k))
                return {FailKrivoi, nomer, "Лишняя запись после k строк."};

            // координаты и значение
            Zapisulka z = {};
            bool verno = celoePole(s, pos, z.stroka);
            if (verno)
                verno = razdelitel(s, pos);
            if (verno)
                verno = celoePole(s, pos, z.stolbec);

            if (verno)
                verno = razdelitel(s, pos);
            if (verno)
                verno = drobnoePole(s, pos, z.znachenie);

            if (verno)
                verno = konecStroki(s, pos);
            if (z.stroka < 1 || z.stroka > n)
                verno = false;
            if (z.stolbec < 1 || z.stolbec > p)
                verno = false;
            if (!verno)
                return {FailKrivoi, nomer, "Проверьте номера и значение элемента."};

            stroki.push_back({z, nomer});
        }
        if (f.bad())
            return {FailKrivoi, nomer + 1, "Сбой чтения файла."};
        if (n == 0 || static_cast<int>(stroki.size()) != k)
            return {FailKrivoi, nomer + 1, "Файл закончился раньше ожидаемого."};

        // после сортировки повторы окажутся рядом
        sort(stroki.begin(), stroki.end(), ransheVFaile);

        if (k > 0)
            zapisi = new Zapisulka[k];
        int skolko = 0;
        for (int i = 0; i < k; i++)
        {
            const Zapisulka& z = stroki[i].zapis;
            if (i > 0 && !ranshe(stroki[i - 1].zapis, z))
            {
                delete[] zapisi;
                zapisi = nullptr;
                return {FailKrivoi, stroki[i].nomer, "Координаты элемента повторяются."};
            }
            if (fabs(z.znachenie) >= EPS)
            {
                zapisi[skolko] = z;
                skolko++;
            }
        }
        proveritVremya(start);
        return zavershit(m, n, p, skolko, k, zapisi);
    }
    catch (Nastroenie oshibka)
    {
        delete[] zapisi;
        return {oshibka, nomer, "Превышен лимит 5 минут."};
    }
    catch (const filesystem::filesystem_error&)
    {
        delete[] zapisi;
        return {FailNeOtkrylsya, 0, "Не удалось обработать имя файла."};
    }
    catch (const bad_alloc&)
    {
        delete[] zapisi;
        return {PamyatKonchilas, nomer, "Недостаточно памяти для загрузки."};
    }
    catch (...)
    {
        delete[] zapisi;
        throw;
    }
}

Verdikt skolkoGenerirovat(const Receptik& recept, int& skolko)
{
    int n = recept.strok;
    int p = recept.stolbcov;
    bool razmery = razmerVNorme(n) && razmerVNorme(p);
    if (!razmery || !isfinite(recept.plotnost) || recept.plotnost < 0)
        return {ChushVvel, 0, "Проверьте параметры генерации."};
    if (recept.plotnost > 10)
        return {NeRazrezhennaya, 0, "Плотность больше 10 %."};

    long long vsego = 1LL * n * p;
    double kol = vsego * recept.plotnost / 100;
    long long k = llround(kol);
    if (k > MAX_ZAPISEI)
        return {NeVlezaet, 0, "Слишком много записей. Введите меньший процент."};
    if (k > limitZapisei(n, p))
        return {NeRazrezhennaya,
                0,
                "После округления плотность больше 10 %. Введите меньший процент."};
    skolko = static_cast<int>(k);
    return {Otlichno, 0, ""};
}

static long long sluchainayaPoziciya(long long vsego)
{
    // одного rand может не хватить для номера ячейки
    const long long osnova = 1LL + RAND_MAX;
    long long granica = osnova;
    while (granica < vsego)
        granica *= osnova;

    // оставляем целое число полных наборов позиций
    long long ostatok = granica % vsego;
    long long limit = granica - ostatok;
    long long nomer = 0;
    do
    {
        nomer = rand();
        for (long long razryad = osnova; razryad < granica; razryad *= osnova)
        {
            nomer *= osnova;
            nomer += rand();
        }
    } while (nomer >= limit);
    return nomer % vsego;
}

static float sluchainoeZnachenie(float minimum, float maksimum)
{
    // отрезаем значения между -eps и eps
    double kon = maksimum;
    if (kon > -EPS)
        kon = -EPS;
    double nach = minimum;
    if (nach < EPS)
        nach = EPS;

    // длины отрицательной и положительной частей диапазона
    double otric = kon - minimum;
    double polozh = maksimum - nach;
    if (otric < 0)
        otric = 0;
    if (polozh < 0)
        polozh = 0;
    double len = otric + polozh;

    // подходят только крайние точки
    if (len == 0)
    {
        if (minimum > -EPS)
            return maksimum;
        if (maksimum < EPS)
            return minimum;
        if (rand() < (RAND_MAX + 1.0) / 2)
            return minimum;
        return maksimum;
    }

    double dolya = rand() / (RAND_MAX + 1.0);
    double pos = dolya * len;
    double x = 0;

    if (polozh == 0 || pos < otric)
    {
        x = minimum + pos;
        if (x > kon)
            x = kon;
    }
    else
    {
        double otstup = pos - otric;
        x = nach + otstup;
        if (x > maksimum)
            x = maksimum;
    }

    return static_cast<float>(x);
}

Verdikt kidaemKubiki(const Receptik& recept, Matrichka& m)
{
    int k = 0;
    Verdikt v = skolkoGenerirovat(recept, k);
    if (v.nastroenie != Otlichno)
        return v;

    bool verno = isfinite(recept.minimum) && isfinite(recept.maksimum);
    if (!verno || recept.minimum >= recept.maksimum)
        return {ChushVvel, 0, "Проверьте минимальное и максимальное значения."};
    if (k > 0 && recept.minimum > -EPS && recept.maksimum < EPS)
        return {ChushVvel, 0, "В диапазоне нет ненулевых значений."};

    int n = recept.strok;
    int p = recept.stolbcov;
    long long vsego = 1LL * n * p;
    Zapisulka* zapisi = nullptr;
    try
    {
        chrono::steady_clock::time_point start = chrono::steady_clock::now();
        if (k == 0)
            return zavershit(m, n, p, 0, 0, zapisi);

        static bool zapushchen = false;
        if (!zapushchen)
        {
            time_t vremya = time(nullptr);
            srand(static_cast<unsigned int>(vremya));
            zapushchen = true;
        }

        zapisi = new Zapisulka[k];
        unordered_set<long long> zanyato;
        zanyato.reserve(k);
        int i = 0;
        while (i < k)
        {
            if (i % 4096 == 0)
                proveritVremya(start);
            long long pos = sluchainayaPoziciya(vsego);
            // вставка сразу показывает, встречалась ли позиция раньше
            bool novaya = zanyato.insert(pos).second;
            if (!novaya)
                continue;

            // позиции начинаются с нуля, координаты с единицы
            int str = static_cast<int>(pos / p) + 1;
            int st = static_cast<int>(pos % p) + 1;
            zapisi[i].stroka = str;
            zapisi[i].stolbec = st;
            zapisi[i].znachenie = sluchainoeZnachenie(recept.minimum, recept.maksimum);
            i++;
        }
        if (i > 1)
            sort(zapisi, zapisi + i, ranshe);
        proveritVremya(start);
        return zavershit(m, n, p, i, i, zapisi);
    }
    catch (Nastroenie oshibka)
    {
        delete[] zapisi;
        return {oshibka, 0, "Превышен лимит 5 минут."};
    }
    catch (const bad_alloc&)
    {
        delete[] zapisi;
        return {PamyatKonchilas, 0, "Недостаточно памяти для генерации."};
    }
    catch (...)
    {
        delete[] zapisi;
        throw;
    }
}

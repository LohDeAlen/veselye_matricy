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

                    Zapisulka* temp = vydelitZapisi(razm);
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

// номер второй записи с такими координатами нужен только при ошибке
static int nomerPovtora(ifstream& f, const Zapisulka& z, chrono::steady_clock::time_point start)
{
    f.clear();
    f.seekg(0);
    string s;
    int nom = 0;
    bool zagolovok = true;
    bool byl = false;

    while (getline(f, s))
    {
        if (nom == numeric_limits<int>::max())
            return 0;
        nom++;
        if (nom % 4096 == 0)
            proveritVremya(start);
        size_t pos = s.find_first_not_of(" \t\r");
        if (pos == string::npos || s[pos] == '#')
            continue;
        if (zagolovok)
        {
            zagolovok = false;
            continue;
        }

        int i = 0, j = 0;
        if (!celoePole(s, pos, i) || !celoePole(s, pos, j))
            return 0;
        if (i == z.stroka && j == z.stolbec)
        {
            if (byl)
                return nom;
            byl = true;
        }
    }
    return 0;
}

// читаем сразу в массив будущей матрицы
static Verdikt chitatZapisi(ifstream& f, Matrichka& temp, int& nomer,
                            chrono::steady_clock::time_point start)
{
    string s;
    int n = 0, p = 0, k = 0;
    int kol = 0;
    bool poPoryadku = true;
    StrokaFaila pred = {};

    while (getline(f, s))
    {
        if (nomer >= numeric_limits<int>::max() - 1)
            return {FailKrivoi, nomer, "Слишком много строк файла."};
        nomer++;
        if (nomer % 4096 == 0 || nomer == 1)
            proveritVremya(start);
        size_t pos = s.find_first_not_of(" \t\r");
        if (pos == string::npos || s[pos] == '#')
            continue;

        if (n == 0)
        {
            long long chislo = 0;
            bool verno = celoePole(s, pos, n);
            if (verno)
                verno = razdelitel(s, pos);
            if (verno)
                verno = celoePole(s, pos, p);
            if (verno)
                verno = razdelitel(s, pos);
            if (verno)
                verno = dlinnoePole(s, pos, chislo);
            if (verno)
                verno = konecStroki(s, pos);
            if (!razmerVNorme(n) || !razmerVNorme(p))
                verno = false;
            if (!verno || chislo < 0)
                return {FailKrivoi, nomer, "Ошибка заголовка n m k."};
            if (chislo > limitZapisei(n, p))
                return {NeRazrezhennaya, nomer, "По заголовку плотность больше 10 %."};

            k = static_cast<int>(chislo);
            temp.strok = n;
            temp.stolbcov = p;
            temp.vid = Obychnaya;
            temp.vmestimost = k;
            temp.zapisulki = vydelitZapisi(k);
            continue;
        }

        if (kol == k)
            return {FailKrivoi, nomer, "Лишняя запись после k строк."};

        Zapisulka& z = temp.zapisulki[kol];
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
        if (!verno || z.stroka < 1 || z.stroka > n || z.stolbec < 1 || z.stolbec > p)
            return {FailKrivoi, nomer, "Проверьте номера и значение элемента."};

        if (poPoryadku)
        {
            StrokaFaila tek = {z, nomer};
            if (kol > 0 && ransheVFaile(tek, pred))
                poPoryadku = false;
            pred = tek;
        }
        kol++;
    }

    if (f.bad())
        return {FailKrivoi, nomer + 1, "Сбой чтения файла."};
    if (n == 0 || kol != k)
        return {FailKrivoi, nomer + 1, "Файл закончился раньше ожидаемого."};

    Zapisulka* a = temp.zapisulki;
    if (!poPoryadku)
        sort(a, a + k, ranshe);

    // сравниваем соседей до отбрасывания нулей, уплотняем тот же массив
    for (int i = 0; i < k; i++)
    {
        if (i % 65536 == 0)
            proveritVremya(start);
        if (i > 0 && !ranshe(a[i - 1], a[i]))
        {
            int nom = nomerPovtora(f, a[i], start);
            return {FailKrivoi, nom, "Координаты элемента повторяются."};
        }
        if (fabs(a[i].znachenie) >= EPS)
        {
            if (temp.skolko != i)
                a[temp.skolko] = a[i];
            temp.skolko++;
        }
    }
    proveritVremya(start);
    return {Otlichno, 0, ""};
}

Verdikt tyanemIzFaila(const string& put, Matrichka& m)
{
    int nomer = 0;
    Matrichka temp = {};
    try
    {
        chrono::steady_clock::time_point start = chrono::steady_clock::now();
        filesystem::path imya = filesystem::u8path(put);
        ifstream f(imya);
        if (!f)
            return {FailNeOtkrylsya, 0, "Не удалось открыть файл."};

        Verdikt v = chitatZapisi(f, temp, nomer, start);
        if (v.nastroenie == Otlichno)
            pereezzhaem(temp, m);
        else
            otpuskaemNaVolyu(temp);
        return v;
    }
    catch (Nastroenie oshibka)
    {
        otpuskaemNaVolyu(temp);
        return {oshibka, nomer, "Превышен лимит 5 минут."};
    }
    catch (const filesystem::filesystem_error&)
    {
        otpuskaemNaVolyu(temp);
        return {FailNeOtkrylsya, 0, "Не удалось обработать имя файла."};
    }
    catch (const bad_alloc&)
    {
        otpuskaemNaVolyu(temp);
        return {PamyatKonchilas, nomer, "Недостаточно памяти для загрузки."};
    }
    catch (...)
    {
        otpuskaemNaVolyu(temp);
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

        zapisi = vydelitZapisi(k);
        vector<int> kol(n, 0);
        vector<int> metka(p, 0);

        // сначала выбираем строки с учетом числа свободных мест в каждой
        int vybrano = 0;
        long long popytka = 0;
        while (vybrano < k)
        {
            if (popytka % 4096 == 0)
                proveritVremya(start);
            popytka++;

            long long pos = sluchainayaPoziciya(vsego);
            int i = static_cast<int>(pos / p);
            int mesto = static_cast<int>(pos % p);
            if (mesto < kol[i])
                continue;

            kol[i]++;
            vybrano++;
        }

        // метка действует только в текущей строке
        int pos = 0;
        for (int i = 0; i < n; i++)
        {
            int nach = pos;
            while (pos - nach < kol[i])
            {
                if (popytka % 4096 == 0)
                    proveritVremya(start);
                popytka++;

                int j = static_cast<int>(sluchainayaPoziciya(p));
                if (metka[j] == i + 1)
                    continue;
                metka[j] = i + 1;

                zapisi[pos].stroka = i + 1;
                zapisi[pos].stolbec = j + 1;
                zapisi[pos].znachenie = sluchainoeZnachenie(recept.minimum, recept.maksimum);
                pos++;
            }
            if (kol[i] > 1)
                sort(zapisi + nach, zapisi + pos, ranshe);
        }
        proveritVremya(start);
        return zavershit(m, n, p, k, k, zapisi);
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

#include "matrichka.h"
#include "dialog.h"
#include <algorithm>
#include <chrono>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <random>
#include <sstream>
#include <unordered_set>
#include <vector>

using namespace std;

static bool razmerVNorme(int x)
{
    return x >= 1 && x <= MAX_RAZMER;
}

static void proveritVremya(chrono::steady_clock::time_point start)
{
    if (chrono::steady_clock::now() - start >= chrono::minutes(5))
        throw Zasidelis;
}

// Пока ввод не завершен, памятью владеет временный указатель.
static Verdikt zavershit(Matrichka& m, int n, int p, int k, int vmestimost,
                         unique_ptr<Zapisulka[]>& zapisi)
{
    Matrichka novaya = {n, p, k, vmestimost, Obychnaya, zapisi.release()};
    pereezzhaem(novaya, m);
    return {Otlichno, 0, ""};
}

Verdikt nabivaemRuchkami(Matrichka& m)
{
    try
    {
        int n = celoe("Число строк: ", 1, MAX_RAZMER);
        int p = celoe("Число столбцов: ", 1, MAX_RAZMER);
        int limit = limitZapisei(n, p);
        int k = 0, vmestimost = 0, poslednyaya = 0;
        unique_ptr<Zapisulka[]> zapisi;
        while (k < limit && poslednyaya < n)
        {
            int i = celoe("Строка (0 — закончить): ", 0, n);
            if (i == 0) break;
            if (i <= poslednyaya)
            {
                cout << "Номер строки должен быть больше " << poslednyaya << ".\n";
                continue;
            }
            poslednyaya = i;
            int pred = 0;
            while (k < limit)
            {
                istringstream in(vopros("Столбец и значение (0 — следующая строка): "));
                int j;
                if (!(in >> j) || (!in.eof() && !isspace(in.peek()))
                    || (j != 0 && (j <= pred || j > p)))
                {
                    cout << "Проверьте номер и порядок столбцов.\n";
                    continue;
                }
                string ostatok;
                getline(in, ostatok);
                if (j == 0)
                {
                    if (ostatok.find_first_not_of(" \t") == string::npos) break;
                    cout << "Для перехода введите только 0.\n";
                    continue;
                }
                double x;
                while (!chislo(ostatok, x) || fabs(x) > numeric_limits<float>::max())
                    ostatok = vopros("Введите конечное значение выбранного элемента: ");
                pred = j;
                float a = static_cast<float>(x);
                if (fabs(a) < EPS) continue;
                if (k == vmestimost)
                {
                    int novaya = min(limit, max(1, 2 * vmestimost));
                    unique_ptr<Zapisulka[]> t(new Zapisulka[novaya]);
                    if (k > 0) copy_n(zapisi.get(), k, t.get());
                    zapisi.swap(t);
                    vmestimost = novaya;
                }
                zapisi[k++] = {i, j, a};
            }
        }
        if (k == limit) cout << "Достигнут предел числа ненулевых элементов.\n";
        return zavershit(m, n, p, k, vmestimost, zapisi);
    }
    catch (Komanda komanda)
    {
        if (komanda == Vyhod) throw;
        return {Peredumal, 0, "Ввод отменён."};
    }
    catch (const bad_alloc&)
    {
        return {PamyatKonchilas, 0, "Недостаточно памяти для ввода."};
    }
}

struct StrokaFaila
{
    Zapisulka zapis;
    int nomer;
};

// Между полями файла должен быть пробел или табуляция.
static bool razdelitel(istream& in)
{
    return in.peek() == ' ' || in.peek() == '\t';
}

Verdikt tyanemIzFaila(const string& put, Matrichka& m)
{
    int nomer = 0;
    try
    {
        auto start = chrono::steady_clock::now();
        ifstream f(filesystem::u8path(put));
        if (!f) return {FailNeOtkrylsya, 0, "Не удалось открыть файл."};
        string s;
        int n = 0, p = 0, k = 0;
        vector<StrokaFaila> stroki;
        while (getline(f, s))
        {
            ++nomer;
            proveritVremya(start);
            size_t nach = s.find_first_not_of(" \t\r");
            if (nach == string::npos || s[nach] == '#') continue;
            istringstream in(s);
            char lishnee;
            if (n == 0)
            {
                if (!(in >> n) || !razdelitel(in) || !(in >> p)
                    || !razdelitel(in) || !(in >> k) || in >> lishnee || !razmerVNorme(n)
                    || !razmerVNorme(p) || k < 0)
                    return {FailKrivoi, nomer, "Ошибка заголовка n m k."};
                if (k > MAX_ZAPISEI)
                    return {NeVlezaet, nomer, "Превышен предел 10 000 000 записей."};
                if (10LL * k > 1LL * n * p)
                    return {NeRazrezhennaya, nomer, "По заголовку плотность больше 10 %."};
                stroki.reserve(k);
                continue;
            }
            Zapisulka z;
            if ((int)stroki.size() == k)
                return {FailKrivoi, nomer, "Лишняя запись после k строк."};
            if (!(in >> z.stroka) || !razdelitel(in) || !(in >> z.stolbec)
                || !razdelitel(in) || !(in >> z.znachenie) || in >> lishnee
                || !isfinite(z.znachenie) || z.stroka < 1 || z.stroka > n
                || z.stolbec < 1 || z.stolbec > p)
                return {FailKrivoi, nomer, "Проверьте номера и значение элемента."};
            stroki.push_back({z, nomer});
        }
        if (f.bad()) return {FailKrivoi, nomer + 1, "Сбой чтения файла."};
        if (n == 0 || (int)stroki.size() != k)
            return {FailKrivoi, nomer + 1, "Файл закончился раньше ожидаемого."};

        // Номер исходной строки нужен для сообщения о втором вхождении.
        sort(stroki.begin(), stroki.end(), [](const StrokaFaila& a, const StrokaFaila& b)
        {
            if (ranshe(a.zapis, b.zapis)) return true;
            if (ranshe(b.zapis, a.zapis)) return false;
            return a.nomer < b.nomer;
        });
        unique_ptr<Zapisulka[]> zapisi;
        if (k > 0) zapisi.reset(new Zapisulka[k]);
        int skolko = 0;
        for (int i = 0; i < k; ++i)
        {
            const Zapisulka& z = stroki[i].zapis;
            if (i > 0 && !ranshe(stroki[i - 1].zapis, z))
                return {FailKrivoi, stroki[i].nomer, "Координаты элемента повторяются."};
            if (fabs(z.znachenie) >= EPS) zapisi[skolko++] = z;
        }
        proveritVremya(start);
        return zavershit(m, n, p, skolko, k, zapisi);
    }
    catch (Nastroenie oshibka)
    {
        return {oshibka, nomer, "Превышен лимит 5 минут."};
    }
    catch (const filesystem::filesystem_error&)
    {
        return {FailNeOtkrylsya, 0, "Не удалось обработать имя файла."};
    }
    catch (const bad_alloc&)
    {
        return {PamyatKonchilas, nomer, "Недостаточно памяти для загрузки."};
    }
}

// Выбираем равномерно из частей диапазона, лежащих за порогом нуля.
static float sluchainoeZnachenie(mt19937& d, float minimum, float maksimum)
{
    double lev = min(maksimum, -EPS);
    double prav = max(minimum, EPS);
    double minus = max(0.0, lev - minimum);
    double plyus = max(0.0, maksimum - prav);
    if (minus + plyus == 0)
    {
        if (minimum <= -EPS && maksimum >= EPS)
            return uniform_int_distribution<int>(0, 1)(d) ? EPS : -EPS;
        if (minimum <= -EPS) return minimum;
        return maksimum;
    }
    double x = uniform_real_distribution<double>(0, minus + plyus)(d);
    if (x < minus) return min(static_cast<float>(lev), static_cast<float>(minimum + x));
    return min(maksimum, static_cast<float>(prav + (x - minus)));
}

Verdikt kidaemKubiki(const Receptik& recept, Matrichka& m)
{
    int n = recept.strok, p = recept.stolbcov;
    if (!razmerVNorme(n) || !razmerVNorme(p) || recept.skolko < 0
        || !isfinite(recept.plotnost) || recept.plotnost < 0 || recept.plotnost > 100
        || !isfinite(recept.minimum) || !isfinite(recept.maksimum)
        || recept.minimum >= recept.maksimum)
        return {ChushVvel, 0, "Проверьте параметры генерации."};
    long long vsego = 1LL * n * p;
    if (recept.skolko == 0 && recept.plotnost > 10)
        return {NeRazrezhennaya, 0, "Плотность больше 10 %."};
    long long k = recept.skolko;
    if (k == 0) k = llround(vsego * recept.plotnost / 100);
    if (k > MAX_ZAPISEI) return {NeVlezaet, 0, "Слишком много записей."};
    if (k > limitZapisei(n, p)) return {NeRazrezhennaya, 0, "Плотность больше 10 %."};
    if (k && recept.minimum > -EPS && recept.maksimum < EPS)
        return {ChushVvel, 0, "В диапазоне нет ненулевых значений."};
    try
    {
        auto start = chrono::steady_clock::now();
        unsigned int zerno = recept.zerno;
        if (!recept.svoyoZerno)
            zerno = static_cast<unsigned int>(chrono::high_resolution_clock::now().time_since_epoch().count());
        mt19937 d(zerno);
        unique_ptr<Zapisulka[]> zapisi;
        if (k > 0) zapisi.reset(new Zapisulka[k]);
        unordered_set<long long> zanyato;
        zanyato.reserve(k);
        int i = 0;
        // Алгоритм Флойда: добавляем по одной новой позиции на каждом шаге.
        for (long long j = vsego - k; j < vsego; ++j)
        {
            if (i % 4096 == 0) proveritVremya(start);
            long long pos = uniform_int_distribution<long long>(0, j)(d);
            if (!zanyato.insert(pos).second)
            {
                pos = j;
                zanyato.insert(pos);
            }
            zapisi[i++] = {int(pos / p + 1), int(pos % p + 1),
                           sluchainoeZnachenie(d, recept.minimum, recept.maksimum)};
        }
        if (k > 1) sort(zapisi.get(), zapisi.get() + k, ranshe);
        proveritVremya(start);
        string itog = "Начальное значение датчика: " + to_string(zerno);
        Verdikt v = zavershit(m, n, p, i, i, zapisi);
        v.soobshchenie.swap(itog);
        return v;
    }
    catch (Nastroenie oshibka)
    {
        return {oshibka, 0, "Превышен лимит 5 минут."};
    }
    catch (const bad_alloc&)
    {
        return {PamyatKonchilas, 0, "Недостаточно памяти для генерации."};
    }
}

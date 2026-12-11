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
#include <new>
#include <random>
#include <sstream>
#include <unordered_set>
#include <vector>

using namespace std;

// одинаково проверяем размеры для файла и генерации
static bool razmerVNorme(int x)
{
    return x >= 1 && x <= MAX_RAZMER;
}

// если прошло пять минут, выходим через обработчик ошибки
static void proveritVremya(chrono::steady_clock::time_point start)
{
    if (chrono::steady_clock::now() - start >= chrono::minutes(5))
        throw Zasidelis;
}

// меняем матрицу в слоте, когда все записи уже готовы
static Verdikt zavershit(Matrichka& m, int n, int p, int k, int vmestimost,
                        Zapisulka*& zapisi)
{
    Matrichka novaya = {n, p, k, vmestimost, Obychnaya, zapisi};
    pereezzhaem(novaya, m);
    // теперь массив хранится в слоте, временный указатель сбрасываем
    zapisi = nullptr;
    return {Otlichno, 0, {}};
}

// вводим строки и столбцы по возрастанию, так порядок получается сразу
Verdikt nabivaemRuchkami(Matrichka& m)
{
    Zapisulka* zapisi = nullptr;
    try
    {
        int n = celoe("Число строк: ", 1, MAX_RAZMER);
        int p = celoe("Число столбцов: ", 1, MAX_RAZMER);
        int limit = limitZapisei(n, p);
        int k = 0, vmestimost = 0, poslednyaya = 0;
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
            // нулевой номер столбца завершает ввод текущей строки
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
                // совсем маленькие значения считаем нулями и пропускаем
                if (fabs(a) < EPS) continue;
                if (k == vmestimost)
                {
                    // увеличиваем массив с запасом, чтобы реже переносить записи
                    int novaya = min(limit, max(1, 2 * vmestimost));
                    Zapisulka* novyeZapisi = new Zapisulka[novaya];
                    if (k > 0) copy_n(zapisi, k, novyeZapisi);
                    delete[] zapisi;
                    zapisi = novyeZapisi;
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
        delete[] zapisi;
        if (komanda == Vyhod) throw;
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

// вместе с записью помним её исходное место в файле
struct StrokaFaila
{
    Zapisulka zapis;
    int nomer;
};

// между числами ждём пробел или табуляцию
static bool razdelitel(istream& in)
{
    return in.peek() == ' ' || in.peek() == '\t';
}

// читаем файл во временные записи и проверяем их до замены матрицы
Verdikt tyanemIzFaila(const string& put, Matrichka& m)
{
    int nomer = 0;
    Zapisulka* zapisi = nullptr;
    try
    {
        auto start = chrono::steady_clock::now();
        // так можно открыть файл, у которого имя на русском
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
            // первая строка с данными задаёт размеры и количество записей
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

        // одинаковые координаты окажутся рядом, вторая запись даст номер строки для ошибки
        sort(stroki.begin(), stroki.end(), [](const StrokaFaila& a, const StrokaFaila& b)
        {
            if (ranshe(a.zapis, b.zapis)) return true;
            if (ranshe(b.zapis, a.zapis)) return false;
            return a.nomer < b.nomer;
        });
        if (k > 0) zapisi = new Zapisulka[k];
        // складываем в итоговый массив только значения за порогом нуля
        int skolko = 0;
        for (int i = 0; i < k; ++i)
        {
            const Zapisulka& z = stroki[i].zapis;
            if (i > 0 && !ranshe(stroki[i - 1].zapis, z))
            {
                delete[] zapisi;
                zapisi = nullptr;
                return {FailKrivoi, stroki[i].nomer, "Координаты элемента повторяются."};
            }
            if (fabs(z.znachenie) >= EPS) zapisi[skolko++] = z;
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

// переводим процент в число записей и проверяем оба лимита
Verdikt skolkoGenerirovat(const Receptik& recept, int& skolko)
{
    int n = recept.strok;
    int p = recept.stolbcov;
    if (!razmerVNorme(n) || !razmerVNorme(p)
        || !isfinite(recept.plotnost) || recept.plotnost < 0)
        return {ChushVvel, 0, "Проверьте параметры генерации."};
    if (recept.plotnost > 10)
        return {NeRazrezhennaya, 0, "Плотность больше 10 %."};

    // умножаем как long long, потому что число ячеек может не влезть в int
    long long vsego = 1LL * n * p;
    long long k = llround(vsego * recept.plotnost / 100);
    if (k > MAX_ZAPISEI)
        return {NeVlezaet, 0, "Слишком много записей. Введите меньший процент."};
    if (k > limitZapisei(n, p))
        return {NeRazrezhennaya, 0, "После округления плотность больше 10 %. Введите меньший процент."};
    skolko = static_cast<int>(k);
    return {Otlichno, 0, ""};
}

// берём число из отрицательной или положительной части диапазона за порогом нуля
static float sluchainoeZnachenie(mt19937_64& d, float minimum, float maksimum)
{
    double konecOtricatelnyh = min(maksimum, -EPS);
    double nachaloPolozhitelnyh = max(minimum, EPS);
    double otricatelnye = max(0.0, konecOtricatelnyh - minimum);
    double polozhitelnye = max(0.0, maksimum - nachaloPolozhitelnyh);

    if (otricatelnye + polozhitelnye == 0)
    {
        // иногда из всего диапазона подходят только крайние значения
        if (minimum > -EPS) return maksimum;
        if (maksimum < EPS) return minimum;
        if (uniform_int_distribution<int>(0, 1)(d) == 0) return minimum;
        return maksimum;
    }

    // выбираем отступ по общей длине двух частей диапазона
    double otstup = uniform_real_distribution<double>(0, otricatelnye + polozhitelnye)(d);
    if (polozhitelnye == 0 || otstup < otricatelnye)
        return static_cast<float>(min(konecOtricatelnyh, minimum + otstup));

    double znachenie = nachaloPolozhitelnyh + (otstup - otricatelnye);
    return static_cast<float>(min(static_cast<double>(maksimum), znachenie));
}

// проверяем параметры и заполняем случайные ячейки
Verdikt kidaemKubiki(const Receptik& recept, Matrichka& m)
{
    int k;
    Verdikt v = skolkoGenerirovat(recept, k);
    if (v.nastroenie != Otlichno) return v;

    if (!isfinite(recept.minimum) || !isfinite(recept.maksimum) || recept.minimum >= recept.maksimum)
        return {ChushVvel, 0, "Проверьте минимальное и максимальное значения."};
    if (k > 0 && recept.minimum > -EPS && recept.maksimum < EPS)
        return {ChushVvel, 0, "В диапазоне нет ненулевых значений."};

    int n = recept.strok;
    int p = recept.stolbcov;
    long long vsego = 1LL * n * p;
    Zapisulka* zapisi = nullptr;
    try
    {
        auto start = chrono::steady_clock::now();
        if (k == 0) return zavershit(m, n, p, 0, 0, zapisi);

        // при первой генерации запускаем датчик от текущего времени
        static mt19937_64 d(chrono::system_clock::now().time_since_epoch().count());
        uniform_int_distribution<long long> sluchainayaPoziciya(0, vsego - 1);

        zapisi = new Zapisulka[k];
        unordered_set<long long> zanyato;
        zanyato.reserve(k);
        int i = 0;
        // бросаем жребий и пропускаем занятые ячейки
        while (i < k)
        {
            if (i % 4096 == 0) proveritVremya(start);
            long long pos = sluchainayaPoziciya(d);
            if (!zanyato.insert(pos).second) continue;

            // деление и остаток превращают номер ячейки в строку и столбец
            int stroka = static_cast<int>(pos / p) + 1;
            int stolbec = static_cast<int>(pos % p) + 1;
            float znachenie = sluchainoeZnachenie(d, recept.minimum, recept.maksimum);
            zapisi[i] = {stroka, stolbec, znachenie};
            i++;
        }
        // после случайного заполнения раскладываем записи по порядку
        if (i > 1) sort(zapisi, zapisi + i, ranshe);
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

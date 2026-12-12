#include "matrichka.h"  // структуры матрицы, лимиты и передача массива в слот
#include "dialog.h"     // вопросы, проверка полей в строке и команды назад и выход
#include <algorithm>    // min и max для границ, copy_n для копирования, sort для сортировки
#include <chrono>       // steady_clock для проверки лимита времени
#include <cmath>        // fabs для модуля, isfinite для проверки числа, llround для округления
#include <cstdlib>      // rand и srand для случайных позиций и значений
#include <ctime>        // time даёт текущее время для запуска генератора
#include <filesystem>   // u8path для имён файлов в utf-8 и filesystem_error для ошибок пути
#include <fstream>      // ifstream открывает файл для чтения
#include <iostream>     // cout выводит подсказки и ошибки
#include <limits>       // numeric_limits подсказывает самое большое значение float
#include <new>          // bad_alloc сообщает, что память выделить не удалось
#include <unordered_set> // проверяем, попадалась ли уже выбранная позиция
#include <vector>       // временно держим записи файла вместе с номерами строк

using namespace std;

// одинаково проверяем размеры для файла и генерации
static bool razmerVNorme(int x)
{
    return x >= 1 && x <= MAX_RAZMER;
}

// если прошло пять минут, выходим через обработчик ошибки
static void proveritVremya(chrono::steady_clock::time_point start)
{
    // steady_clock из <chrono> отсчитывает время даже при переводе системных часов
    if (chrono::steady_clock::now() - start >= chrono::minutes(5))
        throw Zasidelis;
}

// меняем матрицу в слоте, когда все записи уже готовы
static Verdikt zavershit(Matrichka& m, int n, int p, int k, int vmestimost,
                        Zapisulka*& zapisi)
{
    Matrichka novaya = {n, p, k, vmestimost, Obychnaya, zapisi};
    // функция из matrichka.cpp освобождает прежние записи слота и принимает новый массив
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
        // целые размеры проверяет диалог из dialog.cpp, лимит записей считает matrichka.cpp
        int n = celoe("Число строк: ", 1, MAX_RAZMER);
        int p = celoe("Число столбцов: ", 1, MAX_RAZMER);
        int limit = limitZapisei(n, p);
        int k = 0, vmestimost = 0, poslednyaya = 0;
        // берём следующую строку, пока есть куда добавлять записи
        while (k < limit && poslednyaya < n)
        {
            int i = celoe("Строка (0 — закончить): ", 0, n);
            // нулевая строка завершает весь ручной ввод
            if (i == 0) break;
            // пройти строку второй раз или вернуться к предыдущей нельзя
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
                // читаем ответ целиком через cin, затем разбираем номер столбца
                string otvet = vopros("Столбец и значение (0 — следующая строка): ");
                size_t poziciya = 0;
                int j;
                // celoePole из dialog.cpp проверяет разделитель сразу после числа
                // так 3 -5 пройдёт, а 3-5 придётся ввести заново
                if (!celoePole(otvet, poziciya, j) || (j != 0 && (j <= pred || j > p)))
                {
                    cout << "Проверьте номер и порядок столбцов.\n";
                    continue;
                }
                if (j == 0)
                {
                    // для перехода к другой строке достаточно одиночного нуля
                    if (konecStroki(otvet, poziciya)) break;
                    cout << "Для перехода введите только 0.\n";
                    continue;
                }
                // substr берёт часть строки, которая осталась после столбца
                string ostatok = otvet.substr(poziciya);
                double x;
                // chislo из dialog.cpp проверяет число, fabs из <cmath> берёт его модуль
                // если ответ некорректен или число слишком велико для float, повторяем только этот вопрос
                while (!chislo(ostatok, x) || fabs(x) > numeric_limits<float>::max())
                    ostatok = vopros("Введите конечное значение выбранного элемента: ");
                pred = j;
                float a = static_cast<float>(x);
                // совсем маленькие значения считаем нулями и пропускаем
                if (fabs(a) < EPS) continue;
                // если массив заполнился, выделяем больший и переносим туда записи
                if (k == vmestimost)
                {
                    // увеличиваем массив с запасом, чтобы реже переносить записи
                    int novaya = min(limit, max(1, 2 * vmestimost));
                    Zapisulka* novyeZapisi = new Zapisulka[novaya];
                    // copy_n из <algorithm> копирует k уже введённых записей
                    if (k > 0) copy_n(zapisi, k, novyeZapisi);
                    delete[] zapisi;
                    zapisi = novyeZapisi;
                    vmestimost = novaya;
                }
                zapisi[k++] = {i, j, a};
            }
        }
        // можно закончить прямо на лимите, получится обычная готовая матрица
        if (k == limit) cout << "Достигнут предел числа ненулевых элементов.\n";
        return zavershit(m, n, p, k, vmestimost, zapisi);
    }
    // при отмене чистим временный массив, команду выхода после очистки передаём в main.cpp
    catch (Komanda komanda)
    {
        delete[] zapisi;
        if (komanda == Vyhod) throw;
        return {Peredumal, 0, "Ввод отменён."};
    }
    // bad_alloc из <new> ловим, например, когда не смогли увеличить массив
    catch (const bad_alloc&)
    {
        delete[] zapisi;
        return {PamyatKonchilas, 0, "Недостаточно памяти для ввода."};
    }
    // если прилетела другая ошибка, сначала чистим массив и передаём её дальше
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

// читаем файл во временные записи и проверяем их до замены матрицы
Verdikt tyanemIzFaila(const string& put, Matrichka& m)
{
    int nomer = 0;
    Zapisulka* zapisi = nullptr;
    try
    {
        auto start = chrono::steady_clock::now();
        // ifstream из <fstream> открывает файл, u8path из <filesystem> понимает кириллицу в пути
        ifstream f(filesystem::u8path(put));
        // если открыть файл не удалось, до выделения массива ещё не дошли
        if (!f) return {FailNeOtkrylsya, 0, "Не удалось открыть файл."};
        string s;
        int n = 0, p = 0, k = 0;
        vector<StrokaFaila> stroki;
        // getline из <string> читает по строке, номер нужен для понятного сообщения об ошибке
        while (getline(f, s))
        {
            ++nomer;
            proveritVremya(start);
            size_t nach = s.find_first_not_of(" \t\r");
            // пропускаем пустые строки и комментарии после знака #
            if (nach == string::npos || s[nach] == '#') continue;
            size_t poziciya = nach;
            // первая строка с данными задаёт размеры и количество записей
            if (n == 0)
            {
                // проверяем три целых числа и разделители между ними
                if (!celoePole(s, poziciya, n) || !razdelitel(s, poziciya)
                    || !celoePole(s, poziciya, p) || !razdelitel(s, poziciya)
                    || !celoePole(s, poziciya, k) || !konecStroki(s, poziciya) || !razmerVNorme(n)
                    || !razmerVNorme(p) || k < 0)
                    return {FailKrivoi, nomer, "Ошибка заголовка n m k."};
                // сначала проверяем общий лимит записей, потом процент заполнения
                if (k > MAX_ZAPISEI)
                    return {NeVlezaet, nomer, "Превышен предел 10 000 000 записей."};
                if (10LL * k > 1LL * n * p)
                    return {NeRazrezhennaya, nomer, "По заголовку плотность больше 10 %."};
                // reserve из <vector> заранее готовит место под заявленные записи
                stroki.reserve(k);
                continue;
            }
            Zapisulka z;
            // если уже прочитали все записи из заголовка, следующая будет лишней
            if ((int)stroki.size() == k)
                return {FailKrivoi, nomer, "Лишняя запись после k строк."};
            // теперь ждём координаты в пределах матрицы и конечное значение
            if (!celoePole(s, poziciya, z.stroka) || !razdelitel(s, poziciya)
                || !celoePole(s, poziciya, z.stolbec) || !razdelitel(s, poziciya)
                || !drobnoePole(s, poziciya, z.znachenie) || !konecStroki(s, poziciya)
                || z.stroka < 1 || z.stroka > n
                || z.stolbec < 1 || z.stolbec > p)
                return {FailKrivoi, nomer, "Проверьте номера и значение элемента."};
            stroki.push_back({z, nomer});
        }
        // после цикла отличаем сбой потока от файла с недостающими записями
        if (f.bad()) return {FailKrivoi, nomer + 1, "Сбой чтения файла."};
        if (n == 0 || (int)stroki.size() != k)
            return {FailKrivoi, nomer + 1, "Файл закончился раньше ожидаемого."};

        // sort из <algorithm> ставит одинаковые координаты рядом
        // среди таких записей сначала идёт та, которая встретилась раньше в файле
        sort(stroki.begin(), stroki.end(), [](const StrokaFaila& a, const StrokaFaila& b)
        {
            if (ranshe(a.zapis, b.zapis)) return true;
            if (ranshe(b.zapis, a.zapis)) return false;
            return a.nomer < b.nomer;
        });
        // если в заголовке ноль записей, оставляем указатель пустым
        if (k > 0) zapisi = new Zapisulka[k];
        // складываем в итоговый массив только значения за порогом нуля
        int skolko = 0;
        for (int i = 0; i < k; ++i)
        {
            const Zapisulka& z = stroki[i].zapis;
            // вторая запись с теми же координатами прерывает загрузку
            if (i > 0 && !ranshe(stroki[i - 1].zapis, z))
            {
                delete[] zapisi;
                zapisi = nullptr;
                return {FailKrivoi, stroki[i].nomer, "Координаты элемента повторяются."};
            }
            // fabs из <cmath> помогает пропустить и ноль, и значения почти у нуля
            if (fabs(z.znachenie) >= EPS) zapisi[skolko++] = z;
        }
        proveritVremya(start);
        return zavershit(m, n, p, skolko, k, zapisi);
    }
    // при тайм-ауте, ошибке пути или нехватке памяти оставляем прежний слот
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
    // остальные ошибки передаём дальше после очистки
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
    // проверяем размеры и процент, isfinite из <cmath> отсекает особые значения
    if (!razmerVNorme(n) || !razmerVNorme(p)
        || !isfinite(recept.plotnost) || recept.plotnost < 0)
        return {ChushVvel, 0, "Проверьте параметры генерации."};
    if (recept.plotnost > 10)
        return {NeRazrezhennaya, 0, "Плотность больше 10 %."};

    // умножаем как long long, потому что число ячеек может не влезть в int
    long long vsego = 1LL * n * p;
    // llround из <cmath> округляет число заполненных ячеек до целого
    long long k = llround(vsego * recept.plotnost / 100);
    // после округления проверяем и общий лимит, и десятипроцентную границу
    if (k > MAX_ZAPISEI)
        return {NeVlezaet, 0, "Слишком много записей. Введите меньший процент."};
    if (k > limitZapisei(n, p))
        return {NeRazrezhennaya, 0, "После округления плотность больше 10 %. Введите меньший процент."};
    skolko = static_cast<int>(k);
    return {Otlichno, 0, ""};
}

// склеиваем столько результатов rand, сколько нужно для всех номеров ячеек
static long long sluchainayaPoziciya(long long vsego)
{
    const long long osnova = 1LL + RAND_MAX;
    long long granica = osnova;
    while (granica < vsego)
        granica *= osnova;

    // отбрасываем неполный диапазон, чтобы остаток не добавлял перекос
    long long limit = granica - granica % vsego;
    long long nomer;
    do
    {
        nomer = rand();
        for (long long razryad = osnova; razryad < granica; razryad *= osnova)
            nomer = nomer * osnova + rand();
    } while (nomer >= limit);
    return nomer % vsego;
}

// берём число из отрицательной или положительной части диапазона за порогом нуля
static float sluchainoeZnachenie(float minimum, float maksimum)
{
    double konecOtricatelnyh = min(maksimum, -EPS);
    double nachaloPolozhitelnyh = max(minimum, EPS);
    double otricatelnye = max(0.0, konecOtricatelnyh - minimum);
    double polozhitelnye = max(0.0, maksimum - nachaloPolozhitelnyh);

    if (otricatelnye + polozhitelnye == 0)
    {
        // иногда из всего диапазона подходят только крайние значения
        // если подходят оба конца, rand из <cstdlib> помогает выбрать один
        if (minimum > -EPS) return maksimum;
        if (maksimum < EPS) return minimum;
        if (rand() < (RAND_MAX + 1.0) / 2) return minimum;
        return maksimum;
    }

    // из rand получаем долю от нуля до единицы и растягиваем её на нужный диапазон
    double dolya = rand() / (RAND_MAX + 1.0);
    double otstup = dolya * (otricatelnye + polozhitelnye);
    // короткий отступ попадает в отрицательную часть, остальное в положительную
    if (polozhitelnye == 0 || otstup < otricatelnye)
        return static_cast<float>(min(konecOtricatelnyh, minimum + otstup));

    double znachenie = nachaloPolozhitelnyh + (otstup - otricatelnye);
    return static_cast<float>(min(static_cast<double>(maksimum), znachenie));
}

// проверяем параметры и заполняем случайные ячейки
Verdikt kidaemKubiki(const Receptik& recept, Matrichka& m)
{
    int k;
    // сначала считаем число записей, дальше проверяем границы значений
    Verdikt v = skolkoGenerirovat(recept, k);
    if (v.nastroenie != Otlichno) return v;

    if (!isfinite(recept.minimum) || !isfinite(recept.maksimum) || recept.minimum >= recept.maksimum)
        return {ChushVvel, 0, "Проверьте минимальное и максимальное значения."};
    // при положительном числе записей хотя бы один край должен выходить за порог нуля
    if (k > 0 && recept.minimum > -EPS && recept.maksimum < EPS)
        return {ChushVvel, 0, "В диапазоне нет ненулевых значений."};

    int n = recept.strok;
    int p = recept.stolbcov;
    long long vsego = 1LL * n * p;
    Zapisulka* zapisi = nullptr;
    try
    {
        auto start = chrono::steady_clock::now();
        // при нуле процентов или округлении до нуля сразу отдаём пустую матрицу
        if (k == 0) return zavershit(m, n, p, 0, 0, zapisi);

        // time из <ctime> задаёт начальное значение rand один раз за запуск программы
        static bool zapushchen = false;
        if (!zapushchen)
        {
            srand(static_cast<unsigned int>(time(nullptr)));
            zapushchen = true;
        }

        zapisi = new Zapisulka[k];
        // unordered_set хранит выбранные номера, резервируем место заранее
        unordered_set<long long> zanyato;
        zanyato.reserve(k);
        int i = 0;
        // бросаем жребий и пропускаем занятые ячейки
        while (i < k)
        {
            // отслеживаем время через каждые 4096 готовых записей
            if (i % 4096 == 0) proveritVremya(start);
            long long pos = sluchainayaPoziciya(vsego);
            // insert возвращает false во втором поле, если номер уже был в наборе
            if (!zanyato.insert(pos).second) continue;

            // деление и остаток превращают номер ячейки в строку и столбец
            int stroka = static_cast<int>(pos / p) + 1;
            int stolbec = static_cast<int>(pos % p) + 1;
            float znachenie = sluchainoeZnachenie(recept.minimum, recept.maksimum);
            zapisi[i] = {stroka, stolbec, znachenie};
            i++;
        }
        // sort из <algorithm> упорядочивает записи, чтобы их можно было искать двоичным поиском
        if (i > 1) sort(zapisi, zapisi + i, ranshe);
        proveritVremya(start);
        return zavershit(m, n, p, i, i, zapisi);
    }
    // в каждом обработчике освобождаем временный массив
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

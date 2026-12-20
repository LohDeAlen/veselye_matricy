#include "matrichka.h"  // записи матрицы, лимиты и сравнение координат ranshe
#include "dialog.h"  // вопросы с клавиатуры и разбор полей файла
#include <algorithm>  // sort для порядка по строке и столбцу
#include <chrono>  // steady_clock для отсчёта пяти минут без привязки к часам на стене
#include <cmath>  // log1p для смещения, fabs для модуля, isfinite и llround для проверки и округления
#include <cstdlib>  // rand для случайных чисел и srand для старта генератора
#include <ctime>  // время в секундах для srand
#include <filesystem>  // путь к файлу из текста в utf-8 в том числе с русскими буквами
#include <fstream>  // поток ifstream для чтения матрицы с диска
#include <iostream>  // cout для подсказок и ошибок ввода
#include <limits>  // верхняя граница float перед записью значения
#include <new>  // bad_alloc на случай нехватки памяти
#include <vector>  // строки файла вместе с их номерами до сортировки

using namespace std;

// проверка одной стороны матрицы для ф2 и ф3
static bool razmerVNorme(int x)
{
    return x >= 1 && x <= MAX_RAZMER;
}

// местная проверка времени для загрузки и генерации
static void proveritVremya(chrono::steady_clock::time_point start)
{
    chrono::steady_clock::duration proshlo = chrono::steady_clock::now() - start;
    if (proshlo >= chrono::minutes(5))
        throw Zasidelis;
}

// общий конец ф1–ф3. k это занятые места а vmestimost ещё и запас
static Verdikt zavershit(Matrichka& m, int n, int p, int k, int vmestimost, Zapisulka*& zapisi)
{
    Matrichka novaya = {};
    novaya.strok = n;
    novaya.stolbcov = p;
    novaya.skolko = k;
    novaya.vmestimost = vmestimost;
    novaya.vid = Obychnaya;
    novaya.zapisulki = zapisi;

    // pereezzhaem из matrichka.cpp отдаёт массив слоту. старый указатель уже лишний
    pereezzhaem(novaya, m);
    zapisi = nullptr;
    return {Otlichno, 0, {}};
}


// ф1. номера строк только вверх и внутри строки столбцы тоже по порядку
Verdikt nabivaemRuchkami(Matrichka& m)
{
    Zapisulka* zapisi = nullptr;
    try
    {
        // celoe из dialog.cpp само переспросит если размер не годится
        int n = celoe("Число строк: ", 1, MAX_RAZMER);
        int p = celoe("Число столбцов: ", 1, MAX_RAZMER);
        // limitZapisei из matrichka.cpp учитывает и 10 процентов и общий предел
        int limit = limitZapisei(n, p);
        int k = 0, vmestimost = 0, predStr = 0;

        // пока есть место и после predStr ещё возможна строка. ноль вместо номера это конец ввода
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

            // с начала выбранной строки до лимита записей или отдельного нуля вместо столбца
            while (k < limit)
            {
                // vopros и разбор полей из dialog.cpp. pos потом укажет на хвост после номера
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
                    // ноль с чем-то ещё уже не команда
                    if (konecStroki(otvet, pos))
                        break;
                    cout << "Для перехода введите только 0.\n";
                    continue;
                }
                string ostatok = otvet.substr(pos);
                double x = 0;

                // сначала остаток ответа. до конечного числа в пределах float или отмены ввода
                while (true)
                {
                    // chislo из dialog.cpp требует одно число на весь остаток
                    if (chislo(ostatok, x) && fabs(x) <= numeric_limits<float>::max())
                        break;
                    ostatok = vopros("Введите конечное значение выбранного элемента: ");
                }

                // этот столбец уже занят по порядку даже если само значение почти ноль
                pred = j;
                float a = static_cast<float>(x);
                if (fabs(a) < EPS)
                    continue;
                if (k == vmestimost)
                {
                    // первый размер один. дальше вдвое больше но в пределах лимита
                    int razm = 2 * vmestimost;
                    if (razm == 0)
                        razm = 1;
                    if (razm > limit)
                        razm = limit;

                    Zapisulka* temp = new Zapisulka[razm];

                    // от нуля до k без самого k. в новый массив только занятая часть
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
        // zavershit выше в этом файле. до этого места старая матрица цела
        return zavershit(m, n, p, k, vmestimost, zapisi);
    }
    // команда из dialog.cpp. при выходе после очистки дело уже за main.cpp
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

// номер строки нужен для ошибки даже после перестановки записей
struct StrokaFaila
{
    Zapisulka zapis;
    int nomer;
};

// порядок для sort из ф2. при равных координатах раньше та что выше в файле
static bool ransheVFaile(const StrokaFaila& a, const StrokaFaila& b)
{
    if (a.zapis.stroka != b.zapis.stroka)
        return a.zapis.stroka < b.zapis.stroka;
    if (a.zapis.stolbec != b.zapis.stolbec)
        return a.zapis.stolbec < b.zapis.stolbec;
    return a.nomer < b.nomer;
}


// ф2. сначала заголовок и все записи с номерами строк потом сортировка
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

        // с первой строки пока getline даёт следующую. при ошибке формата выход сразу
        while (getline(f, s))
        {
            nomer++;
            // proveritVremya отсюда же. пустые строки и комментарии тоже отнимают время
            proveritVremya(start);
            size_t nach = s.find_first_not_of(" \t\r");
            if (nach == string::npos || s[nach] == '#')
                continue;
            size_t pos = nach;

            // пока n равно нулю заголовка ещё нет. в нём размеры и число записей
            if (n == 0)
            {
                // разбор из dialog.cpp. после каждого числа pos на разделителе или в конце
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
                    return {NeVlezaet, nomer, "Превышен предел 200 000 000 записей."};
                // десятая часть без дробей. 10 * k не должно быть больше числа ячеек
                long long vsego = 1LL * n * p;
                if (10LL * k > vsego)
                    return {NeRazrezhennaya, nomer, "По заголовку плотность больше 10 %."};
                stroki.reserve(k);
                continue;
            }

            if (stroki.size() == static_cast<size_t>(k))
                return {FailKrivoi, nomer, "Лишняя запись после k строк."};

            // после заголовка формат другой. строка столбец и значение
            Zapisulka z = {};
            bool verno = celoePole(s, pos, z.stroka);
            if (verno)
                verno = razdelitel(s, pos);
            if (verno)
                verno = celoePole(s, pos, z.stolbec);

            if (verno)
                verno = razdelitel(s, pos);
            if (verno)
                // drobnoePole из dialog.cpp для самого значения. за ним только пробелы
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
        // обычный конец файла и сбой чтения это разные случаи
        if (f.bad())
            return {FailKrivoi, nomer + 1, "Сбой чтения файла."};
        if (n == 0 || static_cast<int>(stroki.size()) != k)
            return {FailKrivoi, nomer + 1, "Файл закончился раньше ожидаемого."};

        // sort из algorithm с местной ransheVFaile ставит повторы рядом
        sort(stroki.begin(), stroki.end(), ransheVFaile);

        if (k > 0)
            zapisi = new Zapisulka[k];
        int skolko = 0;

        // с нулевой записи до k - 1. при повторе сразу ошибка с номером строки файла
        for (int i = 0; i < k; i++)
        {
            const Zapisulka& z = stroki[i].zapis;
            // ranshe из matrichka.h. раз порядок уже есть то сосед не раньше только при совпадении
            if (i > 0 && !ranshe(stroki[i - 1].zapis, z))
            {
                delete[] zapisi;
                zapisi = nullptr;
                return {FailKrivoi, stroki[i].nomer, "Координаты элемента повторяются."};
            }
            // почти нули мимо массива. поэтому skolko может быть меньше k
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


// ф3. сколько целых записей получится при таком проценте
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
    // например 10 % от 9 это 0.9 ячейки. после округления одна а это уже больше 10 %
    long long k = llround(kol);
    if (k > MAX_ZAPISEI)
        return {NeVlezaet, 0, "Слишком много записей. Введите меньший процент."};
    // отсюда вторая проверка по limitZapisei из matrichka.cpp
    if (k > limitZapisei(n, p))
        return {NeRazrezhennaya,
                0,
                "После округления плотность больше 10 %. Введите меньший процент."};
    skolko = static_cast<int>(k);
    return {Otlichno, 0, ""};
}

// случайный номер ячейки для ф3. вся матрица тут как одна длинная строка
static long long sluchainayaPoziciya(long long vsego)
{
    // один rand даёт цифру от 0 до RAND_MAX поэтому основание на единицу больше
    const long long osnova = 1LL + RAND_MAX;
    long long granica = osnova;
    // с одного разряда до первой степени основания которой хватит на все ячейки
    while (granica < vsego)
        granica *= osnova;

    // например из 10 вариантов на 4 ячейки годятся 0..7. с 8 и 9 первым двум везло бы чаще
    long long ostatok = granica % vsego;
    long long limit = granica - ostatok;
    long long nomer = 0;
    // хотя бы одна попытка. если номер попал в хвост от limit и выше то ещё раз
    do
    {
        nomer = rand();

        // после первого rand ещё по цифре пока вес разряда меньше granica
        for (long long razryad = osnova; razryad < granica; razryad *= osnova)
        {
            nomer *= osnova;
            nomer += rand();
        }
    } while (nomer >= limit);
    return nomer % vsego;
}

// случайная дробь между нулём и единицей. в windows у rand всего 15 бит
static double sluchainayaDolya()
{
    const double osnova = RAND_MAX + 1.0;
    double chislo = rand();
    double granica = osnova;
    // от одной цифры rand пока не хватит точности даже для 10 миллиардов ячеек
    while (granica < 4503599627370496.0)  // 2 в степени 52
    {
        chislo = chislo * osnova + rand();
        granica *= osnova;
    }
    return chislo / granica;
}

// сколько нулей до следующей записи. у каждой ячейки шанс равен nuzhno / ostalos
static long long propusk(long long ostalos, int nuzhno)
{
    if (nuzhno == 1)
        return sluchainayaPoziciya(ostalos);

    long long nuli = 0;
    // пока есть лишние места и ещё нет подходящей позиции. если мест впритык то пропуск ноль
    while (ostalos > nuzhno)
    {
        // на коротком участке шанс растёт совсем немного. в конце он самый большой
        long long poslednee = (ostalos - nuzhno) / 8;
        long long minimum = ostalos - poslednee;
        double shans = static_cast<double>(nuzhno) / minimum;

        // при постоянном шансе p вероятность пропустить t мест равна (1 - p) в степени t
        // log1p из cmath даёт длину прыжка без обхода всех этих нулей
        double u = sluchainayaDolya();
        long long t = static_cast<long long>(log1p(-u) / log1p(-shans));
        if (t > poslednee)
        {
            // весь участок пуст. за его границей уже другой шанс
            nuli += poslednee + 1;
            ostalos -= poslednee + 1;
            continue;
        }

        nuli += t;
        ostalos -= t;
        // поправка для текущего места. (nuzhno / minimum) * (minimum / ostalos)
        // даёт ровно nuzhno / ostalos. при отказе ещё один ноль
        if (sluchainayaPoziciya(ostalos) < minimum)
            break;
        nuli++;
        ostalos--;
    }
    return nuli;
}

// значение для ф3 из двух кусков диапазона без почти нулевой середины
static float sluchainoeZnachenie(float minimum, float maksimum)
{
    // kon это правый край отрицательного куска а nach левый край положительного
    double kon = maksimum;
    if (kon > -EPS)
        kon = -EPS;
    double nach = minimum;
    if (nach < EPS)
        nach = EPS;

    // если целый кусок за пределами диапазона то его длина ноль
    double otric = kon - minimum;
    double polozh = maksimum - nach;
    if (otric < 0)
        otric = 0;
    if (polozh < 0)
        polozh = 0;
    double len = otric + polozh;

    // при нулевой длине могут остаться сами точки -eps или eps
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

    // оба куска как одна лента. pos это расстояние от её начала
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
        // во втором куске отсчёт заново от nach
        double otstup = pos - otric;
        x = nach + otstup;
        if (x > maksimum)
            x = maksimum;
    }

    return static_cast<float>(x);
}


// ф3 из меню генерации. случайные места отдельно от случайных значений
Verdikt kidaemKubiki(const Receptik& recept, Matrichka& m)
{
    int k = 0;
    // skolkoGenerirovat выше в этом файле. k это цель а не число попыток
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
        // для матрицы из нулей даже массив не нужен
        if (k == 0)
            return zavershit(m, n, p, 0, 0, zapisi);

        // время для srand только один раз за запуск. иначе за одну секунду могли бы выйти близнецы
        static bool zapushchen = false;
        if (!zapushchen)
        {
            time_t vremya = time(nullptr);
            srand(static_cast<unsigned int>(vremya));
            zapushchen = true;
        }

        zapisi = new Zapisulka[k];
        long long pos = -1;
        // от первой записи до k-й. каждый шаг хотя бы на одну ячейку вперёд
        for (int i = 0; i < k; i++)
        {
            if (i % 4096 == 0)
                proveritVremya(start);

            // после предыдущей записи сначала нули из propusk выше потом само число
            long long ostalos = vsego - pos - 1;
            pos += 1 + propusk(ostalos, k - i);

            // при пяти столбцах номер 7 это вторая строка и третий столбец
            int str = static_cast<int>(pos / p) + 1;
            int st = static_cast<int>(pos % p) + 1;
            zapisi[i].stroka = str;
            zapisi[i].stolbec = st;

            // значение из местной sluchainoeZnachenie уже вне промежутка около нуля
            zapisi[i].znachenie = sluchainoeZnachenie(recept.minimum, recept.maksimum);
        }
        // координаты уже по порядку. сортировке сегодня выходной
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

#include "matrichka.h"  // записи матрицы, лимиты и сравнение координат ranshe
#include "dialog.h"  // вопросы с клавиатуры и разбор полей файла
#include <algorithm>  // sort для порядка по строке и столбцу
#include <chrono>  // steady_clock для отсчёта пяти минут без привязки к часам на стене
#include <cmath>  // fabs для модуля, isfinite для проверки числа и llround для округления
#include <cstdlib>  // rand для случайных чисел и srand для старта генератора
#include <ctime>  // время в секундах для srand
#include <filesystem>  // путь к файлу из текста в utf-8 в том числе с русскими буквами
#include <fstream>  // поток ifstream для чтения матрицы с диска
#include <iostream>  // cout для подсказок и ошибок ввода
#include <limits>  // верхняя граница float перед записью значения
#include <new>  // bad_alloc на случай нехватки памяти
#include <vector>  // количество записей в строке и метки столбцов для ф3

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

                    // старый массив пока жив. если на удвоение не хватает то сколько влезет
                    if (razm >= 65536)
                    {
                        long long est = dostupnoZapisei(0);
                        if (est >= 0 && est < razm)
                            razm = static_cast<int>(est);
                        if (razm <= k)
                            throw bad_alloc();
                    }
                    Zapisulka* temp = vydelitZapisi(razm);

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

// номер второй записи с такими координатами нужен только при ошибке
static int nomerPovtora(ifstream& f, const Zapisulka& z, chrono::steady_clock::time_point start)
{
    f.clear();
    f.seekg(0);
    string s;
    int nom = 0;
    bool zagolovok = true;
    bool byl = false;

    // с начала файла до второго совпадения или конца данных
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

// ф2 сразу в будущий массив. если порядок правильный то и сортировка не нужна
static Verdikt chitatZapisi(ifstream& f, Matrichka& temp, int& nomer,
                            chrono::steady_clock::time_point start)
{
    string s;
    int n = 0, p = 0, k = 0;
    int kol = 0;
    bool poPoryadku = true;

    // с первой строки пока getline даёт следующую. при ошибке формата выход сразу
    while (getline(f, s))
    {
        if (nomer >= numeric_limits<int>::max() - 1)
            return {FailKrivoi, nomer, "Слишком много строк файла."};
        nomer++;
        if (nomer % 4096 == 0 || nomer == 1)
            // proveritVremya отсюда же. пустые строки и комментарии тоже отнимают время
            proveritVremya(start);
        size_t pos = s.find_first_not_of(" \t\r");
        if (pos == string::npos || s[pos] == '#')
            continue;

        // пока n равно нулю заголовка ещё нет. в нём размеры и число записей
        if (n == 0)
        {
            long long chislo = 0;
            // разбор из dialog.cpp. после каждого числа pos на разделителе или в конце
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
            // drobnoePole из dialog.cpp для самого значения. за ним только пробелы
            verno = drobnoePole(s, pos, z.znachenie);

        if (verno)
            verno = konecStroki(s, pos);
        if (!verno || z.stroka < 1 || z.stroka > n || z.stolbec < 1 || z.stolbec > p)
            return {FailKrivoi, nomer, "Проверьте номера и значение элемента."};

        if (kol > 0 && ranshe(z, temp.zapisulki[kol - 1]))
            poPoryadku = false;
        kol++;
    }
    // обычный конец файла и сбой чтения это разные случаи
    if (f.bad())
        return {FailKrivoi, nomer + 1, "Сбой чтения файла."};
    if (n == 0 || kol != k)
        return {FailKrivoi, nomer + 1, "Файл закончился раньше ожидаемого."};

    Zapisulka* a = temp.zapisulki;
    if (!poPoryadku)
        sort(a, a + k, ranshe);

    // с нулевой записи до k - 1. при повторе сразу ошибка с номером строки файла
    for (int i = 0; i < k; i++)
    {
        if (i % 65536 == 0)
            proveritVremya(start);
        if (i > 0 && !ranshe(a[i - 1], a[i]))
        {
            int nom = nomerPovtora(f, a[i], start);
            return {FailKrivoi, nom, "Координаты элемента повторяются."};
        }
        // уплотнение в том же массиве после проверки координат даже у нулей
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

// загрузка из файла в отдельную матрицу до полной проверки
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


// у ф3 два коротких массива вместо таблицы всех занятых координат
long long pamyatGeneracii(int n, int p)
{
    return (1LL * n + p) * sizeof(int);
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

        zapisi = vydelitZapisi(k, pamyatGeneracii(n, p));
        vector<int> kol(n, 0);
        vector<int> metka(p, 0);

        int vybrano = 0;
        long long popytka = 0;
        // с нуля до k мест. чем полнее строка тем меньше шанс ещё одного места в ней
        while (vybrano < k)
        {
            if (popytka % 4096 == 0)
                proveritVremya(start);
            popytka++;
            // sluchainayaPoziciya отсюда же даёт номер от нуля до vsego - 1
            long long pos = sluchainayaPoziciya(vsego);
            int i = static_cast<int>(pos / p);
            int mesto = static_cast<int>(pos % p);
            if (mesto < kol[i])
                continue;

            kol[i]++;
            vybrano++;
        }

        int pos = 0;
        // от первой до последней строки. метки прошлых строк уже не мешают
        for (int i = 0; i < n; i++)
        {
            int nach = pos;
            // пока в строке меньше kol[i] разных столбцов. повтор не меняет pos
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

#include "lu.h"  // столбцы разложения, рабочие массивы vector и время старта из chrono
#include <cmath>  // fabs для выбора ведущего числа по модулю и isfinite для проверки результата
#include <limits>  // точность double и предел float для готового ответа
#include <new>  // bad_alloc при нехватке памяти на разложение или копию матрицы
#include <set>  // очередь номеров без повторов. с одного края самый маленький с другого самый большой

using namespace std;

// таймер на пять минут для разложения и запросов строк
static void proveritVremya(const Razlozhenie& lu)
{
    if (chrono::steady_clock::now() - lu.start >= chrono::minutes(5))
        throw Zasidelis;
}

// общий перевод кода ошибки в текст для ф5 просмотра и записи
Verdikt oshibkaLU(Nastroenie kod)
{
    switch (kod)
    {
        case Vyrozhdena:
            return {kod, 0, "Матрица вырождена или численно близка к вырожденной."};
        case Perepolnenie:
            return {kod, 0, "Переполнение при вычислении обратной матрицы."};
        case Zasidelis:
            return {kod, 0, "Превышен лимит 5 минут."};
        case PamyatKonchilas:
            return {kod, 0, "Недостаточно памяти для LU-разложения."};
        case NeKvadrat:
            return {kod, 0, "Для обращения нужна квадратная матрица."};
        default:
            return {kod, 0, "Не удалось вычислить обратную матрицу."};
    }
}

// прямой ход по нижнему треугольнику. у него на диагонали единицы
// в rab пока остаток столбца а в verh уже готовая часть ответа
static void pryamoiHod(Razlozhenie& lu, set<int>& ochered, int shag,
                       vector<ElementLU>& verh)
{
    int kol = 0;
    // пока в очереди есть номера. по ходу дела туда могут попасть ещё строки ниже
    while (!ochered.empty())
    {
        if (kol % 256 == 0)
            proveritVremya(lu);
        kol++;

        // k самый маленький номер после перестановки а str исходная строка
        int k = *ochered.begin();
        ochered.erase(ochered.begin());
        int str = lu.porjadok[k];
        double a = lu.rab[str];
        lu.rab[str] = 0;
        if (a == 0)
            continue;

        // здесь уже готов коэффициент a. дальше его вклад в строки ниже
        verh.push_back({k, a});
        const vector<ElementLU>& niz = lu.stolbcy[k].niz;

        // от первого до последнего сохранённого элемента под диагональю столбца k
        for (size_t t = 0; t < niz.size(); t++)
        {
            int j = niz[t].nomer;
            int nom = lu.nomer[j];
            // если у строки уже есть новый номер то её очередь ещё впереди
            if (nom > 0)
            {
                if (lu.rab[j] == 0)
                    ochered.insert(nom);
            }
            // иначе это кандидат на ведущую строку. метка от повторного попадания в список
            else if (lu.metka[j] != shag)
            {
                lu.metka[j] = shag;
                lu.ostalos.push_back(j);
            }

            // из остатка строки j долой уже известную часть
            lu.rab[j] -= a * niz[t].x;
            if (!isfinite(lu.rab[j]))
                throw Perepolnenie;
        }
    }
}


// ф5. разложение для транспонированной матрицы с перестановкой строк
// так потом из одного решения получится целая строка обратной
void razlozhitLU(const Matrichka& m, Razlozhenie& lu)
{
    lu.start = chrono::steady_clock::now();
    if (m.strok != m.stolbcov || m.strok < 1)
        throw NeKvadrat;
    int n = m.strok;
    // меньше n записей на n строк значит хотя бы одна строка пустая
    if (m.skolko < n)
        throw Vyrozhdena;

    // нулевой номер свободен. настоящие строки и столбцы с единицы
    lu.stolbcy.clear();
    // описания столбцов, четыре массива индексов и рабочий столбец
    long long osnova = (n + 1LL) * (sizeof(StolbecLU) + 4 * sizeof(int) + sizeof(double));
    // запас под очередь с узлами дерева и временные данные одной строки
    long long zapas = (n + 1LL) * (64 + 2 * sizeof(ElementLU) + 2 * sizeof(Zapisulka));
    proveritPamyat(osnova + zapas);
    lu.stolbcy.resize(n + 1);
    lu.nomer.assign(n + 1, 0);
    lu.porjadok.resize(n + 1);
    lu.rab.assign(n + 1, 0);
    lu.metka.assign(n + 1, 0);
    lu.ostalos.reserve(n);
    vector<int>& ostalos = lu.ostalos;
    set<int> ochered;
    long long pos = 0;
    size_t novyh = 0;

    // с первого столбца до n включительно. на каждом шаге одна новая ведущая строка
    for (int i = 1; i <= n; i++)
    {
        proveritVremya(lu);
        StolbecLU& stolbec = lu.stolbcy[i];
        ostalos.clear();
        double masshtab = 0;

        // от текущей позиции до конца строки i или массива. у транспонированной это столбец i
        while (pos < m.skolko && m.zapisulki[pos].stroka == i)
        {
            int j = m.zapisulki[pos].stolbec;
            double x = m.zapisulki[pos].znachenie;
            lu.rab[j] = x;
            if (fabs(x) > masshtab)
                masshtab = fabs(x);

            // уже выбранные строки в очередь для прямого хода. остальные пока в кандидаты
            if (lu.nomer[j] > 0)
                ochered.insert(lu.nomer[j]);
            else
            {
                lu.metka[j] = i;
                ostalos.push_back(j);
            }
            pos++;
        }

        // после местной pryamoiHod в rab остаток столбца для выбора ведущей строки
        pryamoiHod(lu, ochered, i, stolbec.verh);

        // пока gl ноль лучший кандидат тоже ноль
        int gl = 0;
        // от первого до последнего кандидата в ostalos. нужен наибольший модуль
        for (size_t t = 0; t < ostalos.size(); t++)
        {
            int j = ostalos[t];
            if (fabs(lu.rab[j]) > fabs(lu.rab[gl]))
                gl = j;
        }

        double d = lu.rab[gl];
        // здесь точность double с учётом масштаба столбца. обычный eps мог бы отсечь нужное число
        double pogreshnost = masshtab * numeric_limits<double>::epsilon() * 16;
        if (fabs(d) <= pogreshnost)
            throw Vyrozhdena;

        // одна перестановка в обе стороны чтобы не таскать целые строки по памяти
        lu.nomer[gl] = i;
        lu.porjadok[i] = gl;
        stolbec.diagonal = d;

        // снова от нулевого кандидата до конца списка. под диагональю отношение к d
        // сама единица на диагонали нижнего треугольника и так известна
        for (size_t t = 0; t < ostalos.size(); t++)
        {
            int j = ostalos[t];
            if (j != gl && lu.rab[j] != 0)
                stolbec.niz.push_back({j, lu.rab[j] / d});
            lu.rab[j] = 0;
        }

        // при разложении могут появиться новые ненулевые элементы
        novyh += stolbec.verh.capacity() + stolbec.niz.capacity();
        if (novyh >= 262144 && i < n)
        {
            // объём факторов заранее неизвестен. место под следующий кусок и рабочую строку
            proveritPamyat(zapas + 262144LL * sizeof(ElementLU));
            novyh = 0;
        }
    }
    proveritVremya(lu);
}

// для строки i нужна система aᵀ x = eᵢ где у eᵢ единица только на месте i
// после транспонирования x даёт как раз строку i обратной
void strokaObratnoi(Razlozhenie& lu, int i, vector<Zapisulka>& stroka)
{
    proveritVremya(lu);
    stroka.clear();
    set<int> ochered;
    vector<ElementLU> b;
    lu.rab[i] = 1;
    ochered.insert(lu.nomer[i]);

    // местный pryamoiHod теперь для правой части. все перестановки уже известны
    pryamoiHod(lu, ochered, 0, b);

    // с нуля до конца b. в очередь обратного хода только найденные номера
    for (size_t t = 0; t < b.size(); t++)
    {
        int k = b[t].nomer;
        lu.rab[k] = b[t].x;
        ochered.insert(k);
    }

    // пока есть номера в очереди. тут уже с самого большого к меньшим
    while (!ochered.empty())
    {
        proveritVremya(lu);
        int k = *ochered.rbegin();
        ochered.erase(k);
        const StolbecLU& stolbec = lu.stolbcy[k];
        // в строке k неизвестен только x поэтому остаток делится на диагональ
        double x = lu.rab[k] / stolbec.diagonal;
        lu.rab[k] = 0;
        if (!isfinite(x) || fabs(x) > numeric_limits<float>::max())
            throw Perepolnenie;

        // порог только для записи ответа. выше по столбцу ещё нужен исходный double
        float a = static_cast<float>(x);
        if (fabs(a) >= EPS)
            stroka.push_back({i, k, a});

        // с первого элемента над диагональю до конца списка verh. от каждого остатка минус вклад x
        for (size_t t = 0; t < stolbec.verh.size(); t++)
        {
            int j = stolbec.verh[t].nomer;
            if (lu.rab[j] == 0)
                ochered.insert(j);
            lu.rab[j] -= x * stolbec.verh[t].x;
        }
    }
}


// вход из меню ф5. в r своя копия исходных данных с пометкой «обратная»
Verdikt vyvorachivaemNaiznanku(const Matrichka& x, Matrichka& r)
{
    if (x.strok == 0)
        return {PolkaPusta, 0, "Слот пуст."};
    if (x.vid != Obychnaya)
        return {NuzhnaObychnaya, 0, "Выберите обычную матрицу."};

    try
    {
        // к моменту копирования память под l и u уже освобождена
        {
            Razlozhenie lu;
            // razlozhitLU отсюда же. если разложение не вышло то старый r цел
            razlozhitLU(x, lu);
        }

        Matrichka temp = x;
        temp.vid = Obratnaya;
        temp.vmestimost = x.skolko;
        temp.zapisulki = vydelitZapisi(x.skolko);

        // от нулевой до последней занятой записи x. запас пустых мест в копии ни к чему
        for (long long i = 0; i < x.skolko; i++)
        {
            temp.zapisulki[i] = x.zapisulki[i];
        }
        // pereezzhaem из matrichka.cpp передаёт готовый массив слоту r
        pereezzhaem(temp, r);
        return {Otlichno, 0, ""};
    }
    catch (Nastroenie kod)
    {
        return oshibkaLU(kod);
    }
    catch (const bad_alloc&)
    {
        return oshibkaLU(PamyatKonchilas);
    }
}

// проверка ф5 по выбранным строкам. в идеале исходная на обратную даёт единичную матрицу
Verdikt proverkaNaVshivost(const Matrichka& x, const Matrichka& obratnaya,
                           int vyborka, double& otklonenie)
{
    if (x.strok != obratnaya.strok || x.stolbcov != obratnaya.stolbcov)
        return {RazmeryNeTe, 0, "Размеры матриц не совпадают."};
    if (obratnaya.vid != Obratnaya || vyborka < 1)
        return {ChushVvel, 0, "Проверьте параметры проверки."};

    try
    {
        Razlozhenie lu;
        // одно разложение из razlozhitLU на всю проверку
        razlozhitLU(obratnaya, lu);
        int n = x.strok;
        if (vyborka > n)
            vyborka = n;
        vector<double> sum(n + 1, 0);
        vector<Zapisulka> stroka;
        long long pos = 0;
        double max = 0;

        // от нуля до размера выборки без правой границы. одна строка это первая
        // если их больше то промежутки примерно равны и последняя тоже в деле
        for (int t = 0; t < vyborka; t++)
        {
            int i = 1;
            if (vyborka > 1)
                i += static_cast<int>(1LL * t * (n - 1) / (vyborka - 1));

            // с прошлого pos до первой строки с номером от i и выше или до конца массива
            while (pos < x.skolko && x.zapisulki[pos].stroka < i)
                pos++;

            // минус единица заранее на диагонали. тогда в sum останется ошибка вместо произведения
            sum[i] = -1;
            // пока в x ещё есть записи именно строки i. после неё pos уже у следующей
            while (pos < x.skolko && x.zapisulki[pos].stroka == i)
            {
                int k = x.zapisulki[pos].stolbec;
                double a = x.zapisulki[pos].znachenie;
                // для x[i,k] нужна строка k обратной из местной strokaObratnoi
                strokaObratnoi(lu, k, stroka);

                // от нуля до конца этой строки обратной. у каждого столбца своя сумма
                for (size_t j = 0; j < stroka.size(); j++)
                {
                    int st = stroka[j].stolbec;
                    sum[st] += a * stroka[j].znachenie;
                }
                pos++;
            }

            // с первого столбца по n включительно. важен самый большой промах по модулю
            for (int j = 1; j <= n; j++)
            {
                if (fabs(sum[j]) > max)
                    max = fabs(sum[j]);
                sum[j] = 0;
            }
        }
        otklonenie = max;
        return {Otlichno, 0, ""};
    }
    catch (Nastroenie kod)
    {
        return oshibkaLU(kod);
    }
    catch (const bad_alloc&)
    {
        return oshibkaLU(PamyatKonchilas);
    }
}

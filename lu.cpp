#include "lu.h"
#include <cmath>
#include <limits>
#include <new>
#include <set>

using namespace std;

static void proveritVremya(const Razlozhenie& lu)
{
    if (chrono::steady_clock::now() - lu.start >= chrono::minutes(5))
        throw Zasidelis;
}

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

// в очереди номера уже выбранных ведущих строк, по возрастанию
static void pryamoiHod(Razlozhenie& lu, set<int>& ochered, int shag,
                       vector<ElementLU>& verh)
{
    int kol = 0;
    while (!ochered.empty())
    {
        if (kol % 256 == 0)
            proveritVremya(lu);
        kol++;

        int k = *ochered.begin();
        ochered.erase(ochered.begin());
        int str = lu.porjadok[k];
        double a = lu.rab[str];
        lu.rab[str] = 0;
        if (a == 0)
            continue;

        verh.push_back({k, a});
        const vector<ElementLU>& niz = lu.stolbcy[k].niz;
        for (size_t t = 0; t < niz.size(); t++)
        {
            int j = niz[t].nomer;
            int nom = lu.nomer[j];
            if (nom > 0)
            {
                if (lu.rab[j] == 0)
                    ochered.insert(nom);
            }
            else if (lu.metka[j] != shag)
            {
                lu.metka[j] = shag;
                lu.ostalos.push_back(j);
            }

            lu.rab[j] -= a * niz[t].x;
            if (!isfinite(lu.rab[j]))
                throw Perepolnenie;
        }
    }
}

void razlozhitLU(const Matrichka& m, Razlozhenie& lu)
{
    lu.start = chrono::steady_clock::now();
    if (m.strok != m.stolbcov || m.strok < 1)
        throw NeKvadrat;
    int n = m.strok;
    if (m.skolko < n)
        throw Vyrozhdena;

    // раскладываем транспонированную матрицу, чтобы получать ответ по строкам
    lu.stolbcy.clear();
    lu.stolbcy.resize(n + 1);
    lu.nomer.assign(n + 1, 0);
    lu.porjadok.resize(n + 1);
    lu.rab.assign(n + 1, 0);
    lu.metka.assign(n + 1, 0);
    vector<int>& ostalos = lu.ostalos;
    set<int> ochered;
    long long pos = 0;
    size_t novyh = 0;

    for (int i = 1; i <= n; i++)
    {
        proveritVremya(lu);
        StolbecLU& stolbec = lu.stolbcy[i];
        ostalos.clear();
        double masshtab = 0;

        // строка исходной матрицы становится столбцом транспонированной
        while (pos < m.skolko && m.zapisulki[pos].stroka == i)
        {
            int j = m.zapisulki[pos].stolbec;
            double x = m.zapisulki[pos].znachenie;
            lu.rab[j] = x;
            if (fabs(x) > masshtab)
                masshtab = fabs(x);

            if (lu.nomer[j] > 0)
                ochered.insert(lu.nomer[j]);
            else
            {
                lu.metka[j] = i;
                ostalos.push_back(j);
            }
            pos++;
        }

        pryamoiHod(lu, ochered, i, stolbec.verh);

        // выбираем наибольший по модулю элемент среди оставшихся строк
        int gl = 0;
        for (size_t t = 0; t < ostalos.size(); t++)
        {
            int j = ostalos[t];
            if (fabs(lu.rab[j]) > fabs(lu.rab[gl]))
                gl = j;
        }

        double d = lu.rab[gl];
        // eps для хранения здесь не подходит, ведущий элемент может быть очень мал
        double pogreshnost = masshtab * numeric_limits<double>::epsilon() * 16;
        if (fabs(d) <= pogreshnost)
            throw Vyrozhdena;

        lu.nomer[gl] = i;
        lu.porjadok[i] = gl;
        stolbec.diagonal = d;

        // единицы на диагонали l не храним
        for (size_t t = 0; t < ostalos.size(); t++)
        {
            int j = ostalos[t];
            if (j != gl && lu.rab[j] != 0)
                stolbec.niz.push_back({j, lu.rab[j] / d});
            lu.rab[j] = 0;
        }

        // при разложении могут появиться новые ненулевые элементы
        novyh += stolbec.verh.capacity() + stolbec.niz.capacity();
        if (novyh >= 1000000 && i < n)
        {
            proveritPamyat(1000000LL * sizeof(ElementLU));
            novyh = 0;
        }
    }
    proveritVremya(lu);
}

// решаем aᵀ x = eᵢ, получаем строку i обратной матрицы
void strokaObratnoi(Razlozhenie& lu, int i, vector<Zapisulka>& stroka)
{
    proveritVremya(lu);
    stroka.clear();
    set<int> ochered;
    vector<ElementLU> b;
    lu.rab[i] = 1;
    ochered.insert(lu.nomer[i]);

    // после разложения у каждой строки уже есть номер
    pryamoiHod(lu, ochered, 0, b);
    for (size_t t = 0; t < b.size(); t++)
    {
        int k = b[t].nomer;
        lu.rab[k] = b[t].x;
        ochered.insert(k);
    }

    // обратный ход по u, начинаем с последнего ненулевого элемента
    while (!ochered.empty())
    {
        proveritVremya(lu);
        int k = *ochered.rbegin();
        ochered.erase(k);
        const StolbecLU& stolbec = lu.stolbcy[k];
        double x = lu.rab[k] / stolbec.diagonal;
        lu.rab[k] = 0;
        if (!isfinite(x) || fabs(x) > numeric_limits<float>::max())
            throw Perepolnenie;

        // порог нуля применяем только к готовым значениям
        float a = static_cast<float>(x);
        if (fabs(a) >= EPS)
            stroka.push_back({i, k, a});

        for (size_t t = 0; t < stolbec.verh.size(); t++)
        {
            int j = stolbec.verh[t].nomer;
            if (lu.rab[j] == 0)
                ochered.insert(j);
            lu.rab[j] -= x * stolbec.verh[t].x;
        }
    }
}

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
            razlozhitLU(x, lu);
        }

        // в r остается собственная копия исходных записей
        Matrichka temp = x;
        temp.vid = Obratnaya;
        temp.vmestimost = x.skolko;
        temp.zapisulki = vydelitZapisi(x.skolko);
        for (long long i = 0; i < x.skolko; i++)
        {
            temp.zapisulki[i] = x.zapisulki[i];
        }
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
        razlozhitLU(obratnaya, lu);
        int n = x.strok;
        if (vyborka > n)
            vyborka = n;
        vector<double> sum(n + 1, 0);
        vector<Zapisulka> stroka;
        long long pos = 0;
        double max = 0;

        // выбираем строки равномерно, включая первую и последнюю
        for (int t = 0; t < vyborka; t++)
        {
            int i = 1;
            if (vyborka > 1)
                i += static_cast<int>(1LL * t * (n - 1) / (vyborka - 1));

            while (pos < x.skolko && x.zapisulki[pos].stroka < i)
                pos++;

            sum[i] = -1;
            while (pos < x.skolko && x.zapisulki[pos].stroka == i)
            {
                int k = x.zapisulki[pos].stolbec;
                double a = x.zapisulki[pos].znachenie;
                strokaObratnoi(lu, k, stroka);
                for (size_t j = 0; j < stroka.size(); j++)
                {
                    int st = stroka[j].stolbec;
                    sum[st] += a * stroka[j].znachenie;
                }
                pos++;
            }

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

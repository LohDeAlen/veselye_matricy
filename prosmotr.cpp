#include "matrichka.h"
#include "konsol.h"
#include "lu.h"
#include <new>
#include <charconv>
#include <iomanip>
#include <iostream>
#include <string>

using namespace std;

static long long pervayaZapis(const Matrichka& m, int stroka, int stolbec)
{
    Zapisulka koordinaty = {stroka, stolbec, 0};
    long long levo = 0;
    long long pravo = m.skolko;

    // двоичный поиск первой записи с нужными или следующими координатами
    while (levo < pravo)
    {
        long long seredina = levo + (pravo - levo) / 2;
        if (ranshe(m.zapisulki[seredina], koordinaty))
            levo = seredina + 1;
        else
            pravo = seredina;
    }
    return levo;
}

static void vyvestiOkno(const Matrichka& m, const Okoshko& okno)
{
    int i0 = okno.pervayaStroka;
    int j0 = okno.pervyiStolbec;
    int n = okno.strokNaEkrane;
    int p = okno.stolbcovNaEkrane;

    if (m.vid != Obychnaya)
        return;
    if (i0 < 1 || i0 > m.strok)
        return;
    if (j0 < 1 || j0 > m.stolbcov)
        return;
    if (n < 1 || p < 1)
        return;

    // у правого и нижнего края окно может быть меньше
    if (n > Okoshko::MAX_STROK)
        n = Okoshko::MAX_STROK;
    if (p > Okoshko::MAX_STOLBCOV)
        p = Okoshko::MAX_STOLBCOV;

    int i1 = i0 + n - 1;
    int j1 = j0 + p - 1;
    if (i1 > m.strok)
        i1 = m.strok;
    if (j1 > m.stolbcov)
        j1 = m.stolbcov;

    n = i1 - i0 + 1;
    p = j1 - j0 + 1;

    cout << "\nФрагмент: строки " << i0 << "–" << i1 << " из " << m.strok << ", столбцы " << j0
         << "–" << j1 << " из " << m.stolbcov << "\n\n";

    string yacheiki[Okoshko::MAX_STROK][Okoshko::MAX_STOLBCOV];
    int shirina[Okoshko::MAX_STOLBCOV] = {};
    for (int j = 0; j < p; j++)
    {
        shirina[j] = 9;
    }

    // i и j считаем от угла окна, в матрице прибавляем i0 и j0
    for (int i = 0; i < n; i++)
    {
        int str = i0 + i;
        long long pos = pervayaZapis(m, str, j0);

        while (pos < m.skolko)
        {
            const Zapisulka& z = m.zapisulki[pos];
            if (z.stroka != str || z.stolbec > j1)
                break;

            int j = z.stolbec - j0;
            char buf[32] = {};
            to_chars_result t = to_chars(buf, buf + sizeof(buf), z.znachenie);
            yacheiki[i][j].assign(buf, t.ptr);

            // оставляем пробел перед самым длинным числом
            int len = static_cast<int>(yacheiki[i][j].size()) + 1;
            if (len > shirina[j])
                shirina[j] = len;
            pos++;
        }
    }

    // номера столбцов
    const int otstup = 7;
    cout << string(otstup, ' ') << cvet(Zagolovok);
    for (int j = 0; j < p; j++)
    {
        cout << setw(shirina[j]) << j0 + j;
    }
    cout << '\n';

    // пустая ячейка означает ноль
    for (int i = 0; i < n; i++)
    {
        cout << cvet(Zagolovok) << setw(otstup) << i0 + i;
        for (int j = 0; j < p; j++)
        {
            if (yacheiki[i][j].empty())
                cout << cvet(Priglushennyi) << setw(shirina[j]) << '0';
            else
                cout << cvet(Belyi) << setw(shirina[j]) << yacheiki[i][j];
        }
        cout << '\n';
    }
    cout << cvet(Osnovnoi);
}

// получаем только нужные строки, в окно переносим не больше 80 значений
static void obratnoeOkno(const Matrichka& m, const Okoshko& okno, Razlozhenie& lu)
{
    if (lu.stolbcy.empty())
        razlozhitLU(m, lu);
    else
        lu.start = chrono::steady_clock::now();

    Zapisulka zapisi[Okoshko::MAX_STROK * Okoshko::MAX_STOLBCOV] = {};
    Matrichka fragment = {};
    fragment.strok = m.strok;
    fragment.stolbcov = m.stolbcov;
    fragment.vmestimost = Okoshko::MAX_STROK * Okoshko::MAX_STOLBCOV;
    fragment.zapisulki = zapisi;
    fragment.vid = Obychnaya;

    vector<Zapisulka> stroka;
    int i0 = okno.pervayaStroka;
    int j0 = okno.pervyiStolbec;
    for (int t = 0; t < okno.strokNaEkrane && t < Okoshko::MAX_STROK; t++)
    {
        int i = i0 + t;
        if (i > m.strok)
            break;
        strokaObratnoi(lu, i, stroka);

        int kol = static_cast<int>(stroka.size());
        for (int k = kol - 1; k >= 0; k--)
        {
            int j = stroka[k].stolbec - j0;
            if (j >= 0 && j < okno.stolbcovNaEkrane && j < Okoshko::MAX_STOLBCOV)
            {
                zapisi[fragment.skolko] = stroka[k];
                fragment.skolko++;
            }
        }
    }
    vyvestiOkno(fragment, okno);
}

void pokazhiKrasotu(const Matrichka& m, const Okoshko& okno, Razlozhenie& lu)
{
    if (m.vid == Obychnaya)
    {
        vyvestiOkno(m, okno);
        return;
    }
    if (okno.pervayaStroka < 1 || okno.pervayaStroka > m.strok)
        return;
    if (okno.pervyiStolbec < 1 || okno.pervyiStolbec > m.stolbcov)
        return;

    try
    {
        obratnoeOkno(m, okno, lu);
    }
    catch (Nastroenie kod)
    {
        lu = {};
        cout << cvet(Krasnyi) << oshibkaLU(kod).soobshchenie << '\n' << cvet(Osnovnoi);
    }
    catch (const bad_alloc&)
    {
        lu = {};
        cout << "Недостаточно памяти для просмотра.\n";
    }
}

void pokazhiKrasotu(const Matrichka& m, const Okoshko& okno)
{
    Razlozhenie lu;
    pokazhiKrasotu(m, okno, lu);
}

Adresnik sobiraemAdresa(Matrichka& m)
{
    Adresnik a = {};
    a.adresDeskriptora = &m;
    a.razmerDeskriptora = sizeof(Matrichka);
    a.adresZapisulok = m.zapisulki;
    a.razmerZapisulki = sizeof(Zapisulka);

    // память выделена и под свободные места в конце массива
    a.vsegoBait = a.razmerDeskriptora + a.razmerZapisulki * m.vmestimost;
    long long vsego = 1LL * m.strok * m.stolbcov;
    a.plotnayaFormaBait = vsego * sizeof(float);
    return a;
}

void adresaIYavki(Matrichka& m, int stranica)
{
    Adresnik a = sobiraemAdresa(m);
    cout << "Дескриптор: адрес " << a.adresDeskriptora
         << ", размер " << a.razmerDeskriptora << " байт\n";
    cout << "Записи: начало ";
    if (a.adresZapisulok == nullptr)
        cout << "—";
    else
        cout << a.adresZapisulok;

    cout << ", размер записи " << a.razmerZapisulki << " байт"
         << " (i: " << sizeof(int) << ", j: " << sizeof(int) << ", a: " << sizeof(float) << ")\n";
    cout << "Объём структуры: " << a.razmerDeskriptora << " + " << m.vmestimost
         << " × " << a.razmerZapisulki << " = " << a.vsegoBait << " байт"
         << " (занято мест " << m.skolko << " из " << m.vmestimost << ")\n";
    cout << "Плотная форма: " << m.strok << " × " << m.stolbcov
         << " × " << sizeof(float) << " = " << a.plotnayaFormaBait << " байт. ";

    long long raznica = a.plotnayaFormaBait - a.vsegoBait;
    if (raznica >= 0)
        cout << "Экономия: " << raznica << " байт\n";
    else
        cout << "Перерасход: " << -raznica << " байт\n";

    if (m.skolko == 0)
    {
        cout << "\nНенулевых элементов нет.\n";
        return;
    }

    long long stranicy = (m.skolko - 1) / ZAPISEI_NA_STRANICE + 1;
    if (stranica < 1 || stranica > stranicy)
        return;

    long long nach = (stranica - 1LL) * ZAPISEI_NA_STRANICE;
    long long kon = nach + ZAPISEI_NA_STRANICE;
    if (kon > m.skolko)
        kon = m.skolko;

    cout << cvet(Zagolovok)
         << "          №                Адрес     Смещение       i       j   Значение\n";
    for (long long i = nach; i < kon; i++)
    {
        AdresZapisulki z = {};
        z.nomer = i;
        z.adres = &m.zapisulki[i];
        z.smeshchenie = a.razmerZapisulki * i;
        z.stroka = m.zapisulki[i].stroka;
        z.stolbec = m.zapisulki[i].stolbec;
        z.znachenie = m.zapisulki[i].znachenie;

        // в массиве счет с нуля, на экране с единицы
        char buf[32] = {};
        to_chars_result t = to_chars(buf, buf + sizeof(buf), z.znachenie);
        string chislo(buf, t.ptr);
        cout << cvet(Osnovnoi) << setw(11) << z.nomer + 1
             << cvet(Biruzovyi) << setw(21) << z.adres
             << cvet(Osnovnoi) << setw(13) << z.smeshchenie
             << setw(8) << z.stroka << setw(8) << z.stolbec
             << cvet(Belyi) << "   " << chislo << '\n';
    }
    cout << cvet(Osnovnoi) << "Записи " << nach + 1 << "–" << kon << " из " << m.skolko
         << " (стр. " << stranica << " из " << stranicy << ")\n";
}

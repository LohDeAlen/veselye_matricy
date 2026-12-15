#include "matrichka.h"
#include "konsol.h"
#include <charconv>
#include <iomanip>
#include <iostream>
#include <string>

using namespace std;

static int pervayaZapis(const Matrichka& m, int stroka, int stolbec)
{
    Zapisulka koordinaty = {stroka, stolbec, 0};
    int levo = 0;
    int pravo = m.skolko;

    // двоичный поиск первой записи с нужными или следующими координатами
    while (levo < pravo)
    {
        int seredina = levo + (pravo - levo) / 2;
        if (ranshe(m.zapisulki[seredina], koordinaty))
            levo = seredina + 1;
        else
            pravo = seredina;
    }
    return levo;
}

void pokazhiKrasotu(const Matrichka& m, const Okoshko& okno)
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
        int pos = pervayaZapis(m, str, j0);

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

    int stranicy = (m.skolko - 1) / ZAPISEI_NA_STRANICE + 1;
    if (stranica < 1 || stranica > stranicy)
        return;

    int nach = (stranica - 1) * ZAPISEI_NA_STRANICE;
    int kon = nach + ZAPISEI_NA_STRANICE;
    if (kon > m.skolko)
        kon = m.skolko;

    cout << cvet(Zagolovok)
         << "       №                Адрес   Смещение       i       j   Значение\n";
    for (int i = nach; i < kon; i++)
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
        cout << cvet(Osnovnoi) << setw(8) << z.nomer + 1
             << cvet(Biruzovyi) << setw(21) << z.adres
             << cvet(Osnovnoi) << setw(11) << z.smeshchenie
             << setw(8) << z.stroka << setw(8) << z.stolbec
             << cvet(Belyi) << "   " << chislo << '\n';
    }
    cout << cvet(Osnovnoi) << "Записи " << nach + 1 << "–" << kon << " из " << m.skolko
         << " (стр. " << stranica << " из " << stranicy << ")\n";
}

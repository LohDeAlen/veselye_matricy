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

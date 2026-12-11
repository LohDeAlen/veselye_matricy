#include "matrichka.h"
#include "konsol.h"
#include <algorithm>
#include <charconv>
#include <iomanip>
#include <iostream>
#include <string>

using namespace std;

void pokazhiKrasotu(const Matrichka& m, const Okoshko& okno)
{
    int i0 = okno.pervayaStroka;
    int j0 = okno.pervyiStolbec;
    if (m.vid != Obychnaya || i0 < 1 || i0 > m.strok || j0 < 1 || j0 > m.stolbcov
        || okno.strokNaEkrane < 1 || okno.stolbcovNaEkrane < 1)
        return;

    int strok = min({okno.strokNaEkrane, Okoshko::MAX_STROK, m.strok - i0 + 1});
    int stolbcov = min({okno.stolbcovNaEkrane, Okoshko::MAX_STOLBCOV, m.stolbcov - j0 + 1});
    int i1 = i0 + strok - 1;
    int j1 = j0 + stolbcov - 1;
    cout << "\nФрагмент: строки " << i0 << "–" << i1 << " из " << m.strok
         << ", столбцы " << j0 << "–" << j1 << " из " << m.stolbcov << "\n\n";

    string yacheiki[Okoshko::MAX_STROK][Okoshko::MAX_STOLBCOV];
    int shiriny[Okoshko::MAX_STOLBCOV];
    fill_n(shiriny, stolbcov, 9);

    // Для каждой видимой строки находим первую запись внутри окна двоичным поиском.
    if (m.skolko > 0)
    {
        const Zapisulka* nachalo = m.zapisulki;
        const Zapisulka* konec = nachalo + m.skolko;
        for (int i = i0; i <= i1; ++i)
        {
            const Zapisulka* zapis = lower_bound(nachalo, konec, Zapisulka{i, j0, 0}, ranshe);
            for (; zapis != konec && zapis->stroka == i && zapis->stolbec <= j1; ++zapis)
            {
                char cifry[32];
                auto chislo = to_chars(cifry, cifry + sizeof(cifry), zapis->znachenie);
                int j = zapis->stolbec - j0;
                string& yacheika = yacheiki[i - i0][j];
                yacheika.assign(cifry, chislo.ptr);
                shiriny[j] = max(shiriny[j], 1 + static_cast<int>(yacheika.size()));
            }
        }
    }

    const int shirinaStroki = 7;
    cout << string(shirinaStroki, ' ') << cvet(Zagolovok);
    for (int j = j0; j <= j1; ++j)
        cout << setw(shiriny[j - j0]) << j;
    cout << '\n';

    for (int i = i0; i <= i1; ++i)
    {
        cout << cvet(Zagolovok) << setw(shirinaStroki) << i;
        for (int j = j0; j <= j1; ++j)
        {
            const string& yacheika = yacheiki[i - i0][j - j0];
            cout << cvet(yacheika.empty() ? Priglushennyi : Belyi)
                 << setw(shiriny[j - j0]) << (yacheika.empty() ? "0" : yacheika);
        }
        cout << '\n';
    }
    cout << cvet(Osnovnoi);
}

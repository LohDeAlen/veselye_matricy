#include "matrichka.h" // матрица, размеры окна и сравнение записей
#include "konsol.h"    // цвета для заголовков, нулей и ненулевых значений
#include <charconv>    // to_chars превращает float в текст без лишних нулей
#include <iomanip>     // setw выравнивает числа в столбцах
#include <iostream>    // cout печатает фрагмент
#include <string>      // string хранит текст, который попадёт в ячейки

using namespace std;

// двоичным поиском находим первую запись от заданных координат
static int pervayaZapis(const Matrichka& m, int stroka, int stolbec)
{
    Zapisulka koordinaty = {stroka, stolbec, 0};
    int levo = 0;
    int pravo = m.skolko;
    // правая граница указывает за последнюю проверяемую запись
    while (levo < pravo)
    {
        int seredina = levo + (pravo - levo) / 2;
        // сравнение из matrichka.h решает, какую половину диапазона оставить
        if (ranshe(m.zapisulki[seredina], koordinaty))
            levo = seredina + 1;
        else
            pravo = seredina;
    }
    return levo;
}

// печатаем один фрагмент обычной матрицы размером до 10 на 8
void pokazhiKrasotu(const Matrichka& m, const Okoshko& okno)
{
    int i0 = okno.pervayaStroka;
    int j0 = okno.pervyiStolbec;
    // у обычной матрицы проверяем, что начало окна и его размеры допустимы
    if (m.vid != Obychnaya || i0 < 1 || i0 > m.strok || j0 < 1 || j0 > m.stolbcov
        || okno.strokNaEkrane < 1 || okno.stolbcovNaEkrane < 1)
        return;

    // ближе к краю матрицы окно может получиться меньше
    int strok = okno.strokNaEkrane;
    if (strok > Okoshko::MAX_STROK) strok = Okoshko::MAX_STROK;
    if (strok > m.strok - i0 + 1) strok = m.strok - i0 + 1;

    int stolbcov = okno.stolbcovNaEkrane;
    if (stolbcov > Okoshko::MAX_STOLBCOV) stolbcov = Okoshko::MAX_STOLBCOV;
    if (stolbcov > m.stolbcov - j0 + 1) stolbcov = m.stolbcov - j0 + 1;

    int i1 = i0 + strok - 1;
    int j1 = j0 + stolbcov - 1;
    cout << "\nФрагмент: строки " << i0 << "–" << i1 << " из " << m.strok
         << ", столбцы " << j0 << "–" << j1 << " из " << m.stolbcov << "\n\n";

    string yacheiki[Okoshko::MAX_STROK][Okoshko::MAX_STOLBCOV];
    int shiriny[Okoshko::MAX_STOLBCOV];
    // сначала отводим каждому столбцу по девять позиций
    for (int j = 0; j < stolbcov; j++)
        shiriny[j] = 9;

    // собираем видимые значения и оставляем место для самых длинных чисел
    for (int i = i0; i <= i1; i++)
    {
        // для каждой строки прыгаем двоичным поиском к началу видимой части
        for (int pos = pervayaZapis(m, i, j0); pos < m.skolko; pos++)
        {
            const Zapisulka& zapis = m.zapisulki[pos];
            // дальше идут записи за правым краем окна или из другой строки
            if (zapis.stroka != i || zapis.stolbec > j1) break;

            // to_chars из <charconv> записывает число в буфер, ptr указывает за его конец
            char cifry[32];
            auto chislo = to_chars(cifry, cifry + sizeof(cifry), zapis.znachenie);
            int j = zapis.stolbec - j0;
            string& yacheika = yacheiki[i - i0][j];
            yacheika.assign(cifry, chislo.ptr);

            int shirina = 1 + static_cast<int>(yacheika.size());
            // расширяем столбец, если в нём встретилось более длинное число
            if (shirina > shiriny[j]) shiriny[j] = shirina;
        }
    }

    // сначала печатаем номера столбцов
    const int shirinaStroki = 7;
    cout << string(shirinaStroki, ' ') << cvet(Zagolovok);
    // setw из <iomanip> задаёт ширину для следующего числа в потоке
    for (int j = j0; j <= j1; ++j)
        cout << setw(shiriny[j - j0]) << j;
    cout << '\n';

    // потом печатаем строки, а на месте пропущенных ячеек ставим нули
    for (int i = i0; i <= i1; ++i)
    {
        cout << cvet(Zagolovok) << setw(shirinaStroki) << i;
        // идём по видимым столбцам этой строки
        for (int j = j0; j <= j1; ++j)
        {
            const string& yacheika = yacheiki[i - i0][j - j0];
            // сохранённое значение выводим белым, ноль рисуем серым
            if (yacheika.empty())
                cout << cvet(Priglushennyi) << setw(shiriny[j - j0]) << '0';
            else
                cout << cvet(Belyi) << setw(shiriny[j - j0]) << yacheika;
        }
        cout << '\n';
    }
    cout << cvet(Osnovnoi);
}

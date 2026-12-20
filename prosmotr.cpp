#include "matrichka.h"  // записи матрицы, размер окна и адреса для ф7
#include "konsol.h"  // cvet из konsol.cpp для заголовков нулей и обычных чисел
#include "lu.h"  // разложение и строки обратной из lu.cpp плюс vector и таймер chrono
#include <new>  // bad_alloc если разложению не хватило памяти
#include <charconv>  // to_chars для перевода числа в текст прямо в буфер
#include <iomanip>  // setw для ровных столбцов даже с разной длиной чисел
#include <iostream>  // cout для матрицы и таблицы адресов
#include <string>  // подписи и числа в ячейках в виде текста

using namespace std;

// двоичный поиск первой записи с нужной координатой или после неё
static long long pervayaZapis(const Matrichka& m, int stroka, int stolbec)
{
    Zapisulka koordinaty = {stroka, stolbec, 0};
    long long levo = 0;
    long long pravo = m.skolko;

    // сначала весь массив от 0 до skolko без правой границы. стоп когда границы сошлись
    while (levo < pravo)
    {
        long long seredina = levo + (pravo - levo) / 2;
        // ranshe из matrichka.h. если середина раньше цели то слева точно ничего нужного
        if (ranshe(m.zapisulki[seredina], koordinaty))
            levo = seredina + 1;
        else
            pravo = seredina;
    }
    // если подходящей записи нет то тут индекс сразу за массивом
    return levo;
}

// ф6. у окна свои номера от нуля а у матрицы настоящие координаты от единицы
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

    // сначала ограничение 10 на 8 потом поправка на края матрицы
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

    // текст только для видимых ячеек. десять миллиардов строковых переменных отменяются
    string yacheiki[Okoshko::MAX_STROK][Okoshko::MAX_STOLBCOV];
    int shirina[Okoshko::MAX_STOLBCOV] = {};

    // с нулевого столбца окна до p - 1. для начала каждому по 9 мест
    for (int j = 0; j < p; j++)
    {
        shirina[j] = 9;
    }

    // от нуля до n - 1 по видимым строкам. i0 + i это номер в матрице
    for (int i = 0; i < n; i++)
    {
        int str = i0 + i;
        // pervayaZapis выше в этом файле сразу к левому краю окна
        long long pos = pervayaZapis(m, str, j0);

        // от найденного места до конца массива. раньше стоп при смене строки или за j1
        while (pos < m.skolko)
        {
            const Zapisulka& z = m.zapisulki[pos];
            if (z.stroka != str || z.stolbec > j1)
                break;

            int j = z.stolbec - j0;
            char buf[32] = {};
            // у to_chars из charconv указатель ptr сразу за последним символом числа
            to_chars_result t = to_chars(buf, buf + sizeof(buf), z.znachenie);
            yacheiki[i][j].assign(buf, t.ptr);

            // одно место на пробел перед самым длинным числом
            int len = static_cast<int>(yacheiki[i][j].size()) + 1;
            if (len > shirina[j])
                shirina[j] = len;
            pos++;
        }
    }

    // небольшой отступп слева под номер строки
    const int otstup = 7;
    cout << string(otstup, ' ') << cvet(Zagolovok);
    // с нуля до последнего видимого столбца. в шапке настоящие номера от j0
    for (int j = 0; j < p; j++)
    {
        cout << setw(shirina[j]) << j0 + j;
    }
    cout << '\n';

    // с первой строки окна до последней видимой. всего n строк
    for (int i = 0; i < n; i++)
    {
        cout << cvet(Zagolovok) << setw(otstup) << i0 + i;

        // с нуля до p - 1 даже для пустых ячеек. если записи нет то на экране ноль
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


// для обратной тут временный фрагмент с настоящими координатами
static void obratnoeOkno(const Matrichka& m, const Okoshko& okno, Razlozhenie& lu)
{
    // razlozhitLU из lu.cpp нужен только на первой странице. дальше новый отсчёт времени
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

    // от верхнего края пока есть строки окна. максимум десять и стоп у нижнего края матрицы
    for (int t = 0; t < okno.strokNaEkrane && t < Okoshko::MAX_STROK; t++)
    {
        int i = i0 + t;
        if (i > m.strok)
            break;
        // strokaObratnoi из lu.cpp даёт одну строку справа налево
        strokaObratnoi(lu, i, stroka);

        int kol = static_cast<int>(stroka.size());

        // с последней записи до нулевой включительно чтобы в окне столбцы шли по возрастанию
        for (int k = kol - 1; k >= 0; k--)
        {
            int j = stroka[k].stolbec - j0;
            // в массив фрагмента только то что видно по ширине
            if (j >= 0 && j < okno.stolbcovNaEkrane && j < Okoshko::MAX_STOLBCOV)
            {
                zapisi[fragment.skolko] = stroka[k];
                fragment.skolko++;
            }
        }
    }
    // дальше тот же вывод через местную vyvestiOkno
    vyvestiOkno(fragment, okno);
}

// из main.cpp сюда приходит ещё и разложение для листания без повторного расчёта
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
        // obratnoeOkno из этого файла для обратной. у обычной сразу vyvestiOkno
        obratnoeOkno(m, okno, lu);
    }
    catch (Nastroenie kod)
    {
        lu = {};
        // текст ошибки из oshibkaLU в lu.cpp
        cout << cvet(Krasnyi) << oshibkaLU(kod).soobshchenie << '\n' << cvet(Osnovnoi);
    }
    catch (const bad_alloc&)
    {
        lu = {};
        cout << "Недостаточно памяти для просмотра.\n";
    }
}

// вариант для одиночного просмотра. разложение только до выхода из функции
void pokazhiKrasotu(const Matrichka& m, const Okoshko& okno)
{
    Razlozhenie lu;
    pokazhiKrasotu(m, okno, lu);
}


// ф7. адрес самой структуры и адрес её массива это две разные вещи
Adresnik sobiraemAdresa(Matrichka& m)
{
    Adresnik a = {};
    a.adresDeskriptora = &m;
    a.razmerDeskriptora = sizeof(Matrichka);
    a.adresZapisulok = m.zapisulki;
    a.razmerZapisulki = sizeof(Zapisulka);

    // в памяти место под всю vmestimost даже если занята только часть
    a.vsegoBait = a.razmerDeskriptora + a.razmerZapisulki * m.vmestimost;
    long long vsego = 1LL * m.strok * m.stolbcov;
    a.plotnayaFormaBait = vsego * sizeof(float);
    return a;
}

// ф7 из меню памяти. сверху общие размеры ниже одна страница записей
void adresaIYavki(Matrichka& m, int stranica)
{
    // размеры и адреса из sobiraemAdresa чуть выше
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

    // даже одна запись на хвосте это ещё одна страница
    long long stranicy = (m.skolko - 1) / ZAPISEI_NA_STRANICE + 1;
    if (stranica < 1 || stranica > stranicy)
        return;

    long long nach = (stranica - 1LL) * ZAPISEI_NA_STRANICE;
    long long kon = nach + ZAPISEI_NA_STRANICE;
    if (kon > m.skolko)
        kon = m.skolko;

    cout << cvet(Zagolovok)
         << "          №                Адрес     Смещение       i       j   Значение\n";

    // от nach до kon не включая kon. максимум десять записей и стоп у конца массива
    for (long long i = nach; i < kon; i++)
    {
        AdresZapisulki z = {};
        z.nomer = i;
        z.adres = &m.zapisulki[i];
        // смещение в байтах от начала массива. у первой записи ноль
        z.smeshchenie = a.razmerZapisulki * i;
        z.stroka = m.zapisulki[i].stroka;
        z.stolbec = m.zapisulki[i].stolbec;
        z.znachenie = m.zapisulki[i].znachenie;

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

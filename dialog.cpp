#include "dialog.h"
#include "konsol.h"
#include <iostream>
#include <cstdlib>
#include <cerrno>
#include <climits>
#include <cmath>

using namespace std;

static bool da(const string& s)
{
    return s == "д" || s == "Д" || s == "y" || s == "Y";
}

static bool net(const string& s)
{
    return s == "н" || s == "Н" || s == "n" || s == "N";
}

static void ubratProbely(string& s)
{
    size_t nachalo = s.find_first_not_of(" \t\r");
    if (nachalo == string::npos)
    {
        s.clear();
        return;
    }

    size_t konec = s.find_last_not_of(" \t\r");
    s = s.substr(nachalo, konec - nachalo + 1);
}

static void pokazatSpravku()
{
    cout << "Введите ответ и нажмите Enter. B или «назад» — отмена, Q — выход.\n"
         << "В поле слота B выбирает слот B. Файл: n m k, затем k строк i j a.\n"
         << "Пример: 5 10 1, на следующей строке 2 3 4.5.\n"
         << "Операции [2]: выберите действие и два слота A, B или R. Результат — в R.\n"
         << "Обращение [3]: выберите квадратную матрицу. Проверка по запросу.\n"
         << "Запись [6]: выберите слот и введите путь к файлу.\n"
         << "Память [5]: N/P — следующая/предыдущая страница, G — к номеру записи.\n"
         << "Просмотр [4]: N/P — вниз/вверх, </> — влево/вправо, G — перейти к (i, j).\n";
}

static void sprositOVyhode()
{
    string otvet;
    while (true)
    {
        cout << "Матрицы в памяти будут потеряны. Выйти (д/н)? ";
        if (!getline(cin, otvet))
            throw Vyhod;
        if (da(otvet))
            throw Vyhod;
        if (net(otvet))
            return;
    }
}

string vopros(const string& tekst, bool vyborSlota, const char* panel)
{
    string s;
    while (true)
    {
        podgotovitStrokuKomand(panel);
        cout << tekst;
        if (!getline(cin, s))
            throw Vyhod;
        ubratStrokuKomand(panel);
        ubratProbely(s);

        if (s == "назад")
            throw Nazad;

        // при выборе слота буква b обозначает вторую матрицу
        if (!vyborSlota && (s == "B" || s == "b"))
            throw Nazad;
        if (s == "H" || s == "h")
        {
            pokazatSpravku();
            continue;
        }
        if (s == "Q" || s == "q")
        {
            sprositOVyhode();
            continue;
        }
        return s;
    }
}

bool podtverdit(const string& tekst)
{
    while (true)
    {
        string s = vopros(tekst);
        if (da(s))
            return true;
        if (net(s))
            return false;
        cout << "Введите д или н.\n";
    }
}

int celoe(const string& tekst, int minimum, int maksimum, const char* panel)
{
    while (true)
    {
        string otvet = vopros(tekst, false, panel);
        size_t pos = 0;
        int x = 0;

        if (celoePole(otvet, pos, x))
        {
            bool vNorme = x >= minimum && x <= maksimum;
            if (vNorme && konecStroki(otvet, pos))
                return x;
        }

        cout << "Введите целое число от " << minimum << " до " << maksimum << ".\n";
    }
}

static bool granicaPolya(const string& tekst, size_t poziciya)
{
    if (poziciya == tekst.size())
        return true;
    if (poziciya > tekst.size())
        return false;

    char c = tekst[poziciya];
    return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f' || c == '\n';
}

bool razdelitel(const string& tekst, size_t poziciya)
{
    if (poziciya >= tekst.size())
        return false;

    char c = tekst[poziciya];
    return c == ' ' || c == '\t';
}

bool konecStroki(const string& tekst, size_t poziciya)
{
    return tekst.find_first_not_of(" \t\r\v\f\n", poziciya) == string::npos;
}

bool dlinnoePole(const string& tekst, size_t& poziciya, long long& x)
{
    const char* nachalo = tekst.c_str() + poziciya;
    char* konec = nullptr;
    errno = 0;
    long long chislo = strtoll(nachalo, &konec, 10);
    if (konec == nachalo || errno == ERANGE)
        return false;

    // проверяем символ сразу за числом
    size_t dalshe = konec - tekst.c_str();
    if (!granicaPolya(tekst, dalshe))
        return false;
    x = chislo;
    poziciya = dalshe;
    return true;
}

bool celoePole(const string& tekst, size_t& poziciya, int& x)
{
    size_t pos = poziciya;
    long long chislo = 0;
    if (!dlinnoePole(tekst, pos, chislo))
        return false;
    if (chislo < INT_MIN || chislo > INT_MAX)
        return false;

    x = static_cast<int>(chislo);
    poziciya = pos;
    return true;
}

static bool desyatichnoePole(const string& tekst, size_t nachalo, size_t konec)
{
    // пропускаем только десятичную запись
    for (size_t i = nachalo; i < konec; i++)
    {
        if (tekst[i] == 'x' || tekst[i] == 'X')
            return false;
    }
    return true;
}

bool drobnoePole(const string& tekst, size_t& poziciya, float& x)
{
    const char* nachalo = tekst.c_str() + poziciya;
    char* konec = nullptr;
    float chislo = strtof(nachalo, &konec);
    if (konec == nachalo || !isfinite(chislo))
        return false;

    // проверяем символ сразу за числом
    size_t dalshe = konec - tekst.c_str();
    if (!granicaPolya(tekst, dalshe))
        return false;
    if (!desyatichnoePole(tekst, poziciya, dalshe))
        return false;
    x = chislo;
    poziciya = dalshe;
    return true;
}

bool chislo(const string& tekst, double& x)
{
    const char* nachalo = tekst.c_str();
    char* konec = nullptr;
    double chislo = strtod(nachalo, &konec);
    if (konec == nachalo || !isfinite(chislo))
        return false;

    size_t dalshe = konec - nachalo;
    if (!konecStroki(tekst, dalshe))
        return false;
    if (!desyatichnoePole(tekst, 0, dalshe))
        return false;
    x = chislo;
    return true;
}

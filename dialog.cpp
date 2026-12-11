#include "dialog.h"
#include "konsol.h"
#include <iostream>
#include <sstream>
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

string vopros(const string& tekst, bool vyborSlota, const char* panel)
{
    string s;
    while (true)
    {
        podgotovitStrokuKomand(panel);
        cout << tekst;
        if (!prochitatStroku(s)) throw Vyhod;
        ubratStrokuKomand(panel);
        size_t nach = s.find_first_not_of(" \t\r");
        if (nach == string::npos) s.clear();
        else s = s.substr(nach, s.find_last_not_of(" \t\r") - nach + 1);

        if (s == "назад" || (!vyborSlota && (s == "B" || s == "b")))
            throw Nazad;
        if (s == "H" || s == "h")
        {
            cout << "Введите ответ и нажмите Enter. B или «назад» — отмена, Q — выход.\n"
                 << "В поле слота B выбирает слот B. Файл: n m k, затем k строк i j a.\n"
                 << "Пример: 5 10 1, на следующей строке 2 3 4.5.\n"
                 << "Просмотр [4]: N/P — вниз/вверх, </> — влево/вправо, G — перейти к (i, j).\n";
        }
        else if (s == "Q" || s == "q")
        {
            while (true)
            {
                cout << "Матрицы в памяти будут потеряны. Выйти (д/н)? ";
                if (!prochitatStroku(s) || da(s)) throw Vyhod;
                if (net(s)) break;
            }
        }
        else return s;
    }
}

bool podtverdit(const string& tekst)
{
    while (true)
    {
        string s = vopros(tekst);
        if (da(s)) return true;
        if (net(s)) return false;
        cout << "Введите д или н.\n";
    }
}

int celoe(const string& tekst, int minimum, int maksimum, const char* panel)
{
    while (true)
    {
        istringstream in(vopros(tekst, false, panel));
        int x;
        char lishnee;
        if (in >> x && !(in >> lishnee) && x >= minimum && x <= maksimum)
            return x;
        cout << "Введите целое число от " << minimum << " до " << maksimum << ".\n";
    }
}

bool chislo(const string& tekst, double& x)
{
    istringstream in(tekst);
    char lishnee;
    return (in >> x) && isfinite(x) && !(in >> lishnee);
}

#include "dialog.h"
#include "konsol.h"
#include <iostream>
#include <sstream>
#include <cmath>

using namespace std;

// понимаем русские и английские ответы в обоих регистрах
static bool da(const string& s)
{
    return s == "д" || s == "Д" || s == "y" || s == "Y";
}

static bool net(const string& s)
{
    return s == "н" || s == "Н" || s == "n" || s == "N";
}

// убираем пробелы по краям, внутри строки они могут быть частью имени файла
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

// справка подсказывает команды и показывает пример файла
static void pokazatSpravku()
{
    cout << "Введите ответ и нажмите Enter. B или «назад» — отмена, Q — выход.\n"
         << "В поле слота B выбирает слот B. Файл: n m k, затем k строк i j a.\n"
         << "Пример: 5 10 1, на следующей строке 2 3 4.5.\n"
         << "Просмотр [4]: N/P — вниз/вверх, </> — влево/вправо, G — перейти к (i, j).\n";
}

// переспрашиваем, пока пользователь не ответит да или нет
static void sprositOVyhode()
{
    string otvet;
    while (true)
    {
        cout << "Матрицы в памяти будут потеряны. Выйти (д/н)? ";
        if (!prochitatStroku(otvet) || da(otvet)) throw Vyhod;
        if (net(otvet)) return;
    }
}

// сначала разбираем команды, потом отдаём обычный ответ
string vopros(const string& tekst, bool vyborSlota, const char* panel)
{
    string s;
    while (true)
    {
        podgotovitStrokuKomand(panel);
        cout << tekst;
        if (!prochitatStroku(s)) throw Vyhod;
        ubratStrokuKomand(panel);
        ubratProbely(s);

        // при выборе слота буква b обозначает слот
        if (s == "назад" || (!vyborSlota && (s == "B" || s == "b")))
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

// используем для подтверждения замены матрицы и повторной загрузки файла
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

// ждём одно целое число в заданных границах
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

// читаем одно конечное число, лишние символы считаем ошибкой
bool chislo(const string& tekst, double& x)
{
    istringstream in(tekst);
    char lishnee;
    if (!(in >> x) || !isfinite(x)) return false;
    return !(in >> lishnee);
}

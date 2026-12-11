#include "dialog.h"  // команды выхода и функции для вопросов
#include "konsol.h"  // читаем строку в терминале и рисуем полосу команд
#include <iostream> // cout выводит вопросы и справку
#include <sstream>   // istringstream разбирает ответ на числа
#include <cmath>     // isfinite проверяет, что число конечное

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
    // если во всей строке только пробелы, ответ считаем пустым
    if (nachalo == string::npos)
    {
        s.clear();
        return;
    }

    size_t konec = s.find_last_not_of(" \t\r");
    // substr из <string> оставляет только часть между первым и последним символами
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
        // если ввода больше нет или ответ да, передаём команду выхода в меню
        if (!prochitatStroku(otvet) || da(otvet)) throw Vyhod;
        // ответ нет возвращает нас к тому вопросу, на котором нажали q
        if (net(otvet)) return;
    }
}

// сначала разбираем команды, потом отдаём обычный ответ
string vopros(const string& tekst, bool vyborSlota, const char* panel)
{
    string s;
    // после справки или отказа от выхода снова задаём тот же вопрос
    while (true)
    {
        // konsol.cpp рисует подсказку под вопросом, после ответа убираем её
        podgotovitStrokuKomand(panel);
        cout << tekst;
        if (!prochitatStroku(s)) throw Vyhod;
        ubratStrokuKomand(panel);
        ubratProbely(s);

        // при выборе слота буква b обозначает слот
        if (s == "назад" || (!vyborSlota && (s == "B" || s == "b")))
            throw Nazad;
        // h показывает справку прямо из текущего диалога
        if (s == "H" || s == "h")
        {
            pokazatSpravku();
            continue;
        }
        // q открывает подтверждение выхода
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
    // произвольный текст не считается ответом, спрашиваем снова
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
    // повторяем вопрос, пока ответ нельзя принять как целое число
    while (true)
    {
        istringstream in(vopros(tekst, false, panel));
        int x;
        char lishnee;
        // число должно входить в диапазон, после него допускаются только пробелы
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
    // isfinite из <cmath> отсекает бесконечность и специальные числовые значения
    if (!(in >> x) || !isfinite(x)) return false;
    // если поток нашёл ещё символ, значит число было только частью ответа
    return !(in >> lishnee);
}

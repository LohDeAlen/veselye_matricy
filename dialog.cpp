#include "dialog.h"  // команды выхода и функции для вопросов
#include "konsol.h"  // рисуем полосу команд
#include <iostream> // cin читает ответы, cout выводит вопросы и справку
#include <cstdlib>  // strtol, strtof и strtod превращают текст в числа
#include <cerrno>   // errno и erange нужны для проверки слишком большого целого
#include <climits>  // границы значений int
#include <cmath>    // isfinite проверяет, что число конечное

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
        if (!getline(cin, otvet) || da(otvet)) throw Vyhod;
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
        if (!getline(cin, s)) throw Vyhod;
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
        string otvet = vopros(tekst, false, panel);
        size_t poziciya = 0;
        int x;
        // число должно входить в диапазон, после него допускаются только пробелы
        if (celoePole(otvet, poziciya, x) && konecStroki(otvet, poziciya)
            && x >= minimum && x <= maksimum)
            return x;
        cout << "Введите целое число от " << minimum << " до " << maksimum << ".\n";
    }
}

// после поля ждём конец строки или пробельный символ
static bool granicaPolya(const string& tekst, size_t poziciya)
{
    return poziciya == tekst.size() ||
           tekst.find_first_of(" \t\r\v\f\n", poziciya) == poziciya;
}

bool razdelitel(const string& tekst, size_t poziciya)
{
    return poziciya < tekst.size() && (tekst[poziciya] == ' ' || tekst[poziciya] == '\t');
}

bool konecStroki(const string& tekst, size_t poziciya)
{
    return tekst.find_first_not_of(" \t\r\v\f\n", poziciya) == string::npos;
}

// strtol из <cstdlib> даёт число и адрес первого символа после него
bool celoePole(const string& tekst, size_t& poziciya, int& x)
{
    const char* nachalo = tekst.c_str() + poziciya;
    char* konec;
    errno = 0;
    long chislo = strtol(nachalo, &konec, 10);
    if (konec == nachalo || errno == ERANGE || chislo < INT_MIN || chislo > INT_MAX)
        return false;

    size_t dalshe = konec - tekst.c_str();
    if (!granicaPolya(tekst, dalshe)) return false;
    x = static_cast<int>(chislo);
    poziciya = dalshe;
    return true;
}

// strtof и strtod умеют читать шестнадцатеричные числа, здесь ждём десятичные
static bool desyatichnoePole(const string& tekst, size_t nachalo, size_t konec)
{
    return tekst.find_first_of("xX", nachalo) >= konec;
}

// для файла читаем сразу во float, так сохраняется округление у границ типа
bool drobnoePole(const string& tekst, size_t& poziciya, float& x)
{
    const char* nachalo = tekst.c_str() + poziciya;
    char* konec;
    float chislo = strtof(nachalo, &konec);
    if (konec == nachalo || !isfinite(chislo)) return false;

    size_t dalshe = konec - tekst.c_str();
    if (!granicaPolya(tekst, dalshe) || !desyatichnoePole(tekst, poziciya, dalshe))
        return false;
    x = chislo;
    poziciya = dalshe;
    return true;
}

// читаем одно конечное число, лишние символы считаем ошибкой
bool chislo(const string& tekst, double& x)
{
    const char* nachalo = tekst.c_str();
    char* konec;
    double chislo = strtod(nachalo, &konec);
    if (konec == nachalo || !isfinite(chislo)) return false;

    size_t dalshe = konec - nachalo;
    if (!konecStroki(tekst, dalshe) || !desyatichnoePole(tekst, 0, dalshe))
        return false;
    x = chislo;
    return true;
}

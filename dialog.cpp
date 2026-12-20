#include "dialog.h"  // наши вопросы и две команды для выхода из диалога
#include "konsol.h"  // панель с подсказками под вопросом
#include <iostream>  // cin для ответа с клавиатуры и cout для текста вопроса
#include <cstdlib>  // strtoll для целого числа и strtof со strtod для дробных
#include <cerrno>  // по errno и ERANGE видно что число не влезло в long long
#include <climits>  // границы int перед переходом от long long к int
#include <cmath>  // isfinite отсеивает бесконечность и nan

using namespace std;

// короткое да в обеих раскладках для подтверждения и выхода
static bool da(const string& s)
{
    return s == "д" || s == "Д" || s == "y" || s == "Y";
}

// а это варианты нет для тех же вопросов в dialog.cpp
static bool net(const string& s)
{
    return s == "н" || s == "Н" || s == "n" || s == "N";
}

// пробелы по краям лишние а внутри пути к файлу вполне законные
static void ubratProbely(string& s)
{
    size_t nachalo = s.find_first_not_of(" \t\r");
    // если кроме пробелов ничего нет то и вырезать нечего
    if (nachalo == string::npos)
    {
        s.clear();
        return;
    }

    size_t konec = s.find_last_not_of(" \t\r");
    s = s.substr(nachalo, konec - nachalo + 1);
}

// справка по h прямо посреди вопроса из vopros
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

// свой вопрос без vopros иначе ещё одна q опять привела бы сюда
static void sprositOVyhode()
{
    string otvet;

    // после q до ответа д или н. при конце ввода тоже выход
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


// отсюда в main.cpp уходит либо обычный ответ либо команда через throw
string vopros(const string& tekst, bool vyborSlota, const char* panel)
{
    string s;

    // до первого обычного ответа. после справки или отказа от выхода вопрос тот же
    // назад и выход прерывают диалог целиком
    while (true)
    {
        // обе функции для строки команд из konsol.cpp
        podgotovitStrokuKomand(panel);
        cout << tekst;
        if (!getline(cin, s))
            throw Vyhod;
        ubratStrokuKomand(panel);
        // тут уже местная ubratProbely
        ubratProbely(s);

        if (s == "назад")
            throw Nazad;

        // в выборе слота b это матрица. для отмены там есть слово «назад»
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

// для замены слота или файла нужен явный ответ из местных da и net
bool podtverdit(const string& tekst)
{
    // с первого вопроса до да или нет. отмена и выход через vopros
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

// общий ввод целого для пунктов меню размеров и номеров записей
int celoe(const string& tekst, int minimum, int maksimum, const char* panel)
{
    // пока нет целого в заданных границах без хвоста. отмена как в vopros
    while (true)
    {
        string otvet = vopros(tekst, false, panel);
        size_t pos = 0;
        int x = 0;

        // celoePole отсюда же отдаёт число и место сразу за ним
        if (celoePole(otvet, pos, x))
        {
            bool vNorme = x >= minimum && x <= maksimum;
            if (vNorme && konecStroki(otvet, pos))
                return x;
        }

        cout << "Введите целое число от " << minimum << " до " << maksimum << ".\n";
    }
}

// после числа годится конец текста или пробельный символ
static bool granicaPolya(const string& tekst, size_t poziciya)
{
    if (poziciya == tekst.size())
        return true;
    if (poziciya > tekst.size())
        return false;

    char c = tekst[poziciya];
    return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f' || c == '\n';
}

// между полями файла правила строже чем в конце строки
bool razdelitel(const string& tekst, size_t poziciya)
{
    if (poziciya >= tekst.size())
        return false;

    char c = tekst[poziciya];
    return c == ' ' || c == '\t';
}

// если дальше одни пробелы то полей больше нет
bool konecStroki(const string& tekst, size_t poziciya)
{
    return tekst.find_first_not_of(" \t\r\v\f\n", poziciya) == string::npos;
}

// длинные номера для заголовка файла и поиска записи в ф7
bool dlinnoePole(const string& tekst, size_t& poziciya, long long& x)
{
    const char* nachalo = tekst.c_str() + poziciya;
    char* konec = nullptr;
    errno = 0;
    long long chislo = strtoll(nachalo, &konec, 10);
    if (konec == nachalo || errno == ERANGE)
        return false;

    // после 12 в «12кг» указатель как раз на к. такое число не годится
    size_t dalshe = konec - tekst.c_str();
    if (!granicaPolya(tekst, dalshe))
        return false;
    x = chislo;
    poziciya = dalshe;
    return true;
}

// у координат и пунктов меню диапазон обычного int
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

// strtof и strtod из cstdlib понимают ещё и шестнадцатеричные числа. здесь они лишние
static bool desyatichnoePole(const string& tekst, size_t nachalo, size_t konec)
{
    // от nachalo до konec без правой границы. при x или X сразу отказ от записи вида 0x...
    for (size_t i = nachalo; i < konec; i++)
    {
        if (tekst[i] == 'x' || tekst[i] == 'X')
            return false;
    }
    return true;
}

// значение для ячейки из ф1 или ф2. дальше в строке могут быть другие поля
bool drobnoePole(const string& tekst, size_t& poziciya, float& x)
{
    const char* nachalo = tekst.c_str() + poziciya;
    char* konec = nullptr;
    float chislo = strtof(nachalo, &konec);
    if (konec == nachalo || !isfinite(chislo))
        return false;

    // конец числа ещё не гарантия конца поля. проверка та же что в celoePole
    size_t dalshe = konec - tekst.c_str();
    if (!granicaPolya(tekst, dalshe))
        return false;
    if (!desyatichnoePole(tekst, poziciya, dalshe))
        return false;
    x = chislo;
    poziciya = dalshe;
    return true;
}

// для процента в ф3 нужен весь ответ целиком и точность double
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

#include "konsol.h"  // названия цветов и функции для экрана
#include <iostream>  // cout для текста и flush для вывода без задержки

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>  // режимы консоли windows, кодировка и ширина окна
#else
#include <cstdlib>  // getenv для типа терминала из переменной TERM
#include <poll.h>  // проверка готовой строки без ожидания во время ф5
#include <sys/ioctl.h>  // запрос размера окна через ioctl
#include <unistd.h>  // isatty и номера стандартных потоков ввода и вывода
#endif

using namespace std;

// если вместо окна файл то цветовые коды в нём ни к чему
static bool terminal = false;

#ifdef _WIN32
static HANDLE vyvod = INVALID_HANDLE_VALUE;
static UINT kodovayaStranicaVvoda = 0;
static UINT kodovayaStranicaVyvoda = 0;
static DWORD rezhimVyvoda = 0;
#endif

// настройка один раз при запуске из main.cpp
void nastroitKonsol()
{
#ifdef _WIN32
    // старые настройки нужны в zavershitKonsol при выходе
    vyvod = GetStdHandle(STD_OUTPUT_HANDLE);
    HANDLE vvod = GetStdHandle(STD_INPUT_HANDLE);
    DWORD rezhimVvoda = 0;
    bool konsolnyiVvod = GetConsoleMode(vvod, &rezhimVvoda) != 0;
    if (konsolnyiVvod)
    {
        kodovayaStranicaVvoda = GetConsoleCP();
        SetConsoleCP(CP_UTF8);
    }
    if (!GetConsoleMode(vyvod, &rezhimVyvoda))
        return;

    kodovayaStranicaVyvoda = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
    if (konsolnyiVvod)
    {
        // эти флаги нужны чтобы консоль понимала команды цвета и курсора
        DWORD novyiRezhim = rezhimVyvoda;
        novyiRezhim |= ENABLE_PROCESSED_OUTPUT;
        novyiRezhim |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        terminal = SetConsoleMode(vyvod, novyiRezhim) != 0;
    }
#else
    // в linux оба потока должны быть связаны с терминалом
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO))
        return;
    const char* tip = getenv("TERM");
    if (tip != nullptr && string(tip) != "dumb")
        terminal = true;
#endif
}

// на выходе цвет по умолчанию и прежние кодировки консоли
void zavershitKonsol()
{
    if (terminal)
        cout << "\033[0m" << flush;
#ifdef _WIN32
    if (terminal)
        SetConsoleMode(vyvod, rezhimVyvoda);
    if (kodovayaStranicaVvoda != 0)
        SetConsoleCP(kodovayaStranicaVvoda);
    if (kodovayaStranicaVyvoda != 0)
        SetConsoleOutputCP(kodovayaStranicaVyvoda);
#endif
}

// cvet из этого файла возвращает код для cout. сам текст идёт следом
const char* cvet(Cvet ton)
{
    if (!terminal)
        return "";
    // в кодах 38 отвечает за буквы а 48 за фон. после двойки красный зелёный синий
    switch (ton)
    {
        case Osnovnoi:
            return "\033[22;38;2;212;212;212;48;2;30;30;30m";
        case Zagolovok:
            return "\033[1;38;2;97;175;239m";
        case Priglushennyi:
            return "\033[22;38;2;138;143;152m";
        case Zheltyi:
            return "\033[22;38;2;229;192;123m";
        case Belyi:
            return "\033[1;38;2;255;255;255m";
        case Biruzovyi:
            return "\033[22;38;2;86;211;196m";
        case Krasnyi:
            return "\033[22;38;2;224;108;117m";
        case Polosa:
            return "\033[22;38;2;30;30;30;48;2;212;212;212m";
    }
    return "";
}

// сначала очистка экрана потом курсор в левый верхний угол
void ochistitEkran()
{
    if (terminal)
        cout << cvet(Osnovnoi) << "\033[2J\033[H";
    else
        cout << '\n';
}

// если ширина неизвестна то запасной вариант на 106 знакомест
int shirinaKonsoli()
{
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info = {};
    if (!terminal)
        return 106;
    if (GetConsoleScreenBufferInfo(vyvod, &info))
        return info.srWindow.Right - info.srWindow.Left + 1;
#else
    if (!terminal)
        return 106;
    winsize razmer = {};
    int kod = ioctl(STDOUT_FILENO, TIOCGWINSZ, &razmer);
    if (kod == 0 && razmer.ws_col != 0)
        return razmer.ws_col;
#endif
    return 106;
}

// для отступов в меню нужна длина надписи в символах
int dlinaTeksta(const string& tekst)
{
    int dlina = 0;
    // от нулевого байта до последнего. в utf-8 у русской буквы два байта
    // второй попадает в диапазон 128..191 и второй раз в длину не идёт
    for (size_t i = 0; i < tekst.size(); i++)
    {
        unsigned char b = static_cast<unsigned char>(tekst[i]);
        if (b < 128 || b >= 192)
            dlina++;
    }
    return dlina;
}

// цвет полосы до края строки. потом опять обычный текст
void vyvestiPolosu(const string& tekst)
{
    cout << cvet(Polosa) << tekst;
    if (terminal)
        cout << "\033[K";
    cout << cvet(Osnovnoi);
}

// подсказка для vopros из dialog.cpp только если вся строчка влезает
void podgotovitStrokuKomand(const char* panel)
{
    if (!terminal || panel == nullptr)
        return;
    int dlina = dlinaTeksta(panel);
    if (dlina >= shirinaKonsoli())
        return;

    // панель на две строки ниже вопроса. потом курсор на две строки вверх
    cout << "\n\n";
    vyvestiPolosu(panel);
    cout << "\033[2F";
}

// после ответа всё ниже курсора уже лишнее
void ubratStrokuKomand(const char* panel)
{
    if (terminal && panel)
        cout << "\033[J";
}

// отмена расчёта по enter. команды из файла или канала остаются для обычного меню
bool nazhatEnter()
{
#ifdef _WIN32
    HANDLE vvod = GetStdHandle(STD_INPUT_HANDLE);
    DWORD kol = 0;
    if (!GetNumberOfConsoleInputEvents(vvod, &kol))
        return false;

    // только события уже в очереди до первого нажатия enter или конца очереди
    for (DWORD i = 0; i < kol; i++)
    {
        INPUT_RECORD zapis = {};
        DWORD prochitano = 0;
        if (!ReadConsoleInputW(vvod, &zapis, 1, &prochitano) || prochitano == 0)
            break;
        if (zapis.EventType != KEY_EVENT)
            continue;
        const KEY_EVENT_RECORD& klavisha = zapis.Event.KeyEvent;
        if (klavisha.bKeyDown && klavisha.wVirtualKeyCode == VK_RETURN)
            return true;
    }
    return false;
#else
    if (!isatty(STDIN_FILENO))
        return false;
    // в обычном терминале linux строка доступна после enter. ноль значит без ожидания
    pollfd vvod = {STDIN_FILENO, POLLIN, 0};
    if (poll(&vvod, 1, 0) <= 0 || !(vvod.revents & POLLIN))
        return false;
    string stroka;
    return static_cast<bool>(getline(cin, stroka));
#endif
}

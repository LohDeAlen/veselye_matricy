#include "konsol.h"
#include <iostream>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <cstdlib>
#include <sys/ioctl.h>
#include <unistd.h>
#endif

using namespace std;

static bool terminal = false;

#ifdef _WIN32
static HANDLE vyvod = INVALID_HANDLE_VALUE;
static UINT kodovayaStranicaVvoda = 0;
static UINT kodovayaStranicaVyvoda = 0;
static DWORD rezhimVyvoda = 0;
#endif

void nastroitKonsol()
{
#ifdef _WIN32
    // запоминаем настройки для выхода из программы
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
        DWORD novyiRezhim = rezhimVyvoda;
        novyiRezhim |= ENABLE_PROCESSED_OUTPUT;
        novyiRezhim |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        terminal = SetConsoleMode(vyvod, novyiRezhim) != 0;
    }
#else
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO))
        return;
    const char* tip = getenv("TERM");
    if (tip != nullptr && string(tip) != "dumb")
        terminal = true;
#endif
}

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

const char* cvet(Cvet ton)
{
    if (!terminal)
        return "";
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

void ochistitEkran()
{
    if (terminal)
        cout << cvet(Osnovnoi) << "\033[2J\033[H";
    else
        cout << '\n';
}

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

int dlinaTeksta(const string& tekst)
{
    int dlina = 0;
    // в utf-8 у буквы может быть несколько байтов, считаем только первый
    for (size_t i = 0; i < tekst.size(); i++)
    {
        unsigned char b = static_cast<unsigned char>(tekst[i]);
        if (b < 128 || b >= 192)
            dlina++;
    }
    return dlina;
}

void vyvestiPolosu(const string& tekst)
{
    cout << cvet(Polosa) << tekst;
    if (terminal)
        cout << "\033[K";
    cout << cvet(Osnovnoi);
}

void podgotovitStrokuKomand(const char* panel)
{
    if (!terminal || panel == nullptr)
        return;
    int dlina = dlinaTeksta(panel);
    if (dlina >= shirinaKonsoli())
        return;

    // рисуем панель и возвращаем курсор к вопросу
    cout << "\n\n";
    vyvestiPolosu(panel);
    cout << "\033[2F";
}

void ubratStrokuKomand(const char* panel)
{
    if (terminal && panel)
        cout << "\033[J";
}

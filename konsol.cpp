#include "konsol.h" // цвета, команды терминала и интерфейс чтения строки
#include <iostream> // cin и cout для ввода и вывода

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h> // функции консоли windows для режима вывода, ширины окна и unicode
#else
#include <cstdlib>     // getenv читает тип терминала из переменной среды
#include <sys/ioctl.h> // ioctl запрашивает ширину окна
#include <unistd.h>    // isatty проверяет, связан ли поток с терминалом
#endif

using namespace std;

// включаем оформление только в обычном терминале
static bool terminal = false;

#ifdef _WIN32
// запоминаем настройки windows, чтобы вернуть их при выходе
static HANDLE vyvod = INVALID_HANDLE_VALUE;
static HANDLE vvod = INVALID_HANDLE_VALUE;
static bool konsolnyiVvod = false;
static UINT kodovayaStranica = 0;
static DWORD rezhimVyvoda = 0;
#endif

void nastroitKonsol()
{
#ifdef _WIN32
    // находим консоль windows и включаем utf-8 и ansi-команды
    vyvod = GetStdHandle(STD_OUTPUT_HANDLE);
    vvod = GetStdHandle(STD_INPUT_HANDLE);
    DWORD rezhimVvoda;
    konsolnyiVvod = GetConsoleMode(vvod, &rezhimVvoda) != 0;
    // если вывод перенаправили, системные настройки окна менять незачем
    if (!GetConsoleMode(vyvod, &rezhimVyvoda)) return;

    kodovayaStranica = GetConsoleOutputCP();
    SetConsoleOutputCP(CP_UTF8);
    // включаем команды оформления, когда и ввод, и вывод идут через консоль
    if (konsolnyiVvod)
    {
        DWORD novyiRezhim = rezhimVyvoda | ENABLE_PROCESSED_OUTPUT |
                            ENABLE_VIRTUAL_TERMINAL_PROCESSING;
        terminal = SetConsoleMode(vyvod, novyiRezhim) != 0;
    }
#else
    // isatty из <unistd.h> проверяет оба потока
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) return;
    // getenv из <cstdlib> читает тип терминала, режим dumb оставляем без оформления
    const char* tip = getenv("TERM");
    if (tip != nullptr && string(tip) != "dumb")
        terminal = true;
#endif
}

// возвращаем обычные цвета и прежние системные настройки
void zavershitKonsol()
{
    // код сброса цвета отправляем сразу, flush выталкивает его из буфера
    if (terminal) cout << "\033[0m" << flush;
#ifdef _WIN32
    // через <windows.h> восстанавливаем лишь те настройки, которые удалось прочитать или изменить
    if (terminal) SetConsoleMode(vyvod, rezhimVyvoda);
    if (kodovayaStranica != 0) SetConsoleOutputCP(kodovayaStranica);
#endif
}

// код цвета идёт в тот же поток, что и текст
const char* cvet(Cvet ton)
{
    // пустая строка позволяет печатать обычный текст в файл без цветовых кодов
    if (!terminal) return "";
    // каждому цвету соответствует своя ansi-команда
    switch (ton)
    {
        case Osnovnoi:      return "\033[22;38;2;212;212;212;48;2;30;30;30m";
        case Zagolovok:     return "\033[1;38;2;97;175;239m";
        case Priglushennyi: return "\033[22;38;2;138;143;152m";
        case Zheltyi:       return "\033[22;38;2;229;192;123m";
        case Belyi:         return "\033[1;38;2;255;255;255m";
        case Biruzovyi:     return "\033[22;38;2;86;211;196m";
        case Krasnyi:       return "\033[22;38;2;224;108;117m";
        case Polosa:       return "\033[22;38;2;30;30;30;48;2;212;212;212m";
    }
    return "";
}

// в терминале чистим экран, в перенаправленном выводе ставим пустую строку
void ochistitEkran()
{
    // первая команда стирает экран, вторая ставит курсор в начало
    if (terminal) cout << cvet(Osnovnoi) << "\033[2J\033[H";
    else cout << '\n';
}

// берём ширину окна у системы или используем 106 колонок по умолчанию
int shirinaKonsoli()
{
#ifdef _WIN32
    CONSOLE_SCREEN_BUFFER_INFO info;
    // вызов из <windows.h> возвращает координаты видимых краёв окна
    if (terminal && GetConsoleScreenBufferInfo(vyvod, &info))
        return info.srWindow.Right - info.srWindow.Left + 1;
#else
    winsize razmer{};
    // ioctl из <sys/ioctl.h> записывает число видимых колонок в razmer
    if (terminal && ioctl(STDOUT_FILENO, TIOCGWINSZ, &razmer) == 0 && razmer.ws_col != 0)
        return razmer.ws_col;
#endif
    return 106;
}

// считаем символы в подписях по первым байтам utf-8
int dlinaTeksta(const string& tekst)
{
    int dlina = 0;
    // в utf-8 байты продолжения начинаются с 10, их не считаем отдельно
    for (unsigned char bajt : tekst)
        if ((bajt & 0xC0) != 0x80) ++dlina;
    return dlina;
}

// докрашиваем полосу до правого края и возвращаем обычный цвет
void vyvestiPolosu(const string& tekst)
{
    cout << cvet(Polosa) << tekst;
    // команда очистки до конца строки заполняет остаток текущим фоном
    if (terminal) cout << "\033[K";
    cout << cvet(Osnovnoi);
}

void podgotovitStrokuKomand(const char* panel)
{
    // для узкого окна или перенаправленного вывода оставляем только сам вопрос
    if (!terminal || !panel || dlinaTeksta(panel) >= shirinaKonsoli()) return;
    // рисуем подсказку ниже вопроса, потом возвращаем курсор к вводу
    cout << "\n\n";
    vyvestiPolosu(panel);
    cout << "\033[2F";
}

// после ответа убираем старую подсказку с экрана
void ubratStrokuKomand(const char* panel)
{
    if (terminal && panel) cout << "\033[J";
}

#ifdef _WIN32
// в windows читаем строку кусочками и переводим её из utf-16 в utf-8
static bool prochitatStrokuWindows(string& stroka)
{
    // перед системным чтением сразу выводим вопрос из буфера cout
    cout.flush();

    wstring shirokaya;
    wchar_t bufer[256];
    DWORD prochitano;
    // вызов из <windows.h> даёт до 256 символов за раз, читаем до перевода строки
    do
    {
        if (!ReadConsoleW(vvod, bufer, 256, &prochitano, nullptr) || prochitano == 0)
            return false;
        shirokaya.append(bufer, prochitano);
    } while (shirokaya.back() != L'\n');

    // сначала убираем перевод строки, затем убираем возврат каретки, если он пришёл
    shirokaya.pop_back();
    if (!shirokaya.empty() && shirokaya.back() == L'\r')
        shirokaya.pop_back();

    int dlina = static_cast<int>(shirokaya.size());
    // первый вызов из <windows.h> считает длину utf-8, второй заполняет готовую строку
    int bajtov = WideCharToMultiByte(CP_UTF8, 0, shirokaya.data(), dlina,
                                    nullptr, 0, nullptr, nullptr);
    stroka.resize(bajtov);
    if (bajtov > 0)
        WideCharToMultiByte(CP_UTF8, 0, shirokaya.data(), dlina,
                            stroka.data(), bajtov, nullptr, nullptr);
    return true;
}
#endif

// для консоли windows используем её ввод, в остальных случаях читаем через getline
bool prochitatStroku(string& stroka)
{
#ifdef _WIN32
    if (konsolnyiVvod) return prochitatStrokuWindows(stroka);
#endif
    // getline из <string> читает строку из стандартного потока cin
    if (!getline(cin, stroka)) return false;
    return true;
}

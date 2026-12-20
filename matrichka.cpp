#include "matrichka.h"  // устройство матрицы и общий предел числа записей
#include <new>  // bad_alloc при нехватке места
#include <algorithm>  // min для самого строгого ограничения памяти
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>  // доступная память windows и предел выделения для процесса
#else
#include <fstream>  // доступная память linux и ограничения контейнера
#include <sys/resource.h>  // getrlimit для ограничения адресного пространства
#include <unistd.h>  // размер страницы для перевода в байты
#endif

using namespace std;

// сколько ещё можно занять. старые слоты уже в памяти пока новая матрица не готова
static long long svobodno()
{
    const long long neizvestno = -1;
    long long bait = neizvestno;
#ifdef _WIN32
    MEMORYSTATUSEX info = {};
    info.dwLength = sizeof(info);
    if (GlobalMemoryStatusEx(&info))
    {
        bait = min(info.ullAvailPhys, info.ullAvailPageFile);
        bait = min(bait, static_cast<long long>(info.ullAvailVirtual));
    }
#else
    ifstream f("/proc/meminfo");
    string pole;
    long long kb = 0;
    // от начала файла до доступной памяти или конца списка
    while (f >> pole)
    {
        if (pole == "MemAvailable:")
        {
            if (f >> kb)
                bait = kb * 1024;
            break;
        }
    }

    // память всей машины иногда куда больше лимита контейнера
    ifstream limit("/sys/fs/cgroup/memory.max");
    ifstream zanyato("/sys/fs/cgroup/memory.current");
    long long predel = 0, tek = 0;
    if (limit >> predel && zanyato >> tek)
    {
        ifstream stat("/sys/fs/cgroup/memory.stat");
        long long x = 0;
        // до размера неактивного файлового кеша либо конца списка
        while (stat >> pole >> x)
        {
            if (pole == "inactive_file")
            {
                tek -= x;
                break;
            }
        }
        if (bait == neizvestno || predel - tek < bait)
            bait = max(0LL, predel - tek);
    }

    rlimit ram = {};
    if (getrlimit(RLIMIT_AS, &ram) == 0 && ram.rlim_cur != RLIM_INFINITY)
    {
        ifstream proc("/proc/self/statm");
        long long stranic = 0;
        long razmer = sysconf(_SC_PAGESIZE);
        if (razmer > 0 && proc >> stranic)
        {
            long long ostatok = static_cast<long long>(ram.rlim_cur) - stranic * razmer;
            if (bait == neizvestno || ostatok < bait)
                bait = max(0LL, ostatok);
        }
    }
#endif
    // при неизвестном лимите окончательное решение за new
    if (bait == neizvestno)
        return neizvestno;
    // небольшой запас на служебные расходы и изменения между проверкой и new
    return bait - min(bait / 100, 64LL * 1024 * 1024);
}

// только новые массивы которые нужны одновременно. уже занятое второй раз не в счёт
long long dostupnoZapisei(long long vremenno)
{
    long long bait = svobodno();
    if (bait < 0)
        return -1;
    if (bait <= vremenno)
        return 0;
    return (bait - vremenno) / sizeof(Zapisulka);
}

// оценка не гарантирует что найдётся непрерывный участок. bad_alloc всё равно нужен
void proveritPamyat(long long bait)
{
    if (bait < 1024 * 1024)
        return;
    long long est = svobodno();
    if (est >= 0 && bait > est)
        throw bad_alloc();
}

// у ф4 результат может занять все ячейки включая те где на входе были нули
Zapisulka* vydelitZapisi(long long kol, long long vremenno)
{
    if (kol < 0 || kol > 1LL * MAX_RAZMER * MAX_RAZMER)
        throw bad_alloc();
    if (kol == 0)
        return nullptr;
    proveritPamyat(kol * sizeof(Zapisulka) + vremenno);
    return new Zapisulka[kol];
}

// для ф1–ф3 до десятой части всех ячеек
int limitZapisei(int strok, int stolbcov)
{
    // при 100000 на 100000 уже 10 миллиардов ячеек. отсюда 1LL до умножения
    long long vsego = 1LL * strok * stolbcov;
    long long limit = vsego / 10;

    if (limit > MAX_ZAPISEI)
        return MAX_ZAPISEI;

    return static_cast<int>(limit);
}

// после delete[] в описании матрицы не должно остаться старого адреса
void otpuskaemNaVolyu(Matrichka& m)
{
    delete[] m.zapisulki;
    m = {};
}

// переезд без копии массива. если адреса совпали то переезжать некуда
void pereezzhaem(Matrichka& otkuda, Matrichka& kuda)
{
    if (&otkuda == &kuda)
        return;

    // очистка старого содержимого через otpuskaemNaVolyu отсюда же
    otpuskaemNaVolyu(kuda);

    // у массива один хозяин. иначе на выходе два delete[] на один адрес
    kuda = otkuda;
    otkuda = {};
}

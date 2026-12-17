#include "matrichka.h"
#include <new>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <fstream>
#endif

using namespace std;

// оценка перед крупным выделением, сам new тоже может отказать
void proveritPamyat(long long bait)
{
    if (bait < 1024 * 1024)
        return;

#ifdef _WIN32
    MEMORYSTATUSEX info = {};
    info.dwLength = sizeof(info);
    if (GlobalMemoryStatusEx(&info))
    {
        if (static_cast<unsigned long long>(bait) > info.ullAvailPhys)
            throw bad_alloc();
    }
#else
    ifstream f("/proc/meminfo");
    string pole;
    long long kb = 0;
    while (f >> pole)
    {
        if (pole == "MemAvailable:")
        {
            if (f >> kb && bait > kb * 1024)
                throw bad_alloc();
            break;
        }
    }

    // в контейнере памяти может быть меньше, чем у всей системы
    ifstream limit("/sys/fs/cgroup/memory.max");
    ifstream zanyato("/sys/fs/cgroup/memory.current");
    long long max = 0, tek = 0;
    if (limit >> max && zanyato >> tek)
    {
        ifstream stat("/sys/fs/cgroup/memory.stat");
        long long x = 0;
        while (stat >> pole >> x)
        {
            if (pole == "inactive_file")
            {
                tek -= x;
                break;
            }
        }
        if (bait > max - tek)
            throw bad_alloc();
    }
#endif
}

Zapisulka* vydelitZapisi(long long kol)
{
    if (kol < 0 || kol > 1LL * MAX_RAZMER * MAX_RAZMER)
        throw bad_alloc();
    if (kol == 0)
        return nullptr;
    long long razm = sizeof(Zapisulka);
    proveritPamyat(kol * razm);
    return new Zapisulka[kol];
}

int limitZapisei(int strok, int stolbcov)
{
    // в самой большой матрице 10 миллиардов ячеек
    long long vsego = 1LL * strok * stolbcov;
    long long limit = vsego / 10;

    if (limit > MAX_ZAPISEI)
        return MAX_ZAPISEI;

    return static_cast<int>(limit);
}

void otpuskaemNaVolyu(Matrichka& m)
{
    delete[] m.zapisulki;
    m = {};
}

void pereezzhaem(Matrichka& otkuda, Matrichka& kuda)
{
    if (&otkuda == &kuda)
        return;

    otpuskaemNaVolyu(kuda);

    // передаем указатель и убираем его из старой матрицы
    kuda = otkuda;
    otkuda = {};
}

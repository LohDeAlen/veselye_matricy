#include "matrichka.h"  // устройство матрицы и общий предел числа записей
#include <new>  // nothrow для проверки нехватки памяти при копировании

// для ф1–ф3 годится меньший из двух пределов. десятая часть ячеек или 200 млн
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

// общий подсчёт для ф7 и ф9. запас в конце массива тоже занимает память
long long skolkoVesit(const Matrichka& m)
{
    return sizeof(Matrichka) + sizeof(Zapisulka) * m.vmestimost;
}

// ф9. у пустой полки есть только имя а у нулевой матрицы ещё и размеры
Spravochka chtoNaPolochkah(const Polochka& polka)
{
    Spravochka s = {};
    s.imya = polka.imya;
    s.pustaya = polka.pustaya;
    if (s.pustaya)
        return s;

    const Matrichka& m = polka.matrichka;
    s.strok = m.strok;
    s.stolbcov = m.stolbcov;
    s.skolko = m.skolko;
    long long vsego = 1LL * m.strok * m.stolbcov;
    s.plotnost = 100.0 * m.skolko / vsego;
    s.bait = skolkoVesit(m);
    return s;
}

// ф10. новая полка со своим массивом даже если у исходной стоит пометка обратной
Verdikt kseroksim(const Polochka& otkuda, Polochka& kuda)
{
    if (otkuda.pustaya)
        return {PolkaPusta, 0, "Исходный слот пуст."};
    if (&otkuda == &kuda)
        return {ChushVvel, 0, "Выберите другой слот для копии."};

    const Matrichka& m = otkuda.matrichka;
    Matrichka kopiya = {m.strok, m.stolbcov, m.skolko, m.skolko, m.vid, nullptr};
    if (m.skolko > 0)
    {
        kopiya.zapisulki = new (std::nothrow) Zapisulka[m.skolko];
        if (kopiya.zapisulki == nullptr)
            return {PamyatKonchilas, 0, "Недостаточно памяти для копии. Слот не изменён."};

        // от нулевой до последней занятой записи. свободный хвост копии ни к чему
        for (int i = 0; i < m.skolko; i++)
            kopiya.zapisulki[i] = m.zapisulki[i];
    }

    // старый массив уходит только когда новая копия целиком готова
    pereezzhaem(kopiya, kuda.matrichka);
    kuda.pustaya = false;
    return {Otlichno, 0, ""};
}

// ф11. имя полки остаётся на месте а массив уходит через otpuskaemNaVolyu выше
void vynosimMusor(Polochka& polka)
{
    otpuskaemNaVolyu(polka.matrichka);
    polka.pustaya = true;
}

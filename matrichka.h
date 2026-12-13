#ifndef MATRICHKA_H
#define MATRICHKA_H

#include <string>

const int MAX_RAZMER = 100000;
const int MAX_ZAPISEI = 10000000;
const float EPS = 0.000001f;

enum Vid : unsigned char
{
    Obychnaya,
    Obratnaya
};

enum Nastroenie : unsigned char
{
    Otlichno,
    Peredumal,
    ChushVvel,
    PolkaPusta,
    RazmeryNeTe,
    NuzhnaObychnaya,
    NeKvadrat,
    Vyrozhdena,
    NeRazrezhennaya,
    NeVlezaet,
    PamyatKonchilas,
    Perepolnenie,
    Zasidelis,
    FailNeOtkrylsya,
    FailKrivoi,
    FailNeZapisalsya
};

// координаты считаем с единицы
struct Zapisulka
{
    int stroka;
    int stolbec;
    float znachenie;
};

// сначала сравниваем строки, потом столбцы
inline bool ranshe(const Zapisulka& a, const Zapisulka& b)
{
    if (a.stroka == b.stroka)
        return a.stolbec < b.stolbec;
    return a.stroka < b.stroka;
}

// в массиве храним только ненулевые элементы
struct Matrichka
{
    int strok;
    int stolbcov;
    int skolko;     // занято записей
    int vmestimost; // выделено мест
    Vid vid;
    Zapisulka* zapisulki;
};

struct Polochka
{
    char imya;
    bool pustaya;
    Matrichka matrichka;
};

// границы видимой части матрицы
struct Okoshko
{
    static constexpr int MAX_STROK = 10;
    static constexpr int MAX_STOLBCOV = 8;

    int pervayaStroka = 1;
    int pervyiStolbec = 1;
    int strokNaEkrane = MAX_STROK;
    int stolbcovNaEkrane = MAX_STOLBCOV;
};

// данные для генерации
struct Receptik
{
    int strok;
    int stolbcov;
    double plotnost;
    float minimum;
    float maksimum;
};

struct Verdikt
{
    Nastroenie nastroenie;
    int strokaFaila;
    std::string soobshchenie;
};

int limitZapisei(int strok, int stolbcov);
void otpuskaemNaVolyu(Matrichka& m);
void pereezzhaem(Matrichka& otkuda, Matrichka& kuda);

Verdikt nabivaemRuchkami(Matrichka& m);
Verdikt tyanemIzFaila(const std::string& put, Matrichka& m);
Verdikt skolkoGenerirovat(const Receptik& recept, int& skolko);
Verdikt kidaemKubiki(const Receptik& recept, Matrichka& m);

void pokazhiKrasotu(const Matrichka& m, const Okoshko& okno);

#endif

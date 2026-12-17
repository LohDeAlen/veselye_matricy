#ifndef MATRICHKA_H
#define MATRICHKA_H

#include <string>

const int MAX_RAZMER = 100000;
// предел для исходной матрицы при заполнении 10 %
const int MAX_ZAPISEI = static_cast<int>(1LL * MAX_RAZMER * MAX_RAZMER / 10);
const float EPS = 0.000001f;

enum Vid : unsigned char
{
    Obychnaya,
    Obratnaya
};

enum Fokus : unsigned char
{
    Plyus,
    Minus,
    Umnozhit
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
    long long skolko;     // занято записей
    long long vmestimost; // выделено мест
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

// сведения о выделенной памяти
struct Adresnik
{
    void* adresDeskriptora;
    long long razmerDeskriptora;
    void* adresZapisulok;
    long long razmerZapisulki;
    long long vsegoBait;
    long long plotnayaFormaBait;
};

struct AdresZapisulki
{
    long long nomer;
    void* adres;
    long long smeshchenie;
    int stroka;
    int stolbec;
    float znachenie;
};

struct Verdikt
{
    Nastroenie nastroenie;
    int strokaFaila;
    std::string soobshchenie;
};

void proveritPamyat(long long bait);
Zapisulka* vydelitZapisi(long long kol);
int limitZapisei(int strok, int stolbcov);
void otpuskaemNaVolyu(Matrichka& m);
void pereezzhaem(Matrichka& otkuda, Matrichka& kuda);

Verdikt nabivaemRuchkami(Matrichka& m);
Verdikt tyanemIzFaila(const std::string& put, Matrichka& m);
Verdikt skolkoGenerirovat(const Receptik& recept, int& skolko);
Verdikt kidaemKubiki(const Receptik& recept, Matrichka& m);

Verdikt proveritOperandy(const Matrichka& x, const Matrichka& y, Fokus fokus);
long long skolkoUmnozhenii(const Matrichka& x, const Matrichka& y);
Verdikt kolduemArifmetiku(const Matrichka& x, const Matrichka& y, Fokus fokus, Matrichka& r);

Verdikt vyvorachivaemNaiznanku(const Matrichka& x, Matrichka& r);
Verdikt proverkaNaVshivost(const Matrichka& x, const Matrichka& obratnaya,
                          int vyborka, double& otklonenie);
Verdikt pryachemVFail(const Matrichka& m, const std::string& put);

const int ZAPISEI_NA_STRANICE = 10;
Adresnik sobiraemAdresa(Matrichka& m);
void adresaIYavki(Matrichka& m, int stranica);
void pokazhiKrasotu(const Matrichka& m, const Okoshko& okno);

#endif

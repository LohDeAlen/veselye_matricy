#ifndef MATRICHKA_H
#define MATRICHKA_H

#include <string>  // путь к файлу и текст ответа в Verdikt

// предел для каждой стороны отдельно
const int MAX_RAZMER = 100000;
// предел на матрицу в этой версии проекта
const int MAX_ZAPISEI = 200000000;
// если модуль строго меньше eps то это ноль
const float EPS = 0.000001f;

// варианты для поля vid из Matrichka
enum Vid : unsigned char
{
    Obychnaya,
    Obratnaya
};

// выбор действия для ф4 из operacii.cpp
enum Fokus : unsigned char
{
    Plyus,
    Minus,
    Umnozhit
};

// код результата для меню. подробности в Verdikt ниже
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

// одна ненулевая ячейка. оба номера с единицы
struct Zapisulka
{
    int stroka;
    int stolbec;
    float znachenie;
};

// ranshe прямо здесь в заголовке. сначала строка а при равенстве столбец
// такой порядок нужен и сортировке из postroenie.cpp и слиянию из operacii.cpp
inline bool ranshe(const Zapisulka& a, const Zapisulka& b)
{
    if (a.stroka == b.stroka)
        return a.stolbec < b.stolbec;
    return a.stroka < b.stroka;
}

// в самой структуре только описание и адрес. основной вес в массиве записей
struct Matrichka
{
    int strok;
    int stolbcov;
    int skolko;     // занято записей
    int vmestimost; // выделено мест
    // у обратной в массиве исходные числа. отличить её можно по vid
    Vid vid;
    Zapisulka* zapisulki;
};

// пустой слот и готовая матрица из одних нулей это разные вещи
struct Polochka
{
    char imya;
    bool pustaya;
    Matrichka matrichka;
};

// угол и размеры видимой части для ф6
struct Okoshko
{
    static constexpr int MAX_STROK = 10;
    static constexpr int MAX_STOLBCOV = 8;

    int pervayaStroka = 1;
    int pervyiStolbec = 1;
    int strokNaEkrane = MAX_STROK;
    int stolbcovNaEkrane = MAX_STOLBCOV;
};

// параметры для генератора из postroenie.cpp
struct Receptik
{
    int strok;
    int stolbcov;
    double plotnost;
    float minimum;
    float maksimum;
};

// размеры в байтах для ф7 вместе с оценкой полной матрицы
struct Adresnik
{
    void* adresDeskriptora;
    long long razmerDeskriptora;
    void* adresZapisulok;
    long long razmerZapisulki;
    long long vsegoBait;
    long long plotnayaFormaBait;
};

// одна строчка на экране памяти. смещение от начала массива в байтах
struct AdresZapisulki
{
    int nomer;
    void* adres;
    long long smeshchenie;
    int stroka;
    int stolbec;
    float znachenie;
};

// д9. одна строка таблицы ф9 без копии самой матрицы
struct Spravochka
{
    char imya;
    bool pustaya;
    int strok;
    int stolbcov;
    int skolko;
    double plotnost;
    long long bait;
};

// помимо кода тут текст для меню и номер строки если ошибка в файле
struct Verdikt
{
    Nastroenie nastroenie;
    int strokaFaila;
    std::string soobshchenie;
};


// из matrichka.cpp — лимит входа, очистка и передача массива другому слоту
int limitZapisei(int strok, int stolbcov);
void otpuskaemNaVolyu(Matrichka& m);
void pereezzhaem(Matrichka& otkuda, Matrichka& kuda);

// тоже из matrichka.cpp — память и работа со слотами ф9–ф11
long long skolkoVesit(const Matrichka& m);
Spravochka chtoNaPolochkah(const Polochka& polka);
Verdikt kseroksim(const Polochka& otkuda, Polochka& kuda);
void vynosimMusor(Polochka& polka);

// из postroenie.cpp — ф1 с клавиатуры, ф2 из файла и ф3 случайно
Verdikt nabivaemRuchkami(Matrichka& m);
Verdikt tyanemIzFaila(const std::string& put, Matrichka& m);
Verdikt skolkoGenerirovat(const Receptik& recept, int& skolko);
Verdikt kidaemKubiki(const Receptik& recept, Matrichka& m);

// из operacii.cpp — ф4 от проверки размеров до готового результата
Verdikt proveritOperandy(const Matrichka& x, const Matrichka& y, Fokus fokus);
long long skolkoUmnozhenii(const Matrichka& x, const Matrichka& y);
Verdikt kolduemArifmetiku(const Matrichka& x, const Matrichka& y, Fokus fokus, Matrichka& r);

// из lu.cpp — ф5 и проверка произведения на обратную
Verdikt vyvorachivaemNaiznanku(const Matrichka& x, Matrichka& r);
Verdikt proverkaNaVshivost(const Matrichka& x, const Matrichka& obratnaya,
                          int vyborka, double& otklonenie);

// из zapis.cpp — ф8 для обоих видов матрицы
Verdikt pryachemVFail(const Matrichka& m, const std::string& put);

// из prosmotr.cpp — адреса для ф7 и окно матрицы для ф6
const int ZAPISEI_NA_STRANICE = 10;
Adresnik sobiraemAdresa(Matrichka& m);
void adresaIYavki(Matrichka& m, int stranica);
void pokazhiKrasotu(const Matrichka& m, const Okoshko& okno);

#endif

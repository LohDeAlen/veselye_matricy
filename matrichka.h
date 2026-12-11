#ifndef MATRICHKA_H
#define MATRICHKA_H

#include <string> // std::string хранит сообщение об ошибке и путь к файлу

// ограничения по размеру, числу записей и порогу нуля
const int MAX_RAZMER = 100000;
const int MAX_ZAPISEI = 10000000;
const float EPS = 0.000001f;

// помечаем вид матрицы, сейчас строим обычные
enum Vid : unsigned char { Obychnaya, Obratnaya };

// по этому коду меню узнаёт, чем закончилась операция
enum Nastroenie : unsigned char
{
    Otlichno, Peredumal, ChushVvel, PolkaPusta, RazmeryNeTe,
    NuzhnaObychnaya, NeKvadrat, Vyrozhdena, NeRazrezhennaya,
    NeVlezaet, PamyatKonchilas, Perepolnenie, Zasidelis,
    FailNeOtkrylsya, FailKrivoi, FailNeZapisalsya
};

// один ненулевой элемент с координатами от единицы
struct Zapisulka
{
    int stroka;
    int stolbec;
    float znachenie;
};

// сравниваем сначала строки, потом столбцы
inline bool ranshe(const Zapisulka& a, const Zapisulka& b)
{
    // внутри одной строки порядок определяется только столбцом
    if (a.stroka == b.stroka) return a.stolbec < b.stolbec;
    return a.stroka < b.stroka;
}

// здесь размер матрицы и указатель на один массив записей
// skolko — сколько записей сейчас в массиве, vmestimost — сколько влезет
struct Matrichka
{
    int strok;
    int stolbcov;
    int skolko;
    int vmestimost;
    Vid vid;
    Zapisulka* zapisulki;
};

// слот для одной матрицы, может быть пустым
struct Polochka
{
    char imya;
    bool pustaya;
    Matrichka matrichka;
};

// какая часть матрицы видна на экране и откуда её показываем
struct Okoshko
{
    static constexpr int MAX_STROK = 10;
    static constexpr int MAX_STOLBCOV = 8;

    int pervayaStroka = 1;
    int pervyiStolbec = 1;
    int strokNaEkrane = MAX_STROK;
    int stolbcovNaEkrane = MAX_STOLBCOV;
};

// всё, что спрашиваем перед случайной генерацией
struct Receptik
{
    int strok;
    int stolbcov;
    double plotnost;
    float minimum;
    float maksimum;
};

// результат операции и пояснение, для ошибки в файле ещё есть номер строки
struct Verdikt
{
    Nastroenie nastroenie;
    int strokaFaila;
    std::string soobshchenie;
};

// общие операции с массивом записей
int limitZapisei(int strok, int stolbcov);
void otpuskaemNaVolyu(Matrichka& m);
void pereezzhaem(Matrichka& otkuda, Matrichka& kuda);

// строим матрицу вручную, из файла или случайным образом
Verdikt nabivaemRuchkami(Matrichka& m);
Verdikt tyanemIzFaila(const std::string& put, Matrichka& m);
Verdikt skolkoGenerirovat(const Receptik& recept, int& skolko);
Verdikt kidaemKubiki(const Receptik& recept, Matrichka& m);

// показываем фрагмент обычной матрицы
void pokazhiKrasotu(const Matrichka& m, const Okoshko& okno);

#endif

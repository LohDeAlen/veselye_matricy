#ifndef KONSOL_H
#define KONSOL_H

#include <string>  // надписи в меню и на полосе подсказок

// для каждого цвета свой код в cvet из konsol.cpp
enum Cvet
{
    Osnovnoi,
    Zagolovok,
    Priglushennyi,
    Zheltyi,
    Belyi,
    Biruzovyi,
    Krasnyi,
    Polosa
};

// всё ниже из konsol.cpp. настройки на входе и выходе плюс оформление экранов
void nastroitKonsol();
void zavershitKonsol();
bool nazhatEnter();
void ochistitEkran();
int shirinaKonsoli();
int dlinaTeksta(const std::string& tekst);
const char* cvet(Cvet ton);
void vyvestiPolosu(const std::string& tekst);
void podgotovitStrokuKomand(const char* panel);
void ubratStrokuKomand(const char* panel);

#endif

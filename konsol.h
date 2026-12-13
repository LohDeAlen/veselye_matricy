#ifndef KONSOL_H
#define KONSOL_H

#include <string>

// цвета текста и панелей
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

void nastroitKonsol();
void zavershitKonsol();
void ochistitEkran();
int shirinaKonsoli();
int dlinaTeksta(const std::string& tekst);
const char* cvet(Cvet ton);
void vyvestiPolosu(const std::string& tekst);
void podgotovitStrokuKomand(const char* panel);
void ubratStrokuKomand(const char* panel);

#endif

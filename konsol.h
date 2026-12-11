#ifndef KONSOL_H
#define KONSOL_H

#include <string>

// выбираем цвет по тому, что рисуем на экране
enum Cvet
{
    Osnovnoi, Zagolovok, Priglushennyi, Zheltyi, Belyi, Biruzovyi, Krasnyi, Polosa
};

// этими функциями меню рисует экран и читает строки
void nastroitKonsol();
void zavershitKonsol();
void ochistitEkran();
int shirinaKonsoli();
int dlinaTeksta(const std::string& tekst);
const char* cvet(Cvet ton);
void vyvestiPolosu(const std::string& tekst);
void podgotovitStrokuKomand(const char* panel);
void ubratStrokuKomand(const char* panel);
bool prochitatStroku(std::string& stroka);

#endif

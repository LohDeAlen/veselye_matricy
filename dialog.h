#ifndef DIALOG_H
#define DIALOG_H

#include <string>  // текст вопроса и ответа плюс позиция в строке через std::size_t

// эти команды из dialog.cpp ловит main.cpp даже из глубины вложенного меню
enum Komanda
{
    Nazad,
    Vyhod
};

// вопросы и проверка ответа из dialog.cpp
std::string vopros(const std::string& tekst, bool vyborSlota = false, const char* panel = nullptr);
int celoe(const std::string& tekst, int minimum, int maksimum, const char* panel = nullptr);
bool podtverdit(const std::string& tekst);
bool chislo(const std::string& tekst, double& x);

// тоже из dialog.cpp. после удачного чтения позиция сразу за числом
bool dlinnoePole(const std::string& tekst, std::size_t& poziciya, long long& x);
bool celoePole(const std::string& tekst, std::size_t& poziciya, int& x);
bool drobnoePole(const std::string& tekst, std::size_t& poziciya, float& x);
bool razdelitel(const std::string& tekst, std::size_t poziciya);
bool konecStroki(const std::string& tekst, std::size_t poziciya);

#endif

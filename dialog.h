#ifndef DIALOG_H
#define DIALOG_H

#include <string>

enum Komanda { Nazad, Vyhod };
std::string vopros(const std::string& tekst, bool vyborSlota = false,
                   const char* panel = nullptr);
int celoe(const std::string& tekst, int minimum, int maksimum, const char* panel = nullptr);
bool podtverdit(const std::string& tekst);
bool chislo(const std::string& tekst, double& x);

#endif

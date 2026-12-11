#ifndef DIALOG_H
#define DIALOG_H

#include <string> // std::string нужен для текста вопросов и ответов

// эти команды прерывают текущий вопрос и передают управление меню
enum Komanda { Nazad, Vyhod };

// здесь всё для вопросов, проверок чисел и подтверждений
std::string vopros(const std::string& tekst, bool vyborSlota = false,
                   const char* panel = nullptr);
int celoe(const std::string& tekst, int minimum, int maksimum, const char* panel = nullptr);
bool podtverdit(const std::string& tekst);
bool chislo(const std::string& tekst, double& x);

#endif

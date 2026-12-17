#include "../matrichka.h"  // описание матрицы и функции ф3 и ф6
#include "../konsol.h"  // настройка консоли из konsol.cpp
#include <chrono>  // секунды для двух этапов
#include <iostream>  // cout и flush для сообщений перед расчётом
#include <new>  // bad_alloc на случай нехватки памяти

using namespace std;
using Chasy = chrono::steady_clock;

// из selected.cpp. весь результат помещается в одно окно ф6
void vyborochno(const Matrichka& m, double otvet[][Okoshko::MAX_STOLBCOV]);

// только для показа первого окна. за его пределами значения неизвестны
static void pokazat(const Matrichka& m, const double otvet[][Okoshko::MAX_STOLBCOV])
{
    Okoshko okno;
    Zapisulka zapisi[Okoshko::MAX_STROK * Okoshko::MAX_STOLBCOV];
    Matrichka fragment = {m.strok, m.stolbcov, 0, 80, Obychnaya, zapisi};
    // от верхней строки окна до десятой включительно
    for (int i = 0; i < okno.strokNaEkrane; i++)
    {
        // слева направо до восьмого столбца. в массиве индексы с нуля
        for (int j = 0; j < okno.stolbcovNaEkrane; j++)
        {
            float x = static_cast<float>(otvet[i][j]);
            if (x != 0)
                zapisi[fragment.skolko++] = {i + 1, j + 1, x};
        }
    }
    // ф6 из prosmotr.cpp получает уже готовые числа. второе разложение не нужно
    pokazhiKrasotu(fragment, okno);
}

int main()
{
    nastroitKonsol();
    Matrichka m = {};
    int kod = 1;
    try
    {
        cout << "Случайная матрица 5000 × 5000, заполнение 10 %, значения от -10 до 10\n" << flush;
        Receptik r = {5000, 5000, 10, -10, 10};
        Chasy::time_point start = Chasy::now();
        // ф3 из postroenie.cpp. обычная случайная матрица без подмены диагонали
        Verdikt v = kidaemKubiki(r, m);
        if (v.nastroenie != Otlichno)
            cout << v.soobshchenie << '\n';
        else
        {
            chrono::duration<double> vremya = Chasy::now() - start;
            cout << "Ненулевых элементов " << m.skolko << ". Генерация за " << vremya.count() << " с\n";
            cout << "Выборочное обращение ...\n" << flush;
            double otvet[Okoshko::MAX_STROK][Okoshko::MAX_STOLBCOV] = {};
            start = Chasy::now();
            vyborochno(m, otvet);
            vremya = Chasy::now() - start;
            cout << "Обратная матрица. Расчёт окна за " << vremya.count() << " с\n";
            pokazat(m, otvet);
            kod = 0;
        }
    }
    catch (Nastroenie oshibka)
    {
        if (oshibka == Zasidelis)
            cout << "Превышен лимит 5 минут.\n";
        else if (oshibka == Vyrozhdena)
            cout << "Матрица вырождена или близка к вырожденной.\n";
        else
            cout << "Ошибка размера или переполнение.\n";
    }
    catch (const bad_alloc&)
    {
        cout << "Недостаточно памяти.\n";
    }
    // очистка из matrichka.cpp нужна и после ошибки
    otpuskaemNaVolyu(m);
    zavershitKonsol();
    return kod;
}

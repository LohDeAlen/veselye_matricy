#include "matrichka.h"
#include "dialog.h"
#include "konsol.h"
#include <cmath>
#include <cstdio>
#include <iostream>
#include <limits>
#include <new>

using namespace std;

static void zagolovokEkrana(const string& razdel, const Polochka polki[])
{
    string sleva = "  ВЕСЕЛЫЕ МАТРИЦЫ :-)  │  " + razdel;
    string sprava;

    // вывод размеров матриц
    for (int i = 0; i < 3; i++)
    {
        if (i > 0)
            sprava += "   ";
        sprava += polki[i].imya;
        sprava += ": ";

        if (polki[i].pustaya)
        {
            sprava += "—";
        }
        else
        {
            int n = polki[i].matrichka.strok;
            int m = polki[i].matrichka.stolbcov;
            sprava += to_string(n);
            sprava += "×";
            sprava += to_string(m);
        }
    }

    int mesto = shirinaKonsoli() - 2;
    mesto -= dlinaTeksta(sleva);
    mesto -= dlinaTeksta(sprava);
    if (mesto >= 2)
    {
        sleva += string(mesto, ' ');
        sleva += sprava;
        vyvestiPolosu(sleva);
    }
    else
    {
        vyvestiPolosu(sleva);
        cout << '\n' << "  " << sprava;
    }
    cout << "\n\n";
}

static int vybratPolku(bool dlyaProsmotra = false)
{
    string tekst = "Слот [A/B], «назад» — отмена: ";
    string oshibka = "Введите A или B.\n";
    if (dlyaProsmotra)
    {
        tekst = "Слот [A/B/R], «назад» — отмена: ";
        oshibka = "Введите A, B или R.\n";
    }

    while (true)
    {
        string s = vopros(tekst, true);
        if (s == "A" || s == "a")
            return 0;
        if (s == "B" || s == "b")
            return 1;
        if (dlyaProsmotra && (s == "R" || s == "r"))
            return 2;

        cout << cvet(Krasnyi) << oshibka << cvet(Osnovnoi);
    }
}

static const char* const ulybka[] =
{
    R"(    .-""""""-.)",
    R"(  .'          '.)",
    R"( /   O      O   \)",
    R"(:                :)",
    R"(|                |)",
    R"(:   \        /   :)",
    R"( \   '.____.'   /)",
    R"(  '.          .')",
    R"(    '-......-')",
    "",
    "Хорошего дня с матрицами!"
};
static const int strokUlybki = sizeof(ulybka) / sizeof(ulybka[0]);

static void zakonchitStrokuMenu(int dlina, int strokaUlybki, int pravayaKolonka)
{
    if (pravayaKolonka > 0 && strokaUlybki >= 0 && strokaUlybki < strokUlybki)
    {
        int otstup = pravayaKolonka - dlina;
        Cvet ton = Priglushennyi;
        if (strokaUlybki < strokUlybki - 1)
        {
            otstup += 4;
            ton = Zheltyi;
        }
        if (otstup < 2)
            otstup = 2;
        cout << string(otstup, ' ') << cvet(ton) << ulybka[strokaUlybki];
    }
    cout << cvet(Osnovnoi) << '\n';
}

static void pokazatMenu(const Polochka polki[], const string& soobshchenie)
{
    ochistitEkran();
    zagolovokEkrana("Главное меню", polki);
    cout << cvet(Zagolovok) << "  ГЛАВНОЕ МЕНЮ\n\n" << cvet(Osnovnoi);

    struct Punkt
    {
        int nomer;
        const char* tekst;
    };
    const Punkt punkty[] =
    {
        {0, "Построение"},
        {1, "Построить матрицу"},
        {0, ""},
        {0, "Операции"},
        {2, "Сложение, вычитание, умножение"},
        {3, "Обратная матрица"},
        {0, ""},
        {0, "Просмотр и сохранение"},
        {4, "Вывести матрицу на экран"},
        {5, "Расположение элементов в памяти"},
        {6, "Сохранить матрицу в файл"},
        {0, ""},
        {0, "Служебные"},
        {7, "Сведения о слотах A, B, R"},
        {8, "Копировать матрицу из слота в слот"},
        {9, "Очистить слот"}
    };
    const string opisanie = "клавиатура · файл · датчик случайных чисел";
    int shirina = shirinaKonsoli();

    // на узком экране переносим описание под первый пункт
    bool strokaVmeste = shirina >= 100;
    int pravayaKolonka = 0;
    if (strokaVmeste)
    {
        pravayaKolonka = shirina * 2 / 3;
        if (pravayaKolonka < 71)
            pravayaKolonka = 71;
    }
    else if (shirina >= 68)
    {
        pravayaKolonka = shirina - 26;
    }

    // если справа мало места, рисуем смайлик над меню
    if (pravayaKolonka == 0)
    {
        cout << cvet(Zheltyi);
        for (int i = 0; i < strokUlybki - 1; i++)
            cout << "  " << ulybka[i] << '\n';
        cout << cvet(Priglushennyi) << "  " << ulybka[strokUlybki - 1] << "\n\n";
    }
    int strokaUlybki = -1;
    int kol = sizeof(punkty) / sizeof(punkty[0]);
    for (int i = 0; i < kol; i++)
    {
        const Punkt& punkt = punkty[i];
        int dlina = 0;
        if (punkt.nomer != 0)
        {
            string klavisha = "    [";
            klavisha += to_string(punkt.nomer);
            klavisha += "] ";
            dlina = dlinaTeksta(klavisha) + dlinaTeksta(punkt.tekst);
            cout << cvet(Zagolovok) << klavisha << cvet(Osnovnoi) << punkt.tekst;
            if (punkt.nomer == 1 && strokaVmeste)
            {
                dlina += 3 + dlinaTeksta(opisanie);
                cout << cvet(Priglushennyi) << "   " << opisanie;
            }
        }
        else if (punkt.tekst[0] != '\0')
        {
            dlina = 2 + dlinaTeksta(punkt.tekst);
            cout << cvet(Priglushennyi) << "  " << punkt.tekst;
        }
        zakonchitStrokuMenu(dlina, strokaUlybki, pravayaKolonka);
        strokaUlybki++;

        if (punkt.nomer == 1 && !strokaVmeste)
        {
            cout << cvet(Priglushennyi) << "        " << opisanie;
            dlina = 8 + dlinaTeksta(opisanie);
            zakonchitStrokuMenu(dlina, strokaUlybki, pravayaKolonka);
            strokaUlybki++;
        }
    }

    cout << cvet(Osnovnoi) << '\n';
    if (!soobshchenie.empty())
        cout << cvet(Zheltyi) << "  " << soobshchenie << cvet(Osnovnoi) << '\n';
}

static void pereitiKElementu(const Matrichka& m, Okoshko& okno)
{
    try
    {
        while (true)
        {
            string otvet = vopros("Строка и столбец (i j, B — отмена): ");
            size_t pos = 0;
            int i = 0, j = 0;

            bool verno = celoePole(otvet, pos, i);
            if (verno)
                verno = razdelitel(otvet, pos);
            if (verno)
                verno = celoePole(otvet, pos, j);
            if (verno)
                verno = konecStroki(otvet, pos);

            if (i < 1 || i > m.strok)
                verno = false;
            if (j < 1 || j > m.stolbcov)
                verno = false;
            if (verno)
            {
                okno.pervayaStroka = i;
                okno.pervyiStolbec = j;
                return;
            }
            cout << cvet(Krasnyi) << "Введите номер строки от 1 до " << m.strok
                 << " и столбца от 1 до " << m.stolbcov << ".\n"
                 << cvet(Osnovnoi);
        }
    }
    catch (Komanda deistvie)
    {
        if (deistvie == Vyhod)
            throw;
    }
}

static void pokazatShapkuProsmotra(const Polochka polki[])
{
    ochistitEkran();
    zagolovokEkrana("Вывод матрицы", polki);
    cout << cvet(Zagolovok) << "  ВЫВОД МАТРИЦЫ НА ЭКРАН (Ф6)\n\n" << cvet(Osnovnoi);
}

static void ekranProsmotra(const Polochka polki[])
{
    const char* panel = "  B Назад    H Справка    Q Выход";
    pokazatShapkuProsmotra(polki);

    int nomer = 0;
    while (true)
    {
        nomer = vybratPolku(true);
        if (polki[nomer].pustaya)
            cout << cvet(Zheltyi) << "Слот " << polki[nomer].imya << " пуст.\n" << cvet(Osnovnoi);
        else if (polki[nomer].matrichka.vid != Obychnaya)
            cout << cvet(Zheltyi) << "Для просмотра выберите обычную матрицу.\n" << cvet(Osnovnoi);
        else
            break;
    }

    const Polochka& polka = polki[nomer];
    const Matrichka& m = polka.matrichka;
    long long vsego = 1LL * m.strok * m.stolbcov;
    double plotnost = 100.0 * m.skolko / vsego;

    // маленький процент при обычном округлении превратится в ноль
    char proc[32] = {};
    if (plotnost == 0 || plotnost >= 0.01)
        snprintf(proc, sizeof(proc), "%.2f", plotnost);
    else
        snprintf(proc, sizeof(proc), "%.3g", plotnost);
    string procent = proc;
    size_t tochka = procent.find('.');
    if (tochka != string::npos)
        procent[tochka] = ',';

    Okoshko okno;
    while (true)
    {
        pokazatShapkuProsmotra(polki);
        cout << "Слот [A/B/R]: " << cvet(Biruzovyi) << polka.imya << cvet(Priglushennyi) << "    "
             << m.strok << "×" << m.stolbcov << ", ненулевых " << m.skolko << ", плотность "
             << procent << " %\n"
             << cvet(Osnovnoi);
        pokazhiKrasotu(m, okno);
        cout
            << cvet(Priglushennyi)
            << "\nN — вниз   P — вверх   > — вправо   < — влево   G — перейти к элементу (i, j)\n\n"
            << cvet(Osnovnoi);

        while (true)
        {
            string komanda = vopros("Команда (B — назад): ", false, panel);
            char klavisha = '\0';
            if (komanda.size() == 1)
                klavisha = komanda[0];

            int str = okno.pervayaStroka;
            int st = okno.pervyiStolbec;
            int n = okno.strokNaEkrane;
            int p = okno.stolbcovNaEkrane;

            // сдвиг окна на одну страницу
            switch (klavisha)
            {
                case 'n':
                case 'N':
                    if (str + n <= m.strok)
                        okno.pervayaStroka = str + n;
                    break;
                case 'p':
                case 'P':
                    okno.pervayaStroka -= n;
                    if (okno.pervayaStroka < 1)
                        okno.pervayaStroka = 1;
                    break;
                case '>':
                    if (st + p <= m.stolbcov)
                        okno.pervyiStolbec = st + p;
                    break;
                case '<':
                    okno.pervyiStolbec -= p;
                    if (okno.pervyiStolbec < 1)
                        okno.pervyiStolbec = 1;
                    break;
                case 'g':
                case 'G':
                    pereitiKElementu(m, okno);
                    break;
                default:
                    cout << cvet(Krasnyi) << "Введите N, P, >, <, G или B.\n" << cvet(Osnovnoi);
                    continue;
            }
            break;
        }
    }
}

static void vyvestiVerdikt(const Verdikt& v)
{
    if (v.strokaFaila > 0)
        cout << "Строка файла " << v.strokaFaila << ". ";
    cout << v.soobshchenie << endl;
}

static float sprositZnachenie(const string& tekst, float minimum, float maksimum)
{
    double x = 0;
    while (true)
    {
        string otvet = vopros(tekst);
        if (chislo(otvet, x) && x >= minimum && x <= maksimum)
            return static_cast<float>(x);

        cout << "Введите число от " << minimum << " до " << maksimum << ".\n";
    }
}

static Verdikt sprositGeneraciyu(Matrichka& m)
{
    Receptik r = {};
    r.strok = celoe("Число строк: ", 1, MAX_RAZMER);
    r.stolbcov = celoe("Число столбцов: ", 1, MAX_RAZMER);
    int skolko = 0;
    while (true)
    {
        string otvet = vopros("Плотность в процентах (0–10): ");
        bool verno = chislo(otvet, r.plotnost);
        if (!verno || r.plotnost < 0 || r.plotnost > 10)
        {
            cout << "Введите число от 0 до 10.\n";
            continue;
        }
        Verdikt v = skolkoGenerirovat(r, skolko);
        if (v.nastroenie == Otlichno)
            break;
        vyvestiVerdikt(v);
    }

    float granica = numeric_limits<float>::max();

    // оставляем хотя бы одно значение для верхней границы
    float predel = nextafterf(granica, 0);
    r.minimum = sprositZnachenie("Минимальное значение: ", -granica, predel);
    while (true)
    {
        r.maksimum = sprositZnachenie("Максимальное значение: ", -granica, granica);
        if (r.maksimum <= r.minimum)
        {
            cout << "Максимальное значение должно быть больше минимального.\n";
            continue;
        }
        if (skolko > 0 && r.minimum > -EPS && r.maksimum < EPS)
        {
            cout << "Для непустой матрицы диапазон должен содержать значение с модулем от 1e-6.\n";
            continue;
        }
        return kidaemKubiki(r, m);
    }
}

static void postroit(int nomer, Polochka& polka)
{
    if (!polka.pustaya)
    {
        bool zamena = podtverdit("В слоте уже есть матрица. Заменить (д/н)? ");
        if (!zamena)
            return;
    }

    Verdikt v = {};
    if (nomer == 1)
    {
        v = nabivaemRuchkami(polka.matrichka);
    }
    else if (nomer == 2)
    {
        cout << "Формат: n m k, затем k строк i j a. Комментарии начинаются с #.\n";
        do
        {
            string put = vopros("Имя файла: ");
            v = tyanemIzFaila(put, polka.matrichka);
            if (v.nastroenie == Otlichno)
                break;
            vyvestiVerdikt(v);
        } while (podtverdit("Повторить ввод имени файла (д/н)? "));
        if (v.nastroenie != Otlichno)
            return;
    }
    else
    {
        v = sprositGeneraciyu(polka.matrichka);
    }

    if (v.nastroenie == Otlichno)
    {
        polka.pustaya = false;
        const Matrichka& m = polka.matrichka;
        double procent = 100.0 * m.skolko / m.strok / m.stolbcov;
        cout << "Слот " << polka.imya << ": " << m.strok << "x" << m.stolbcov << ", ненулевых "
             << m.skolko << " (" << procent << " %).\n";
    }
    if (!v.soobshchenie.empty())
        vyvestiVerdikt(v);
}

int main()
{
    nastroitKonsol();
    Polochka polki[3] = {};
    polki[0].imya = 'A';
    polki[1].imya = 'B';
    polki[2].imya = 'R';
    for (int i = 0; i < 3; i++)
    {
        polki[i].pustaya = true;
    }

    enum Ekran
    {
        Zastavka,
        Glavnoe,
        Postroenie,
        Funkciya,
        Prosmotr
    };
    Ekran ekran = Zastavka;
    int nomer = 0;
    string soobshchenieMenu;

    while (true)
    {
        try
        {
            // обработка текущего экрана
            switch (ekran)
            {
                case Zastavka:
                {
                    ochistitEkran();
                    cout << "ВЕСЕЛЫЕ МАТРИЦЫ :-)\nБолотов, Рыбин, Еговцев, Глебов · КМБ\n";
                    vopros("Enter — начать, Q — выход: ");
                    ekran = Glavnoe;
                    break;
                }

                case Glavnoe:
                {
                    pokazatMenu(polki, soobshchenieMenu);
                    soobshchenieMenu.clear();
                    int punkt = celoe("  Ваш выбор (1–9, H — справка, Q — выход): ",
                                      1,
                                      9,
                                      "  H Справка    Q Выход");
                    if (punkt == 1)
                        ekran = Postroenie;
                    else if (punkt == 4)
                        ekran = Prosmotr;
                    else
                    {
                        soobshchenieMenu = "Пункт [";
                        soobshchenieMenu += to_string(punkt);
                        soobshchenieMenu += "] пока недоступен.";
                    }
                    break;
                }

                case Postroenie:
                {
                    ochistitEkran();
                    zagolovokEkrana("Построение матрицы", polki);
                    cout << cvet(Zagolovok) << "  ПОСТРОЕНИЕ МАТРИЦЫ\n\n"
                         << cvet(Osnovnoi) << "  Матрица помещается в слот A или B.\n\n"
                         << cvet(Zagolovok) << "  [1] " << cvet(Osnovnoi)
                         << "Ввод с клавиатуры                    Ф1\n"
                         << cvet(Zagolovok) << "  [2] " << cvet(Osnovnoi)
                         << "Загрузка из текстового файла         Ф2\n"
                         << cvet(Zagolovok) << "  [3] " << cvet(Osnovnoi)
                         << "Генерация датчиком случайных чисел   Ф3\n\n";
                    nomer = celoe("  Ваш выбор (1–3, B — назад): ",
                                  1,
                                  3,
                                  "  B Назад    H Справка    Q Выход");
                    ekran = Funkciya;
                    break;
                }

                case Prosmotr:
                {
                    ekranProsmotra(polki);
                    break;
                }

                case Funkciya:
                {
                    int i = vybratPolku();
                    postroit(nomer, polki[i]);
                    vopros("Enter — в главное меню: ");
                    ekran = Glavnoe;
                    break;
                }
            }
        }
        catch (Komanda komanda)
        {
            if (komanda == Vyhod)
                break;
            if (ekran == Funkciya)
                ekran = Postroenie;
            else
                ekran = Glavnoe;
        }
        catch (const bad_alloc&)
        {
            soobshchenieMenu = "Недостаточно памяти.";
            ekran = Glavnoe;
        }
    }

    // освобождение памяти
    for (int i = 0; i < 3; i++)
    {
        otpuskaemNaVolyu(polki[i].matrichka);
    }
    cout << "Работа завершена. Память освобождена.\n";
    zavershitKonsol();
    return 0;
}

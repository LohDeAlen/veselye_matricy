#include "matrichka.h"  // слоты, данные и объявления ф1–ф11. у каждой группы там свой файл
#include "dialog.h"  // вопросы vopros и celoe, подтверждение и команды из dialog.cpp
#include "lu.h"  // разложение для просмотра обратной по страницам
#include "konsol.h"  // цвета, ширина экрана и панели из konsol.cpp
#include <chrono>  // время работы ф4 и ф5 в секундах
#include <cmath>  // nextafterf для соседнего значения float при выборе границ ф3
#include <cstdio>  // snprintf для плотности и объёма памяти
#include <iostream>  // cout для меню и flush чтобы сразу было видно начало долгой операции
#include <limits>  // наибольшее значение float для границ генератора
#include <new>  // bad_alloc на случай нехватки памяти

using namespace std;

// общая шапка экранов. слева название раздела справа размеры матриц
static void zagolovokEkrana(const string& razdel, const Polochka polki[])
{
    string sleva = "  ВЕСЕЛЫЕ МАТРИЦЫ :-)  │  " + razdel;
    string sprava;

    // от нулевой полки до второй. по одному месту на a b и r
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

    // ширина окна и длины надписей из konsol.cpp. если тесно то размеры строкой ниже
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

// при построении только a и b. для чтения годится ещё и результат r
static int vybratPolku(bool dlyaProsmotra = false, bool enterNazad = false)
{
    string tekst = "Слот [A/B], «назад» — отмена: ";
    string oshibka = "Введите A или B.\n";
    if (dlyaProsmotra)
    {
        tekst = "Слот [A/B/R], «назад» — отмена: ";
        oshibka = "Введите A, B или R.\n";
    }

    if (enterNazad)
        tekst = "Слот [A/B/R], Enter или «назад» — в главное меню: ";

    // до первой подходящей буквы или команды из dialog.cpp
    while (true)
    {

        // true здесь для vopros из dialog.cpp чтобы b не значило «назад»
        string s = vopros(tekst, true);
        if (enterNazad && s.empty())
            throw Nazad;
        if (s == "A" || s == "a")
            return 0;
        if (s == "B" || s == "b")
            return 1;
        if (dlyaProsmotra && (s == "R" || s == "r"))
            return 2;

        cout << cvet(Krasnyi) << oshibka << cvet(Osnovnoi);
    }
}


// единственный в проекте кто рад даже вырожденной матрице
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

// справа от пункта одна строка смайлика если для неё есть место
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

// главное меню отсюда же из main.cpp. цвета и очистка из konsol.cpp
static void pokazatMenu(const Polochka polki[], const string& soobshchenie)
{
    ochistitEkran();
    zagolovokEkrana("Главное меню", polki);
    cout << cvet(Zagolovok) << "  ГЛАВНОЕ МЕНЮ\n\n" << cvet(Osnovnoi);

    // у заголовков и пустых строк номер ноль. с клавиатуры их выбрать нельзя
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

    // если ширина меньше ста то пояснение к первому пункту пойдёт ниже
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

    // если справа маловато местаа то смайлик сверху
    if (pravayaKolonka == 0)
    {
        cout << cvet(Zheltyi);
        // с первой строки рисунка до предпоследней строки массива. последняя это подпись
        for (int i = 0; i < strokUlybki - 1; i++)
            cout << "  " << ulybka[i] << '\n';
        cout << cvet(Priglushennyi) << "  " << ulybka[strokUlybki - 1] << "\n\n";
    }
    int strokaUlybki = -1;
    int kol = sizeof(punkty) / sizeof(punkty[0]);
    // от нуля до kol - 1 по всему меню вместе с промежутками
    for (int i = 0; i < kol; i++)
    {
        const Punkt& punkt = punkty[i];
        int dlina = 0;
        if (punkt.nomer != 0)
        {
            string klavisha = "    [";
            klavisha += to_string(punkt.nomer);
            klavisha += "] ";
            // длина в символах из dlinaTeksta в konsol.cpp. байтов у русских букв больше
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

        // местная zakonchitStrokuMenu отвечает за правую часть этой же строки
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


// команда g из ф6. выбранная ячейка будет верхним левым углом
static void pereitiKElementu(const Matrichka& m, Okoshko& okno)
{
    try
    {
        // до двух целых внутри матрицы или отмены. при отмене старый угол на месте
        while (true)
        {
            string otvet = vopros("Строка и столбец (i j, B — отмена): ");
            size_t pos = 0;
            int i = 0, j = 0;

            // всё из dialog.cpp. после первого числа pos на разделителе после второго нужен конец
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

// очистка из konsol.cpp и общая шапка из начала main.cpp
static void pokazatShapkuProsmotra(const Polochka polki[])
{
    ochistitEkran();
    zagolovokEkrana("Вывод матрицы", polki);
    cout << cvet(Zagolovok) << "  ВЫВОД МАТРИЦЫ НА ЭКРАН (Ф6)\n\n" << cvet(Osnovnoi);
}

// десятичная запятая на экране без смены формата чисел в файлах
static string sZapyatoi(string tekst)
{
    size_t tochka = tekst.find('.');
    if (tochka != string::npos)
        tekst[tochka] = ',';
    return tekst;
}

// общий формат плотности в ф6 и ф9
static string procentStrokoi(double plotnost)
{
    // у совсем маленькой плотности два знака после точки дали бы на экране 0,00
    char proc[32] = {};
    if (plotnost == 0 || plotnost >= 0.01)
        snprintf(proc, sizeof(proc), "%.2f", plotnost);
    else
        snprintf(proc, sizeof(proc), "%.3g", plotnost);
    return sZapyatoi(proc);
}

// экран ф6. тут выбор слота и команды а вывод самих чисел в prosmotr.cpp
static void ekranProsmotra(const Polochka polki[])
{
    const char* panel = "  B Назад    H Справка    Q Выход";
    pokazatShapkuProsmotra(polki);

    int nomer = 0;
    // до выбора непустого слота или отмены через местную vybratPolku
    while (true)
    {
        nomer = vybratPolku(true);
        if (polki[nomer].pustaya)
            cout << cvet(Zheltyi) << "Слот " << polki[nomer].imya << " пуст.\n" << cvet(Osnovnoi);
        else
            break;
    }

    const Polochka& polka = polki[nomer];
    const Matrichka& m = polka.matrichka;
    long long vsego = 1LL * m.strok * m.stolbcov;
    double plotnost = 100.0 * m.skolko / vsego;

    string procent = procentStrokoi(plotnost);

    // одно разложение на весь просмотр. иначе при каждом листании всё с нуля
    Razlozhenie lu;
    Okoshko okno;
    // с первого окна пока нет команды назад или выхода из vopros
    while (true)
    {
        pokazatShapkuProsmotra(polki);
        cout << "Слот [A/B/R]: " << cvet(Biruzovyi) << polka.imya << cvet(Priglushennyi)
             << "    " << m.strok << "×" << m.stolbcov;
        if (m.vid == Obratnaya)
            cout << ", обратная матрица, в исходной ненулевых " << m.skolko << "\n";
        else
            cout << ", ненулевых " << m.skolko << ", плотность " << procent << " %\n";
        cout << cvet(Osnovnoi);

        // pokazhiKrasotu из prosmotr.cpp. на входе матрица угол окна и место под разложение
        pokazhiKrasotu(m, okno, lu);
        cout
            << cvet(Priglushennyi)
            << "\nN — вниз   P — вверх   > — вправо   < — влево   G — перейти к элементу (i, j)\n\n"
            << cvet(Osnovnoi);

        // до знакомой команды. при ошибке тот же вопрос а при отмене выход из просмотра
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

            // n строк вверх или вниз и p столбцов вбок. левее единицы уже некуда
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
                    // переход по координатам из pereitiKElementu выше в этом файле
                    pereitiKElementu(m, okno);
                    break;
                default:
                    cout << cvet(Krasnyi) << "Введите N, P, >, <, G или B.\n" << cvet(Osnovnoi);
                    continue;
            }
            // этот break уже из цикла команд. дальше новое окно во внешнем цикле
            break;
        }
    }
}

// общий ответ подпрограммы. при ошибке ф2 ещё и номер строки
static void vyvestiVerdikt(const Verdikt& v)
{
    if (v.strokaFaila > 0)
        cout << "Строка файла " << v.strokaFaila << ". ";
    cout << v.soobshchenie << endl;
}

// одна из границ случайных значений для ф3
static float sprositZnachenie(const string& tekst, float minimum, float maksimum)
{
    double x = 0;
    // до числа от minimum до maksimum включительно либо до отмены в dialog.cpp
    while (true)
    {
        // vopros из dialog.cpp даёт текст а chislo оттуда же проверяет его целиком
        string otvet = vopros(tekst);
        if (chislo(otvet, x) && x >= minimum && x <= maksimum)
            return static_cast<float>(x);

        cout << "Введите число от " << minimum << " до " << maksimum << ".\n";
    }
}


// параметры ф3. размеры отдельно от процента и от диапазона значений
static Verdikt sprositGeneraciyu(Matrichka& m)
{
    Receptik r = {};
    r.strok = celoe("Число строк: ", 1, MAX_RAZMER);
    r.stolbcov = celoe("Число столбцов: ", 1, MAX_RAZMER);
    int skolko = 0;
    // до допустимого процента и числа записей после округления или до отмены
    while (true)
    {
        string otvet = vopros("Плотность в процентах (0–10): ");
        bool verno = chislo(otvet, r.plotnost);
        if (!verno || r.plotnost < 0 || r.plotnost > 10)
        {
            cout << "Введите число от 0 до 10.\n";
            continue;
        }

        // skolkoGenerirovat из postroenie.cpp проверяет влезет ли столько записей
        Verdikt v = skolkoGenerirovat(r, skolko);
        if (v.nastroenie == Otlichno)
            break;
        vyvestiVerdikt(v);
    }

    float granica = numeric_limits<float>::max();

    // nextafterf из cmath даёт соседнее число ближе к нулю. так сверху ещё есть место
    float predel = nextafterf(granica, 0);
    r.minimum = sprositZnachenie("Минимальное значение: ", -granica, predel);
    // до максимума выше минимума или отмены. для непустой матрицы нужен хоть один ненулевой вариант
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

        // дальше ф3 из postroenie.cpp. в kidaemKubiki уже готовый набор параметров
        return kidaemKubiki(r, m);
    }
}

// три способа заполнения одного слота. при отказе от замены всё по старому
static void postroit(int nomer, Polochka& polka)
{
    if (!polka.pustaya)
    {
        // podtverdit из dialog.cpp для вопроса с ответом да или нет
        bool zamena = podtverdit("В слоте уже есть матрица. Заменить (д/н)? ");
        if (!zamena)
            return;
    }

    Verdikt v = {};
    if (nomer == 1)
    {
        // ф1 из postroenie.cpp. там и ввод по строкам и выделение памяти
        v = nabivaemRuchkami(polka.matrichka);
    }
    else if (nomer == 2)
    {
        cout << "Формат: n m k, затем k строк i j a. Комментарии начинаются с #.\n";
        // хотя бы один запрос имени. до успеха отказа от повтора или отмены
        do
        {
            string put = vopros("Имя файла: ");
            // ф2 из postroenie.cpp. при ошибке в ответе бывает номер строки файла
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
        // местная sprositGeneraciyu сначала про размеры и процент потом сама ф3
        v = sprositGeneraciyu(polka.matrichka);
    }

    // только после успеха слот точно занят даже если в матрице ни одной записи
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

// для действий с готовой матрицей одного правильного имени мало
static int vybratMatricu(const Polochka polki[], const string& tekst, bool enterNazad = false)
{
    // пока местная vybratPolku не даст занятый слот или из dialog.cpp не придёт отмена
    while (true)
    {
        cout << tekst;
        int i = vybratPolku(true, enterNazad);
        if (!polki[i].pustaya)
            return i;

        cout << cvet(Zheltyi) << "Слот " << polki[i].imya << " пуст.\n" << cvet(Osnovnoi);
    }
}

// короткая подпись к выбранной матрице для ф4 ф5 и ф8
static void pokazatOperand(const Polochka& polka)
{
    const Matrichka& m = polka.matrichka;
    cout << cvet(Biruzovyi) << polka.imya << cvet(Priglushennyi)
         << "    " << m.strok << "×" << m.stolbcov;
    if (m.vid == Obratnaya)
        cout << ", обратная матрица";
    else
        cout << ", ненулевых " << m.skolko;
    cout << "\n\n" << cvet(Osnovnoi);
}


// выбор для ф4. из номера пункта получается действие из matrichka.h
static Fokus menuOperacii(const Polochka polki[])
{
    ochistitEkran();
    zagolovokEkrana("Операции", polki);
    cout << cvet(Zagolovok) << "  АРИФМЕТИЧЕСКИЕ ОПЕРАЦИИ (Ф4)\n\n" << cvet(Osnovnoi);
    cout << "  Операнды выбираются из слотов A, B, R. Результат помещается в слот R.\n\n";
    cout << cvet(Zagolovok) << "  [1] " << cvet(Osnovnoi) << "Сложение       R = X + Y\n";
    cout << cvet(Zagolovok) << "  [2] " << cvet(Osnovnoi) << "Вычитание      R = X − Y\n";
    cout << cvet(Zagolovok) << "  [3] " << cvet(Osnovnoi) << "Умножение      R = X · Y\n\n";

    const char* panel = "  B Назад    H Справка    Q Выход";
    int vibor = celoe("  Ваш выбор (1–3, B — назад): ", 1, 3, panel);
    if (vibor == 1)
        return Plyus;
    if (vibor == 2)
        return Minus;
    return Umnozhit;
}

// одно действие ф4. до подтверждения здесь только выбор и оценка
static void vypolnitOperaciyu(Polochka polki[], Fokus fokus)
{
    string nazvanie = "Сложение";
    string zagolovok = "СЛОЖЕНИЕ";
    string znak = " + ";
    if (fokus == Minus)
    {
        nazvanie = "Вычитание";
        zagolovok = "ВЫЧИТАНИЕ";
        znak = " − ";
    }
    else if (fokus == Umnozhit)
    {
        nazvanie = "Умножение";
        zagolovok = "УМНОЖЕНИЕ";
        znak = " · ";
    }

    ochistitEkran();
    zagolovokEkrana(nazvanie, polki);
    cout << cvet(Zagolovok) << "  " << zagolovok << " МАТРИЦ (Ф4)    R = X"
         << znak << "Y\n\n" << cvet(Osnovnoi);

    // обе функции выше в main.cpp. сначала выбор слота потом его размеры
    int i = vybratMatricu(polki, "Первый операнд X. ");
    pokazatOperand(polki[i]);
    int j = vybratMatricu(polki, "Второй операнд Y. ");
    pokazatOperand(polki[j]);

    const Matrichka& x = polki[i].matrichka;
    const Matrichka& y = polki[j].matrichka;
    Matrichka& r = polki[2].matrichka;

    // proveritOperandy из operacii.cpp проверяет вид и совместимость размеров
    Verdikt v = proveritOperandy(x, y, fokus);
    if (v.nastroenie != Otlichno)
    {
        cout << cvet(Krasnyi) << v.soobshchenie << " Слот R не изменён.\n" << cvet(Osnovnoi);
        return;
    }

    if (fokus == Umnozhit)
    {
        // skolkoUmnozhenii из operacii.cpp по длинам строк без самого произведения
        long long kol = skolkoUmnozhenii(x, y);
        cout << "Число умножений ненулевых элементов: " << kol << ".\n";

        // очень примерная скорость. у каждого компьютера свой характер
        const int skorost = 10000000;
        double sek = static_cast<double>(kol) / skorost;
        cout << "При 10 млн умножений в секунду это около " << sek << " с без сортировки.\n";
        if (sek >= 300)
            cout << cvet(Zheltyi) << "Возможно превышение лимита 5 минут.\n" << cvet(Osnovnoi);
    }

    if (!polki[2].pustaya)
        cout << cvet(Zheltyi) << "Прежний результат в R будет заменён.\n" << cvet(Osnovnoi);
    if (fokus == Umnozhit || !polki[2].pustaya)
    {
        if (!podtverdit("Выполнить (д/н)? "))
        {
            cout << "Операция отменена. Слот R не изменён.\n";
            return;
        }
    }

    cout << nazvanie << "... " << flush;
    chrono::steady_clock::time_point start = chrono::steady_clock::now();

    // ф4 из operacii.cpp. в замер попадает только вызов kolduemArifmetiku
    v = kolduemArifmetiku(x, y, fokus, r);
    chrono::duration<double> proshlo = chrono::steady_clock::now() - start;
    if (v.nastroenie != Otlichno)
    {
        cout << cvet(Krasnyi) << v.soobshchenie << " Слот R не изменён.\n" << cvet(Osnovnoi);
        return;
    }

    polki[2].pustaya = false;
    long long vsego = 1LL * r.strok * r.stolbcov;
    double procent = 100.0 * r.skolko / vsego;
    if (proshlo.count() < 0.01)
        cout << "готово (менее 0,01 с)\n\n";
    else
        cout << "готово (" << proshlo.count() << " с)\n\n";
    cout << cvet(Biruzovyi) << "R = " << polki[i].imya << znak << polki[j].imya
         << cvet(Osnovnoi) << ": " << r.strok << "×" << r.stolbcov
         << ", ненулевых элементов " << r.skolko << " (" << procent << " %).\n";
}

// подменю ф4. выбор действия и его запуск тут же выше
static void ekranOperacii(Polochka polki[])
{
    // до возврата из vypolnitOperaciyu. отмена внутри неё снова к выбору действия
    // назад из самого menuOperacii уже в главное меню
    while (true)
    {
        Fokus fokus = menuOperacii(polki);
        try
        {
            vypolnitOperaciyu(polki, fokus);
            break;
        }
        catch (Komanda komanda)
        {
            if (komanda == Vyhod)
                throw;
        }
    }
    vopros("Enter — в главное меню: ");
}

// шапка страницы ф7 с общей полосой из zagolovokEkrana
static void shapkaPamyati(const Polochka polki[])
{
    ochistitEkran();
    zagolovokEkrana("Расположение в памяти", polki);
    cout << cvet(Zagolovok) << "  РАСПОЛОЖЕНИЕ ЭЛЕМЕНТОВ В ОПЕРАТИВНОЙ ПАМЯТИ (Ф7)\n"
         << cvet(Osnovnoi);
}


// тут номера страниц ф7. адреса самих записей в prosmotr.cpp
static void ekranPamyati(Polochka polki[])
{
    shapkaPamyati(polki);
    int i = vybratMatricu(polki, "");
    Matrichka& m = polki[i].matrichka;
    int stranica = 1;
    const char* panel = "  B Назад    H Справка    Q Выход";

    string oshibka;
    // с первой страницы до возврата или выхода через vopros из dialog.cpp
    while (true)
    {
        shapkaPamyati(polki);
        cout << "Слот [A/B/R]: " << cvet(Biruzovyi) << polki[i].imya
             << cvet(Osnovnoi) << "    " << m.strok << "×" << m.stolbcov << '\n';
        if (m.vid == Obratnaya)
            cout << "В памяти хранится копия исходной матрицы с пометкой Obratnaya.\n";

        // adresaIYavki из prosmotr.cpp показывает память и записи этой страницы
        adresaIYavki(m, stranica);
        if (m.skolko > 0)
            cout << cvet(Priglushennyi) << "N — далее    P — назад    G — к записи №\n"
                 << cvet(Osnovnoi);

        if (!oshibka.empty())
        {
            cout << cvet(Krasnyi) << oshibka << cvet(Osnovnoi) << '\n';
            oshibka.clear();
        }
        string s = vopros("Команда (B — назад): ", false, panel);
        if (s == "N" || s == "n")
        {
            if (stranica * ZAPISEI_NA_STRANICE < m.skolko)
                stranica++;
        }
        else if (s == "P" || s == "p")
        {
            if (stranica > 1)
                stranica--;
        }
        else if (s == "G" || s == "g")
        {
            if (m.skolko == 0)
                continue;
            try
            {
                int nom = celoe("Номер записи (B — отмена): ", 1, m.skolko);
                // у записи 10 ещё первая страница а у 11 уже вторая. отсюда минус один
                stranica = (nom - 1) / ZAPISEI_NA_STRANICE + 1;
            }
            catch (Komanda komanda)
            {
                if (komanda == Vyhod)
                    throw;
            }
        }
        else
        {
            oshibka = "Введите N, P, G или B.";
        }
    }
}

// ф5. сначала проверка вида и размеров а само разложение в lu.cpp
static void ekranObrashcheniya(Polochka polki[], string& soobshchenieMenu)
{
    const char* panel = "  B Назад    H Справка    Q Выход";
    ochistitEkran();
    zagolovokEkrana("Обратная матрица", polki);
    cout << cvet(Zagolovok) << "  ОБРАТНАЯ МАТРИЦА (Ф5)    R = X⁻¹\n\n" << cvet(Osnovnoi);
    cout << "Квадратная матрица. LU-разложение с выбором главного элемента.\n\n";

    Matrichka& r = polki[2].matrichka;
    // повтор выбора только для неподходящей матрицы. enter сразу в меню
    while (true)
    {
        int i = vybratMatricu(polki, "Матрица X. ", true);
        pokazatOperand(polki[i]);
        const Matrichka& x = polki[i].matrichka;
        if (x.vid != Obychnaya || x.strok != x.stolbcov)
        {
            cout << cvet(Krasnyi) << "Нужна обычная квадратная матрица. Слот R не изменён.\n"
                 << cvet(Osnovnoi);
            continue;
        }
        if (!polki[2].pustaya && !podtverdit("Заменить прежний результат в R (д/н)? "))
            return;

        cout << "Enter — отменить и вернуться в главное меню.\nВычисление LU... " << flush;
        chrono::steady_clock::time_point start = chrono::steady_clock::now();

        // vyvorachivaemNaiznanku из lu.cpp оставит в r копию исходных записей с пометкой
        Verdikt v = vyvorachivaemNaiznanku(x, r);
        chrono::duration<double> proshlo = chrono::steady_clock::now() - start;
        if (v.nastroenie != Otlichno)
        {
            // сообщение останется на экране даже после очистки консоли в главном меню
            soobshchenieMenu = v.soobshchenie + " Слот R не изменён.";
            return;
        }

        polki[2].pustaya = false;
        if (proshlo.count() < 0.01)
            cout << "готово (менее 0,01 с)\n\n";
        else
            cout << "готово (" << proshlo.count() << " с)\n\n";
        cout << cvet(Biruzovyi) << "R = " << polki[i].imya << "⁻¹" << cvet(Osnovnoi)
             << ", размер " << r.strok << "×" << r.stolbcov << ".\n";
        cout << "Элементы обратной матрицы вычисляются при просмотре и записи.\n\n";

        if (podtverdit("Проверить результат умножением X · R (д/н)? "))
        {
            // максимум десять строк для проверки. если строк меньше то вся матрица
            int kol = r.strok;
            if (kol > 10)
                kol = 10;
            cout << "Enter — отменить проверку и вернуться в меню.\nПроверка строк: " << kol << " из " << r.strok << "... " << flush;

            double otklonenie = 0;
            // копия только описания. массив тот же что у r даже если исходным слотом был сам r
            Matrichka ishodnaya = r;
            ishodnaya.vid = Obychnaya;

            // proverkaNaVshivost из lu.cpp даёт наибольшее отклонение от единичной по выборке
            v = proverkaNaVshivost(ishodnaya, r, kol, otklonenie);
            if (v.nastroenie == Otlichno)
                cout << "max |(X · R − E)ij| = " << otklonenie << "\n";
            else
            {
                soobshchenieMenu = v.soobshchenie + " Результат сохранён в R.";
                return;
            }
        }
        vopros("Enter — в главное меню: ", false, panel);
        return;
    }
}

// ф8. один слот на все попытки сохранения
static void ekranZapisi(const Polochka polki[])
{
    const char* panel = "  B Назад    H Справка    Q Выход";
    ochistitEkran();
    zagolovokEkrana("Сохранение в файл", polki);
    cout << cvet(Zagolovok) << "  СОХРАНЕНИЕ МАТРИЦЫ В ТЕКСТОВЫЙ ФАЙЛ (Ф8)\n\n"
         << cvet(Osnovnoi);

    int i = vybratMatricu(polki, "");
    pokazatOperand(polki[i]);
    const Matrichka& m = polki[i].matrichka;
    if (m.vid == Obratnaya)
    {
        cout << "Будут записаны элементы обратной матрицы.\n";
        cout << cvet(Zheltyi) << "Файл может быть большим. Ф2 принимает до 10 % заполнения.\n"
             << cvet(Osnovnoi);
    }

    // с первого запроса пути до успеха отмены или ошибки расчёта
    // повтор только при ошибке открытия или записи и согласии пользователя
    while (true)
    {
        string put = vopros("Имя файла: ", false, panel);

        // pryachemVFail из zapis.cpp отвечает и за формат и за замену старого файла
        Verdikt v = pryachemVFail(m, put);
        if (v.nastroenie == Otlichno)
            cout << cvet(Biruzovyi);
        else
            cout << cvet(Zheltyi);
        vyvestiVerdikt(v);
        cout << cvet(Osnovnoi);

        if (v.nastroenie != FailNeOtkrylsya && v.nastroenie != FailNeZapisalsya)
            break;
        if (!podtverdit("Повторить ввод имени файла (д/н)? "))
            break;
    }
    vopros("Enter — в главное меню: ", false, panel);
}


// память в тех же единицах что на макете. для маленьких матриц удобнее байты
static string obemPamyati(long long bait)
{
    if (bait < 1024)
        return to_string(bait) + " Б";

    const char* edinicy[] = {"КБ", "МБ", "ГБ"};
    double obem = bait / 1024.0;
    int i = 0;
    // от килобайтов до первой подходящей единицы или до гигабайтов
    while (obem >= 1024 && i < 2)
    {
        obem /= 1024;
        i++;
    }
    char buf[32] = {};
    snprintf(buf, sizeof(buf), "%.1f", obem);
    return sZapyatoi(buf) + " " + edinicy[i];
}

// ширина в символах из konsol.cpp. у русских букв и знака умножения больше одного байта
static void pole(const string& tekst, int shirina)
{
    int probely = shirina - dlinaTeksta(tekst);
    if (probely > 0)
        cout << string(probely, ' ');
    cout << tekst;
}

// общий верх служебных экранов и тот же заголовок со слотами что у ф4–ф8
static void shapkaSlotov(const Polochka polki[], const string& razdel, const string& nazvanie)
{
    ochistitEkran();
    zagolovokEkrana(razdel, polki);
    cout << cvet(Zagolovok) << "  " << nazvanie << "\n\n" << cvet(Osnovnoi);
}

// ф9. сведения из matrichka.cpp по тому что сейчас в памяти без запуска lu
static void ekranSlotov(const Polochka polki[])
{
    shapkaSlotov(polki, "Сведения о слотах", "СВЕДЕНИЯ О СЛОТАХ (Ф9)");
    cout << cvet(Zagolovok) << "  Слот";
    pole("Размер", 15);
    pole("Ненулевых", 13);
    pole("Плотность", 13);
    pole("Память", 12);
    pole("Плотная форма", 16);
    cout << '\n';

    long long vsego = 0;
    bool estObratnaya = false;
    // от a до r по одной строке даже для пустых слотов
    for (int i = 0; i < 3; i++)
    {
        Spravochka s = chtoNaPolochkah(polki[i]);
        cout << cvet(Biruzovyi) << "  " << s.imya;
        if (s.pustaya)
        {
            cout << cvet(Priglushennyi) << "     пусто\n";
            continue;
        }

        if (polki[i].matrichka.vid == Obratnaya)
        {
            cout << "*  ";
            estObratnaya = true;
        }
        else
            cout << "   ";

        cout << cvet(Osnovnoi);
        long long yacheek = 1LL * s.strok * s.stolbcov;
        pole(to_string(s.strok) + "×" + to_string(s.stolbcov), 15);
        pole(to_string(s.skolko), 13);
        pole(procentStrokoi(s.plotnost) + " %", 13);
        pole(obemPamyati(s.bait), 12);
        pole(obemPamyati(yacheek * sizeof(float)), 16);
        cout << '\n';
        vsego += s.bait;
    }
    cout << cvet(Osnovnoi);
    if (estObratnaya)
        cout << "\n  * Обратная матрица. Число записей и плотность указаны для исходной.\n";
    cout << "\n  Всего занято матрицами: " << cvet(Biruzovyi) << obemPamyati(vsego)
         << cvet(Priglushennyi) << "\n  Порог нуля ε = " << EPS << "   ·   Лимит времени операции: 5 мин\n"
         << cvet(Osnovnoi);
}

// ф10. до подтверждения замены обе матрицы на своих местах
static void ekranKopii(Polochka polki[])
{
    shapkaSlotov(polki, "Копирование", "КОПИРОВАНИЕ МАТРИЦЫ (Ф10)");
    if (polki[0].pustaya && polki[1].pustaya && polki[2].pustaya)
    {
        cout << "Все слоты пусты.\n";
        return;
    }
    int i = vybratMatricu(polki, "Откуда. ", true);
    pokazatOperand(polki[i]);

    int j = i;
    // до выбора другой полки или отмены через vybratPolku из начала main.cpp
    while (i == j)
    {
        cout << "Куда. ";
        j = vybratPolku(true, true);
        if (i == j)
            cout << cvet(Zheltyi) << "Выберите другой слот для копии.\n" << cvet(Osnovnoi);
    }
    if (!polki[j].pustaya)
    {
        cout << cvet(Zheltyi) << "В слоте уже есть матрица: " << cvet(Osnovnoi);
        pokazatOperand(polki[j]);
        if (!podtverdit("Заменить матрицу (д/н)? "))
        {
            cout << "Копирование отменено. Слот не изменён.\n";
            return;
        }
    }

    // kseroksim из matrichka.cpp отдаёт получателю отдельный массив
    Verdikt v = kseroksim(polki[i], polki[j]);
    if (v.nastroenie != Otlichno)
    {
        vyvestiVerdikt(v);
        return;
    }
    cout << cvet(Biruzovyi) << "Матрица скопирована из слота " << polki[i].imya
         << " в слот " << polki[j].imya << ".\n" << cvet(Osnovnoi);
}

// ф11. размер нужен до удаления пока указатель и ёмкость ещё на месте
static void ekranOchistki(Polochka polki[])
{
    shapkaSlotov(polki, "Очистка слота", "ОЧИСТКА СЛОТА (Ф11)");
    if (polki[0].pustaya && polki[1].pustaya && polki[2].pustaya)
    {
        cout << "Все слоты пусты.\n";
        return;
    }
    int i = vybratMatricu(polki, "", true);
    Polochka& polka = polki[i];
    pokazatOperand(polka);
    cout << cvet(Zheltyi) << "Матрица в слоте " << polka.imya
         << " будет удалена без возможности восстановления.\n" << cvet(Osnovnoi);
    if (!podtverdit("Продолжить (д/н)? "))
    {
        cout << "Очистка отменена. Слот не изменён.\n";
        return;
    }

    // сам дескриптор остаётся в полке. освобождён только массив записей
    string obem = obemPamyati(1LL * polka.matrichka.vmestimost * sizeof(Zapisulka));
    vynosimMusor(polka);
    cout << cvet(Biruzovyi) << "Слот " << polka.imya << " очищен, освобождено "
         << obem << ".\n" << cvet(Osnovnoi);
}


// отсюда весь маршрут от заставки до выхода. функции экранов выше в main.cpp
int main()
{
    // начальные настройки из konsol.cpp. в конце им в пару zavershitKonsol
    nastroitKonsol();
    Polochka polki[3] = {};
    polki[0].imya = 'A';
    polki[1].imya = 'B';
    polki[2].imya = 'R';

    // с нуля по два включительно. на старте все три слота пусты
    for (int i = 0; i < 3; i++)
    {
        polki[i].pustaya = true;
    }

    // экран это куда дальше а nomer какой способ построения выбран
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

    // от заставки до команды выхода. при конце ввода из dialog.cpp тоже придёт Vyhod
    while (true)
    {
        try
        {
            // один проход это один экран. break внутри switch только до следующего прохода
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
                    // celoe из dialog.cpp отвечает за диапазон. здесь уже выбор нужного экрана
                    int punkt = celoe("  Ваш выбор (1–9, H — справка, Q — выход): ",
                                      1,
                                      9,
                                      "  H Справка    Q Выход");
                    // функции экранов выше в main.cpp. пункт 1 ведёт в подменю а 4 к просмотру
                    if (punkt == 1)
                        ekran = Postroenie;
                    else if (punkt == 2)
                        ekranOperacii(polki);
                    else if (punkt == 3)
                        ekranObrashcheniya(polki, soobshchenieMenu);
                    else if (punkt == 4)
                        ekran = Prosmotr;
                    else if (punkt == 5)
                        ekranPamyati(polki);
                    else if (punkt == 6)
                        ekranZapisi(polki);
                    else
                    {
                        if (punkt == 7)
                            ekranSlotov(polki);
                        else if (punkt == 8)
                            ekranKopii(polki);
                        else
                            ekranOchistki(polki);
                        vopros("\nНажмите Enter для возврата в главное меню: ", false,
                               "  B Назад    H Справка    Q Выход");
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
                    // тут свой номер от одного до трёх для ф1–ф3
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
                    // слот из местной vybratPolku а выбор между ф1–ф3 в postroit
                    int i = vybratPolku();
                    postroit(nomer, polki[i]);
                    vopros("Enter — в главное меню: ");
                    ekran = Glavnoe;
                    break;
                }
            }
        }
        // сюда долетают команды из dialog.cpp. назад на шаг а выход из всего цикла
        catch (Komanda komanda)
        {
            if (komanda == Vyhod)
                break;
            if (ekran == Funkciya)
                ekran = Postroenie;
            else
                ekran = Glavnoe;
        }
        // если память кончилась вне подпрограммы то сообщение в главном меню
        catch (const bad_alloc&)
        {
            soobshchenieMenu = "Недостаточно памяти.";
            ekran = Glavnoe;
        }
    }

    // снова от нулевой полки до второй. у каждой свой массив или пустой указатель
    for (int i = 0; i < 3; i++)
    {
        // otpuskaemNaVolyu из matrichka.cpp для массива этой полки
        otpuskaemNaVolyu(polki[i].matrichka);
    }
    cout << "Работа завершена. Память освобождена.\n";
    // консоль обратно в привычный режим через konsol.cpp
    zavershitKonsol();
    return 0;
}

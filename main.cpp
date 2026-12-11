#include "matrichka.h"  // слоты, матрицы и функции построения и просмотра
#include "dialog.h"     // читаем команды, целые и дробные числа, спрашиваем подтверждение
#include "konsol.h"     // рисуем цвета, полосы и шапки в терминале
#include <cmath>        // nextafterf находит соседнее число float
#include <iomanip>     // setprecision задаёт точность процента заполнения
#include <iostream>    // cout печатает меню и сообщения
#include <limits>      // numeric_limits даёт границы значений float
#include <new>         // bad_alloc ловим при нехватке памяти
#include <sstream>     // istringstream читает координаты, ostringstream формирует строку процента

using namespace std;

// в шапке показываем название экрана и размеры матриц в слотах
static void zagolovokEkrana(const string& razdel, const Polochka polki[])
{
    string sleva = "  ВЕСЕЛЫЕ МАТРИЦЫ :-)  │  " + razdel;
    string sprava;
    // собираем из всех трёх слотов одну строку состояния
    for (int i = 0; i < 3; ++i)
    {
        const Matrichka& m = polki[i].matrichka;
        // пробелы нужны между слотами, а пустое место обозначаем тире
        if (i > 0) sprava += "   ";
        sprava += polki[i].imya;
        sprava += ": ";
        sprava += polki[i].pustaya ? "—" : to_string(m.strok) + "×" + to_string(m.stolbcov);
    }
    // ширину окна и число символов узнаём через функции из konsol.cpp
    int promezhutok = shirinaKonsoli() - dlinaTeksta(sleva) - dlinaTeksta(sprava) - 2;
    // если обе части помещаются, рисуем их на одной полосе
    if (promezhutok >= 2)
        vyvestiPolosu(sleva + string(promezhutok, ' ') + sprava);
    // если шапке тесно, переносим слоты на следующую строку
    else
    {
        vyvestiPolosu(sleva);
        cout << '\n' << "  " << sprava;
    }
    cout << "\n\n";
}

// третий слот доступен при просмотре, построение кладёт матрицу в первые два
static int vybratPolku(bool dlyaProsmotra = false)
{
    // повторяем вопрос до выбора подходящего слота или команды назад
    while (true)
    {
        string s = vopros(dlyaProsmotra ? "Слот [A/B/R], «назад» — отмена: "
                                       : "Слот [A/B], «назад» — отмена: ", true);
        // возвращаем индекс слота в массиве, поэтому счёт начинается с нуля
        if (s == "A" || s == "a") return 0;
        if (s == "B" || s == "b") return 1;
        if (dlyaProsmotra && (s == "R" || s == "r")) return 2;
        cout << cvet(Krasnyi) << (dlyaProsmotra ? "Введите A, B или R.\n"
                                              : "Введите A или B.\n") << cvet(Osnovnoi);
    }
}

// смайлик хранится построчно, последняя строка — подпись
static const char* const ulybka[] = {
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

// дописываем кусочек смайлика справа и переходим на новую строку
static void zakonchitStrokuMenu(int dlina, int strokaUlybki, int pravayaKolonka)
{
    // дописываем смайлик, пока справа есть колонка и строка рисунка
    if (pravayaKolonka > 0 && strokaUlybki >= 0 && strokaUlybki < strokUlybki)
    {
        int otstup = pravayaKolonka - dlina;
        Cvet ton = Priglushennyi;
        // рисунок делаем жёлтым и сдвигаем, подпись остаётся серой
        if (strokaUlybki < strokUlybki - 1)
        {
            otstup += 4;
            ton = Zheltyi;
        }
        // хотя бы два пробела отделяют смайлик от текста меню
        if (otstup < 2) otstup = 2;
        cout << string(otstup, ' ') << cvet(ton) << ulybka[strokaUlybki];
    }
    cout << cvet(Osnovnoi) << '\n';
}

// рисуем главное меню и подстраиваем его под ширину окна
static void pokazatMenu(const Polochka polki[], const string& soobshchenie)
{
    // очищаем экран через консольный модуль и рисуем шапку
    ochistitEkran();
    zagolovokEkrana("Главное меню", polki);
    cout << cvet(Zagolovok) << "  ГЛАВНОЕ МЕНЮ\n\n" << cvet(Osnovnoi);

    struct Punkt
    {
        int nomer;
        const char* tekst;
    };
    // нулевой номер обозначает заголовок группы или пустую строку
    const Punkt punkty[] = {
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
    bool strokaVmeste = shirina >= 100;
    int pravayaKolonka = 0;
    // на широком экране оставляем справа место под рисунок и его подпись
    if (strokaVmeste)
    {
        pravayaKolonka = shirina * 2 / 3;
        // левая часть должна вмещать описание первого пункта
        if (pravayaKolonka < 71) pravayaKolonka = 71;
    }
    // на средней ширине описание уйдёт ниже, рисунок всё ещё помещается сбоку
    else if (shirina >= 68)
    {
        pravayaKolonka = shirina - 26;
    }
    // в узком окне смайлик идёт над списком пунктов
    if (pravayaKolonka == 0)
    {
        cout << cvet(Zheltyi);
        // печатаем все строки рисунка, а подпись выводим отдельно другим цветом
        for (int i = 0; i < strokUlybki - 1; ++i) cout << "  " << ulybka[i] << '\n';
        cout << cvet(Priglushennyi) << "  " << ulybka[strokUlybki - 1] << "\n\n";
    }
    // начинаем смайлик рядом с пунктом [1], когда справа хватает места
    int strokaUlybki = -1;
    for (const Punkt& punkt : punkty)
    {
        int dlina = 0;
        // у пункта есть номер, печатаем и отдельно считаем его ширину
        if (punkt.nomer != 0)
        {
            string klavisha = "    [" + to_string(punkt.nomer) + "] ";
            dlina = dlinaTeksta(klavisha) + dlinaTeksta(punkt.tekst);
            cout << cvet(Zagolovok) << klavisha << cvet(Osnovnoi) << punkt.tekst;
            // в широком меню подсказку к первому пункту дописываем здесь же
            if (punkt.nomer == 1 && strokaVmeste)
            {
                dlina += 3 + dlinaTeksta(opisanie);
                cout << cvet(Priglushennyi) << "   " << opisanie;
            }
        }
        // непустая строка без номера — название группы пунктов
        else if (*punkt.tekst)
        {
            dlina = 2 + dlinaTeksta(punkt.tekst);
            cout << cvet(Priglushennyi) << "  " << punkt.tekst;
        }
        // добавляем правую часть строки по уже посчитанной ширине текста
        zakonchitStrokuMenu(dlina, strokaUlybki, pravayaKolonka);
        strokaUlybki++;

        // когда места меньше, описание первого пункта получает отдельную строку
        if (punkt.nomer == 1 && !strokaVmeste)
        {
            cout << cvet(Priglushennyi) << "        " << opisanie;
            zakonchitStrokuMenu(8 + dlinaTeksta(opisanie), strokaUlybki, pravayaKolonka);
            strokaUlybki++;
        }
    }

    cout << cvet(Osnovnoi) << '\n';
    // сообщение появится, например, если выбран недоступный пункт
    if (!soobshchenie.empty())
        cout << cvet(Zheltyi) << "  " << soobshchenie << cvet(Osnovnoi) << '\n';
}

// выбранные координаты становятся левым верхним углом окна
static void pereitiKElementu(const Matrichka& m, Okoshko& okno)
{
    try
    {
        // переспрашиваем координаты, пока не получим допустимую пару
        while (true)
        {
            istringstream in(vopros("Строка и столбец (i j, B — отмена): "));
            int i, j;
            char lishnee;
            // поток из <sstream> читает два целых с разделителем и отсекает лишние символы
            if (in >> i && (in.peek() == ' ' || in.peek() == '\t')
                && in >> j && !(in >> lishnee) && i >= 1 && i <= m.strok
                && j >= 1 && j <= m.stolbcov)
            {
                okno.pervayaStroka = i;
                okno.pervyiStolbec = j;
                return;
            }
            cout << cvet(Krasnyi) << "Введите номер строки от 1 до " << m.strok
                 << " и столбца от 1 до " << m.stolbcov << ".\n" << cvet(Osnovnoi);
        }
    }
    catch (Komanda deistvie)
    {
        // по команде назад остаёмся на прежнем фрагменте, выход передаём выше
        if (deistvie == Vyhod) throw;
    }
}

// перерисовываем шапку при открытии просмотра и при смене фрагмента
static void pokazatShapkuProsmotra(const Polochka polki[])
{
    ochistitEkran();
    zagolovokEkrana("Вывод матрицы", polki);
    cout << cvet(Zagolovok) << "  ВЫВОД МАТРИЦЫ НА ЭКРАН (Ф6)\n\n" << cvet(Osnovnoi);
}

// выбираем обычную матрицу и листаем её по кусочкам
static void ekranProsmotra(const Polochka polki[])
{
    const char* panel = "  B Назад    H Справка    Q Выход";
    pokazatShapkuProsmotra(polki);

    int nomer;
    // повторяем выбор, пока слот пуст или матрица помечена как обратная
    while (true)
    {
        nomer = vybratPolku(true);
        if (polki[nomer].pustaya)
            cout << cvet(Zheltyi) << "Слот " << polki[nomer].imya << " пуст.\n" << cvet(Osnovnoi);
        else if (polki[nomer].matrichka.vid != Obychnaya)
            cout << cvet(Zheltyi) << "Для просмотра выберите обычную матрицу.\n" << cvet(Osnovnoi);
        else break;
    }

    const Polochka& polka = polki[nomer];
    const Matrichka& m = polka.matrichka;
    // считаем плотность всей матрицы и показываем даже очень маленький процент
    double plotnost = 100.0 * m.skolko / (1LL * m.strok * m.stolbcov);
    ostringstream proc;
    // для обычных процентов ставим два знака, для крошечных оставляем гибкий формат
    if (plotnost == 0 || plotnost >= 0.01) proc << fixed << setprecision(2);
    else proc << setprecision(3);
    proc << plotnost;
    string procent = proc.str();
    size_t tochka = procent.find('.');
    // в подписи процента используем привычную десятичную запятую
    if (tochka != string::npos) procent[tochka] = ',';

    Okoshko okno;
    // после каждой удачной команды перерисовываем новый фрагмент
    while (true)
    {
        pokazatShapkuProsmotra(polki);
        cout << "Слот [A/B/R]: " << cvet(Biruzovyi) << polka.imya
             << cvet(Priglushennyi) << "    " << m.strok << "×" << m.stolbcov
             << ", ненулевых " << m.skolko << ", плотность " << procent << " %\n"
             << cvet(Osnovnoi);
        // в prosmotr.cpp печатаются числа и нули видимого фрагмента
        pokazhiKrasotu(m, okno);
        cout << cvet(Priglushennyi)
             << "\nN — вниз   P — вверх   > — вправо   < — влево   G — перейти к элементу (i, j)\n\n"
             << cvet(Osnovnoi);

        // если команда непонятна, повторяем вопрос на том же экране
        while (true)
        {
            string komanda = vopros("Команда (B — назад): ", false, panel);
            char klavisha = '\0';
            // для перелистывания ждём одну клавишу
            if (komanda.size() == 1) klavisha = komanda[0];

            // шагаем на высоту или ширину одного окна и учитываем края матрицы
            switch (klavisha)
            {
                case 'n':
                case 'N':
                    // листаем вниз, если за текущим окном есть ещё строки
                    if (okno.pervayaStroka + okno.strokNaEkrane <= m.strok)
                        okno.pervayaStroka += okno.strokNaEkrane;
                    break;
                case 'p':
                case 'P':
                    // листаем вверх и останавливаемся на первой строке
                    okno.pervayaStroka -= okno.strokNaEkrane;
                    if (okno.pervayaStroka < 1) okno.pervayaStroka = 1;
                    break;
                case '>':
                    // вправо можно шагнуть, пока остались столбцы
                    if (okno.pervyiStolbec + okno.stolbcovNaEkrane <= m.stolbcov)
                        okno.pervyiStolbec += okno.stolbcovNaEkrane;
                    break;
                case '<':
                    // влево шаг ограничен первым столбцом
                    okno.pervyiStolbec -= okno.stolbcovNaEkrane;
                    if (okno.pervyiStolbec < 1) okno.pervyiStolbec = 1;
                    break;
                case 'g':
                case 'G':
                    // спрашиваем адрес ячейки и переносим туда начало окна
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

// к ошибке чтения добавляем номер строки, если он известен
static void vyvestiVerdikt(const Verdikt& v)
{
    if (v.strokaFaila > 0) cout << "Строка файла " << v.strokaFaila << ". ";
    cout << v.soobshchenie << endl;
}

// ждём число в нужных границах, потом сохраняем его как float
static float sprositZnachenie(const string& tekst, float minimum, float maksimum)
{
    double x;
    // vopros читает строку, chislo из dialog.cpp проверяет, что это одно число
    while (!chislo(vopros(tekst), x) || x < minimum || x > maksimum)
        cout << "Введите число от " << minimum << " до " << maksimum << ".\n";
    return static_cast<float>(x);
}

// перед генерацией спрашиваем размер, процент заполнения и границы значений
static Verdikt sprositGeneraciyu(Matrichka& m)
{
    Receptik r = {};
    r.strok = celoe("Число строк: ", 1, MAX_RAZMER);
    r.stolbcov = celoe("Число столбцов: ", 1, MAX_RAZMER);
    int skolko;
    // сначала решаем, сколько записей влезает, потом спрашиваем диапазон
    while (true)
    {
        // пустой ответ, текст и проценты за пределами диапазона просим ввести заново
        if (!chislo(vopros("Плотность в процентах (0–10): "), r.plotnost)
            || r.plotnost < 0 || r.plotnost > 10)
        {
            cout << "Введите число от 0 до 10.\n";
            continue;
        }
        // postroenie.cpp проверяет лимит уже по целому числу будущих записей
        Verdikt v = skolkoGenerirovat(r, skolko);
        if (v.nastroenie == Otlichno) break;
        vyvestiVerdikt(v);
    }

    // numeric_limits из <limits> даёт верхний предел float
    // nextafterf из <cmath> выбирает число чуть меньше, чтобы осталось место для максимума
    float granica = numeric_limits<float>::max();
    r.minimum = sprositZnachenie("Минимальное значение: ", -granica, nextafterf(granica, 0));
    // если диапазон не подходит, заново спрашиваем только верхнюю границу
    while (true)
    {
        r.maksimum = sprositZnachenie("Максимальное значение: ", -granica, granica);
        // верхняя граница должна быть строго больше нижней
        if (r.maksimum <= r.minimum)
        {
            cout << "Максимальное значение должно быть больше минимального.\n";
            continue;
        }
        // при ненулевом числе записей нужны значения за порогом нуля
        if (skolko > 0 && r.minimum > -EPS && r.maksimum < EPS)
        {
            cout << "Для непустой матрицы диапазон должен содержать значение с модулем от 1e-6.\n";
            continue;
        }
        // передаём проверенный рецепт генератору из postroenie.cpp
        return kidaemKubiki(r, m);
    }
}

// запускаем выбранный способ, для занятого слота сначала спрашиваем про замену
static void postroit(int nomer, Polochka& polka)
{
    // podtverdit из dialog.cpp решает, согласен ли пользователь заменить матрицу
    if (!polka.pustaya && !podtverdit("В слоте уже есть матрица. Заменить (д/н)? "))
        return;
    Verdikt v;
    // пункт 1 запускает ручное заполнение в postroenie.cpp
    if (nomer == 1) v = nabivaemRuchkami(polka.matrichka);
    // пункт 2 предлагает загрузить матрицу из файла
    else if (nomer == 2)
    {
        cout << "Формат: n m k, затем k строк i j a. Комментарии начинаются с #.\n";
        // при ошибке можно попробовать другой файл
        do
        {
            // путь спрашиваем в диалоге, чтение и проверки делает postroenie.cpp
            v = tyanemIzFaila(vopros("Имя файла: "), polka.matrichka);
            if (v.nastroenie == Otlichno) break;
            vyvestiVerdikt(v);
        } while (podtverdit("Повторить ввод имени файла (д/н)? "));
        if (v.nastroenie != Otlichno) return;
    }
    // пункт 3 собирает параметры случайной генерации
    else v = sprositGeneraciyu(polka.matrichka);

    // отмечаем слот занятым только после успешного построения
    if (v.nastroenie == Otlichno)
    {
        polka.pustaya = false;
        const Matrichka& m = polka.matrichka;
        cout << "Слот " << polka.imya << ": " << m.strok << "x" << m.stolbcov
             << ", ненулевых " << m.skolko << " ("
             << 100.0 * m.skolko / m.strok / m.stolbcov << " %).\n";
    }
    if (!v.soobshchenie.empty()) vyvestiVerdikt(v);
}

int main()
{
    // konsol.cpp готовит терминал, слоты создаём пустыми на месте
    nastroitKonsol();
    Polochka polki[3] = {{'A', true, {}}, {'B', true, {}}, {'R', true, {}}};
    enum Ekran { Zastavka, Glavnoe, Postroenie, Funkciya, Prosmotr };
    Ekran ekran = Zastavka;
    int nomer = 0;
    string soobshchenieMenu;
    // в каждом проходе обрабатываем текущий экран
    while (true)
    {
        try
        {
            // заставку показываем один раз перед главным меню
            if (ekran == Zastavka)
            {
                ochistitEkran();
                cout << "ВЕСЕЛЫЕ МАТРИЦЫ :-)\nБолотов, Рыбин, Еговцев, Глебов · КМБ\n";
                vopros("Enter — начать, Q — выход: ");
                ekran = Glavnoe;
            }
            // главное меню выбирает, куда перейти с текущего экрана
            else if (ekran == Glavnoe)
            {
                pokazatMenu(polki, soobshchenieMenu);
                soobshchenieMenu.clear();
                int punkt = celoe("  Ваш выбор (1–9, H — справка, Q — выход): ", 1, 9,
                                 "  H Справка    Q Выход");
                // доступны построение и просмотр, для остальных пунктов печатаем подсказку
                if (punkt == 1) ekran = Postroenie;
                else if (punkt == 4) ekran = Prosmotr;
                else soobshchenieMenu = "Пункт [" + to_string(punkt) + "] пока недоступен.";
            }
            // здесь выбираем, откуда брать данные для новой матрицы
            else if (ekran == Postroenie)
            {
                ochistitEkran();
                zagolovokEkrana("Построение матрицы", polki);
                cout << cvet(Zagolovok) << "  ПОСТРОЕНИЕ МАТРИЦЫ\n\n" << cvet(Osnovnoi)
                     << "  Матрица помещается в слот A или B.\n\n"
                     << cvet(Zagolovok) << "  [1] " << cvet(Osnovnoi)
                     << "Ввод с клавиатуры                    Ф1\n"
                     << cvet(Zagolovok) << "  [2] " << cvet(Osnovnoi)
                     << "Загрузка из текстового файла         Ф2\n"
                     << cvet(Zagolovok) << "  [3] " << cvet(Osnovnoi)
                     << "Генерация датчиком случайных чисел   Ф3\n\n";
                nomer = celoe("  Ваш выбор (1–3, B — назад): ", 1, 3,
                              "  B Назад    H Справка    Q Выход");
                ekran = Funkciya;
            }
            // просмотр сам обрабатывает команды перелистывания
            else if (ekran == Prosmotr)
            {
                ekranProsmotra(polki);
            }
            // после построения ждём enter и возвращаемся в главное меню
            else
            {
                int i = vybratPolku();
                postroit(nomer, polki[i]);
                vopros("Enter — в главное меню: ");
                ekran = Glavnoe;
            }
        }
        // сюда приходят команды назад и выход из диалога
        catch (Komanda komanda)
        {
            if (komanda == Vyhod) break;
            // из формы ввода возвращаемся к выбору способа построения
            if (ekran == Funkciya) ekran = Postroenie;
            else ekran = Glavnoe;
        }
        // при нехватке памяти показываем сообщение в главном меню
        catch (const bad_alloc&)
        {
            soobshchenieMenu = "Недостаточно памяти.";
            ekran = Glavnoe;
        }
    }
    // перед выходом освобождаем записи из всех слотов через matrichka.cpp
    for (int i = 0; i < 3; ++i) otpuskaemNaVolyu(polki[i].matrichka);
    cout << "Работа завершена. Память освобождена.\n";
    // консольный модуль возвращает прежнее оформление терминала
    zavershitKonsol();
    return 0;
}

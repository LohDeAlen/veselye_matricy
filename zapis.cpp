#include "matrichka.h"  // матрица и ограничения для повторной загрузки
#include "dialog.h"  // подтверждение перезаписи из dialog.cpp
#include "lu.h"  // строки обратной из lu.cpp плюс vector для строки и chrono для времени
#include <filesystem>  // пути, размер файла, временная папка и переименование
#include <fstream>  // ofstream для записи в файл и перехода обратно к заголовку
#include <iomanip>  // setprecision для нужного числа значащих цифр
#include <iostream>  // cout и flush чтобы надпись о записи появилась сразу
#include <limits>  // сколько цифр нужно для точного чтения float обратно
#include <new>  // bad_alloc при нехватке памяти

using namespace std;

// одна запись в формате ф2. между номерами и значением по пробелу
static void zapisatElement(ofstream& f, const Zapisulka& z)
{
    f << z.stroka << ' ' << z.stolbec << ' ' << z.znachenie << '\n';
    if (!f)
        throw FailNeZapisalsya;
}

// общий заголовок для обоих видов матрицы. число записей обратной заранее неизвестно
static long long zapisatStroki(const Matrichka& m, ofstream& f)
{
    long long kol = 0;
    chrono::steady_clock::time_point start = chrono::steady_clock::now();
    f << setprecision(numeric_limits<float>::max_digits10);
    f << m.strok << ' ' << m.stolbcov << ' ';

    // tellp из файлового потока даёт место для k. даже у 100000 × 100000 хватит 11 цифр
    streampos pos = f.tellp();
    f << "           \n";
    if (!f)
        throw FailNeZapisalsya;

    if (m.vid == Obychnaya)
    {
        // от нулевой записи до последней занятой. после каждых 4096 ещё проверка времени
        for (long long i = 0; i < m.skolko; i++)
        {
            if (i % 4096 == 0 && chrono::steady_clock::now() - start >= chrono::minutes(5))
                throw Zasidelis;

            // формат строки из местной zapisatElement
            zapisatElement(f, m.zapisulki[i]);
            kol++;
        }
    }
    else
    {
        Razlozhenie lu;
        // razlozhitLU из lu.cpp один раз на весь файл
        razlozhitLU(m, lu);
        vector<Zapisulka> stroka;

        // с первой строки по последнюю. по одной строке из strokaObratnoi в lu.cpp
        for (int i = 1; i <= m.strok; i++)
        {
            strokaObratnoi(lu, i, stroka);

            int n = static_cast<int>(stroka.size());
            // с n - 1 до нуля включительно. после обратного хода столбцы идут задом наперёд
            for (int j = n - 1; j >= 0; j--)
            {
                zapisatElement(f, stroka[j]);
                kol++;
            }
        }
    }

    // теперь k известен. seekp обратно к оставленным пробелам в заголовке
    f.seekp(pos);
    f << kol;
    f.close();
    if (!f)
        throw FailNeZapisalsya;
    if (chrono::steady_clock::now() - start >= chrono::minutes(5))
        throw Zasidelis;
    return kol;
}


// ф8 из main.cpp. сначала запись рядом с нужным файлом потом замена
Verdikt pryachemVFail(const Matrichka& m, const string& put)
{
    if (m.strok == 0)
        return {PolkaPusta, 0, "Слот пуст."};
    if (put.empty() || put.find('\0') != string::npos)
        return {FailNeOtkrylsya, 0, "Введите имя файла."};

    filesystem::path papka;
    filesystem::path temp;
    bool sozdana = false;
    Nastroenie kod = FailNeZapisalsya;
    error_code oshibka;

    try
    {
        filesystem::path imya = filesystem::u8path(put);
        bool est = filesystem::exists(imya);
        if (imya.filename().empty() || (est && !filesystem::is_regular_file(imya)))
            return {FailNeOtkrylsya, 0, "Укажите путь к обычному файлу."};
        // podtverdit из dialog.cpp на случай если файл уже есть
        if (est && !podtverdit("Файл " + put + " уже существует. Перезаписать (д/н)? "))
            return {Peredumal, 0, "Запись отменена. Файл не изменён."};

        // своё временное место рядом с файлом. чужая папка с таким именем не подойдёт
        long long nom = chrono::steady_clock::now().time_since_epoch().count();
        papka = imya.parent_path() / (".matrix-" + to_string(nom));
        temp = papka / "data.txt";
        sozdana = filesystem::create_directory(papka);
        if (!sozdana)
            return {FailNeOtkrylsya, 0, "Не удалось создать временный каталог."};

        // режим binary нужен для точных позиций в файле. внутри всё равно текст
        ofstream f(temp, ios::binary);
        if (!f)
            throw FailNeOtkrylsya;
        cout << "Запись... " << flush;
        // zapisatStroki выше в этом файле уже закрыла поток и вернула фактическое k
        long long kol = zapisatStroki(m, f);
        long long razm = filesystem::file_size(temp);

        string s = "Матрица сохранена в " + put + ".\n";
        s += "Записей: " + to_string(kol) + ", байт: " + to_string(razm) + ".";
        // у ф2 из postroenie.cpp свои ограничения даже если на диск всё влезло
        if (kol > MAX_ZAPISEI)
            s += "\nФ2 не загрузит этот файл — больше 1 000 000 000 записей.";
        else if (10 * kol > 1LL * m.strok * m.stolbcov)
            s += "\nФ2 не загрузит этот файл — плотность больше 10 %.";
        else
            s += "\nФайл можно снова загрузить через Ф2.";

        // вдруг за время записи по этому пути уже появился файл
        if (!est && filesystem::exists(imya))
            throw FailNeZapisalsya;
        Verdikt v = {Otlichno, 0, s};
        // только теперь у готового файла будет нужное имя
        filesystem::rename(temp, imya);
        filesystem::remove(papka, oshibka);
        return v;
    }
    catch (Nastroenie prichina)
    {
        kod = prichina;
    }
    catch (const filesystem::filesystem_error&)
    {
        if (!sozdana)
            kod = FailNeOtkrylsya;
    }
    catch (const bad_alloc&)
    {
        kod = PamyatKonchilas;
    }

    // при ошибке уборка только в своей временной папке
    if (sozdana)
    {
        filesystem::remove(temp, oshibka);
        filesystem::remove(papka, oshibka);
    }
    if (kod == FailNeOtkrylsya)
        return {kod, 0, "Не удалось открыть файл. Проверьте путь и права доступа."};
    if (kod == FailNeZapisalsya)
        return {kod, 0, "Ошибка записи. Исходный файл не изменён."};
    if (kod == PamyatKonchilas)
        return {kod, 0, "Недостаточно памяти для записи."};
    // остальные ошибки от расчёта обратной. текст из lu.cpp
    return oshibkaLU(kod);
}

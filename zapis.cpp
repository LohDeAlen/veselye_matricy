#include "matrichka.h"
#include "dialog.h"
#include "lu.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <new>

using namespace std;

static void zapisatElement(ofstream& f, const Zapisulka& z)
{
    f << z.stroka << ' ' << z.stolbec << ' ' << z.znachenie << '\n';
    if (!f)
        throw FailNeZapisalsya;
}

static long long zapisatStroki(const Matrichka& m, ofstream& f)
{
    long long kol = 0;
    chrono::steady_clock::time_point start = chrono::steady_clock::now();
    f << setprecision(numeric_limits<float>::max_digits10);
    f << m.strok << ' ' << m.stolbcov << ' ';

    // оставляем место для количества записей, включая случай 100000 × 100000
    streampos pos = f.tellp();
    f << "           \n";
    if (!f)
        throw FailNeZapisalsya;

    if (m.vid == Obychnaya)
    {
        for (long long i = 0; i < m.skolko; i++)
        {
            if (i % 4096 == 0 && chrono::steady_clock::now() - start >= chrono::minutes(5))
                throw Zasidelis;

            zapisatElement(f, m.zapisulki[i]);
            kol++;
        }
    }
    else
    {
        Razlozhenie lu;
        razlozhitLU(m, lu);
        vector<Zapisulka> stroka;
        for (int i = 1; i <= m.strok; i++)
        {
            strokaObratnoi(lu, i, stroka);

            // обратный ход дает столбцы от последнего к первому
            int n = static_cast<int>(stroka.size());
            for (int j = n - 1; j >= 0; j--)
            {
                zapisatElement(f, stroka[j]);
                kol++;
            }
        }
    }

    f.seekp(pos);
    f << kol;
    f.close();
    if (!f)
        throw FailNeZapisalsya;
    if (chrono::steady_clock::now() - start >= chrono::minutes(5))
        throw Zasidelis;
    return kol;
}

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
        if (est && !podtverdit("Файл " + put + " уже существует. Перезаписать (д/н)? "))
            return {Peredumal, 0, "Запись отменена. Файл не изменён."};

        // временный каталог рядом с файлом принадлежит только этой операции
        long long nom = chrono::steady_clock::now().time_since_epoch().count();
        papka = imya.parent_path() / (".matrix-" + to_string(nom));
        temp = papka / "data.txt";
        sozdana = filesystem::create_directory(papka);
        if (!sozdana)
            return {FailNeOtkrylsya, 0, "Не удалось создать временный каталог."};

        ofstream f(temp, ios::binary);
        if (!f)
            throw FailNeOtkrylsya;
        cout << "Запись... " << flush;
        long long kol = zapisatStroki(m, f);
        long long razm = filesystem::file_size(temp);

        string s = "Матрица сохранена в " + put + ".\n";
        s += "Записей: " + to_string(kol) + ", байт: " + to_string(razm) + ".";
        if (kol > MAX_ZAPISEI)
            s += "\nФ2 не загрузит этот файл — больше 1 000 000 000 записей.";
        else if (10 * kol > 1LL * m.strok * m.stolbcov)
            s += "\nФ2 не загрузит этот файл — плотность больше 10 %.";
        else
            s += "\nФайл можно снова загрузить через Ф2.";

        // заменяем старый файл только после успешной записи и закрытия
        if (!est && filesystem::exists(imya))
            throw FailNeZapisalsya;
        Verdikt v = {Otlichno, 0, s};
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
    return oshibkaLU(kod);
}

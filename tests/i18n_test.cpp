// v23 i18n: сообщения мода на трёх языках.
// Проверяем то, что реально может сломаться:
//   1) для каждого ключа есть непустая строка во всех языках;
//   2) число и порядок format-спецификаторов (%s/%% ) совпадают между языками
//      (иначе snprintf при смене языка прочитает лишний/недостающий аргумент);
//   3) парсинг значения из INI (en/ru/zh и их варианты) и код языка.

#include "i18n.h"

#include <cstdio>
#include <cstring>
#include <string>

namespace {

int g_failures = 0;

void Check(bool ok, const char* what)
{
    if (ok)
    {
        std::printf("[ok] %s\n", what);
        return;
    }
    ++g_failures;
    std::printf("[FAIL] %s\n", what);
}

// Последовательность format-спецификаторов строки (только то, что мы
// используем в сообщениях): %s и %%.
std::string Specs(const char* text)
{
    std::string out;
    for (const char* p = text; *p; ++p)
    {
        if (*p != '%')
            continue;
        ++p;
        if (*p == '\0')
            break;
        out += *p;
    }
    return out;
}

} // namespace

int main()
{
    const i18n::Lang langs[] = {i18n::Lang::En, i18n::Lang::Ru, i18n::Lang::Zh};
    const char* langNames[] = {"en", "ru", "zh"};

    // 1) все строки непустые
    for (int li = 0; li < 3; ++li)
    {
        i18n::SetLanguage(langs[li]);
        bool allNonEmpty = true;
        for (int k = 0; k < static_cast<int>(i18n::Key::Count); ++k)
        {
            const char* t = i18n::T(static_cast<i18n::Key>(k));
            if (t == nullptr || t[0] == '\0')
            {
                std::printf("[FAIL] %s: empty key #%d\n", langNames[li], k);
                allNonEmpty = false;
            }
        }
        Check(allNonEmpty, (std::string(langNames[li]) + ": all keys non-empty").c_str());
    }

    // 2) одинаковые format-спецификаторы во всех языках
    {
        i18n::SetLanguage(i18n::Lang::En);
        bool same = true;
        for (int k = 0; k < static_cast<int>(i18n::Key::Count); ++k)
        {
            const std::string en = Specs(i18n::T(static_cast<i18n::Key>(k)));
            for (int li = 1; li < 3 && same; ++li)
            {
                i18n::SetLanguage(langs[li]);
                const std::string other = Specs(i18n::T(static_cast<i18n::Key>(k)));
                if (other != en)
                {
                    std::printf("[FAIL] key #%d: en specs '%s' vs %s '%s'\n", k,
                                en.c_str(), langNames[li], other.c_str());
                    same = false;
                    break;
                }
            }
            i18n::SetLanguage(i18n::Lang::En);
        }
        Check(same, "format specifiers match across en/ru/zh");
    }

    // 3) парсинг языка из INI
    {
        i18n::SetLanguageFromString("ru");
        Check(i18n::Language() == i18n::Lang::Ru, "parse 'ru'");
        i18n::SetLanguageFromString("Russian");
        Check(i18n::Language() == i18n::Lang::Ru, "parse 'Russian'");
        i18n::SetLanguageFromString("zh");
        Check(i18n::Language() == i18n::Lang::Zh, "parse 'zh'");
        i18n::SetLanguageFromString("CHS");
        Check(i18n::Language() == i18n::Lang::Zh, "parse 'CHS'");
        i18n::SetLanguageFromString("en");
        Check(i18n::Language() == i18n::Lang::En, "parse 'en'");
        // неизвестное значение не должно менять язык
        i18n::SetLanguageFromString("klingon");
        Check(i18n::Language() == i18n::Lang::En, "unknown value keeps language");
        Check(std::strcmp(i18n::LanguageCode(), "en") == 0, "LanguageCode en");
    }

    // 4) реальная подстановка аргумента (как в snprintf на месте вызова)
    {
        i18n::SetLanguage(i18n::Lang::Ru);
        char buf[256];
        std::snprintf(buf, sizeof(buf), i18n::T(i18n::Key::PlayerDead), "Lapka");
        Check(std::strstr(buf, "Lapka") != nullptr, "ru PlayerDead substitutes name");
        i18n::SetLanguage(i18n::Lang::Zh);
        std::snprintf(buf, sizeof(buf), i18n::T(i18n::Key::PlayerDead), "Lapka");
        Check(std::strstr(buf, "Lapka") != nullptr, "zh PlayerDead substitutes name");
        i18n::SetLanguage(i18n::Lang::En);
    }

    if (g_failures == 0)
    {
        std::printf("\ni18n_test: PASS\n");
        return 0;
    }
    std::printf("\ni18n_test: FAIL (%d)\n", g_failures);
    return 1;
}

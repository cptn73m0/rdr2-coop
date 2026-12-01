#pragma once

// Мультиязычность пользовательских сообщений мода (v23 i18n).
// Язык выбирается в INI: language = en | ru | zh.
// Строки хранятся в UTF-8; проект собирается с /utf-8 (см. CMakeLists).
//
// Использование:
//   std::snprintf(buf, sizeof(buf), i18n::T(i18n::Key::PlayerDead), who);
// Формат-строки содержат те же %s/%% , что и раньше.

#include <string>

namespace i18n {

enum class Lang {
    En = 0,
    Ru = 1,
    Zh = 2,
    Count
};

// Стабильные ключи сообщений (сами ключи не переводятся).
enum class Key {
    GuestReady = 0,
    GuestStarted,
    HostMissionOffer,
    MissionUnavailable,
    StartNow,
    StartWindowClosed,
    PlayerRespawn,
    HostMission,
    MissionStarted,
    StartWindowExpired,
    YouAreHost,
    YouAreGuest,
    PlayerJoined,
    ConnectionLost,
    PlayerLeft,
    PlayerDead,
    PartnerDowned,
    YouAreDowned,
    GiveUp,
    PartyOn,
    PartyOff,
    CompanionYouPlay,
    Count
};

// Разобрать значение из INI: "ru"/"russian"/"рус" -> Ru и т.п.
// Неизвестное значение оставляет текущий язык (по умолчанию En).
void SetLanguageFromString(const std::string& value);

void SetLanguage(Lang lang);
Lang Language();

// Код языка для логов: "en" | "ru" | "zh".
const char* LanguageCode();

// Строка сообщения (UTF-8) на выбранном языке. Никогда не nullptr.
const char* T(Key key);

} // namespace i18n

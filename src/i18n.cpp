#include "i18n.h"

#include <algorithm>
#include <cctype>
#include <cstring>

namespace i18n {
namespace {

// [язык][ключ] — UTF-8. Порядок ключей должен совпадать с enum class Key.
const char* const kTexts[static_cast<int>(Lang::Count)][static_cast<int>(Key::Count)] = {
    // ---------------- English ----------------
    {
        "Guest ready - start the mission!",
        "Guest started: %s",
        "Host mission offer: %s",
        "Mission unavailable: %s",
        "START NOW: %s",
        "Mission start window closed",
        "Player %s is respawned",
        "Host mission: %s",
        "Mission started: %s",
        "Mission start window expired",
        "You are now HOST",
        "You are now GUEST",
        "Player %s joined",
        "Connection lost - reconnecting...",
        "Player %s left",
        "Player %s is dead",
        "%s is down - go revive",
        "You are down - a partner can revive you (hold E to give up)",
        "Give up",
        "Mission party: you ride with the host",
        "Mission party ended",
        "You are playing %s",
    },
    // ---------------- Русский ----------------
    {
        "Гость готов — начинай миссию!",
        "Гость начал: %s",
        "Хост предлагает миссию: %s",
        "Миссия недоступна: %s",
        "НАЧИНАЕМ: %s",
        "Окно старта миссии закрыто",
        "Игрок %s возродился",
        "Миссия хоста: %s",
        "Миссия начата: %s",
        "Время старта миссии истекло",
        "Теперь вы ХОСТ",
        "Теперь вы ГОСТЬ",
        "Игрок %s подключился",
        "Связь потеряна — переподключение...",
        "Игрок %s вышел",
        "Игрок %s погиб",
        "%s сбит — подойди и оживи",
        "Вы сбиты — партнёр может оживить (держите E, чтобы сдаться)",
        "Сдаться",
        "Партия миссии: вы едете с хостом",
        "Партия миссии завершена",
        "Вы играете за %s",
    },
    // ---------------- 中文（简体） ----------------
    {
        "队友已就绪 — 开始任务吧！",
        "队友开始：%s",
        "主机任务邀请：%s",
        "任务不可用：%s",
        "立即开始：%s",
        "任务开始窗口已关闭",
        "玩家 %s 已重生",
        "主机任务：%s",
        "任务已开始：%s",
        "任务开始窗口已超时",
        "你现在是主机",
        "你现在是客人",
        "玩家 %s 已加入",
        "连接中断 — 正在重连…",
        "玩家 %s 已离开",
        "玩家 %s 已死亡",
        "%s 倒地 — 去救他",
        "你已倒地 — 队友可以救你（长按 E 放弃）",
        "放弃",
        "任务队伍：你正与主机同行",
        "任务队伍已结束",
        "你正在扮演 %s",
    },
};

Lang g_lang = Lang::En;

std::string Lower(std::string s)
{
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

} // namespace

void SetLanguage(Lang lang)
{
    const int idx = static_cast<int>(lang);
    if (idx >= 0 && idx < static_cast<int>(Lang::Count))
        g_lang = lang;
}

Lang Language() { return g_lang; }

const char* LanguageCode()
{
    switch (g_lang)
    {
    case Lang::Ru: return "ru";
    case Lang::Zh: return "zh";
    default: return "en";
    }
}

void SetLanguageFromString(const std::string& value)
{
    const std::string v = Lower(value);
    if (v == "ru" || v == "rus" || v == "russian" || v == "рус" || v == "русский")
    {
        g_lang = Lang::Ru;
        return;
    }
    if (v == "zh" || v == "cn" || v == "chs" || v == "chinese" ||
        v == "zh-cn" || v == "zh_cn" || v == "中文" || v == "简体中文")
    {
        g_lang = Lang::Zh;
        return;
    }
    if (v == "en" || v == "eng" || v == "english" || v == "англ" || v == "english (us)")
    {
        g_lang = Lang::En;
        return;
    }
    // Неизвестное значение: оставляем текущий язык (по умолчанию английский).
}

const char* T(Key key)
{
    const int li = static_cast<int>(g_lang);
    const int ki = static_cast<int>(key);
    if (li < 0 || li >= static_cast<int>(Lang::Count))
        return kTexts[0][ki];
    if (ki < 0 || ki >= static_cast<int>(Key::Count))
        return "";
    return kTexts[li][ki];
}

} // namespace i18n

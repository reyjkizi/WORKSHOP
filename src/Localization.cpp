#include "Localization.h"

#include <array>
#include <fstream>
#include <utility>

namespace
{
    constexpr const char* settingsPath = "workshop.lang";

    constexpr std::array<std::pair<const char*, const char*>, 6> partNames = {{
        {"Fuse", "Предохранитель"},
        {"Capacitor", "Конденсатор"},
        {"Connector", "Разъём"},
        {"Battery", "Аккумулятор"},
        {"Cooling fan", "Вентилятор"},
        {"Thermal paste", "Термопаста"}
    }};

    constexpr std::array<const char*, 8> devices = {{
        "Wi-Fi роутер", "Портативная колонка", "Игровая приставка",
        "LCD-монитор", "Аудиомикшер", "Мини-ПК", "Радиоприёмник",
        "Источник резервного питания"
    }};
    constexpr std::array<const char*, 8> faults = {{
        "Неисправность платы питания", "Проблема с аккумулятором и зарядным разъёмом",
        "Неисправность системы охлаждения", "Повреждён блок питания",
        "Сломаны входные разъёмы", "Перегрев под нагрузкой",
        "Прерывистый сигнал", "Неисправен блок аккумуляторов"
    }};

    std::string orderLabel(Language language, int id, const std::string& original,
                           const std::array<const char*, 8>& translations)
    {
        if (language == Language::Russian && id >= 1 &&
            static_cast<std::size_t>(id) <= translations.size())
            return translations[static_cast<std::size_t>(id - 1)];
        return original;
    }
}

const char* text(Language language, const char* en, const char* ru)
{
    return language == Language::Russian ? ru : en;
}

std::string partLabel(Language language, const std::string& name)
{
    if (language == Language::Russian)
        for (const auto& entry : partNames)
            if (name == entry.first)
                return entry.second;
    return name;
}

std::string deviceLabel(Language language, int orderId, const std::string& name)
{
    return orderLabel(language, orderId, name, devices);
}

std::string faultLabel(Language language, int orderId, const std::string& fault)
{
    return orderLabel(language, orderId, fault, faults);
}

Language loadLanguage()
{
    std::ifstream in(settingsPath);
    std::string code;
    if (in >> code && code == "ru")
        return Language::Russian;
    return Language::English;
}

bool saveLanguage(Language language)
{
    std::ofstream out(settingsPath);
    out << text(language, "en", "ru") << '\n';
    out.close();
    return static_cast<bool>(out);
}

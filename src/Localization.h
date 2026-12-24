#pragma once

#include <string>

enum class Language { English, Russian };

// Translations are presentation-only. Part identifiers and save files stay in English.
const char* text(Language language, const char* en, const char* ru);
std::string partLabel(Language language, const std::string& name);
std::string deviceLabel(Language language, int orderId, const std::string& name);
std::string faultLabel(Language language, int orderId, const std::string& fault);

Language loadLanguage();
bool saveLanguage(Language language);

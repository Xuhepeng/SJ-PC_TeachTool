#pragma once

#include <QString>

enum class AppLanguage
{
    Chinese,
    English
};

class LanguageManager
{
public:
    static LanguageManager &instance();

    AppLanguage language() const;
    void setLanguage(AppLanguage language);
    bool isChinese() const;
    QString choose(const QString &chinese, const QString &english) const;

private:
    LanguageManager();

    AppLanguage m_language = AppLanguage::Chinese;
};

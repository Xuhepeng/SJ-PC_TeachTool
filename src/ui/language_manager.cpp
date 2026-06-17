#include "ui/language_manager.h"

#include <QSettings>

namespace
{
QString settingsKey()
{
    return QStringLiteral("ui/language");
}
}

LanguageManager &LanguageManager::instance()
{
    static LanguageManager manager;
    return manager;
}

LanguageManager::LanguageManager()
{
    const QString value = QSettings().value(settingsKey(), QStringLiteral("zh_CN")).toString();
    m_language = value == QStringLiteral("en_US") ? AppLanguage::English : AppLanguage::Chinese;
}

AppLanguage LanguageManager::language() const
{
    return m_language;
}

void LanguageManager::setLanguage(AppLanguage language)
{
    m_language = language;
    QSettings().setValue(settingsKey(), language == AppLanguage::Chinese ? QStringLiteral("zh_CN") : QStringLiteral("en_US"));
}

bool LanguageManager::isChinese() const
{
    return m_language == AppLanguage::Chinese;
}

QString LanguageManager::choose(const QString &chinese, const QString &english) const
{
    return isChinese() ? chinese : english;
}

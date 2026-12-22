/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include <algorithm>

#include <QFontDatabase>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QScreen>
#include <QSettings>
#include <QApplication>

#include "uiconfiguration.h"
#include "global/configreader.h"

#include "internal/baseapplication.h"
#include "io/path.h"
#include "io/fileinfo.h"
#include "settings.h"

#include "imainwindow.h"

#ifdef Q_OS_WIN
#include <QOperatingSystemVersion>
#endif

#include "muse_framework_config.h"

#include "log.h"

using namespace Qt::Literals;
using namespace muse;
using namespace muse::ui;
using namespace muse::async;

// { "<theme code>": { "<key in the theme .cfg>": "#RRGGBB[AA]" | number } }, only what the user changed
static const Settings::Key UI_THEME_OVERRIDES_KEY("ui", "ui/theme/overrides");
static const Settings::Key UI_CURRENT_THEME_CODE_KEY("ui", "ui/application/currentThemeCode");
static const Settings::Key UI_CUSTOM_COLORS_KEY("ui", "ui/application/customColors");
static const Settings::Key UI_FOLLOW_SYSTEM_THEME_KEY("ui", "ui/application/followSystemTheme");
static const Settings::Key UI_FONT_FAMILY_KEY("ui", "ui/theme/fontFamily");
static const Settings::Key UI_FONT_SIZE_KEY("ui", "ui/theme/fontSize");
static const Settings::Key UI_ICONS_FONT_FAMILY_KEY("ui", "ui/theme/iconsFontFamily");
static const Settings::Key UI_ICONS_SIZE_KEY("ui", "ui/theme/iconsSize");
static const Settings::Key UI_TOOLBAR_ICONS_SIZE_KEY("ui", "ui/theme/toolbarIconsSize");
static const Settings::Key UI_MUSICAL_FONT_FAMILY_KEY("ui", "ui/theme/musicalFontFamily");
static const Settings::Key UI_MUSICAL_FONT_SIZE_KEY("ui", "ui/theme/musicalFontSize");
static const Settings::Key UI_MUSICAL_TEXT_FONT_FAMILY_KEY("ui", "ui/theme/musicalTextFontFamily");
static const Settings::Key UI_MUSICAL_TEXT_FONT_SIZE_KEY("ui", "ui/theme/musicalTextFontSize");

static const QString DEFAULT_FONT_FAMILY("AVHershey Duplex");
static const QString DEFAULT_ICONS_FONT_FAMILY("MixoIcon");

// The names the framework knows for some of the theme keys. Everything else is reached through ThemeInfo::extra
static const QMap<ThemeStyleKey, QString> THEME_KEYS = {
    { BACKGROUND_PRIMARY_COLOR, "background_primary_color" },
    { BACKGROUND_SECONDARY_COLOR, "background_secondary_color" },
    { BACKGROUND_TERTIARY_COLOR, "background_tertiary_color" },
    { BACKGROUND_QUARTERNARY_COLOR, "background_quarternary_color" },
    { POPUP_BACKGROUND_COLOR, "popup_background_color" },
    { PROJECT_TAB_COLOR, "project_tab_color" },
    { TEXT_FIELD_COLOR, "text_field_color" },
    { ACCENT_COLOR, "accent_color" },
    { STROKE_COLOR, "stroke_color" },
    { STROKE_SECONDARY_COLOR, "stroke_secondary_color" },
    { BUTTON_COLOR, "button_color" },
    { FONT_PRIMARY_COLOR, "font_primary_color" },
    { FONT_SECONDARY_COLOR, "font_secondary_color" },
    { LINK_COLOR, "link_color" },
    { FOCUS_COLOR, "focus_color" },
    { WHITE_COLOR, "white_color" },
    { BLACK_COLOR, "black_color" },
    { PLAY_COLOR, "play_color" },
    { RECORD_COLOR, "record_color" },

    { BORDER_WIDTH, "border_width" },
    { NAVIGATION_CONTROL_BORDER_WIDTH, "navigation_control_border_width" },

    { ACCENT_OPACITY_NORMAL, "accent_opacity_normal" },
    { ACCENT_OPACITY_HOVER, "accent_opacity_hover" },
    { ACCENT_OPACITY_HIT, "accent_opacity_hit" },

    { BUTTON_OPACITY_NORMAL, "button_opacity_normal" },
    { BUTTON_OPACITY_HOVER, "button_opacity_hover" },
    { BUTTON_OPACITY_HIT, "button_opacity_hit" },

    { ITEM_OPACITY_DISABLED, "item_opacity_disabled" },
};

static const int FLICKABLE_MAX_VELOCITY = 4000;

static const int TOOLTIP_DELAY = 500;

// read custom colors saved by Qt < 6.9
// see: https://github.com/qt/qtbase/blob/v6.2.4/src/gui/kernel/qplatformdialoghelper.cpp#L292-L302
static std::vector<Val> readLegacyCustomColors()
{
    constexpr size_t customColorCount = 16;

    QSettings settings(QSettings::UserScope, u"QtProject"_s);
    std::vector<Val> legacyValues(customColorCount, Val(QColorConstants::White));
    for (size_t i = 0; i < customColorCount; ++i) {
        const QVariant value = settings.value(u"Qt/customColors/"_s + QString::number(i));
        if (value.isValid()) {
            legacyValues[i] = Val(QColor::fromRgb(value.toUInt()));
        }
    }

    return legacyValues;
}

void UiConfiguration::init()
{
    m_config = ConfigReader::read(":/configs/ui.cfg");

    settings()->setDefaultValue(UI_CURRENT_THEME_CODE_KEY, Val(LIGHT_THEME_CODE));
    settings()->setDefaultValue(UI_CUSTOM_COLORS_KEY, Val(readLegacyCustomColors()));
    settings()->setDefaultValue(UI_FOLLOW_SYSTEM_THEME_KEY, Val(false));
    settings()->setDefaultValue(UI_FONT_FAMILY_KEY, Val(defaultFontFamily()));
    settings()->setDefaultValue(UI_FONT_SIZE_KEY, Val(defaultFontSize()));
    settings()->setDefaultValue(UI_ICONS_FONT_FAMILY_KEY, Val(DEFAULT_ICONS_FONT_FAMILY.toStdString()));
    settings()->setDefaultValue(UI_ICONS_SIZE_KEY, Val(16));
    settings()->setDefaultValue(UI_TOOLBAR_ICONS_SIZE_KEY, Val(16));
    settings()->setDefaultValue(UI_MUSICAL_FONT_FAMILY_KEY, Val("Leland"));
    settings()->setDefaultValue(UI_MUSICAL_FONT_SIZE_KEY, Val(24));
    settings()->setDefaultValue(UI_MUSICAL_TEXT_FONT_FAMILY_KEY, Val("Leland Text"));
    settings()->setDefaultValue(UI_MUSICAL_TEXT_FONT_SIZE_KEY, Val(defaultFontSize()));
    settings()->setDefaultValue(UI_THEME_OVERRIDES_KEY, Val(""));

    settings()->valueChanged(UI_THEME_OVERRIDES_KEY).onReceive(this, [this](const Val&) {
        updateThemes();
        notifyAboutCurrentThemeChanged();
    });

    settings()->valueChanged(UI_CURRENT_THEME_CODE_KEY).onReceive(this, [this](const Val&) {
        notifyAboutCurrentThemeChanged();
    });

    settings()->valueChanged(UI_FOLLOW_SYSTEM_THEME_KEY).onReceive(this, [this](const Val& val) {
        m_isFollowSystemTheme.set(val.toBool());
        updateSystemThemeListeningStatus();
    });

    settings()->valueChanged(UI_FONT_FAMILY_KEY).onReceive(this, [this](const Val&) {
        m_fontChanged.notify();
    });

    settings()->valueChanged(UI_FONT_SIZE_KEY).onReceive(this, [this](const Val&) {
        m_fontChanged.notify();
        m_iconsFontChanged.notify();
    });

    settings()->valueChanged(UI_ICONS_FONT_FAMILY_KEY).onReceive(this, [this](const Val&) {
        m_iconsFontChanged.notify();
    });

    for (const Settings::Key& key : { UI_ICONS_SIZE_KEY, UI_TOOLBAR_ICONS_SIZE_KEY }) {
        settings()->valueChanged(key).onReceive(this, [this](const Val&) {
            m_iconsFontChanged.notify();
        });
    }

    settings()->valueChanged(UI_MUSICAL_FONT_FAMILY_KEY).onReceive(this, [this](const Val&) {
        m_musicalFontChanged.notify();
    });

    settings()->valueChanged(UI_MUSICAL_FONT_SIZE_KEY).onReceive(this, [this](const Val&) {
        m_musicalFontChanged.notify();
    });

    platformTheme()->platformThemeChanged().onNotify(this, [this]() {
        synchThemeWithSystemIfNecessary();
    });

    m_themeWatcher.fileChanged().onReceive(this, [this](const std::string&){
        updateThemes();
        notifyAboutCurrentThemeChanged();
    });

    correctUserFontIfNeeded();

    initThemes();
}

void UiConfiguration::deinit()
{
    platformTheme()->stopListening();
    m_themeWatcher.stopWatching();
}

void UiConfiguration::initThemes()
{
    m_isFollowSystemTheme.val = settings()->value(UI_FOLLOW_SYSTEM_THEME_KEY).toBool();

    updateSystemThemeListeningStatus();

    updateThemes();
    updateCurrentTheme();
}

void UiConfiguration::correctUserFontIfNeeded()
{
    QString userFontFamily = QString::fromStdString(fontFamily());
    if (!QFontDatabase::hasFamily(userFontFamily)) {
        std::string fallbackFontFamily = defaultFontFamily();
        LOGI() << "The user font " << userFontFamily << " is missing, we will use the fallback font " << fallbackFontFamily;

        setFontFamily(fallbackFontFamily);
    }
}

void UiConfiguration::updateCurrentTheme()
{
    ThemeCode currentCodeKey = currentThemeCodeKey();

    for (size_t i = 0; i < m_themes.size(); ++i) {
        if (m_themes[i].codeKey == currentCodeKey) {
            m_currentThemeIndex = i;
            break;
        }
    }

    platformTheme()->applyPlatformStyleOnAppForTheme(currentCodeKey);
}

void UiConfiguration::updateThemes()
{
    const QJsonObject overrides = themeOverrides();

    m_themes.clear();
    for (const ThemeCode& codeKey : allStandardThemeCodes()) {
        m_themes.push_back(makeTheme(codeKey, overrides.value(QString::fromStdString(codeKey)).toObject()));
    }
}

bool UiConfiguration::isFollowSystemThemeAvailable() const
{
    return platformTheme()->isFollowSystemThemeAvailable();
}

ValNt<bool> UiConfiguration::isFollowSystemTheme() const
{
    return m_isFollowSystemTheme;
}

void UiConfiguration::setFollowSystemTheme(bool follow)
{
    settings()->setSharedValue(UI_FOLLOW_SYSTEM_THEME_KEY, Val(follow));
}

void UiConfiguration::updateSystemThemeListeningStatus()
{
    if (isFollowSystemTheme().val) {
        platformTheme()->startListening();
        synchThemeWithSystemIfNecessary();
    } else {
        platformTheme()->stopListening();
    }
}

void UiConfiguration::synchThemeWithSystemIfNecessary()
{
    if (!m_isFollowSystemTheme.val) {
        return;
    }

    doSetIsDarkMode(platformTheme()->isSystemThemeDark());
}

void UiConfiguration::notifyAboutCurrentThemeChanged()
{
    updateCurrentTheme();
    m_currentThemeChanged.notify();
}

static QColor colorFromHex(const QString& hex)
{
    if (!hex.startsWith('#')) {
        return QColor();
    }

    QString str = hex;
    if (str.length() == 9) { // #RRGGBBAA
        // Convert to Qt notation: #AARRGGBB
        QString alpha = str.mid(7, 2);
        str.chop(2);
        str.insert(1, alpha);
    }

    return QColor::fromString(str);
}

static QString colorToHex(const QColor& color)
{
    const QString rgb = color.name(QColor::HexRgb).toUpper();
    return color.alpha() == 255 ? rgb : rgb + QString("%1").arg(color.alpha(), 2, 16, QChar('0')).toUpper();
}

static QVariant themeValueFromJson(const QJsonValue& val)
{
    if (val.isString()) {
        const QColor color = colorFromHex(val.toString());
        return color.isValid() ? QVariant(color) : QVariant(val.toString());
    }

    return val.toVariant();
}

ThemeInfo UiConfiguration::makeTheme(const ThemeCode& codeKey, const QJsonObject& overrides) const
{
    ThemeInfo theme;
    theme.codeKey = codeKey;

    io::path_t themeFilePath = globalConfiguration()->userAppDataPath() + "/" + codeKey + ".cfg";

    // A theme file in the user data folder replaces the built-in one, and is reloaded each time it is saved
    if (io::FileInfo::exists(themeFilePath)) {
        m_themeWatcher.startWatching(themeFilePath.toStdString());
    } else {
        themeFilePath = ":/configs/" + codeKey + ".cfg";
    }

    Config config = ConfigReader::read(themeFilePath);

    for (const auto& [key, val] : config) {
        if (val.type() == Val::Type::String) {
            QColor color = colorFromHex(val.toQString());
            if (color.isValid()) {
                theme.extra.insert(QString::fromStdString(key), color);
            } else {
                theme.extra.insert(QString::fromStdString(key), val.toQString());
            }
        } else {
            theme.extra.insert(QString::fromStdString(key), val.toDouble());
        }
    }

    for (auto it = overrides.begin(); it != overrides.end(); ++it) {
        theme.extra.insert(it.key(), themeValueFromJson(it.value()));
    }

    for (auto it = THEME_KEYS.begin(); it != THEME_KEYS.end(); ++it) {
        theme.values.insert(it.key(), theme.extra.value(it.value()));
    }

    return theme;
}

QJsonObject UiConfiguration::themeOverrides() const
{
    const QByteArray json = QByteArray::fromStdString(settings()->value(UI_THEME_OVERRIDES_KEY).toString());
    if (json.isEmpty()) {
        return {};
    }

    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(json, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        LOGE() << "Couldn't read the theme overrides: " << err.errorString();
        return {};
    }

    return doc.object();
}

void UiConfiguration::writeThemeOverrides(const QJsonObject& overrides)
{
    const QByteArray json = overrides.isEmpty() ? QByteArray() : QJsonDocument(overrides).toJson(QJsonDocument::Compact);
    settings()->setSharedValue(UI_THEME_OVERRIDES_KEY, Val(json.toStdString()));
}

bool UiConfiguration::isThemeValueModified(const QString& key) const
{
    return themeOverrides().value(QString::fromStdString(currentTheme().codeKey)).toObject().contains(key);
}

void UiConfiguration::setThemeValue(const QString& key, const QVariant& value)
{
    setThemeValues({ { key, value } });
}

void UiConfiguration::setThemeValues(const QVariantMap& values)
{
    const QString code = QString::fromStdString(currentTheme().codeKey);
    const QVariantMap standard = makeTheme(currentTheme().codeKey, {}).extra;

    QJsonObject overrides = themeOverrides();
    QJsonObject theme = overrides.value(code).toObject();

    for (auto it = values.begin(); it != values.end(); ++it) {
        const QVariant& value = it.value();
        if (value == standard.value(it.key())) {
            theme.remove(it.key());
        } else if (value.typeId() == QMetaType::QColor) {
            theme[it.key()] = colorToHex(value.value<QColor>());
        } else {
            theme[it.key()] = QJsonValue::fromVariant(value);
        }
    }

    if (theme.isEmpty()) {
        overrides.remove(code);
    } else {
        overrides[code] = theme;
    }

    writeThemeOverrides(overrides);
}

void UiConfiguration::resetThemeValue(const QString& key)
{
    setThemeValue(key, makeTheme(currentTheme().codeKey, {}).extra.value(key));
}

ThemeList UiConfiguration::themes() const
{
    return m_themes;
}

QStringList UiConfiguration::possibleAccentColors() const
{
    static const QStringList lightAccentColors {
        "#B4442C", "#C2162C", "#A2372F", "#C8742E", "#C99A2E", "#8C8A3C",
        "#5F7A4A", "#4E7268", "#665B4E", "#9E8664", "#8A5A6B", "#1E1A16",
    };

    static const QStringList darkAccentColors {
        "#D0593D", "#D9374B", "#C4574E", "#D98B46", "#D9AE4A", "#A8A654",
        "#7F9C67", "#6D978B", "#9E8E7A", "#C9AF8C", "#AD7A8C", "#FBF8F1",
    };

    return isDarkMode() ? darkAccentColors : lightAccentColors;
}

QStringList UiConfiguration::possibleFontFamilies() const
{
    QStringList allFonts = QFontDatabase::families();
    for (const QString& fontFamily : m_nonTextFonts) {
        allFonts.removeAll(fontFamily);
    }
    return allFonts;
}

QStringList UiConfiguration::nonTextFonts() const
{
    return m_nonTextFonts;
}

void UiConfiguration::setNonTextFonts(const QStringList& fontFamilies)
{
    m_nonTextFonts = fontFamilies;
}

void UiConfiguration::resetThemes()
{
    writeThemeOverrides({});
}

const ThemeInfo& UiConfiguration::currentTheme() const
{
    return m_themes[m_currentThemeIndex];
}

ThemeCode UiConfiguration::currentThemeCodeKey() const
{
    ThemeCode preferredThemeCode = settings()->value(UI_CURRENT_THEME_CODE_KEY).toString();
    return preferredThemeCode.empty() ? LIGHT_THEME_CODE : preferredThemeCode;
}

bool UiConfiguration::isDarkMode() const
{
    return isDarkTheme(currentThemeCodeKey());
}

void UiConfiguration::setIsDarkMode(bool dark)
{
    setFollowSystemTheme(false);

    doSetIsDarkMode(dark);
}

void UiConfiguration::doSetIsDarkMode(bool dark)
{
    if (isHighContrast()) {
        doSetCurrentTheme(dark ? HIGH_CONTRAST_BLACK_THEME_CODE : HIGH_CONTRAST_WHITE_THEME_CODE);
    } else {
        doSetCurrentTheme(dark ? DARK_THEME_CODE : LIGHT_THEME_CODE);
    }
}

bool UiConfiguration::isHighContrast() const
{
    return isHighContrastTheme(currentThemeCodeKey());
}

void UiConfiguration::setIsHighContrast(bool highContrast)
{
    if (isDarkMode()) {
        doSetCurrentTheme(highContrast ? HIGH_CONTRAST_BLACK_THEME_CODE : DARK_THEME_CODE);
    } else {
        doSetCurrentTheme(highContrast ? HIGH_CONTRAST_WHITE_THEME_CODE : LIGHT_THEME_CODE);
    }
}

void UiConfiguration::setCurrentTheme(const ThemeCode& themeCode)
{
    setFollowSystemTheme(false);

    doSetCurrentTheme(themeCode);
}

void UiConfiguration::doSetCurrentTheme(const ThemeCode& themeCode)
{
    settings()->setSharedValue(UI_CURRENT_THEME_CODE_KEY, Val(themeCode));
}

void UiConfiguration::setCurrentThemeStyleValue(ThemeStyleKey key, const Val& val)
{
    IF_ASSERT_FAILED(THEME_KEYS.contains(key)) {
        return;
    }

    QVariant value = val.toQVariant();
    if (value.typeId() == QMetaType::QString) {
        const QColor color = colorFromHex(value.toString());
        value = color.isValid() ? QVariant(color) : value;
    }

    if (key == ACCENT_COLOR) {
        setThemeValues(accentValues(value.value<QColor>()));
        return;
    }

    setThemeValue(THEME_KEYS.value(key), value);
}

//! The accent and the colors that go with it: links, focus, marked icons.
//! They follow as long as the user has not given them a color of their own on the "Colors" page
QVariantMap UiConfiguration::accentValues(const QColor& accent) const
{
    static const QStringList FOLLOWERS {
        "link_color", "focus_color", "focus_state_color", "icon_accent_color",
        "marquee_selection_color", "guideline_snap_enabled_color", "progress_indicator_color"
    };

    const QString accentKey = THEME_KEYS.value(ACCENT_COLOR);
    const QVariantMap& current = currentTheme().extra;
    const QVariantMap standard = makeTheme(currentTheme().codeKey, {}).extra;
    const QColor standardAccent = standard.value(accentKey).value<QColor>();
    const QColor currentAccent = current.value(accentKey).value<QColor>();

    //! NOTE In the dark theme some of them are a little lighter than the accent, keep that difference
    auto derive = [&](const QString& key, const QColor& from) {
        const QColor standardColor = standard.value(key).value<QColor>();
        if (from == standardAccent) {
            return standardColor;
        }
        const float lightness = from.lightnessF() + standardColor.lightnessF() - standardAccent.lightnessF();
        return QColor::fromHslF(std::max(0.0F, from.hslHueF()), from.hslSaturationF(),
                                std::clamp(lightness, 0.0F, 1.0F), standardColor.alphaF()).toRgb();
    };

    QVariantMap values { { accentKey, accent } };
    for (const QString& key : FOLLOWERS) {
        if (!standard.contains(key)) {
            continue;
        }
        const bool follows = !isThemeValueModified(key)
                             || colorToHex(current.value(key).value<QColor>()) == colorToHex(derive(key, currentAccent));
        if (follows) {
            values[key] = derive(key, accent);
        }
    }

    return values;
}

muse::async::Notification UiConfiguration::currentThemeChanged() const
{
    return m_currentThemeChanged;
}

std::string UiConfiguration::fontFamily() const
{
    return settings()->value(UI_FONT_FAMILY_KEY).toString();
}

void UiConfiguration::setFontFamily(const std::string& family)
{
    settings()->setSharedValue(UI_FONT_FAMILY_KEY, Val(family));
}

int UiConfiguration::fontSize(FontSizeType type) const
{
    int bodyFontSize = settings()->value(UI_FONT_SIZE_KEY).toInt();

    /*
     * DEFAULT SIZE:
     * body: 12
     * body large: 14
     * tab: 16
     * header: 22
     * title: 32
     */
    switch (type) {
    case FontSizeType::BODY: return bodyFontSize;
    case FontSizeType::BODY_LARGE: return bodyFontSize + bodyFontSize / 6;
    case FontSizeType::TAB: return bodyFontSize + bodyFontSize / 3;
    case FontSizeType::HEADER: return bodyFontSize + bodyFontSize / 1.2;
    case FontSizeType::TITLE: return bodyFontSize + bodyFontSize / 0.6;
    }

    return bodyFontSize;
}

void UiConfiguration::setBodyFontSize(int size)
{
    settings()->setSharedValue(UI_FONT_SIZE_KEY, Val(size));
}

muse::async::Notification UiConfiguration::fontChanged() const
{
    return m_fontChanged;
}

std::string UiConfiguration::iconsFontFamily() const
{
    return settings()->value(UI_ICONS_FONT_FAMILY_KEY).toString();
}

int UiConfiguration::iconsFontSize(IconSizeType type) const
{
    //! NOTE The icons are drawn on a 16x16 grid, so multiples of 16 are the sharp sizes
    const Settings::Key& key = type == IconSizeType::Toolbar ? UI_TOOLBAR_ICONS_SIZE_KEY : UI_ICONS_SIZE_KEY;
    return std::max(8, settings()->value(key).toInt());
}

muse::async::Notification UiConfiguration::iconsFontChanged() const
{
    return m_iconsFontChanged;
}

io::path_t UiConfiguration::appIconPath() const
{
    return m_config.value("appIconPath").toPath();
}

std::string UiConfiguration::musicalFontFamily() const
{
    return settings()->value(UI_MUSICAL_FONT_FAMILY_KEY).toString();
}

int UiConfiguration::musicalFontSize() const
{
    return settings()->value(UI_MUSICAL_FONT_SIZE_KEY).toInt();
}

muse::async::Notification UiConfiguration::musicalFontChanged() const
{
    return m_musicalFontChanged;
}

std::string UiConfiguration::musicalTextFontFamily() const
{
    return settings()->value(UI_MUSICAL_TEXT_FONT_FAMILY_KEY).toString();
}

int UiConfiguration::musicalTextFontSize() const
{
    return settings()->value(UI_MUSICAL_TEXT_FONT_SIZE_KEY).toInt();
}

Notification UiConfiguration::musicalTextFontChanged() const
{
    return m_musicalTextFontChanged;
}

std::string UiConfiguration::defaultFontFamily() const
{
    if (QFontDatabase::hasFamily(DEFAULT_FONT_FAMILY)) {
        return DEFAULT_FONT_FAMILY.toStdString();
    }

    return QFontDatabase::systemFont(QFontDatabase::GeneralFont).family().toStdString();
}

int UiConfiguration::defaultFontSize() const
{
    return 13;
}

void UiConfiguration::resetFonts()
{
    settings()->setSharedValue(UI_FONT_FAMILY_KEY, settings()->defaultValue(UI_FONT_FAMILY_KEY));
    settings()->setSharedValue(UI_FONT_SIZE_KEY, settings()->defaultValue(UI_FONT_SIZE_KEY));
    settings()->setSharedValue(UI_ICONS_FONT_FAMILY_KEY, settings()->defaultValue(UI_ICONS_FONT_FAMILY_KEY));
    settings()->setSharedValue(UI_ICONS_SIZE_KEY, settings()->defaultValue(UI_ICONS_SIZE_KEY));
    settings()->setSharedValue(UI_TOOLBAR_ICONS_SIZE_KEY, settings()->defaultValue(UI_TOOLBAR_ICONS_SIZE_KEY));
    settings()->setSharedValue(UI_MUSICAL_FONT_FAMILY_KEY, settings()->defaultValue(UI_MUSICAL_FONT_FAMILY_KEY));
    settings()->setSharedValue(UI_MUSICAL_FONT_SIZE_KEY, settings()->defaultValue(UI_MUSICAL_FONT_SIZE_KEY));
}

void UiConfiguration::setCustomPhysicalDotsPerInch(std::optional<double> dpi)
{
    m_customDPI = dpi;
}

std::optional<double> UiConfiguration::customPhysicalDotsPerInch() const
{
    return m_customDPI;
}

bool UiConfiguration::isGlobalMenuAvailable() const
{
    return platformTheme()->isGlobalMenuAvailable();
}

bool UiConfiguration::isSystemDragSupported() const
{
#ifdef MUSE_MODULE_UI_SYSTEMDRAG_SUPPORTED
    return true;
#else
    return false;
#endif
}

void UiConfiguration::applyPlatformStyle(QWindow* window)
{
    platformTheme()->applyPlatformStyleOnWindowForTheme(window, currentThemeCodeKey());
}

int UiConfiguration::flickableMaxVelocity() const
{
    return FLICKABLE_MAX_VELOCITY;
}

int UiConfiguration::tooltipDelay() const
{
    return TOOLTIP_DELAY;
}

std::vector<QColor> UiConfiguration::colorDialogCustomColors() const
{
    const ValList colorVals = settings()->value(UI_CUSTOM_COLORS_KEY).toList();

    std::vector<QColor> customColors;
    customColors.reserve(colorVals.size());
    for (const auto& colorVal : colorVals) {
        customColors.push_back(colorVal.toQColor());
    }

    return customColors;
}

void UiConfiguration::setColorDialogCustomColors(const std::vector<QColor>& customColors)
{
    ValList colorVals;
    colorVals.reserve(customColors.size());
    for (const auto& color: customColors) {
        colorVals.emplace_back(color);
    }

    settings()->setLocalValue(UI_CUSTOM_COLORS_KEY, Val(colorVals));
}

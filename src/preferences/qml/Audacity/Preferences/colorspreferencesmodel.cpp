/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "colorspreferencesmodel.h"

#include <QColor>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

#include "framework/global/settings.h"
#include "framework/global/translation.h"

#include "log.h"

using namespace au::appshell;
using namespace muse;

static const Settings::Key OVERRIDES_KEY("ui", "ui/theme/overrides");
static const QString GROUPS_PATH(":/configs/theme_groups.json");

//! NOTE Keys of the .cfg file that describe the file and not the look of the program
static const QSet<QString> SERVICE_KEYS { "codeKey", "title", "code_key", "description" };

static std::vector<std::string> fileFilter()
{
    return { muse::trc("preferences", "Colors") + " (*.json)" };
}

static QString titleFromKey(const QString& key)
{
    QString title = key;
    title.replace("_color", "").replace('_', ' ');
    if (!title.isEmpty()) {
        title[0] = title[0].toUpper();
    }
    return title.simplified();
}

static QString colorToText(const QColor& color)
{
    QString text = color.name(QColor::HexRgb).toUpper();
    if (color.alpha() != 255) {
        text += QString("%1").arg(color.alpha(), 2, 16, QChar('0')).toUpper();
    }
    return text;
}

static QColor colorFromText(QString text)
{
    text = text.trimmed();
    if (!text.startsWith('#') && QColor::fromString(text).isValid()) {
        return QColor::fromString(text);
    }

    if (!text.startsWith('#')) {
        text.prepend('#');
    }

    if (text.size() == 9) {
        //! NOTE #RRGGBBAA, QColor would read it as #AARRGGBB
        QColor color = QColor::fromString(text.left(7));
        bool ok = false;
        const int alpha = text.mid(7).toInt(&ok, 16);
        if (!color.isValid() || !ok) {
            return QColor();
        }
        color.setAlpha(alpha);
        return color;
    }

    return text.size() == 4 || text.size() == 7 ? QColor::fromString(text) : QColor();
}

ColorsPreferencesModel::ColorsPreferencesModel(QObject* parent)
    : RowsListModel(parent), muse::Contextable(muse::iocCtxForQmlObject(this))
{
}

void ColorsPreferencesModel::load()
{
    loadGroups();
    updateRows();

    uiConfiguration()->currentThemeChanged().onNotify(this, [this]() {
        //! NOTE Rebuild only when the rows change, so that the list doesn't jump while a color is being picked
        if (m_onlyModified) {
            updateRows();
        } else {
            emit dataChanged(index(0), index(rowCount() - 1));
        }
        emit valuesChanged();
    }, async::Asyncable::Mode::SetReplace);

    emit valuesChanged();
}

void ColorsPreferencesModel::loadGroups()
{
    m_groups.clear();
    QSet<QString> grouped;

    QFile file(GROUPS_PATH);
    if (file.open(QIODevice::ReadOnly)) {
        for (const QJsonValue& groupVal : QJsonDocument::fromJson(file.readAll()).array()) {
            const QJsonObject obj = groupVal.toObject();
            Group group;
            group.title = obj.value("title").toString();
            for (const QJsonValue& key : obj.value("keys").toArray()) {
                group.keys << key.toString();
                grouped << key.toString();
            }
            m_groups << group;
        }
    } else {
        LOGE() << "Couldn't read " << GROUPS_PATH;
    }

    Group others;
    others.title = muse::qtrc("preferences", "Other");
    const QVariantMap& extra = uiConfiguration()->currentTheme().extra;
    for (auto it = extra.begin(); it != extra.end(); ++it) {
        if (!grouped.contains(it.key()) && !SERVICE_KEYS.contains(it.key())) {
            others.keys << it.key();
        }
    }
    if (!others.keys.isEmpty()) {
        m_groups << others;
    }
}

void ColorsPreferencesModel::updateRows()
{
    QList<Row> visibleRows;

    const QStringList words = m_searchText.toLower().split(' ', Qt::SkipEmptyParts);
    const QVariantMap& extra = uiConfiguration()->currentTheme().extra;

    for (const Group& group : m_groups) {
        QList<Row> rows;
        for (const QString& key : group.keys) {
            if (!extra.contains(key)) {
                continue;
            }
            if (m_onlyModified && !uiConfiguration()->isThemeValueModified(key)) {
                continue;
            }
            const Row row { key, titleFromKey(key), false };
            const QString haystack = (group.title + ' ' + row.title + ' ' + key + ' ' + value(key).toString()).toLower();
            const bool matches = std::all_of(words.begin(), words.end(), [&haystack](const QString& w) { return haystack.contains(w); });
            if (matches) {
                rows << row;
            }
        }
        if (!rows.isEmpty()) {
            visibleRows << Row { QString(), group.title, true } << rows;
        }
    }

    replaceRows(m_rows, visibleRows, [](const Row& a, const Row& b) { return a.key == b.key && a.title == b.title; });
}

QVariant ColorsPreferencesModel::value(const QString& key) const
{
    return uiConfiguration()->currentTheme().extra.value(key);
}

QVariant ColorsPreferencesModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) {
        return QVariant();
    }

    const Row& row = m_rows.at(index.row());
    switch (role) {
    case KeyRole: return row.key;
    case TitleRole: return row.title;
    case IsSectionRole: return row.isSection;
    case IsModifiedRole: return !row.isSection && uiConfiguration()->isThemeValueModified(row.key);
    }

    if (row.isSection) {
        switch (role) {
        case IsColorRole: return false;
        case ColorRole: return QColor(Qt::transparent);
        case TextRole: return QString();
        }
        return QVariant();
    }

    const QVariant value = this->value(row.key);
    const QColor color = value.typeId() == QMetaType::QColor ? value.value<QColor>() : QColor();
    switch (role) {
    case IsColorRole: return color.isValid();
    case ColorRole: return color.isValid() ? color : QColor(Qt::transparent);
    case TextRole: return color.isValid() ? colorToText(color) : value.toString();
    }

    return QVariant();
}

int ColorsPreferencesModel::rowCount(const QModelIndex&) const
{
    return static_cast<int>(m_rows.size());
}

QHash<int, QByteArray> ColorsPreferencesModel::roleNames() const
{
    return {
        { KeyRole, "keyRole" },
        { TitleRole, "titleRole" },
        { IsSectionRole, "isSectionRole" },
        { IsColorRole, "isColorRole" },
        { ColorRole, "colorRole" },
        { TextRole, "textRole" },
        { IsModifiedRole, "isModifiedRole" },
    };
}

QString ColorsPreferencesModel::searchText() const
{
    return m_searchText;
}

void ColorsPreferencesModel::setSearchText(const QString& text)
{
    if (m_searchText == text) {
        return;
    }
    m_searchText = text;
    updateRows();
    emit searchTextChanged();
}

bool ColorsPreferencesModel::onlyModified() const
{
    return m_onlyModified;
}

void ColorsPreferencesModel::setOnlyModified(bool only)
{
    if (m_onlyModified == only) {
        return;
    }
    m_onlyModified = only;
    updateRows();
    emit onlyModifiedChanged();
}

bool ColorsPreferencesModel::isAnyModified() const
{
    for (const Group& group : m_groups) {
        for (const QString& key : group.keys) {
            if (uiConfiguration()->isThemeValueModified(key)) {
                return true;
            }
        }
    }
    return false;
}

QVariant ColorsPreferencesModel::valueFromText(const QString& key, const QString& text) const
{
    if (value(key).typeId() == QMetaType::QColor) {
        const QColor color = colorFromText(text);
        return color.isValid() ? QVariant(color) : QVariant();
    }

    bool ok = false;
    const double number = QString(text).replace(',', '.').toDouble(&ok);
    return ok ? QVariant(number) : QVariant();
}

bool ColorsPreferencesModel::setValue(const QString& key, const QString& text)
{
    const QVariant value = valueFromText(key, text);
    if (!value.isValid()) {
        return false;
    }
    uiConfiguration()->setThemeValue(key, value);
    return true;
}

void ColorsPreferencesModel::resetValue(const QString& key)
{
    uiConfiguration()->resetThemeValue(key);
}

void ColorsPreferencesModel::resetAll()
{
    uiConfiguration()->resetThemes();
}

void ColorsPreferencesModel::exportToFile()
{
    interactive()->selectSavingFile(muse::trc("preferences", "Export colors"),
                                    globalConfiguration()->homePath() + "/mixo-colors.json", fileFilter())
    .onResolve(this, [this](const io::path_t& path) {
        if (path.empty()) {
            return;
        }
        //! NOTE All the values, not just the changed ones, so that the file is a complete theme to play with
        QJsonObject theme;
        for (const Group& group : m_groups) {
            for (const QString& key : group.keys) {
                const QVariant v = value(key);
                if (!v.isValid()) {
                    continue;
                }
                const QColor color = v.typeId() == QMetaType::QColor ? v.value<QColor>() : QColor();
                theme.insert(key, color.isValid() ? QJsonValue(colorToText(color)) : QJsonValue::fromVariant(v));
            }
        }
        const Ret ret = fileSystem()->writeFile(path, ByteArray::fromQByteArray(QJsonDocument(theme).toJson()));
        if (!ret) {
            interactive()->error(muse::trc("preferences", "The colors could not be exported"), ret.toString());
        }
    });
}

void ColorsPreferencesModel::importFromFile()
{
    interactive()->selectOpeningFile(muse::trc("preferences", "Import colors"), globalConfiguration()->homePath(), fileFilter())
    .onResolve(this, [this](const io::path_t& path) {
        if (path.empty()) {
            return;
        }
        ByteArray data;
        const Ret ret = fileSystem()->readFile(path, data);
        const QJsonObject theme = QJsonDocument::fromJson(data.toQByteArray()).object();
        if (!ret || theme.isEmpty()) {
            interactive()->error(muse::trc("preferences", "The colors could not be imported"),
                                 muse::trc("preferences", "This is not a file with colors."));
            return;
        }
        const QVariantMap extra = uiConfiguration()->currentTheme().extra;
        QVariantMap values;
        for (auto it = theme.begin(); it != theme.end(); ++it) {
            const QVariant value = extra.contains(it.key()) ? valueFromText(it.key(), it.value().toVariant().toString()) : QVariant();
            if (value.isValid()) {
                values.insert(it.key(), value);
            }
        }
        uiConfiguration()->setThemeValues(values);
    });
}

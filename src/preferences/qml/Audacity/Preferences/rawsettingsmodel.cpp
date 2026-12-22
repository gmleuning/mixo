/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "rawsettingsmodel.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUrl>

#include "framework/global/settings.h"
#include "framework/global/translation.h"

#include "advancedpreferencesmodel.h"

#include "log.h"

using namespace au::appshell;
using namespace muse;

static const QString FORMAT("mixo-settings");
static const QString VALUES("values");
static const QString SHORTCUTS("shortcuts");
static const QString FILES("interface files");

//! NOTE Values that hold JSON themselves are written as JSON and not as a string in a string
static const QString JSON_KEYS_PREFIX("ui/customization/");
static const QString THEME_OVERRIDES_KEY("ui/theme/overrides");

static bool isJsonKey(const QString& key)
{
    return key == THEME_OVERRIDES_KEY || (key.startsWith(JSON_KEYS_PREFIX) && !key.endsWith("Open"));
}

static std::vector<std::string> fileFilter()
{
    return { muse::trc("preferences", "Settings") + " (*.json)" };
}

RawSettingsModel::RawSettingsModel(QObject* parent)
    : QObject(parent), muse::Contextable(muse::iocCtxForQmlObject(this))
{
}

io::path_t RawSettingsModel::temporaryFile() const
{
    return globalConfiguration()->userAppDataPath() + "/shortcuts-exchange.json";
}

QJsonObject RawSettingsModel::shortcuts() const
{
    const io::path_t path = temporaryFile();
    ByteArray data;
    if (!shortcutsRegister()->exportToFile(path) || !fileSystem()->readFile(path, data)) {
        LOGE() << "Couldn't export the shortcuts";
    }
    fileSystem()->remove(path);

    const QJsonDocument doc = QJsonDocument::fromJson(data.toQByteArray());
    return doc.isArray() ? QJsonObject { { "list", doc.array() } } : doc.object();
}

Ret RawSettingsModel::setShortcuts(const QJsonObject& shortcuts)
{
    const io::path_t path = temporaryFile();
    const QJsonDocument doc = shortcuts.size() == 1 && shortcuts.contains("list")
                              ? QJsonDocument(shortcuts.value("list").toArray()) : QJsonDocument(shortcuts);

    Ret ret = fileSystem()->writeFile(path, ByteArray::fromQByteArray(doc.toJson()));
    if (ret) {
        ret = shortcutsRegister()->importFromFile(path);
    }
    fileSystem()->remove(path);
    return ret;
}

QString RawSettingsModel::text() const
{
    QJsonObject values;
    for (const auto& [key, item] : settings()->items()) {
        if (item.value.isNull() || (!item.defaultValue.isNull() && item.value == item.defaultValue)) {
            continue;
        }

        const QString name = QString::fromStdString(key.key);
        if (isJsonKey(name)) {
            const QJsonDocument doc = QJsonDocument::fromJson(QByteArray::fromStdString(item.value.toString()));
            values.insert(name, doc.isArray() ? QJsonValue(doc.array()) : QJsonValue(doc.object()));
            continue;
        }

        switch (item.value.type()) {
        case Val::Type::Bool:
        case Val::Type::Int:
        case Val::Type::Int64:
        case Val::Type::Double:
        case Val::Type::List:
        case Val::Type::Map:
            values.insert(name, QJsonValue::fromVariant(item.value.toQVariant()));
            break;
        default:
            values.insert(name, AdvancedPreferencesModel::toText(item.value));
        }
    }

    QJsonObject files;
    for (const QString& file : qmlOverrides()->files()) {
        if (qmlOverrides()->isOverridden(file)) {
            //! NOTE By lines, so that it can be read
            files.insert(file, QJsonArray::fromStringList(qmlOverrides()->text(file).split('\n')));
        }
    }

    const QJsonObject all {
        { "format", FORMAT },
        { VALUES, values },
        { SHORTCUTS, shortcuts() },
        { FILES, files },
    };
    return QString::fromUtf8(QJsonDocument(all).toJson(QJsonDocument::Indented));
}

QString RawSettingsModel::apply(const QString& text)
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(text.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError) {
        const qsizetype line = text.toUtf8().left(error.offset).count('\n') + 1;
        return muse::qtrc("preferences", "Line %1: %2").arg(line).arg(error.errorString());
    }

    const QJsonObject all = doc.object();
    if (all.value("format").toString() != FORMAT) {
        return muse::qtrc("preferences", "These are not settings of this program.");
    }

    QStringList mistakes;

    //! NOTE Read everything first, so that a mistake doesn't leave the settings half changed
    std::map<Settings::Key, Val> newValues;
    const Settings::Items items = settings()->items();
    const std::map<Settings::Key, Val::Type> missing = settings()->missing();
    const QJsonObject values = all.value(VALUES).toObject();
    for (auto it = values.begin(); it != values.end(); ++it) {
        const Settings::Key key(std::string(), it.key().toStdString());

        if (isJsonKey(it.key())) {
            const QJsonDocument json = it.value().isArray() ? QJsonDocument(it.value().toArray()) : QJsonDocument(it.value().toObject());
            newValues.emplace(key, Val(json.toJson(QJsonDocument::Compact).toStdString()));
            continue;
        }

        Val::Type type = Val::Type::Undefined;
        if (const auto item = items.find(key); item != items.end()) {
            type = item->second.defaultValue.isNull() ? item->second.value.type() : item->second.defaultValue.type();
        } else if (const auto unset = missing.find(key); unset != missing.end()) {
            type = unset->second;
        }

        QString valueText;
        if (it.value().isArray()) {
            valueText = QString::fromUtf8(QJsonDocument(it.value().toArray()).toJson(QJsonDocument::Compact));
        } else if (it.value().isObject()) {
            valueText = QString::fromUtf8(QJsonDocument(it.value().toObject()).toJson(QJsonDocument::Compact));
        } else {
            valueText = it.value().toVariant().toString();
        }

        bool ok = false;
        const Val value = AdvancedPreferencesModel::fromText(valueText, type, ok);
        if (ok) {
            newValues.emplace(key, value);
        } else {
            mistakes << muse::qtrc("preferences", "%1: “%2” is not a value for this setting").arg(it.key(), valueText);
        }
    }

    const QJsonObject files = all.value(FILES).toObject();
    const QStringList knownFiles = qmlOverrides()->files();
    QMap<QString, QString> newFiles;
    for (auto it = files.begin(); it != files.end(); ++it) {
        QStringList lines;
        for (const QJsonValue& line : it.value().toArray()) {
            lines << line.toString();
        }
        const QString fileText = lines.join('\n');
        if (!knownFiles.contains(it.key())) {
            mistakes << muse::qtrc("preferences", "%1: there is no such interface file").arg(it.key());
            continue;
        }
        const QString fileMistakes = qmlOverrides()->check(it.key(), fileText);
        if (!fileMistakes.isEmpty()) {
            mistakes << it.key() + ": " + fileMistakes;
        }
        newFiles.insert(it.key(), fileText);
    }

    if (!mistakes.isEmpty()) {
        return mistakes.join('\n');
    }

    //! NOTE What is not in the text gets its original value back: the text is the whole truth
    for (const auto& [key, item] : items) {
        if (!item.defaultValue.isNull() && item.value != item.defaultValue && newValues.find(key) == newValues.end()) {
            settings()->setSharedValue(key, item.defaultValue);
        }
    }
    for (const auto& [key, value] : newValues) {
        settings()->setSharedValue(key, value);
    }

    if (all.contains(SHORTCUTS)) {
        const Ret ret = setShortcuts(all.value(SHORTCUTS).toObject());
        if (!ret) {
            mistakes << muse::qtrc("preferences", "The shortcuts could not be read: %1").arg(QString::fromStdString(ret.toString()));
        }
    }

    for (const QString& file : knownFiles) {
        const Ret ret = newFiles.contains(file) ? qmlOverrides()->save(file, newFiles.value(file)) : qmlOverrides()->reset(file);
        if (!ret) {
            mistakes << file + ": " + QString::fromStdString(ret.toString());
        }
    }

    return mistakes.join('\n');
}

void RawSettingsModel::exportToFile()
{
    interactive()->selectSavingFile(muse::trc("preferences", "Export all settings"),
                                    globalConfiguration()->homePath() + "/mixo-settings.json", fileFilter())
    .onResolve(this, [this](const io::path_t& path) {
        if (path.empty()) {
            return;
        }
        const Ret ret = fileSystem()->writeFile(path, ByteArray::fromQByteArray(text().toUtf8()));
        if (!ret) {
            interactive()->error(muse::trc("preferences", "The settings could not be exported"), ret.toString());
        }
    });
}

void RawSettingsModel::importFromFile()
{
    interactive()->selectOpeningFile(muse::trc("preferences", "Import all settings"), globalConfiguration()->homePath(), fileFilter())
    .onResolve(this, [this](const io::path_t& path) {
        if (path.empty()) {
            return;
        }
        ByteArray data;
        const Ret ret = fileSystem()->readFile(path, data);
        emit imported(ret ? apply(QString::fromUtf8(data.toQByteArray())) : QString::fromStdString(ret.toString()));
    });
}

void RawSettingsModel::showFolder()
{
    platformInteractive()->openUrl(QUrl::fromLocalFile(globalConfiguration()->userAppDataPath().toQString()));
}

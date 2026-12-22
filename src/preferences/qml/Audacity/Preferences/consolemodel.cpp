/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "consolemodel.h"

#include <algorithm>

#include <QFile>
#include <QJSValue>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaProperty>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlExpression>

#include "framework/global/settings.h"

#include "advancedpreferencesmodel.h"

#include "log.h"

using namespace au::appshell;
using namespace muse;

//! NOTE Kept while the program runs, so that it is still there when the settings are opened again
QStringList ConsoleModel::s_history;

ConsoleModel::ConsoleModel(QObject* parent)
    : QObject(parent), muse::Contextable(muse::iocCtxForQmlObject(this)), m_historyIndex(static_cast<int>(s_history.size()))
{
}

QString ConsoleModel::toText(const QVariant& value)
{
    const QVariant plain = value.canConvert<QJSValue>() && value.typeId() == qMetaTypeId<QJSValue>()
                           ? value.value<QJSValue>().toVariant() : value;
    if (!plain.isValid()) {
        return "undefined";
    }
    if (plain.typeId() == QMetaType::QString) {
        return plain.toString();
    }
    if (plain.typeId() == QMetaType::QVariantMap || plain.typeId() == QMetaType::QVariantList) {
        const QJsonValue json = QJsonValue::fromVariant(plain);
        return QString::fromUtf8((json.isArray() ? QJsonDocument(json.toArray()) : QJsonDocument(json.toObject())).toJson()).trimmed();
    }
    if (QObject* object = plain.value<QObject*>()) {
        QStringList lines { object->metaObject()->className() };
        for (int i = 0; i < object->metaObject()->propertyCount(); ++i) {
            const QMetaProperty property = object->metaObject()->property(i);
            lines << QString("    %1: %2").arg(property.name(), property.read(object).toString());
        }
        return lines.join('\n');
    }
    return plain.toString();
}

void ConsoleModel::execute(const QString& code)
{
    const QString line = code.trimmed();
    if (line.isEmpty()) {
        return;
    }

    s_history.removeAll(line);
    s_history << line;
    m_historyIndex = static_cast<int>(s_history.size());

    emit output("> " + line);

    if (line.startsWith("command://")) {
        run(line);
        return;
    }

    QQmlEngine* engine = qmlEngine(this);
    IF_ASSERT_FAILED(engine) {
        return;
    }

    QQmlExpression expression(engine->rootContext(), this, line);
    bool isUndefined = false;
    const QVariant result = expression.evaluate(&isUndefined);
    if (expression.hasError()) {
        emit output(expression.error().description());
    } else if (!isUndefined) {
        emit output(toText(result));
    }
}

QString ConsoleModel::recall(int step)
{
    m_historyIndex = std::clamp(m_historyIndex + step, 0, static_cast<int>(s_history.size()));
    return s_history.value(m_historyIndex);
}

void ConsoleModel::run(const QString& command, const QVariantMap& params)
{
    rcommand::CommandQuery query(command.trimmed().toStdString());
    if (!commandsRegister()->commandInfo(query.uri()).isValid()) {
        emit output("There is no such command. Try: commands(\"play\")");
        return;
    }

    rcommand::Params all(query.params());
    for (auto it = params.begin(); it != params.end(); ++it) {
        all.set(it.key().toStdString(), Val::fromQVariant(it.value()));
    }

    dispatcher()->dispatch(query.uri(), all).onResolve(this, [this](const rcommand::Response& response) {
        emit output(response.ret ? QString("done") : QString::fromStdString(response.ret.toString()));
    });
}

QString ConsoleModel::commands(const QString& filter)
{
    QStringList lines;
    for (const rcommand::CommandInfo& info : commandsRegister()->commandInfoList()) {
        const QString name = QString::fromStdString(info.command.toString());
        const QString title = info.title.qTranslatedWithoutMnemonic();
        if (name.contains(filter, Qt::CaseInsensitive) || title.contains(filter, Qt::CaseInsensitive)) {
            lines << name.leftJustified(56) + title;
        }
    }
    lines.sort();
    return lines.join('\n');
}

QString ConsoleModel::settings(const QString& filter)
{
    QStringList lines;
    for (const auto& [key, item] : muse::settings()->items()) {
        const QString name = QString::fromStdString(key.key);
        if (name.contains(filter, Qt::CaseInsensitive)) {
            lines << name.leftJustified(56) + AdvancedPreferencesModel::toText(item.value);
        }
    }
    return lines.join('\n');
}

QVariant ConsoleModel::get(const QString& key)
{
    return muse::settings()->value(Settings::Key(std::string(), key.toStdString())).toQVariant();
}

void ConsoleModel::set(const QString& key, const QVariant& value)
{
    const Settings::Key settingsKey(std::string(), key.toStdString());
    const Settings::Items& items = muse::settings()->items();
    const auto it = items.find(settingsKey);
    const Val::Type type = it != items.end() ? it->second.value.type() : Val::Type::Undefined;

    bool ok = false;
    const Val newValue = AdvancedPreferencesModel::fromText(toText(value), type, ok);
    if (!ok) {
        emit output("This value doesn't fit the setting");
        return;
    }
    muse::settings()->setSharedValue(settingsKey, newValue);
}

QString ConsoleModel::menus()
{
    return customization()->modelsAsText();
}

QString ConsoleModel::read(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        emit output(file.errorString());
        return QString();
    }
    return QString::fromUtf8(file.readAll());
}

void ConsoleModel::write(const QString& path, const QString& text)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(text.toUtf8()) < 0) {
        emit output(file.errorString());
    }
}

QString ConsoleModel::help()
{
    return QStringList {
        "JavaScript, in the engine that runs the interface. For example:",
        "    commands(\"track\")                             the commands with this text in their name or title",
        "    run(\"command://trackedit/new-mono-track\")     run a command",
        "    run(\"command://dock/toggle\", {dock_name: \"historyPanel\"})",
        "    settings(\"theme\")                             the settings with this text in their name",
        "    get(\"ui/theme/fontSize\")                      read a setting",
        "    set(\"ui/theme/fontSize\", 15)                  change a setting, until Cancel or OK",
        "    ui.theme.accentColor                          anything that the interface files can use",
        "    menus()                                       all menus and toolbars",
        "    write(\"/tmp/commands.txt\", commands())        write a text file; read(\"…\") reads one",
        "    print(...)",
        "A command by itself runs too: command://playback/toggle-play-pause",
        "The arrow keys bring back earlier lines.",
    }.join('\n');
}

void ConsoleModel::print(const QVariant& value)
{
    emit output(toText(value));
}

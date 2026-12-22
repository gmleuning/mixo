/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include <QObject>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include "framework/global/async/asyncable.h"
#include "framework/global/modularity/ioc.h"
#include "framework/rcommand/icommanddispatcher.h"
#include "framework/rcommand/icommandsregister.h"
#include "framework/ui/iuicustomization.h"

namespace au::appshell {
//! NOTE A console: JavaScript in the engine that runs the interface.
//! It sees what the interface files see (`ui`, `api`), and the functions below.
class ConsoleModel : public QObject, public muse::Contextable, public muse::async::Asyncable
{
    Q_OBJECT
    QML_ELEMENT

    muse::GlobalInject<muse::rcommand::ICommandsRegister> commandsRegister;
    muse::GlobalInject<muse::ui::IUiCustomization> customization;
    muse::ContextInject<muse::rcommand::ICommandDispatcher> dispatcher { this };

public:
    explicit ConsoleModel(QObject* parent = nullptr);

    //! A line of JavaScript, or a plain command: "command://playback/stop"
    Q_INVOKABLE void execute(const QString& code);

    //! The lines entered before: step is -1 for the one before, 1 for the one after
    Q_INVOKABLE QString recall(int step);

    // What the console can do. The names are what the user types

    //! run("command://trackedit/new-mono-track"), run("command://dock/toggle", { dock_name: "historyPanel" })
    Q_INVOKABLE void run(const QString& command, const QVariantMap& params = {});
    //! The commands with this text in their name or title
    Q_INVOKABLE QString commands(const QString& filter = QString());
    //! The settings with this text in their name, with their values
    Q_INVOKABLE QString settings(const QString& filter = QString());
    Q_INVOKABLE QVariant get(const QString& key);
    Q_INVOKABLE void set(const QString& key, const QVariant& value);
    //! Everything that is in the menus and toolbars of the program, as text
    Q_INVOKABLE QString menus();
    //! Read and write a text file
    Q_INVOKABLE QString read(const QString& path);
    Q_INVOKABLE void write(const QString& path, const QString& text);
    Q_INVOKABLE QString help();
    Q_INVOKABLE void print(const QVariant& value);

signals:
    void output(const QString& text);

private:
    static QString toText(const QVariant& value);

    static QStringList s_history;
    int m_historyIndex = 0;
};
}

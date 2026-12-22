/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include "framework/global/async/asyncable.h"
#include "framework/global/iglobalconfiguration.h"
#include "framework/global/io/ifilesystem.h"
#include "framework/global/modularity/ioc.h"
#include "framework/interactive/iinteractive.h"
#include "framework/interactive/iplatforminteractive.h"
#include "framework/shortcuts_v2/icommandshortcutsregister.h"
#include "framework/ui/iqmloverrides.h"
#include "framework/ui/iuicustomization.h"

namespace au::appshell {
//! NOTE The settings as text: every value that is not the original one, the shortcuts, the menus, the archive
//! and the changed interface files, in one JSON document. It can be edited, kept, and brought to another computer.
class RawSettingsModel : public QObject, public muse::Contextable, public muse::async::Asyncable
{
    Q_OBJECT
    QML_ELEMENT

    muse::GlobalInject<muse::IGlobalConfiguration> globalConfiguration;
    muse::GlobalInject<muse::io::IFileSystem> fileSystem;
    muse::GlobalInject<muse::shortcuts::ICommandShortcutsRegister> shortcutsRegister;
    muse::GlobalInject<muse::ui::IQmlOverrides> qmlOverrides;
    muse::GlobalInject<muse::IPlatformInteractive> platformInteractive;
    muse::ContextInject<muse::IInteractive> interactive { this };

public:
    explicit RawSettingsModel(QObject* parent = nullptr);

    //! Everything
    Q_INVOKABLE QString text() const;

    //! Returns what is wrong, or nothing if all of it was applied
    Q_INVOKABLE QString apply(const QString& text);

    Q_INVOKABLE void exportToFile();
    Q_INVOKABLE void importFromFile();

    Q_INVOKABLE void showFolder();

signals:
    void imported(const QString& mistakes);

private:
    QJsonObject shortcuts() const;
    muse::Ret setShortcuts(const QJsonObject& shortcuts);
    muse::io::path_t temporaryFile() const;
};
}

/*
* Audacity: A Digital Audio Editor
*/
#pragma once

#include <QObject>
#include <QtQml/qqmlregistration.h>

#include "framework/global/modularity/ioc.h"
#include "iappshellconfiguration.h"
#include "framework/global/iglobalconfiguration.h"
#include "framework/global/iapplication.h"
#include "framework/global/io/ifilesystem.h"

namespace au::appshell {
class AboutModel : public QObject, public muse::Contextable
{
    Q_OBJECT
    QML_ELEMENT

    muse::GlobalInject<IAppShellConfiguration> configuration;
    muse::GlobalInject<muse::IGlobalConfiguration> globalConfiguration;
    muse::GlobalInject<muse::IApplication> application;
    muse::GlobalInject<muse::io::IFileSystem> fileSystem;

public:
    explicit AboutModel(QObject* parent = nullptr);

    Q_INVOKABLE QString appVersion() const;
    Q_INVOKABLE QString licenceNotice() const;
    Q_INVOKABLE QVariantList creditList() const;
    Q_INVOKABLE QString gplText() const;

    Q_INVOKABLE void copyRevisionToClipboard() const;

    Q_INVOKABLE void toggleDevMode();
};
}

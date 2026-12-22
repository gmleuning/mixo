/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include <memory>

#include <QHash>
#include <QQmlAbstractUrlInterceptor>

#include "../iqmloverrides.h"

#include "global/iglobalconfiguration.h"
#include "global/modularity/ioc.h"

namespace muse::ui {
class QmlOverrides : public IQmlOverrides
{
public:
    GlobalInject<IGlobalConfiguration> globalConfiguration;

    void init();

    io::path_t folder() const override;

    QStringList files() const override;
    QString builtInText(const QString& file) const override;
    QString text(const QString& file) const override;
    bool isOverridden(const QString& file) const override;
    Ret save(const QString& file, const QString& text) override;
    Ret reset(const QString& file) override;
    Ret resetAll() override;
    QString check(const QString& file, const QString& text) const override;

    bool isSuspended() const override;
    void suspend() override;

    void install(QQmlEngine* engine) override;
    bool giveUp(QQmlEngine* engine, const QString& error) override;
    QString startupError() const override;
    void confirmStartup() override;

private:
    //! NOTE Called from the engine's loader thread too, so it never changes after it is made
    class Interceptor : public QQmlAbstractUrlInterceptor
    {
    public:
        Interceptor(const QString& folder, const QStringList& files);
        QUrl intercept(const QUrl& path, DataType type) override;
        QString folderUrl() const { return m_folderUrl; }

    private:
        QString m_folderUrl;
        QHash<QString /*url*/, QUrl> m_toOverride;
    };

    QString filePath(const QString& file) const;
    QString markerPath() const;
    QStringList overriddenFiles() const;
    QString prepareFilesInUse(const QStringList& overridden) const;

    bool m_isSuspended = false;
    QString m_startupError;
    std::unique_ptr<Interceptor> m_interceptor;
};
}

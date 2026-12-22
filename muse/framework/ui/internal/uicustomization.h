/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include <map>

#include <QJsonObject>
#include <QMap>
#include <QObject>
#include <QSet>

#include "async/asyncable.h"

#include "../iuicustomization.h"

namespace muse::ui {
//! NOTE QML reads the archive through `ui.customization`: bind to `hiddenKeys`
class UiCustomization : public QObject, public IUiCustomization, public async::Asyncable
{
    Q_OBJECT

    Q_PROPERTY(bool isArchiveOpen READ isArchiveOpen WRITE setIsArchiveOpen NOTIFY archiveStateChanged)
    Q_PROPERTY(bool isPicking READ isPicking WRITE setIsPicking NOTIFY archiveStateChanged)
    Q_PROPERTY(QStringList hiddenKeys READ hiddenKeys NOTIFY archiveStateChanged)

public:
    explicit UiCustomization(QObject* parent = nullptr);

    void init();

    QStringList arrange(const QString& menuKey, const QStringList& sourceIds) const override;
    QStringList layout(const QString& menuKey, const QStringList& sourceIds) const override;
    bool isLayoutModified(const QString& menuKey) const override;
    void setLayout(const QString& menuKey, const QStringList& layout, const QStringList& sourceIds) override;
    void resetLayout(const QString& menuKey) override;

    QString title(const QString& modelId, const QString& itemId) const override;
    void setTitle(const QString& modelId, const QString& itemId, const QString& title) override;

    QString addCustomMenu(const QString& title) override;
    QString customMenuTitle(const QString& menuId) const override;

    bool isModelModified(const QString& modelId) const override;
    void resetModel(const QString& modelId) override;
    void resetMenus() override;

    QString menusAsText() const override;
    Ret setMenusFromText(const QString& text) override;

    async::Notification menusChanged() const override;

    void registerModel(const QString& modelId, const QList<MenuNode>& items, bool isToolBar) override;
    QStringList modelIds() const override;
    bool isToolBar(const QString& modelId) const override;
    QList<MenuNode> modelItems(const QString& modelId) const override;
    QString modelsAsText() const override;

    bool isArchiveOpen() const override;
    void setIsArchiveOpen(bool open) override;

    QStringList archivedKeys() const override;
    void setArchivedKeys(const QStringList& keys) override;
    Q_INVOKABLE bool isArchived(const QString& key) const override;
    Q_INVOKABLE void setIsArchived(const QString& key, bool archived) override;
    Q_INVOKABLE bool canBeArchived(const QString& key) const override;
    Q_INVOKABLE bool isHidden(const QString& key) const override;
    QStringList hiddenKeys() const;

    bool isPicking() const override;
    void setIsPicking(bool picking) override;

    async::Notification archiveChanged() const override;

signals:
    void archiveStateChanged();

private:
    struct Model
    {
        QList<MenuNode> items;
        bool isToolBar = false;
    };

    void readMenus();
    void readArchive();
    void saveMenus();
    void loadShippedModels();

    static QString modelIdOf(const QString& menuKey);

    //! By menu key
    QMap<QString, QStringList> m_layouts;
    QMap<QString, QStringList> m_removed;
    //! By "<model id>/<item id>"
    QMap<QString, QString> m_titles;
    //! By menu id
    QMap<QString, QString> m_customMenus;

    QMap<QString, Model> m_models;

    QStringList m_archivedKeys;
    QSet<QString> m_archivedSet;
    bool m_isArchiveOpen = false;
    bool m_isPicking = false;

    async::Notification m_menusChanged;
    async::Notification m_archiveChanged;
};
}

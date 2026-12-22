/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include "framework/global/async/asyncable.h"
#include "framework/global/modularity/ioc.h"
#include "framework/rcommand/icommandsregister.h"
#include "framework/ui/iuicustomization.h"

namespace au::appshell {
//! NOTE What can be put into the archive: whole aspects of the program (see configs/archive_aspects.json),
//! panels, settings pages, and every single menu, command and button.
class ArchivePreferencesModel : public QAbstractListModel, public muse::async::Asyncable
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(bool isArchiveOpen READ isArchiveOpen WRITE setIsArchiveOpen NOTIFY archiveChanged)
    Q_PROPERTY(int archivedCount READ archivedCount NOTIFY archiveChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(bool onlyArchived READ onlyArchived WRITE setOnlyArchived NOTIFY onlyArchivedChanged)

    muse::GlobalInject<muse::ui::IUiCustomization> customization;
    muse::GlobalInject<muse::rcommand::ICommandsRegister> commandsRegister;

public:
    explicit ArchivePreferencesModel(QObject* parent = nullptr);

    QVariant data(const QModelIndex& index, int role) const override;
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool isArchiveOpen() const;
    void setIsArchiveOpen(bool open);
    int archivedCount() const;
    QString searchText() const;
    void setSearchText(const QString& text);
    bool onlyArchived() const;
    void setOnlyArchived(bool only);

    Q_INVOKABLE void load();
    Q_INVOKABLE void toggle(int row);
    //! Start archiving by clicking in the main window
    Q_INVOKABLE void startPicking();
    //! Take everything out of the archive
    Q_INVOKABLE void emptyArchive();

signals:
    void archiveChanged();
    void searchTextChanged();
    void onlyArchivedChanged();

private:
    enum Roles {
        TitleRole = Qt::UserRole + 1,
        DescriptionRole,
        IsSectionRole,
        IsArchivedRole,
        IsPartlyArchivedRole
    };

    struct Row
    {
        QString title;
        QString description;
        //! One key, or all the keys of an aspect. A section has none
        QStringList keys;
    };

    struct Section
    {
        QString title;
        QList<Row> rows;
    };

    void loadSections();
    Section aspects(const QStringList& allKeys) const;
    Section panels() const;
    Section settingsPages() const;
    Section menuItems() const;
    void updateRows();
    int archivedCount(const Row& row) const;

    QList<Section> m_sections;
    QList<Row> m_rows;
    QString m_searchText;
    bool m_onlyArchived = false;
};
}

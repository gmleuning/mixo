/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include "framework/global/async/asyncable.h"
#include "framework/global/modularity/ioc.h"
#include "framework/global/iglobalconfiguration.h"
#include "framework/global/io/ifilesystem.h"
#include "framework/interactive/iinteractive.h"
#include "framework/ui/iuiconfiguration.h"

namespace au::appshell {
//! NOTE Every value of the current theme's .cfg file. A key that is added there shows up here by itself.
class ColorsPreferencesModel : public QAbstractListModel, public muse::Contextable, public muse::async::Asyncable
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(bool onlyModified READ onlyModified WRITE setOnlyModified NOTIFY onlyModifiedChanged)
    Q_PROPERTY(bool isAnyModified READ isAnyModified NOTIFY valuesChanged)

    muse::GlobalInject<muse::ui::IUiConfiguration> uiConfiguration;
    muse::GlobalInject<muse::IGlobalConfiguration> globalConfiguration;
    muse::GlobalInject<muse::io::IFileSystem> fileSystem;
    muse::ContextInject<muse::IInteractive> interactive { this };

public:
    explicit ColorsPreferencesModel(QObject* parent = nullptr);

    QVariant data(const QModelIndex& index, int role) const override;
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString searchText() const;
    void setSearchText(const QString& text);
    bool onlyModified() const;
    void setOnlyModified(bool only);
    bool isAnyModified() const;

    Q_INVOKABLE void load();

    //! NOTE Takes "#RRGGBB", "#RRGGBBAA", a colour name, or a number for the values that are not colours.
    //! Returns false, and changes nothing, if the text means nothing.
    Q_INVOKABLE bool setValue(const QString& key, const QString& text);
    Q_INVOKABLE void resetValue(const QString& key);
    Q_INVOKABLE void resetAll();

    Q_INVOKABLE void exportToFile();
    Q_INVOKABLE void importFromFile();

signals:
    void searchTextChanged();
    void onlyModifiedChanged();
    void valuesChanged();

private:
    enum Roles {
        KeyRole = Qt::UserRole + 1,
        TitleRole,
        IsSectionRole,
        IsColorRole,
        ColorRole,
        TextRole,
        IsModifiedRole
    };

    struct Row
    {
        QString key;
        QString title;
        bool isSection = false;
    };

    struct Group
    {
        QString title;
        QStringList keys;
    };

    void loadGroups();
    void updateRows();
    QVariant value(const QString& key) const;
    QVariant valueFromText(const QString& key, const QString& text) const;

    QList<Group> m_groups;
    QList<Row> m_rows;
    QString m_searchText;
    bool m_onlyModified = false;
};
}

/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include "framework/global/modularity/ioc.h"
#include "framework/rcommand/icommandsregister.h"

namespace au::appshell {
//! NOTE All commands of the program, to choose one from
class CommandListModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)

    muse::GlobalInject<muse::rcommand::ICommandsRegister> commandsRegister;

public:
    explicit CommandListModel(QObject* parent = nullptr);

    QVariant data(const QModelIndex& index, int role) const override;
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString searchText() const;
    void setSearchText(const QString& text);

    Q_INVOKABLE void load();

    //! NOTE A command can also be typed, with parameters: "command://dock/toggle?dock_name=historyPanel"
    Q_INVOKABLE bool isCommand(const QString& text) const;
    Q_INVOKABLE QString firstCommand() const;

signals:
    void searchTextChanged();

private:
    enum Roles {
        CommandRole = Qt::UserRole + 1,
        TitleRole,
        IconRole
    };

    struct Row
    {
        QString command;
        QString title;
        int icon = 0;
    };

    void updateRows();

    QList<Row> m_all;
    QList<Row> m_rows;
    QString m_searchText;
};
}

/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include "framework/global/modularity/ioc.h"
#include "framework/ui/iqmloverrides.h"

namespace au::appshell {
//! NOTE The QML files that the interface is made of, with an editor. See IQmlOverrides
class InterfaceSourceModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(bool onlyChanged READ onlyChanged WRITE setOnlyChanged NOTIFY onlyChangedChanged)
    Q_PROPERTY(QString currentFile READ currentFile NOTIFY currentFileChanged)
    Q_PROPERTY(bool isCurrentChanged READ isCurrentChanged NOTIFY currentFileChanged)
    Q_PROPERTY(bool isRestartNeeded READ isRestartNeeded NOTIFY currentFileChanged)
    Q_PROPERTY(bool isSuspended READ isSuspended CONSTANT)
    //! "file:line:column: what", or a sentence
    Q_PROPERTY(QString startupError READ startupError CONSTANT)
    Q_PROPERTY(QString folder READ folder CONSTANT)

    muse::GlobalInject<muse::ui::IQmlOverrides> overrides;

public:
    explicit InterfaceSourceModel(QObject* parent = nullptr);

    QVariant data(const QModelIndex& index, int role) const override;
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString searchText() const;
    void setSearchText(const QString& text);
    bool onlyChanged() const;
    void setOnlyChanged(bool only);
    QString currentFile() const;
    bool isCurrentChanged() const;
    bool isRestartNeeded() const;
    bool isSuspended() const;
    QString startupError() const;
    QString folder() const;

    Q_INVOKABLE void load();
    Q_INVOKABLE void open(int row);
    //! Opens the file named in the startup error, and returns the line of the mistake, or 0
    Q_INVOKABLE int openStartupError();
    Q_INVOKABLE QString currentText() const;

    //! Returns what is wrong, or nothing if the text was saved
    Q_INVOKABLE QString save(const QString& text);
    Q_INVOKABLE QString resetCurrent();
    Q_INVOKABLE QString resetAll();

signals:
    void searchTextChanged();
    void onlyChangedChanged();
    void currentFileChanged();

private:
    enum Roles {
        FileRole = Qt::UserRole + 1,
        NameRole,
        FolderRole,
        IsChangedRole
    };

    void updateRows();

    //! file -> its text in small letters, for the search
    QHash<QString, QString> m_searchable;
    QStringList m_files;
    QStringList m_rows;
    QString m_searchText;
    QString m_currentFile;
    bool m_onlyChanged = false;
    bool m_isRestartNeeded = false;
};
}

/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include <QtQml/qqmlregistration.h>

#include "framework/global/settings.h"

#include "rowslistmodel.h"

namespace au::appshell {
//! NOTE Every value the program keeps, by its real name: also the ones that no settings page shows
class AdvancedPreferencesModel : public RowsListModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(bool onlyModified READ onlyModified WRITE setOnlyModified NOTIFY onlyModifiedChanged)
    Q_PROPERTY(QString filePath READ filePath CONSTANT)

public:
    explicit AdvancedPreferencesModel(QObject* parent = nullptr);

    QVariant data(const QModelIndex& index, int role) const override;
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString searchText() const;
    void setSearchText(const QString& text);
    bool onlyModified() const;
    void setOnlyModified(bool only);
    QString filePath() const;

    Q_INVOKABLE void load();

    //! Returns false, and changes nothing, if the text doesn't fit the type of the value
    Q_INVOKABLE bool setValue(int row, const QString& text);
    Q_INVOKABLE void resetValue(int row);

    //! For a value that the program doesn't know (yet). The type is taken from the text.
    //! Returns false, and changes nothing, if the value is known and the text doesn't fit its type
    Q_INVOKABLE bool addValue(const QString& key, const QString& text);

    //! -1 if it isn't in the list
    Q_INVOKABLE int rowOf(const QString& key) const;

    static QString toText(const muse::Val& value);
    static muse::Val fromText(const QString& text, muse::Val::Type type, bool& ok);

    static bool isModified(const muse::Settings::Item& item);
    static bool isBookkeeping(const muse::Settings::Key& key);

signals:
    void searchTextChanged();
    void onlyModifiedChanged();

private:
    enum Roles {
        KeyRole = Qt::UserRole + 1,
        DescriptionRole,
        TypeRole,
        ValueRole,
        DefaultRole,
        IsBoolRole,
        IsModifiedRole,
        IsMissingRole
    };

    struct Row
    {
        muse::Settings::Item item;
        //! The program asked for it but found nothing, and used a value of its own
        bool isMissing = false;
        muse::Val::Type type = muse::Val::Type::Undefined;
    };

    void updateRows();
    void refresh(int row);

    QList<Row> m_rows;
    QString m_searchText;
    bool m_onlyModified = false;
};
}

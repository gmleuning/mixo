/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include <QAbstractListModel>
#include <QSet>
#include <QtQml/qqmlregistration.h>

#include "framework/global/async/asyncable.h"
#include "framework/global/modularity/ioc.h"
#include "framework/rcommand/icommandsregister.h"
#include "framework/shortcuts_v2/icommandshortcutsregister.h"
#include "framework/ui/iuicustomization.h"

namespace au::appshell {
//! NOTE All menus and toolbars of the program as one tree, shown as a list of indented rows
class MenusPreferencesModel : public QAbstractListModel, public muse::async::Asyncable
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(int currentRow READ currentRow WRITE setCurrentRow NOTIFY currentRowChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)

    //! What can be done with the current row
    Q_PROPERTY(bool canEdit READ canEdit NOTIFY currentRowChanged)
    Q_PROPERTY(bool canAdd READ canAdd NOTIFY currentRowChanged)
    Q_PROPERTY(bool canAddMenu READ canAddMenu NOTIFY currentRowChanged)
    Q_PROPERTY(bool canRename READ canRename NOTIFY currentRowChanged)
    Q_PROPERTY(bool canMoveUp READ canMoveUp NOTIFY currentRowChanged)
    Q_PROPERTY(bool canMoveDown READ canMoveDown NOTIFY currentRowChanged)
    Q_PROPERTY(bool canMoveIn READ canMoveIn NOTIFY currentRowChanged)
    Q_PROPERTY(bool canMoveOut READ canMoveOut NOTIFY currentRowChanged)
    Q_PROPERTY(bool canReset READ canReset NOTIFY currentRowChanged)
    Q_PROPERTY(bool isAnyModified READ isAnyModified NOTIFY currentRowChanged)
    Q_PROPERTY(QString currentTitle READ currentTitle NOTIFY currentRowChanged)

    muse::GlobalInject<muse::ui::IUiCustomization> customization;
    muse::GlobalInject<muse::rcommand::ICommandsRegister> commandsRegister;
    muse::GlobalInject<muse::shortcuts::ICommandShortcutsRegister> shortcutsRegister;

public:
    explicit MenusPreferencesModel(QObject* parent = nullptr);

    QVariant data(const QModelIndex& index, int role) const override;
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QHash<int, QByteArray> roleNames() const override;

    int currentRow() const;
    void setCurrentRow(int row);
    QString searchText() const;
    void setSearchText(const QString& text);

    bool canEdit() const;
    bool canAdd() const;
    bool canAddMenu() const;
    bool canRename() const;
    bool canMoveUp() const;
    bool canMoveDown() const;
    bool canMoveIn() const;
    bool canMoveOut() const;
    bool canReset() const;
    bool isAnyModified() const;
    QString currentTitle() const;

    Q_INVOKABLE void load();
    Q_INVOKABLE void toggleExpanded(int row);

    //! New items go after the current one, or into the current menu if it is open
    Q_INVOKABLE void addCommand(const QString& commandQuery);
    Q_INVOKABLE void addSeparator();
    Q_INVOKABLE void addMenu(const QString& title);

    Q_INVOKABLE void rename(const QString& title);
    Q_INVOKABLE void remove();
    Q_INVOKABLE void moveUp();
    Q_INVOKABLE void moveDown();
    //! Into the submenu right above, out of the submenu it is in
    Q_INVOKABLE void moveIn();
    Q_INVOKABLE void moveOut();
    Q_INVOKABLE void resetCurrentMenu();
    Q_INVOKABLE void resetAll();

signals:
    void currentRowChanged();
    void searchTextChanged();

private:
    enum Roles {
        TitleRole = Qt::UserRole + 1,
        LevelRole,
        IsMenuRole,
        IsSeparatorRole,
        IsExpandedRole,
        IsModifiedRole,
        IsArchivedRole,
        ShortcutRole,
        IdRole
    };

    struct Row
    {
        QString modelId;
        //! The menu the row is in, empty for a whole menu bar, context menu or toolbar
        QString parentKey;
        //! The menu the row opens, empty for other rows
        QString menuKey;
        QString id;
        //! The place in the layout of the parent menu
        int position = 0;
        int level = 0;
        bool isMenu = false;
        QString title;
    };

    using Nodes = QHash<QString, muse::ui::MenuNode>;

    struct Target
    {
        QString menuKey;
        int position = 0;
        bool isValid() const { return !menuKey.isEmpty(); }
    };

    void updateRows();
    void appendMenu(QList<Row>& rows, const QString& modelId, const QString& menuKey, const QList<muse::ui::MenuNode>& items,
                    const Nodes& nodes, int level, QSet<QString>& path);
    static void collectNodes(const QList<muse::ui::MenuNode>& items, Nodes& nodes);

    QString modelTitle(const QString& modelId) const;
    QString itemTitle(const QString& modelId, const QString& id, const Nodes& nodes) const;

    const Row* current() const;
    int siblingRow(int direction) const;
    Target addTarget() const;

    QStringList sourceIds(const QString& modelId, const QString& menuKey) const;
    QStringList layout(const Row& row) const;
    QStringList layout(const QString& modelId, const QString& menuKey) const;
    void insert(const QString& id);
    void select(const QString& menuKey, int position);

    QList<Row> m_rows;
    int m_currentRow = -1;
    QSet<QString> m_expanded { "AppMenu" };
    QString m_searchText;
};
}

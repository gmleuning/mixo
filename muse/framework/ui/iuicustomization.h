/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

#include "modularity/imoduleinterface.h"

#include "global/async/notification.h"
#include "global/types/ret.h"

//! NOTE What the user changed in the menus and toolbars, and what they put in the archive.
//!
//! Every menu model and every toolbar model asks this service how to arrange its items, so a menu
//! written tomorrow is customizable without any extra code.
//!
//! Names used here:
//! - model id    the class name of the menu or toolbar model, without the "Model" ending: "AppMenu", "ClipContextMenu"
//! - menu key    the model id, or "<model id>/<menu id>" for a submenu: "AppMenu/menu-file"
//! - item id     the command of the item ("command://project/save"), with its parameters if it has any,
//!               or the id of the submenu ("menu-file-open"), or SEPARATOR
//! - archive key an item id, or a name with one of the prefixes below

namespace muse::ui {
struct MenuNode
{
    QString id;
    QString title;
    bool isMenu = false;
    QList<MenuNode> items;
};

class IUiCustomization : MODULE_GLOBAL_INTERFACE
{
    INTERFACE_ID(IUiCustomization)

public:
    virtual ~IUiCustomization() = default;

    inline static const QString SEPARATOR = QStringLiteral("-");
    inline static const QString CUSTOM_MENU_PREFIX = QStringLiteral("custom-menu-");

    inline static const QString ARCHIVE_PANEL_PREFIX = QStringLiteral("panel:");
    inline static const QString ARCHIVE_PAGE_PREFIX = QStringLiteral("page:");
    inline static const QString ARCHIVE_SETTINGS_PREFIX = QStringLiteral("settings:");
    inline static const QString ARCHIVE_TOOLBAR_PREFIX = QStringLiteral("toolbar:");

    // Menus and toolbars

    //! The items to show, in order. Archived items are already left out.
    //! The ids that are not among sourceIds were added by the user.
    virtual QStringList arrange(const QString& menuKey, const QStringList& sourceIds) const = 0;

    //! The same, but with the archived items still in it: this is what the user edits
    virtual QStringList layout(const QString& menuKey, const QStringList& sourceIds) const = 0;
    virtual bool isLayoutModified(const QString& menuKey) const = 0;

    //! sourceIds are needed to remember which of the program's own items were taken out
    virtual void setLayout(const QString& menuKey, const QStringList& layout, const QStringList& sourceIds) = 0;
    virtual void resetLayout(const QString& menuKey) = 0;

    //! An empty title gives the original title back
    virtual QString title(const QString& modelId, const QString& itemId) const = 0;
    virtual void setTitle(const QString& modelId, const QString& itemId, const QString& title) = 0;

    virtual QString addCustomMenu(const QString& title) = 0;
    virtual QString customMenuTitle(const QString& menuId) const = 0;

    //! Everything about one model: its layouts, submenus and titles
    virtual bool isModelModified(const QString& modelId) const = 0;
    virtual void resetModel(const QString& modelId) = 0;
    virtual void resetMenus() = 0;

    virtual QString menusAsText() const = 0;
    virtual Ret setMenusFromText(const QString& text) = 0;

    virtual async::Notification menusChanged() const = 0;

    // The menus the program has. The models register themselves when they load.
    // The menus that were not opened yet are known from a file that ships with the program.

    virtual void registerModel(const QString& modelId, const QList<MenuNode>& items, bool isToolBar) = 0;
    virtual QStringList modelIds() const = 0;
    virtual bool isToolBar(const QString& modelId) const = 0;
    virtual QList<MenuNode> modelItems(const QString& modelId) const = 0;
    virtual QString modelsAsText() const = 0;

    // Archive

    //! While the archive is closed, what is in it is hidden. Open it to see everything again.
    virtual bool isArchiveOpen() const = 0;
    virtual void setIsArchiveOpen(bool open) = 0;

    virtual QStringList archivedKeys() const = 0;
    virtual void setArchivedKeys(const QStringList& keys) = 0;
    virtual bool isArchived(const QString& key) const = 0;
    virtual void setIsArchived(const QString& key, bool archived) = 0;
    virtual bool canBeArchived(const QString& key) const = 0;

    //! Archived, and the archive is closed
    virtual bool isHidden(const QString& key) const = 0;

    //! While picking, a click on a menu item or a toolbar button archives it instead of running it
    virtual bool isPicking() const = 0;
    virtual void setIsPicking(bool picking) = 0;

    virtual async::Notification archiveChanged() const = 0;
};
}

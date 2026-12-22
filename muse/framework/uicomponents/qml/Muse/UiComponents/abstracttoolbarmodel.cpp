/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore Studio
 * Music Composition & Notation
 *
 * Copyright (C) 2021 MuseScore Limited and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
#include "abstracttoolbarmodel.h"

#include <cstring>

#include "types/translatablestring.h"

#include "toolbaritem.h"
#include "menuitem.h"

#include "log.h"

using namespace muse::uicomponents;
using namespace muse::ui;
#ifdef MUSE_MODULE_ACTIONS_SUPPORT
using namespace muse::actions;
#endif

const int AbstractToolBarModel::INVALID_ITEM_INDEX = -1;

AbstractToolBarModel::AbstractToolBarModel(QObject* parent)
    : QAbstractListModel(parent), muse::Contextable(muse::iocCtxForQmlObject(this))
{
}

QVariant AbstractToolBarModel::data(const QModelIndex& index, int role) const
{
    int row = index.row();

    if (!isIndexValid(row)) {
        return QVariant();
    }

    ToolBarItem* item = m_items.at(row);

    switch (role) {
    case ItemRole: return QVariant::fromValue(item);
    case UserRole: return QVariant();
    }

    return QVariant();
}

bool AbstractToolBarModel::isIndexValid(int index) const
{
    return index >= 0 && index < m_items.size();
}

int AbstractToolBarModel::rowCount(const QModelIndex&) const
{
    return m_items.count();
}

QHash<int, QByteArray> AbstractToolBarModel::roleNames() const
{
    static const QHash<int, QByteArray> roles {
        { ItemRole, "item" }
    };

    return roles;
}

QVariantMap AbstractToolBarModel::get(int index)
{
    QVariantMap result;

    QHash<int, QByteArray> names = roleNames();
    QHashIterator<int, QByteArray> i(names);
    while (i.hasNext()) {
        i.next();
        QModelIndex idx = this->index(index, 0);
        QVariant data = idx.data(i.key());
        result[i.value()] = data;
    }

    return result;
}

void AbstractToolBarModel::load()
{
    commandsState()->commandStateChanged().onReceive(this, [this](const rcommand::Command& command, const rcommand::CommandState& state) {
        onCommandStateChanged(command, state);
    }, async::Asyncable::Mode::SetReplace);

#ifdef MUSE_MODULE_ACTIONS_SUPPORT
    uiActionsRegister()->actionStateChanged().onReceive(this, [this](const ActionCodeList& codes) {
        onActionsStateChanges(codes);
    }, async::Asyncable::Mode::SetReplace);
#endif

    commandShortcutsRegister()->shortcutsChanged().onNotify(this, [this]() {
        updateShortcutsAll();
    }, async::Asyncable::Mode::SetReplace);

    if (customization()) {
        customization()->menusChanged().onNotify(this, [this]() {
            rearrange();
        }, async::Asyncable::Mode::SetReplace);
        customization()->archiveChanged().onNotify(this, [this]() {
            rearrange();
            for (ToolBarItem* item : allItems()) {
                emit item->stateChanged();
            }
        }, async::Asyncable::Mode::SetReplace);
    }
}

void AbstractToolBarModel::onCommandStateChanged(const rcommand::Command& command, const rcommand::CommandState& state)
{
    ToolBarItemList all = allItems();
    updateState(all, command, state);
}

void AbstractToolBarModel::updateState(ToolBarItemList& items, const rcommand::Command& command, const rcommand::CommandState& state)
{
    for (ToolBarItem* toolBarItem : items) {
        if (!toolBarItem) {
            continue;
        }

        if (command == toolBarItem->command()) {
            toolBarItem->setCommandState(state);
        }

        QList<MenuItem*> subitems = toolBarItem->menuItems();
        if (!subitems.empty()) {
            updateState(subitems, command, state);
        }
    }
}

void AbstractToolBarModel::updateState(QList<MenuItem*>& items, const rcommand::Command& command, const rcommand::CommandState& state)
{
    for (MenuItem* menuItem : items) {
        if (!menuItem) {
            continue;
        }

        if (command == menuItem->command()) {
            menuItem->setCommandState(state);
        }

        MenuItemList subitems = menuItem->subitems();
        if (!subitems.empty()) {
            updateState(subitems, command, state);
        }
    }
}

ToolBarItem* AbstractToolBarModel::makeItem(const rcommand::Command& command,
                                            const rcommand::Params& params,
                                            const TranslatableString& title)
{
    const rcommand::CommandInfo& info = commandsRegister()->commandInfo(command);
    if (!info.isValid()) {
        LOGW() << "not found command: " << command;
        return nullptr;
    }

    ToolBarItem* item = new ToolBarItem(info, ToolBarItemType::ACTION, this);
    item->setCommand(command);
    item->setParams(params);
    item->setCommandState(commandsState()->commandState(command));

    if (!title.isEmpty()) {
        item->setTitle(title);
    }

    return item;
}

ToolBarItem* AbstractToolBarModel::makeItem(const rcommand::Command& command, const TranslatableString& title)
{
    return makeItem(command, {}, title);
}

ToolBarItem& AbstractToolBarModel::findItem(const rcommand::Command& command) const
{
    if (ToolBarItem* toolBarItem = findItemPtr(command)) {
        return *toolBarItem;
    }

    static ToolBarItem dummy;
    return dummy;
}

ToolBarItem* AbstractToolBarModel::findItemPtr(const rcommand::Command& command) const
{
    for (ToolBarItem* toolBarItem : allItems()) {
        if (toolBarItem->command() == command) {
            return toolBarItem;
        }
    }

    return nullptr;
}

QVariantList AbstractToolBarModel::itemsProperty() const
{
    QVariantList items;

    for (ToolBarItem* item: m_items) {
        items << QVariant::fromValue(item);
    }

    return items;
}

const ToolBarItemList& AbstractToolBarModel::items() const
{
    return m_items;
}

void AbstractToolBarModel::setItems(const ToolBarItemList& items)
{
    TRACEFUNC;

    beginResetModel();

    qDeleteAll(allItems());
    m_items.clear();
    m_sourceItems.clear();
    m_addedItems.clear();
    m_addedSeparators.clear();

    //! NOTE: make sure that we don't have two separators sequentially
    bool isPreviousSeparator = false;

    for (ToolBarItem* item : items) {
        if (item->type() == ToolBarItemType::SEPARATOR) {
            if (isPreviousSeparator) {
                delete item;
                continue;
            }

            isPreviousSeparator = true;
        } else {
            isPreviousSeparator = false;
        }

        m_sourceItems << item;
    }

    m_items = arrangedItems();
    updateShortcutsAll();

    endResetModel();

    registerInCustomization();

    emit itemsChanged();
}

QString AbstractToolBarModel::customizationId() const
{
    //! NOTE A model that is extended in QML has a generated class name, take the C++ one
    const QMetaObject* meta = metaObject();
    while (meta && strstr(meta->className(), "_QML")) {
        meta = meta->superClass();
    }

    QString name = meta ? QString::fromLatin1(meta->className()).section("::", -1) : QString();
    if (name.endsWith("Model")) {
        name.chop(5);
    }
    return name;
}

ToolBarItem* AbstractToolBarModel::makeAddedItem(const rcommand::CommandQuery& query)
{
    return makeItem(query.uri(), query.params());
}

ToolBarItemList AbstractToolBarModel::allItems() const
{
    return m_sourceItems + m_addedItems.values() + m_addedSeparators;
}

ToolBarItemList AbstractToolBarModel::arrangedItems()
{
    if (!customization()) {
        return m_sourceItems;
    }

    QStringList sourceIds;
    QHash<QString, ToolBarItemList> own;
    for (ToolBarItem* item : std::as_const(m_sourceItems)) {
        const QString id = item->customizationId();
        sourceIds << id;
        own[id] << item;
    }

    const ToolBarItemList oldSeparators = m_addedSeparators;
    m_addedSeparators.clear();

    const QString modelId = customizationId();
    ToolBarItemList result;

    for (const QString& id : customization()->arrange(modelId, sourceIds)) {
        ToolBarItem* item = nullptr;
        if (ToolBarItemList& items = own[id]; !items.empty()) {
            item = items.takeFirst();
        } else if (id == IUiCustomization::SEPARATOR) {
            item = makeSeparator();
            m_addedSeparators << item;
        } else if (m_addedItems.contains(id)) {
            item = m_addedItems.value(id);
        } else if (id.startsWith("command://")) {
            const rcommand::CommandQuery query(id.toStdString());
            const rcommand::CommandInfo& info = commandsRegister()->commandInfo(query.uri());
            item = info.isValid() ? makeAddedItem(query) : nullptr;
            if (item) {
                if (info.decoration.iconCode == IconCode::Code::NONE) {
                    item->setShowTitle(true);
                }
                m_addedItems.insert(id, item);
            }
        }

        if (!item) {
            continue;
        }

        if (id != IUiCustomization::SEPARATOR) {
            item->setCustomTitle(customization()->title(modelId, id));
        }

        result << item;
    }

    for (ToolBarItem* separator : oldSeparators) {
        separator->deleteLater();
    }

    return result;
}

void AbstractToolBarModel::rearrange()
{
    const ToolBarItemList items = arrangedItems();
    if (items == m_items) {
        return;
    }

    beginResetModel();
    m_items = items;
    updateShortcutsAll();
    endResetModel();

    emit itemsChanged();
}

void AbstractToolBarModel::registerInCustomization()
{
    if (!customization()) {
        return;
    }

    QList<MenuNode> nodes;
    for (const ToolBarItem* item : std::as_const(m_sourceItems)) {
        nodes << MenuNode { item->customizationId(), item->originalTitle(), false, {} };
    }
    customization()->registerModel(customizationId(), nodes, true);
}

void AbstractToolBarModel::clear()
{
    setItems(ToolBarItemList());
}

int AbstractToolBarModel::itemIndex(const QString& itemId) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items[i]->id() == itemId) {
            return i;
        }
    }

    return INVALID_ITEM_INDEX;
}

ToolBarItem& AbstractToolBarModel::item(int index)
{
    ToolBarItem& item = *m_items[index];
    if (item.isValid()) {
        return item;
    }

    static ToolBarItem dummy;
    return dummy;
}

ToolBarItem& AbstractToolBarModel::findItem(const QString& itemId)
{
    return item(allItems(), itemId);
}

ToolBarItem* AbstractToolBarModel::findItemPtr(const QString& itemId)
{
    for (ToolBarItem* toolBarItem : allItems()) {
        if (toolBarItem->id() == itemId) {
            return toolBarItem;
        }
    }

    return nullptr;
}

ToolBarItem* AbstractToolBarModel::makeSeparator()
{
    return new ToolBarItem(ToolBarItemType::SEPARATOR, this);
}

void AbstractToolBarModel::setItem(int index, ToolBarItem* item)
{
    if (!isIndexValid(index)) {
        return;
    }

    if (const qsizetype sourceIndex = m_sourceItems.indexOf(m_items.at(index)); sourceIndex >= 0) {
        m_sourceItems[sourceIndex] = item;
    }
    m_items[index] = item;

    QModelIndex modelIndex = this->index(index);
    emit dataChanged(modelIndex, modelIndex);
}

ToolBarItem& AbstractToolBarModel::item(const ToolBarItemList& items, const QString& itemId) const
{
    for (ToolBarItem* toolBarItem : items) {
        if (toolBarItem->id() == itemId) {
            return *toolBarItem;
        }
    }

    static ToolBarItem dummy;
    return dummy;
}

#ifdef MUSE_MODULE_ACTIONS_SUPPORT
ToolBarItem* AbstractToolBarModel::makeItem(const ActionCode& actionCode, const TranslatableString& title)
{
    const UiAction& action = uiActionsRegister()->action(actionCode);
    if (!action.isValid()) {
        LOGW() << "not found action: " << actionCode;
        return nullptr;
    }

    ToolBarItem* item = new ToolBarItem(action, ToolBarItemType::ACTION, this);
    item->setState(uiActionsRegister()->actionState(actionCode));

    if (!title.isEmpty()) {
        item->setTitle(title);
    }

    return item;
}

ToolBarItem* AbstractToolBarModel::makeMenuItem(const TranslatableString& title, const ActionCodeList& subitemsActionCodesList,
                                                const QString& menuId, bool enabled)
{
    ToolBarItem* item = new ToolBarItem(this);
    item->setId(menuId);
    item->setTitle(title);
    item->setEnabled(enabled);

    MenuItemList subitems;
    for (const ActionCode& subitemActionCode: subitemsActionCodesList) {
        const UiAction& action = uiActionsRegister()->action(subitemActionCode);
        if (!action.isValid()) {
            LOGW() << "not found action: " << subitemActionCode;
            continue;
        }

        MenuItem* subitem = new MenuItem(action, this);
        subitem->setState(uiActionsRegister()->actionState(subitemActionCode));

        updateShortcuts(subitem);

        subitems << subitem;
    }
    item->setMenuItems(subitems);

    return item;
}

ToolBarItem& AbstractToolBarModel::item(const ToolBarItemList& items, const ActionCode& actionCode) const
{
    for (ToolBarItem* toolBarItem : items) {
        if (!toolBarItem) {
            continue;
        }

        if (toolBarItem->actionCode() == actionCode) {
            return *toolBarItem;
        }
    }

    static ToolBarItem dummy;
    return dummy;
}

ToolBarItem& AbstractToolBarModel::findItem(const ActionCode& actionCode)
{
    return item(allItems(), actionCode);
}

ToolBarItem* AbstractToolBarModel::findItemPtr(const actions::ActionCode& actionCode)
{
    for (ToolBarItem* toolBarItem : allItems()) {
        if (toolBarItem->actionCode() == actionCode) {
            return toolBarItem;
        }
    }

    return nullptr;
}

void AbstractToolBarModel::onActionsStateChanges(const muse::actions::ActionCodeList& codes)
{
    if (codes.empty()) {
        return;
    }

    for (const ActionCode& code : codes) {
        ToolBarItem& actionItem = findItem(code);
        if (actionItem.isValid()) {
            actionItem.setState(uiActionsRegister()->actionState(code));
        }
    }
}

#endif // MUSE_MODULE_ACTIONS_SUPPORT

bool AbstractToolBarModel::isCompactMode() const
{
    return m_isCompactMode;
}

void AbstractToolBarModel::setIsCompactMode(bool isCompactMode)
{
    if (m_isCompactMode == isCompactMode) {
        return;
    }

    for (ToolBarItem* item : std::as_const(m_items)) {
        if (item) {
            item->setShowTitle(!isCompactMode);
        }
    }

    m_isCompactMode = isCompactMode;
    emit isCompactModeChanged();
}

void AbstractToolBarModel::updateShortcutsAll()
{
    for (ToolBarItem* toolBarItem : allItems()) {
        if (!toolBarItem) {
            continue;
        }

        auto shortcuts = commandShortcutsRegister()->shortcut(toolBarItem->command()).sequences;
        toolBarItem->setShortcuts(shortcuts);

        for (MenuItem* menuItem : std::as_const(toolBarItem->menuItems())) {
            if (!menuItem) {
                continue;
            }

            updateShortcuts(menuItem);
        }
    }
}

void AbstractToolBarModel::updateShortcuts(MenuItem* menuItem)
{
    auto shortcuts = commandShortcutsRegister()->shortcut(menuItem->command()).sequences;
    menuItem->setShortcuts(shortcuts);

    for (MenuItem* subItem : menuItem->subitems()) {
        if (!subItem) {
            continue;
        }

        updateShortcuts(subItem);
    }
}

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
#include "abstractmenumodel.h"

#include <cstring>

#include "rcommand/commandtypes.h"
#include "types/translatablestring.h"

#include "log.h"

using namespace muse::uicomponents;
using namespace muse::ui;
#ifdef MUSE_MODULE_ACTIONS_SUPPORT
using namespace muse::actions;
#endif

const int AbstractMenuModel::INVALID_ITEM_INDEX = -1;

AbstractMenuModel::AbstractMenuModel(QObject* parent)
    : QAbstractListModel(parent), muse::Contextable(muse::iocCtxForQmlObject(this))
{
}

QVariant AbstractMenuModel::data(const QModelIndex& index, int role) const
{
    int row = index.row();

    if (!isIndexValid(row)) {
        return QVariant();
    }

    MenuItem* item = m_items.at(row);

    switch (role) {
    case ItemRole: return QVariant::fromValue(item);
    case UserRole: return QVariant();
    }

    return QVariant();
}

bool AbstractMenuModel::isIndexValid(int index) const
{
    return index >= 0 && index < m_items.size();
}

int AbstractMenuModel::rowCount(const QModelIndex&) const
{
    return m_items.count();
}

QHash<int, QByteArray> AbstractMenuModel::roleNames() const
{
    static const QHash<int, QByteArray> roles {
        { ItemRole, "item" }
    };

    return roles;
}

void AbstractMenuModel::handleMenuItem(const QString& itemId)
{
    MenuItem& menuItem = findItem(itemId);

    if (customization() && customization()->isPicking()) {
        customization()->setIsArchived(menuItem.customizationId(), true);
        return;
    }

    std::string intent = menuItem.intent();
    if (muse::strings::startsWith(intent, "command://")) {
        auto params = menuItem.params();
        if (params.empty()) {
            dispatchCommand(rcommand::CommandQuery(intent));
        } else {
            dispatchCommand(rcommand::Command(intent), params);
        }
    } else {
#ifdef MUSE_MODULE_ACTIONS_SUPPORT
        UriQuery query(intent);
        if (query.isValid()) {
            dispatchAction(query);
        } else {
            dispatchAction(actions::ActionCode(intent), menuItem.args());
        }
#else
        UNREACHABLE;
#endif
    }
}

#ifdef MUSE_MODULE_ACTIONS_SUPPORT
void AbstractMenuModel::dispatchAction(const muse::actions::ActionCode& code, const muse::actions::ActionData& args)
{
    IF_ASSERT_FAILED(!muse::strings::startsWith(code, "command://")) {
        dispatchCommand(rcommand::Command(code));
        return;
    }
    dispatcher()->dispatch(code, args);
}

void AbstractMenuModel::dispatchAction(const muse::UriQuery& query)
{
    IF_ASSERT_FAILED(!muse::strings::startsWith(query.uri().scheme(), "command")) {
        dispatchCommand(rcommand::CommandQuery(query));
        return;
    }
    dispatcher()->dispatch(query);
}

#endif

void AbstractMenuModel::dispatchCommand(const muse::rcommand::Command& command, const muse::rcommand::Params& params)
{
    commandDispatcher()->dispatch(command, params);
}

void AbstractMenuModel::dispatchCommand(const muse::rcommand::CommandQuery& query)
{
    commandDispatcher()->dispatch(query);
}

QVariantMap AbstractMenuModel::get(int index)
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

void AbstractMenuModel::load()
{
    subscribeOnChanges();
}

QVariantList AbstractMenuModel::itemsProperty() const
{
    QVariantList items;

    for (MenuItem* item: m_items) {
        items << QVariant::fromValue(item);
    }

    return items;
}

const MenuItemList& AbstractMenuModel::items() const
{
    return m_items;
}

void AbstractMenuModel::setItems(const MenuItemList& items)
{
    TRACEFUNC;

    beginResetModel();
    m_sourceItems = items;
    m_items = arrangedItems();
    updateShortcutsAll();
    endResetModel();

    registerInCustomization();

    emit itemsChanged();
}

QString AbstractMenuModel::customizationId() const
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

MenuItemList AbstractMenuModel::allItems() const
{
    return m_sourceItems + m_addedItems.values();
}

static void collectItems(const MenuItemList& items, QHash<QString, MenuItem*>& result)
{
    for (MenuItem* item : items) {
        if (!item) {
            continue;
        }
        const QString id = item->customizationId();
        if (id != IUiCustomization::SEPARATOR && !result.contains(id)) {
            result.insert(id, item);
        }
        collectItems(item->allSubitems(), result);
    }
}

bool AbstractMenuModel::isCustomizable() const
{
    //! NOTE A menu without a class of its own, as that of the title of a panel, is a different one at every place
    return customization() && metaObject() != &AbstractMenuModel::staticMetaObject;
}

MenuItemList AbstractMenuModel::arrangedItems()
{
    if (!isCustomizable()) {
        return m_sourceItems;
    }

    ItemsById known;
    collectItems(m_sourceItems, known);

    const MenuItemList oldSeparators = m_addedSeparators;
    m_addedSeparators.clear();

    const QString menuKey = customizationId();
    QSet<QString> path { menuKey };
    const MenuItemList result = arrangedItems(menuKey, m_sourceItems, known, path);

    for (MenuItem* separator : oldSeparators) {
        separator->deleteLater();
    }

    return result;
}

MenuItemList AbstractMenuModel::arrangedItems(const QString& menuKey, const MenuItemList& source, const ItemsById& known,
                                              QSet<QString>& path)
{
    QStringList sourceIds;
    QHash<QString, MenuItemList> own;
    for (MenuItem* item : source) {
        if (item) {
            const QString id = item->customizationId();
            sourceIds << id;
            own[id] << item;
        }
    }

    const QString modelId = customizationId();

    MenuItemList result;
    bool isLastSeparator = true;
    bool isAnyDropped = false;

    for (const QString& id : customization()->arrange(menuKey, sourceIds)) {
        const bool isSeparator = id == IUiCustomization::SEPARATOR;

        MenuItem* item = nullptr;
        if (MenuItemList& items = own[id]; !items.empty()) {
            item = items.takeFirst();
        } else if (isSeparator) {
            item = makeSeparator();
            m_addedSeparators << item;
        } else {
            item = known.value(id);
            if (!item) {
                item = addedItem(id);
            }
        }

        if (!item) {
            continue;
        }

        const bool isCustomMenu = id.startsWith(IUiCustomization::CUSTOM_MENU_PREFIX);
        //! NOTE Some menus are empty now and are filled later (recent files, effects)
        const bool isFilled = !item->allSubitems().isEmpty();
        if (isFilled || isCustomMenu || item->id().startsWith("menu-")) {
            if (path.contains(id)) {
                // A menu inside itself
                continue;
            }

            connect(item, &MenuItem::allSubitemsChanged, this, &AbstractMenuModel::rearrange, Qt::UniqueConnection);

            path.insert(id);
            const MenuItemList subitems = arrangedItems(modelId + '/' + id, item->allSubitems(), known, path);
            path.remove(id);

            item->setShownSubitems(subitems);

            if (subitems.isEmpty() && (isFilled || isCustomMenu)) {
                // Everything in it is archived or taken out
                isAnyDropped = true;
                continue;
            }
        }

        if (isSeparator && isLastSeparator && isAnyDropped) {
            continue;
        }

        if (!isSeparator) {
            item->setCustomTitle(isCustomMenu ? customization()->customMenuTitle(id) : customization()->title(modelId, id));
        }

        result << item;
        isLastSeparator = isSeparator;
    }

    while (isAnyDropped && !result.isEmpty() && result.last()->customizationId() == IUiCustomization::SEPARATOR) {
        result.removeLast();
    }

    return result;
}

MenuItem* AbstractMenuModel::addedItem(const QString& id)
{
    if (MenuItem* item = m_addedItems.value(id)) {
        return item;
    }

    MenuItem* item = nullptr;
    if (id.startsWith(IUiCustomization::CUSTOM_MENU_PREFIX)) {
        item = new MenuItem(this);
    } else if (id.startsWith("command://")) {
        const rcommand::CommandQuery query(id.toStdString());
        if (commandsRegister()->commandInfo(query.uri()).isValid()) {
            item = makeMenuItem(query);
        }
    }

    if (item) {
        //! NOTE Two items can have the same command with different parameters, so the command alone is not enough
        item->setId(id);
        updateShortcuts(item);
        m_addedItems.insert(id, item);
    }

    return item;
}

void AbstractMenuModel::rearrange()
{
    if (m_isRearranging) {
        return;
    }
    m_isRearranging = true;

    const MenuItemList items = arrangedItems();
    if (items != m_items) {
        beginResetModel();
        m_items = items;
        endResetModel();
        emit itemsChanged();
    }
    updateShortcutsAll();
    registerInCustomization();

    m_isRearranging = false;
}

static QList<MenuNode> toNodes(const MenuItemList& items)
{
    QList<MenuNode> nodes;
    for (const MenuItem* item : items) {
        if (!item) {
            continue;
        }
        MenuNode node;
        node.id = item->customizationId();
        node.title = item->originalTitle();
        node.isMenu = !item->allSubitems().isEmpty() || item->id().startsWith("menu-");
        node.items = toNodes(item->allSubitems());
        nodes << node;
    }
    return nodes;
}

void AbstractMenuModel::registerInCustomization()
{
    if (isCustomizable()) {
        customization()->registerModel(customizationId(), toNodes(m_sourceItems), false);
    }
}

void AbstractMenuModel::clear()
{
    setItems(MenuItemList());
}

int AbstractMenuModel::itemIndex(const QString& itemId) const
{
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items[i]->id() == itemId) {
            return i;
        }
    }

    return INVALID_ITEM_INDEX;
}

MenuItem& AbstractMenuModel::item(int index)
{
    MenuItem& item = *m_items[index];
    if (item.isValid()) {
        return item;
    }

    static MenuItem dummy;
    return dummy;
}

MenuItem& AbstractMenuModel::findItem(const QString& itemId)
{
    MenuItemList all = allItems();
    return item(all, itemId);
}

#ifdef MUSE_MODULE_ACTIONS_SUPPORT
MenuItem& AbstractMenuModel::findItem(const ActionCode& actionCode)
{
    MenuItemList list = items(allItems(), actionCode);
    if (list.empty()) {
        static MenuItem dummy;
        return dummy;
    }

    if (list.size() > 1) {
        LOGD() << "There is more than one item for " << actionCode << ", will return the first one found";
    }

    return *list.front();
}

MenuItemList AbstractMenuModel::findItems(const ActionCode& actionCode)
{
    return items(allItems(), actionCode);
}

#endif

MenuItem& AbstractMenuModel::findItem(const muse::rcommand::Command& command)
{
    MenuItemList list = items(allItems(), command);
    if (list.empty()) {
        static MenuItem dummy;
        return dummy;
    }

    if (list.size() > 1) {
        LOGD() << "There is more than one item for " << command << ", will return the first one found";
    }

    return *list.front();
}

MenuItemList AbstractMenuModel::findItems(const muse::rcommand::Command& command)
{
    return items(allItems(), command);
}

MenuItem& AbstractMenuModel::findMenu(const QString& menuId)
{
    MenuItemList all = allItems();
    return menu(all, menuId);
}

MenuItem* AbstractMenuModel::makeMenu(const TranslatableString& title, const MenuItemList& items,
                                      const QString& menuId, bool enabled)
{
    MenuItem* item = new MenuItem(this);
    item->setId(menuId);
    item->setTitle(title);
    item->setSubitems(items);
    item->setEnabled(enabled);

    updateShortcuts(item);

    return item;
}

MenuItem* AbstractMenuModel::makeMenuItem(const muse::rcommand::Command& command,
                                          const muse::rcommand::Params& params,
                                          const TranslatableString& title)
{
    const rcommand::CommandInfo& info = commandsRegister()->commandInfo(command);
    if (!info.isValid()) {
        LOGW() << "not found command: " << command.toString();
        return nullptr;
    }

    MenuItem* item = new MenuItem(info, this);
    item->setCommand(command);
    item->setParams(params);
    item->setCommandState(commandsState()->commandState(command));

    if (!title.isEmpty()) {
        item->setTitle(title);
    }

    return item;
}

MenuItem* AbstractMenuModel::makeMenuItem(const rcommand::Command& command, const TranslatableString& title)
{
    return makeMenuItem(command, {}, title);
}

MenuItem* AbstractMenuModel::makeMenuItem(const rcommand::CommandQuery& query, const TranslatableString& title)
{
    return makeMenuItem(rcommand::Command(query.uri()), query.params(), title);
}

#ifdef MUSE_MODULE_ACTIONS_SUPPORT
MenuItem* AbstractMenuModel::makeMenuItem(const ActionCode& actionCode, const TranslatableString& title)
{
    if (muse::strings::startsWith(actionCode, "command://")) {
        return makeMenuItem(rcommand::CommandQuery(actionCode), title);
    }

    const UiAction& action = uiActionsRegister()->action(actionCode);
    if (!action.isValid()) {
        LOGW() << "not found action: " << actionCode;
        return nullptr;
    }

    MenuItem* item = new MenuItem(action, this);
    item->setState(uiActionsRegister()->actionState(actionCode));

    if (!title.isEmpty()) {
        item->setTitle(title);
    }

    ActionQuery q(actionCode);
    if (q.isValid()) {
        item->setQuery(q);
    }

    return item;
}

#endif

MenuItem* AbstractMenuModel::makeSeparator()
{
    MenuItem* item = new MenuItem(this);
    item->setTitle({});
    return item;
}

MenuItemList AbstractMenuModel::makeItems(const MenuCommandList& commands)
{
    MenuItemList list;
    for (const auto& command : commands) {
        if (MenuItem* item = makeMenuItem(command)) {
            list.append(item);
        }
    }
    return list;
}

MenuItemList AbstractMenuModel::makeItems(const MenuCommandGroups& commandGroups)
{
    MenuItemList list;
    for (auto it = commandGroups.begin(); it != commandGroups.end(); it++) {
        list.append(makeItems(*it));
        if (std::next(it) != commandGroups.end()) {
            list.append(makeSeparator());
        }
    }
    return list;
}

void AbstractMenuModel::subscribeOnChanges()
{
    if (m_subscribedOnChanges) {
        return;
    }

    commandsState()->commandStateChanged().onReceive(this, [this](const rcommand::Command& command, const rcommand::CommandState& state) {
        onCommandStateChanged(command, state);
    });

#ifdef MUSE_MODULE_ACTIONS_SUPPORT
    uiActionsRegister()->actionStateChanged().onReceive(this, [this](const ActionCodeList& codes) {
        onActionsStateChanges(codes);
    });
#endif

    commandShortcutsRegister()->shortcutsChanged().onNotify(this, [this]() {
        updateShortcutsAll();
    });

    if (customization()) {
        customization()->menusChanged().onNotify(this, [this]() { rearrange(); });
        customization()->archiveChanged().onNotify(this, [this]() { rearrange(); });
    }

    m_subscribedOnChanges = true;
}

void AbstractMenuModel::onCommandStateChanged(const rcommand::Command& command, const rcommand::CommandState& state)
{
    MenuItemList all = allItems();
    updateState(all, command, state);
}

#ifdef MUSE_MODULE_ACTIONS_SUPPORT
void AbstractMenuModel::onActionsStateChanges(const muse::actions::ActionCodeList& codes)
{
    TRACEFUNC;

    if (codes.empty()) {
        return;
    }

    std::map<actions::ActionCode, ui::UiActionState> states;
    MenuItemList all = allItems();
    updateState(all, codes, states);
}

#endif

void AbstractMenuModel::setItem(int index, MenuItem* item)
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

MenuItem& AbstractMenuModel::item(MenuItemList& items, const QString& itemId)
{
    for (MenuItem* menuItem : items) {
        if (!menuItem) {
            continue;
        }
        if (menuItem->id() == itemId) {
            return *menuItem;
        }

        auto subitems = menuItem->allSubitems();
        if (!subitems.empty()) {
            MenuItem& subitem = item(subitems, itemId);
            if (subitem.id() == itemId) {
                return subitem;
            }
        }
    }

    static MenuItem dummy;
    return dummy;
}

#ifdef MUSE_MODULE_ACTIONS_SUPPORT
MenuItemList AbstractMenuModel::items(const MenuItemList& items, const ActionCode& actionCode) const
{
    MenuItemList result;

    for (MenuItem* menuItem : items) {
        if (!menuItem) {
            continue;
        }

        if (menuItem->actionCode() == actionCode) {
            result.append(menuItem);
        }

        auto subitems = menuItem->allSubitems();
        if (!subitems.empty()) {
            MenuItemList list = this->items(subitems, actionCode);
            if (!list.empty()) {
                result.append(list);
            }
        }
    }

    return result;
}

#endif

MenuItemList AbstractMenuModel::items(const MenuItemList& items, const muse::rcommand::Command& command) const
{
    MenuItemList result;

    for (MenuItem* menuItem : items) {
        if (!menuItem) {
            continue;
        }

        if (menuItem->command() == command) {
            result.append(menuItem);
        }

        auto subitems = menuItem->allSubitems();
        if (!subitems.empty()) {
            MenuItemList list = this->items(subitems, command);
            if (!list.empty()) {
                result.append(list);
            }
        }
    }

    return result;
}

MenuItem& AbstractMenuModel::menu(MenuItemList& items, const QString& menuId)
{
    for (MenuItem* item : items) {
        if (!item) {
            continue;
        }

        if (item->id() == menuId) {
            return *item;
        }

        auto subitems = item->allSubitems();
        MenuItem& menuItem = menu(subitems, menuId);
        if (menuItem.isValid()) {
            return menuItem;
        }
    }

    static MenuItem dummy;
    return dummy;
}

void AbstractMenuModel::updateState(MenuItemList& items, const rcommand::Command& command, const rcommand::CommandState& state)
{
    for (MenuItem* menuItem : items) {
        if (!menuItem) {
            continue;
        }

        if (command == menuItem->command()) {
            menuItem->setCommandState(state);
        }

        MenuItemList subitems = menuItem->allSubitems();
        if (!subitems.empty()) {
            updateState(subitems, command, state);
        }
    }
}

#ifdef MUSE_MODULE_ACTIONS_SUPPORT
void AbstractMenuModel::updateState(MenuItemList& items, const actions::ActionCodeList& codes,
                                    std::map<actions::ActionCode, ui::UiActionState>& states)
{
    for (MenuItem* menuItem : items) {
        if (!menuItem) {
            continue;
        }

        ActionCode code = menuItem->actionCode();
        if (muse::contains(codes, code)) {
            if (!muse::contains(states, code)) {
                states.insert({ code, uiActionsRegister()->actionState(code) });
            }
            menuItem->setState(states.at(code));
        }

        MenuItemList subitems = menuItem->allSubitems();
        if (!subitems.empty()) {
            updateState(subitems, codes, states);
        }
    }
}

#endif

void AbstractMenuModel::updateShortcutsAll()
{
    for (MenuItem* menuItem : allItems()) {
        if (!menuItem) {
            continue;
        }

        updateShortcuts(menuItem);
    }
}

void AbstractMenuModel::updateShortcuts(MenuItem* item)
{
    std::vector<std::string> shortcuts = commandShortcutsRegister()->shortcut(item->command()).sequences;
    item->setShortcuts(shortcuts);

    for (MenuItem* subItem : item->allSubitems()) {
        if (!subItem) {
            continue;
        }

        updateShortcuts(subItem);
    }
}

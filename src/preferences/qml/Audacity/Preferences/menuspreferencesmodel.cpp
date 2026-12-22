/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "menuspreferencesmodel.h"

#include "framework/global/translation.h"
#include "framework/shortcuts_v2/shortcutstypes.h"

#include "log.h"

using namespace au::appshell;
using namespace muse;
using namespace muse::ui;

static const QString APP_MENU("AppMenu");

MenusPreferencesModel::MenusPreferencesModel(QObject* parent)
    : RowsListModel(parent)
{
}

void MenusPreferencesModel::load()
{
    customization()->menusChanged().onNotify(this, [this]() { updateRows(); }, async::Asyncable::Mode::SetReplace);
    customization()->archiveChanged().onNotify(this, [this]() { updateRows(); }, async::Asyncable::Mode::SetReplace);

    updateRows();
}

// ---------------------------------------------------------------- rows

QString MenusPreferencesModel::modelTitle(const QString& modelId) const
{
    static const QMap<QString, const char*> titles {
        { APP_MENU, QT_TRANSLATE_NOOP("preferences", "Menu bar") },
        { "ClipContextMenu", QT_TRANSLATE_NOOP("preferences", "Clip menu") },
        { "MultiClipContextMenu", QT_TRANSLATE_NOOP("preferences", "Menu of several clips") },
        { "CanvasContextMenu", QT_TRANSLATE_NOOP("preferences", "Canvas menu") },
        { "SelectionContextMenu", QT_TRANSLATE_NOOP("preferences", "Selection menu") },
        { "LabelContextMenu", QT_TRANSLATE_NOOP("preferences", "Label menu") },
        { "TrackContextMenu", QT_TRANSLATE_NOOP("preferences", "Track menu") },
        { "TracksPanelContextMenu", QT_TRANSLATE_NOOP("preferences", "Tracks panel menu") },
        { "TimelineContextMenu", QT_TRANSLATE_NOOP("preferences", "Timeline menu") },
        { "TrackSpectrogramContextMenu", QT_TRANSLATE_NOOP("preferences", "Spectrogram menu") },
        { "AudioSetupContextMenu", QT_TRANSLATE_NOOP("preferences", "Audio setup menu") },
        { "RecentProjectContextMenu", QT_TRANSLATE_NOOP("preferences", "Recent project menu") },
        { "AddEffectMenu", QT_TRANSLATE_NOOP("preferences", "Add effect menu") },
        { "RealtimeEffectListItemMenu", QT_TRANSLATE_NOOP("preferences", "Replace effect menu") },
        { "EffectSaveContextMenu", QT_TRANSLATE_NOOP("preferences", "Preset saving menu") },
        { "PresetsContextMenu", QT_TRANSLATE_NOOP("preferences", "Presets menu") },
        { "WorkspacesMenu", QT_TRANSLATE_NOOP("preferences", "Workspaces menu") },
        { "PlaybackToolBar", QT_TRANSLATE_NOOP("preferences", "Playback toolbar") },
        { "ProjectToolBar", QT_TRANSLATE_NOOP("preferences", "Project toolbar") },
        { "UndoRedoToolBar", QT_TRANSLATE_NOOP("preferences", "Undo and redo toolbar") },
        { "WorkspacesToolBar", QT_TRANSLATE_NOOP("preferences", "Workspaces toolbar") },
        { "ExtensionsToolBar", QT_TRANSLATE_NOOP("preferences", "Extensions toolbar") },
    };

    if (const char* title = titles.value(modelId)) {
        return muse::qtrc("preferences", title);
    }

    //! NOTE A menu without a name here: "SomeNewContextMenu" -> "Some new context menu"
    QString title;
    for (const QChar& ch : modelId) {
        if (ch.isUpper() && !title.isEmpty()) {
            title += ' ';
            title += ch.toLower();
        } else {
            title += ch;
        }
    }
    return title;
}

QString MenusPreferencesModel::itemTitle(const QString& modelId, const QString& id, const Nodes& nodes) const
{
    if (const QString title = customization()->title(modelId, id); !title.isEmpty()) {
        return title;
    }
    if (id.startsWith(IUiCustomization::CUSTOM_MENU_PREFIX)) {
        return customization()->customMenuTitle(id);
    }
    if (const auto it = nodes.constFind(id); it != nodes.constEnd() && !it->title.isEmpty()) {
        return it->title;
    }
    if (id.startsWith("command://")) {
        const rcommand::CommandInfo& info = commandsRegister()->commandInfo(rcommand::CommandQuery(id.toStdString()).uri());
        if (info.isValid()) {
            return info.title.qTranslatedWithoutMnemonic();
        }
    }
    return id;
}

void MenusPreferencesModel::collectNodes(const QList<MenuNode>& items, Nodes& nodes)
{
    for (const MenuNode& node : items) {
        if (node.id != IUiCustomization::SEPARATOR && !nodes.contains(node.id)) {
            nodes.insert(node.id, node);
        }
        collectNodes(node.items, nodes);
    }
}

void MenusPreferencesModel::appendMenu(QList<Row>& rows, const QString& modelId, const QString& menuKey, const QList<MenuNode>& items,
                                       const Nodes& nodes, int level, QSet<QString>& path)
{
    QStringList ids;
    for (const MenuNode& node : items) {
        ids << node.id;
    }

    const QStringList layout = customization()->layout(menuKey, ids);
    for (int i = 0; i < layout.size(); ++i) {
        const QString& id = layout.at(i);
        const auto node = nodes.constFind(id);
        const bool isMenu = id.startsWith(IUiCustomization::CUSTOM_MENU_PREFIX) || (node != nodes.constEnd() && node->isMenu);
        if (isMenu && path.contains(id)) {
            continue;
        }

        Row row;
        row.modelId = modelId;
        row.parentKey = menuKey;
        row.menuKey = isMenu ? modelId + '/' + id : QString();
        row.id = id;
        row.position = i;
        row.level = level;
        row.isMenu = isMenu;
        row.title = id == IUiCustomization::SEPARATOR ? QString() : itemTitle(modelId, id, nodes);

        const bool isOpen = !m_searchText.isEmpty() || m_expanded.contains(row.menuKey);
        rows << row;
        if (isMenu && isOpen) {
            path.insert(id);
            appendMenu(rows, modelId, row.menuKey, node != nodes.constEnd() ? node->items : QList<MenuNode>(), nodes, level + 1, path);
            path.remove(id);
        }
    }
}

void MenusPreferencesModel::updateRows()
{
    //! NOTE The menu bar first, then the other menus, then the toolbars
    QStringList modelIds = customization()->modelIds();
    std::stable_sort(modelIds.begin(), modelIds.end(), [this](const QString& a, const QString& b) {
        auto rank = [this](const QString& id) {
            return id.endsWith(APP_MENU) ? 0 : customization()->isToolBar(id) ? 2 : 1;
        };
        const int rankA = rank(a);
        const int rankB = rank(b);
        return rankA != rankB ? rankA < rankB : QString::localeAwareCompare(modelTitle(a), modelTitle(b)) < 0;
    });

    QList<Row> rows;
    for (const QString& modelId : modelIds) {
        const QList<MenuNode> items = customization()->modelItems(modelId);

        Row row;
        row.modelId = modelId;
        row.menuKey = modelId;
        row.isMenu = true;
        row.title = modelTitle(modelId);
        rows << row;

        if (!m_searchText.isEmpty() || m_expanded.contains(modelId)) {
            Nodes nodes;
            collectNodes(items, nodes);
            QSet<QString> path;
            appendMenu(rows, modelId, modelId, items, nodes, 1, path);
        }
    }

    if (!m_searchText.isEmpty()) {
        //! NOTE Keep what matches and the menus it is in
        const QString text = m_searchText.toLower();
        QList<Row> found;
        QSet<QString> keepMenus;
        for (auto it = rows.crbegin(); it != rows.crend(); ++it) {
            const bool matches = it->title.toLower().contains(text) || it->id.toLower().contains(text);
            if (matches || (it->isMenu && keepMenus.contains(it->menuKey))) {
                found.prepend(*it);
                keepMenus.insert(it->parentKey);
            }
        }
        rows = found;
    }

    //! NOTE Keep the current row current
    QString currentKey;
    int currentPosition = -1;
    if (const Row* row = current()) {
        currentKey = row->parentKey.isEmpty() ? row->menuKey : row->parentKey;
        currentPosition = row->parentKey.isEmpty() ? -1 : row->position;
    }

    m_currentRow = -1;
    replaceRows(m_rows, rows, [](const Row& a, const Row& b) {
        return a.modelId == b.modelId && a.parentKey == b.parentKey && a.menuKey == b.menuKey && a.id == b.id;
    });

    if (!currentKey.isEmpty()) {
        select(currentKey, currentPosition);
    }
    emit currentRowChanged();
}

//! The row at this place in this menu, or the nearest one above it, or the menu itself
void MenusPreferencesModel::select(const QString& menuKey, int position)
{
    int best = -1;
    for (int i = 0; i < m_rows.size(); ++i) {
        const Row& row = m_rows.at(i);
        if (row.menuKey == menuKey && best < 0) {
            best = i;
        } else if (row.parentKey == menuKey && row.position <= position) {
            best = i;
        }
    }
    setCurrentRow(best);
}

QVariant MenusPreferencesModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) {
        return QVariant();
    }

    const Row& row = m_rows.at(index.row());
    switch (role) {
    case TitleRole: return row.title;
    case LevelRole: return row.level;
    case IsMenuRole: return row.isMenu;
    case IsSeparatorRole: return row.id == IUiCustomization::SEPARATOR;
    case IsExpandedRole: return !m_searchText.isEmpty() || m_expanded.contains(row.menuKey);
    case IdRole: return row.id;
    case IsArchivedRole: return !row.id.isEmpty() && customization()->isArchived(row.id);
    case IsModifiedRole:
        return (row.isMenu && customization()->isLayoutModified(row.menuKey))
               || (row.level == 0 && customization()->isModelModified(row.modelId))
               || (!row.id.isEmpty() && !customization()->title(row.modelId, row.id).isEmpty());
    case ShortcutRole:
        if (row.id.startsWith("command://")) {
            return shortcuts::sequencesToNativeText(shortcutsRegister()->shortcut(rcommand::Command(row.id.toStdString())).sequences);
        }
        return QString();
    }

    return QVariant();
}

int MenusPreferencesModel::rowCount(const QModelIndex&) const
{
    return static_cast<int>(m_rows.size());
}

QHash<int, QByteArray> MenusPreferencesModel::roleNames() const
{
    return {
        { TitleRole, "titleRole" },
        { LevelRole, "levelRole" },
        { IsMenuRole, "isMenuRole" },
        { IsSeparatorRole, "isSeparatorRole" },
        { IsExpandedRole, "isExpandedRole" },
        { IsModifiedRole, "isModifiedRole" },
        { IsArchivedRole, "isArchivedRole" },
        { ShortcutRole, "shortcutRole" },
        { IdRole, "idRole" },
    };
}

int MenusPreferencesModel::currentRow() const
{
    return m_currentRow;
}

void MenusPreferencesModel::setCurrentRow(int row)
{
    if (m_currentRow == row) {
        return;
    }
    m_currentRow = row;
    emit currentRowChanged();
}

QString MenusPreferencesModel::searchText() const
{
    return m_searchText;
}

void MenusPreferencesModel::setSearchText(const QString& text)
{
    if (m_searchText == text) {
        return;
    }
    m_searchText = text;
    updateRows();
    emit searchTextChanged();
}

void MenusPreferencesModel::toggleExpanded(int row)
{
    if (row < 0 || row >= m_rows.size() || !m_rows.at(row).isMenu) {
        return;
    }

    const QString key = m_rows.at(row).menuKey;
    if (!m_expanded.remove(key)) {
        m_expanded.insert(key);
    }
    updateRows();
}

// ---------------------------------------------------------------- what can be done

const MenusPreferencesModel::Row* MenusPreferencesModel::current() const
{
    return m_currentRow >= 0 && m_currentRow < m_rows.size() ? &m_rows.at(m_currentRow) : nullptr;
}

//! The row next to the current one in the same menu
int MenusPreferencesModel::siblingRow(int direction) const
{
    const Row* row = current();
    if (!row || row->parentKey.isEmpty()) {
        return -1;
    }
    for (int i = m_currentRow + direction; i >= 0 && i < m_rows.size(); i += direction) {
        const Row& other = m_rows.at(i);
        if (other.level < row->level) {
            break;
        }
        if (other.parentKey == row->parentKey && other.level == row->level) {
            return i;
        }
    }
    return -1;
}

MenusPreferencesModel::Target MenusPreferencesModel::addTarget() const
{
    const Row* row = current();
    if (!row) {
        return {};
    }
    //! NOTE Into an open menu, and into one that has nothing yet, as a new one
    const bool isInside = row->parentKey.isEmpty()
                          || (row->isMenu && (m_expanded.contains(row->menuKey) || layout(row->modelId, row->menuKey).isEmpty()));
    if (isInside) {
        return { row->menuKey, 0 };
    }
    return { row->parentKey, row->position + 1 };
}

bool MenusPreferencesModel::canEdit() const
{
    const Row* row = current();
    return row && !row->parentKey.isEmpty();
}

bool MenusPreferencesModel::canAdd() const
{
    return current() != nullptr;
}

bool MenusPreferencesModel::canAddMenu() const
{
    return current() && !customization()->isToolBar(current()->modelId);
}

bool MenusPreferencesModel::canRename() const
{
    return canEdit() && current()->id != IUiCustomization::SEPARATOR;
}

bool MenusPreferencesModel::canMoveUp() const
{
    return siblingRow(-1) >= 0;
}

bool MenusPreferencesModel::canMoveDown() const
{
    return siblingRow(1) >= 0;
}

bool MenusPreferencesModel::canMoveIn() const
{
    const int previous = siblingRow(-1);
    return previous >= 0 && m_rows.at(previous).isMenu;
}

bool MenusPreferencesModel::canMoveOut() const
{
    return canEdit() && current()->parentKey != current()->modelId;
}

bool MenusPreferencesModel::canReset() const
{
    return current() && customization()->isModelModified(current()->modelId);
}

bool MenusPreferencesModel::isAnyModified() const
{
    const QStringList ids = customization()->modelIds();
    return std::any_of(ids.begin(), ids.end(), [this](const QString& id) { return customization()->isModelModified(id); });
}

QString MenusPreferencesModel::currentTitle() const
{
    return current() ? current()->title : QString();
}

// ---------------------------------------------------------------- changes

QStringList MenusPreferencesModel::sourceIds(const QString& modelId, const QString& menuKey) const
{
    const QList<MenuNode> items = customization()->modelItems(modelId);
    QStringList ids;
    if (menuKey == modelId) {
        for (const MenuNode& node : items) {
            ids << node.id;
        }
        return ids;
    }

    Nodes nodes;
    collectNodes(items, nodes);
    for (const MenuNode& node : nodes.value(menuKey.mid(modelId.size() + 1)).items) {
        ids << node.id;
    }
    return ids;
}

QStringList MenusPreferencesModel::layout(const QString& modelId, const QString& menuKey) const
{
    return customization()->layout(menuKey, sourceIds(modelId, menuKey));
}

QStringList MenusPreferencesModel::layout(const Row& row) const
{
    return layout(row.modelId, row.parentKey);
}

void MenusPreferencesModel::insert(const QString& id)
{
    const Target target = addTarget();
    if (!target.isValid()) {
        return;
    }

    const QString modelId = current()->modelId;
    QStringList ids = layout(modelId, target.menuKey);
    int position = target.position;

    //! NOTE An item can be in a menu only once, so adding it again moves it
    if (id != IUiCustomization::SEPARATOR) {
        const qsizetype existing = ids.indexOf(id);
        if (existing >= 0) {
            ids.removeAt(existing);
            position -= existing < position ? 1 : 0;
        }
    }

    ids.insert(position, id);
    m_expanded.insert(target.menuKey);
    customization()->setLayout(target.menuKey, ids, sourceIds(modelId, target.menuKey));
    select(target.menuKey, position);
}

void MenusPreferencesModel::addCommand(const QString& commandQuery)
{
    if (!commandQuery.isEmpty()) {
        insert(commandQuery);
    }
}

void MenusPreferencesModel::addSeparator()
{
    insert(IUiCustomization::SEPARATOR);
}

void MenusPreferencesModel::addMenu(const QString& title)
{
    if (!canAddMenu() || title.trimmed().isEmpty()) {
        return;
    }
    insert(customization()->addCustomMenu(title.trimmed()));
}

void MenusPreferencesModel::rename(const QString& title)
{
    if (canRename()) {
        customization()->setTitle(current()->modelId, current()->id, title.trimmed());
    }
}

void MenusPreferencesModel::remove()
{
    if (!canEdit()) {
        return;
    }

    const Row row = *current();
    QStringList ids = layout(row);
    ids.removeAt(row.position);
    customization()->setLayout(row.parentKey, ids, sourceIds(row.modelId, row.parentKey));
}

void MenusPreferencesModel::moveUp()
{
    const int sibling = siblingRow(-1);
    if (sibling < 0) {
        return;
    }
    const Row row = *current();
    const int position = m_rows.at(sibling).position;
    QStringList ids = layout(row);
    ids.move(row.position, position);
    customization()->setLayout(row.parentKey, ids, sourceIds(row.modelId, row.parentKey));
    select(row.parentKey, position);
}

void MenusPreferencesModel::moveDown()
{
    const int sibling = siblingRow(1);
    if (sibling < 0) {
        return;
    }
    const Row row = *current();
    const int position = m_rows.at(sibling).position;
    QStringList ids = layout(row);
    ids.move(row.position, position);
    customization()->setLayout(row.parentKey, ids, sourceIds(row.modelId, row.parentKey));
    select(row.parentKey, position);
}

void MenusPreferencesModel::moveIn()
{
    if (!canMoveIn()) {
        return;
    }
    const Row row = *current();
    const QString menuKey = m_rows.at(siblingRow(-1)).menuKey;

    QStringList targetIds = layout(row.modelId, menuKey);
    if (row.id != IUiCustomization::SEPARATOR) {
        targetIds.removeAll(row.id);
    }
    targetIds << row.id;

    QStringList ids = layout(row);
    ids.removeAt(row.position);

    m_expanded.insert(menuKey);
    customization()->setLayout(menuKey, targetIds, sourceIds(row.modelId, menuKey));
    customization()->setLayout(row.parentKey, ids, sourceIds(row.modelId, row.parentKey));
    select(menuKey, static_cast<int>(targetIds.size()) - 1);
}

void MenusPreferencesModel::moveOut()
{
    if (!canMoveOut()) {
        return;
    }
    const Row row = *current();

    //! NOTE The row of the menu that this row is in
    int menuRow = m_currentRow;
    while (menuRow >= 0 && m_rows.at(menuRow).menuKey != row.parentKey) {
        --menuRow;
    }
    if (menuRow < 0 || m_rows.at(menuRow).parentKey.isEmpty()) {
        return;
    }
    const Row menu = m_rows.at(menuRow);

    QStringList targetIds = layout(menu);
    int position = menu.position + 1;
    if (row.id != IUiCustomization::SEPARATOR) {
        const qsizetype existing = targetIds.indexOf(row.id);
        if (existing >= 0) {
            targetIds.removeAt(existing);
            position -= existing < position ? 1 : 0;
        }
    }
    targetIds.insert(position, row.id);

    QStringList ids = layout(row);
    ids.removeAt(row.position);

    customization()->setLayout(menu.parentKey, targetIds, sourceIds(menu.modelId, menu.parentKey));
    customization()->setLayout(row.parentKey, ids, sourceIds(row.modelId, row.parentKey));
    select(menu.parentKey, position);
}

void MenusPreferencesModel::resetCurrentMenu()
{
    if (current()) {
        customization()->resetModel(current()->modelId);
    }
}

void MenusPreferencesModel::resetAll()
{
    customization()->resetMenus();
}

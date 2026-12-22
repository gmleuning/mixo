/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "uicustomization.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>

#include "global/settings.h"

#include "../uierrors.h"

#include "log.h"

using namespace muse;
using namespace muse::ui;

static const Settings::Key MENUS_KEY("ui", "ui/customization/menus");
static const Settings::Key ARCHIVE_KEY("ui", "ui/customization/archive");
static const Settings::Key ARCHIVE_OPEN_KEY("ui", "ui/customization/archiveOpen");

static const QString SHIPPED_MODELS_PATH(":/configs/menus.json");

static const QString LAYOUTS("layouts");
static const QString REMOVED("removed");
static const QString TITLES("titles");
static const QString MENUS("menus");

//! NOTE The way back: these can't be archived, or a click too many would lock the user out
static const QString SETTINGS_COMMAND("command://app/preferences");
static const QSet<QString> ALWAYS_SHOWN {
    SETTINGS_COMMAND,
    "command://app/toggle-archive",
    "command://app/pick-for-archive",
    "command://app/archive-preferences",
    "settings:archive",
    "settings:advanced"
};

static QMap<QString, QStringList> toListMap(const QJsonValue& value)
{
    QMap<QString, QStringList> result;
    const QJsonObject obj = value.toObject();
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        QStringList list;
        for (const QJsonValue& v : it.value().toArray()) {
            list << v.toString();
        }
        result.insert(it.key(), list);
    }
    return result;
}

static QMap<QString, QString> toStringMap(const QJsonValue& value)
{
    QMap<QString, QString> result;
    const QJsonObject obj = value.toObject();
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        result.insert(it.key(), it.value().toString());
    }
    return result;
}

static QJsonObject toJson(const QMap<QString, QStringList>& map)
{
    QJsonObject obj;
    for (auto it = map.begin(); it != map.end(); ++it) {
        obj.insert(it.key(), QJsonArray::fromStringList(it.value()));
    }
    return obj;
}

static QJsonObject toJson(const QMap<QString, QString>& map)
{
    QJsonObject obj;
    for (auto it = map.begin(); it != map.end(); ++it) {
        obj.insert(it.key(), it.value());
    }
    return obj;
}

static QJsonArray toJson(const QList<MenuNode>& nodes)
{
    QJsonArray arr;
    for (const MenuNode& node : nodes) {
        QJsonObject obj;
        obj.insert("id", node.id);
        if (!node.title.isEmpty()) {
            obj.insert("title", node.title);
        }
        if (node.isMenu) {
            obj.insert("items", toJson(node.items));
        }
        arr.append(obj);
    }
    return arr;
}

static QList<MenuNode> toNodes(const QJsonArray& arr)
{
    QList<MenuNode> nodes;
    for (const QJsonValue& value : arr) {
        const QJsonObject obj = value.toObject();
        MenuNode node;
        node.id = obj.value("id").toString();
        node.title = obj.value("title").toString();
        node.isMenu = obj.contains("items");
        node.items = toNodes(obj.value("items").toArray());
        nodes << node;
    }
    return nodes;
}

//! No separator at the start, at the end, or next to another one
static QStringList withoutLooseSeparators(const QStringList& ids)
{
    QStringList result;
    for (const QString& id : ids) {
        if (id == IUiCustomization::SEPARATOR && (result.isEmpty() || result.last() == IUiCustomization::SEPARATOR)) {
            continue;
        }
        result << id;
    }
    while (!result.isEmpty() && result.last() == IUiCustomization::SEPARATOR) {
        result.removeLast();
    }
    return result;
}

UiCustomization::UiCustomization(QObject* parent)
    : QObject(parent)
{
}

void UiCustomization::init()
{
    settings()->setDefaultValue(MENUS_KEY, Val(std::string()));
    settings()->setDefaultValue(ARCHIVE_KEY, Val(std::string()));
    settings()->setDefaultValue(ARCHIVE_OPEN_KEY, Val(false));

    settings()->setDescription(MENUS_KEY, "Changes to the menus and toolbars (JSON)");
    settings()->setDescription(ARCHIVE_KEY, "What is in the archive (JSON)");
    settings()->setDescription(ARCHIVE_OPEN_KEY, "Show what is in the archive, until the next start");

    //! NOTE The archive is only opened for a while, so every start begins with a closed one
    if (settings()->value(ARCHIVE_OPEN_KEY).toBool()) {
        settings()->setLocalValue(ARCHIVE_OPEN_KEY, Val(false));
    }

    settings()->valueChanged(MENUS_KEY).onReceive(this, [this](const Val&) {
        readMenus();
        m_menusChanged.notify();
    });

    settings()->valueChanged(ARCHIVE_KEY).onReceive(this, [this](const Val&) {
        readArchive();
        emit archiveStateChanged();
        m_archiveChanged.notify();
    });

    settings()->valueChanged(ARCHIVE_OPEN_KEY).onReceive(this, [this](const Val&) {
        readArchive();
        emit archiveStateChanged();
        m_archiveChanged.notify();
    });

    loadShippedModels();
    readMenus();
    readArchive();
}

QString UiCustomization::modelIdOf(const QString& menuKey)
{
    return menuKey.section('/', 0, 0);
}

// ---------------------------------------------------------------- menus

void UiCustomization::readMenus()
{
    const QByteArray data = QByteArray::fromStdString(settings()->value(MENUS_KEY).toString());
    const QJsonObject root = QJsonDocument::fromJson(data).object();

    m_layouts = toListMap(root.value(LAYOUTS));
    m_removed = toListMap(root.value(REMOVED));
    m_titles = toStringMap(root.value(TITLES));
    m_customMenus = toStringMap(root.value(MENUS));
}

void UiCustomization::saveMenus()
{
    QJsonObject root;
    if (!m_layouts.isEmpty()) {
        root.insert(LAYOUTS, toJson(m_layouts));
    }
    if (!m_removed.isEmpty()) {
        root.insert(REMOVED, toJson(m_removed));
    }
    if (!m_titles.isEmpty()) {
        root.insert(TITLES, toJson(m_titles));
    }
    if (!m_customMenus.isEmpty()) {
        root.insert(MENUS, toJson(m_customMenus));
    }

    const QByteArray data = root.isEmpty() ? QByteArray() : QJsonDocument(root).toJson(QJsonDocument::Compact);
    settings()->setSharedValue(MENUS_KEY, Val(data.toStdString()));
}

QStringList UiCustomization::layout(const QString& menuKey, const QStringList& sourceIds) const
{
    const auto it = m_layouts.constFind(menuKey);
    if (it == m_layouts.constEnd()) {
        return sourceIds;
    }

    QStringList result = it.value();
    const QStringList removed = m_removed.value(menuKey);

    //! NOTE Items the user has never seen in this menu (a new effect, a new version of the program)
    //! go after the item they follow in the original menu
    QString previous;
    for (const QString& id : sourceIds) {
        if (id == SEPARATOR) {
            continue;
        }
        if (!result.contains(id) && !removed.contains(id)) {
            const qsizetype previousIndex = previous.isEmpty() ? -1 : result.indexOf(previous);
            result.insert(previousIndex >= 0 ? previousIndex + 1 : (previous.isEmpty() ? 0 : result.size()), id);
        }
        if (result.contains(id)) {
            previous = id;
        }
    }

    return result;
}

QStringList UiCustomization::arrange(const QString& menuKey, const QStringList& sourceIds) const
{
    QStringList result = layout(menuKey, sourceIds);

    bool isFiltered = false;
    if (!m_isArchiveOpen && !m_archivedSet.isEmpty()) {
        const qsizetype count = result.size();
        result.removeIf([this](const QString& id) { return isHidden(id); });
        isFiltered = result.size() != count;
    }

    return isFiltered || m_layouts.contains(menuKey) ? withoutLooseSeparators(result) : result;
}

bool UiCustomization::isLayoutModified(const QString& menuKey) const
{
    return m_layouts.contains(menuKey);
}

void UiCustomization::setLayout(const QString& menuKey, const QStringList& layout, const QStringList& sourceIds)
{
    QStringList removed;
    for (const QString& id : sourceIds) {
        if (id != SEPARATOR && !layout.contains(id) && !removed.contains(id)) {
            removed << id;
        }
    }
    //! NOTE What was removed earlier may be missing from the source right now (an effect that is switched off)
    for (const QString& id : m_removed.value(menuKey)) {
        if (!layout.contains(id) && !removed.contains(id)) {
            removed << id;
        }
    }

    if (layout == sourceIds) {
        m_layouts.remove(menuKey);
    } else {
        m_layouts.insert(menuKey, layout);
    }

    if (removed.isEmpty()) {
        m_removed.remove(menuKey);
    } else {
        m_removed.insert(menuKey, removed);
    }

    saveMenus();
}

void UiCustomization::resetLayout(const QString& menuKey)
{
    m_layouts.remove(menuKey);
    m_removed.remove(menuKey);
    saveMenus();
}

QString UiCustomization::title(const QString& modelId, const QString& itemId) const
{
    if (m_titles.isEmpty()) {
        return QString();
    }
    return m_titles.value(modelId + '/' + itemId);
}

void UiCustomization::setTitle(const QString& modelId, const QString& itemId, const QString& title)
{
    if (m_customMenus.contains(itemId)) {
        if (!title.isEmpty()) {
            m_customMenus.insert(itemId, title);
        }
    } else if (title.isEmpty()) {
        m_titles.remove(modelId + '/' + itemId);
    } else {
        m_titles.insert(modelId + '/' + itemId, title);
    }
    saveMenus();
}

QString UiCustomization::addCustomMenu(const QString& title)
{
    int number = 1;
    while (m_customMenus.contains(CUSTOM_MENU_PREFIX + QString::number(number))) {
        ++number;
    }

    const QString id = CUSTOM_MENU_PREFIX + QString::number(number);
    m_customMenus.insert(id, title);
    saveMenus();
    return id;
}

QString UiCustomization::customMenuTitle(const QString& menuId) const
{
    return m_customMenus.value(menuId);
}

bool UiCustomization::isModelModified(const QString& modelId) const
{
    auto contains = [&modelId](const QStringList& keys) {
        return std::any_of(keys.begin(), keys.end(), [&modelId](const QString& key) { return modelIdOf(key) == modelId; });
    };
    return contains(m_layouts.keys()) || contains(m_titles.keys());
}

void UiCustomization::resetModel(const QString& modelId)
{
    auto removeModel = [&modelId](auto& map) {
        const QStringList keys = map.keys();
        for (const QString& key : keys) {
            if (modelIdOf(key) == modelId) {
                map.remove(key);
            }
        }
    };
    removeModel(m_layouts);
    removeModel(m_removed);
    removeModel(m_titles);

    //! NOTE Forget the submenus that no menu shows anymore
    const QStringList customMenus = m_customMenus.keys();
    for (const QString& id : customMenus) {
        const bool isUsed = std::any_of(m_layouts.begin(), m_layouts.end(), [&id](const QStringList& layout) {
            return layout.contains(id);
        });
        if (!isUsed) {
            m_customMenus.remove(id);
        }
    }

    saveMenus();
}

void UiCustomization::resetMenus()
{
    m_layouts.clear();
    m_removed.clear();
    m_titles.clear();
    m_customMenus.clear();
    saveMenus();
}

QString UiCustomization::menusAsText() const
{
    const QByteArray data = QByteArray::fromStdString(settings()->value(MENUS_KEY).toString());
    return data.isEmpty() ? QString("{\n}\n") : QString::fromUtf8(QJsonDocument::fromJson(data).toJson(QJsonDocument::Indented));
}

Ret UiCustomization::setMenusFromText(const QString& text)
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(text.toUtf8(), &error);
    if (!doc.isObject()) {
        return make_ret(Ret::Code::UnknownError, error.errorString().toStdString());
    }

    const QByteArray data = doc.object().isEmpty() ? QByteArray() : doc.toJson(QJsonDocument::Compact);
    settings()->setSharedValue(MENUS_KEY, Val(data.toStdString()));
    return make_ok();
}

async::Notification UiCustomization::menusChanged() const
{
    return m_menusChanged;
}

// ---------------------------------------------------------------- the menus the program has

void UiCustomization::loadShippedModels()
{
    QFile file(SHIPPED_MODELS_PATH);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }

    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    for (auto it = root.begin(); it != root.end(); ++it) {
        const QJsonObject obj = it.value().toObject();
        Model model;
        model.isToolBar = obj.value("toolbar").toBool();
        model.items = toNodes(obj.value("items").toArray());
        if (!m_models.contains(it.key())) {
            m_models.insert(it.key(), model);
        }
    }
}

void UiCustomization::registerModel(const QString& modelId, const QList<MenuNode>& items, bool isToolBar)
{
    //! NOTE A context menu without items has nothing to say, keep what was known
    if (items.isEmpty() && m_models.contains(modelId)) {
        return;
    }

    m_models.insert(modelId, Model { items, isToolBar });
}

QStringList UiCustomization::modelIds() const
{
    return m_models.keys();
}

bool UiCustomization::isToolBar(const QString& modelId) const
{
    return m_models.value(modelId).isToolBar;
}

QList<MenuNode> UiCustomization::modelItems(const QString& modelId) const
{
    return m_models.value(modelId).items;
}

QString UiCustomization::modelsAsText() const
{
    QJsonObject root;
    for (auto it = m_models.begin(); it != m_models.end(); ++it) {
        QJsonObject obj;
        if (it->isToolBar) {
            obj.insert("toolbar", true);
        }
        obj.insert("items", toJson(it->items));
        root.insert(it.key(), obj);
    }
    return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

// ---------------------------------------------------------------- archive

void UiCustomization::readArchive()
{
    const QByteArray data = QByteArray::fromStdString(settings()->value(ARCHIVE_KEY).toString());

    m_archivedKeys.clear();
    for (const QJsonValue& value : QJsonDocument::fromJson(data).array()) {
        const QString key = value.toString();
        if (canBeArchived(key) && !m_archivedKeys.contains(key)) {
            m_archivedKeys << key;
        }
    }

    m_archivedSet = QSet<QString>(m_archivedKeys.begin(), m_archivedKeys.end());
    m_isArchiveOpen = settings()->value(ARCHIVE_OPEN_KEY).toBool();
}

bool UiCustomization::isArchiveOpen() const
{
    return m_isArchiveOpen;
}

void UiCustomization::setIsArchiveOpen(bool open)
{
    settings()->setSharedValue(ARCHIVE_OPEN_KEY, Val(open));
}

QStringList UiCustomization::archivedKeys() const
{
    return m_archivedKeys;
}

void UiCustomization::setArchivedKeys(const QStringList& keys)
{
    const QByteArray data = keys.isEmpty()
                            ? QByteArray()
                            : QJsonDocument(QJsonArray::fromStringList(keys)).toJson(QJsonDocument::Compact);
    settings()->setSharedValue(ARCHIVE_KEY, Val(data.toStdString()));
}

bool UiCustomization::isArchived(const QString& key) const
{
    return m_archivedSet.contains(key);
}

void UiCustomization::setIsArchived(const QString& key, bool archived)
{
    if (isArchived(key) == archived || (archived && !canBeArchived(key))) {
        return;
    }

    QStringList keys = m_archivedKeys;
    if (archived) {
        keys << key;
    } else {
        keys.removeAll(key);
    }
    setArchivedKeys(keys);
}

static bool containsItem(const QList<MenuNode>& items, const QString& id)
{
    return std::any_of(items.begin(), items.end(), [&id](const MenuNode& node) {
        return node.id == id || containsItem(node.items, id);
    });
}

static bool isMenuWithItem(const QList<MenuNode>& items, const QString& menuId, const QString& id)
{
    return std::any_of(items.begin(), items.end(), [&](const MenuNode& node) {
        return node.isMenu && ((node.id == menuId && containsItem(node.items, id)) || isMenuWithItem(node.items, menuId, id));
    });
}

bool UiCustomization::canBeArchived(const QString& key) const
{
    if (key.isEmpty() || key == SEPARATOR || ALWAYS_SHOWN.contains(key)) {
        return false;
    }

    //! NOTE The same goes for the menu that the settings are in
    return std::none_of(m_models.begin(), m_models.end(), [&key](const Model& model) {
        return isMenuWithItem(model.items, key, SETTINGS_COMMAND);
    });
}

bool UiCustomization::isHidden(const QString& key) const
{
    return !m_isArchiveOpen && m_archivedSet.contains(key);
}

QStringList UiCustomization::hiddenKeys() const
{
    return m_isArchiveOpen ? QStringList() : m_archivedKeys;
}

bool UiCustomization::isPicking() const
{
    return m_isPicking;
}

void UiCustomization::setIsPicking(bool picking)
{
    if (m_isPicking == picking) {
        return;
    }

    m_isPicking = picking;
    emit archiveStateChanged();
    m_archiveChanged.notify();
}

async::Notification UiCustomization::archiveChanged() const
{
    return m_archiveChanged;
}

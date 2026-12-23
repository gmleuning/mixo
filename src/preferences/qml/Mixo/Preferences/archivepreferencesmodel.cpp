/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "archivepreferencesmodel.h"

#include <functional>

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>

#include "framework/global/translation.h"

#include "appshell/appshelltypes.h"

#include "log.h"

using namespace au::appshell;
using namespace muse;
using namespace muse::ui;

static const QString ASPECTS_PATH(":/configs/archive_aspects.json");

ArchivePreferencesModel::ArchivePreferencesModel(QObject* parent)
    : RowsListModel(parent)
{
}

void ArchivePreferencesModel::load()
{
    loadSections();
    updateRows();

    customization()->archiveChanged().onNotify(this, [this]() {
        if (m_onlyArchived) {
            updateRows();
        } else if (!m_rows.isEmpty()) {
            emit dataChanged(index(0), index(rowCount() - 1));
        }
        emit archiveChanged();
    }, async::Asyncable::Mode::SetReplace);

    emit archiveChanged();
}

void ArchivePreferencesModel::loadSections()
{
    const Section menus = menuItems();

    QSet<QString> keys;
    for (const Row& row : menus.rows) {
        keys.insert(row.keys.first());
    }
    //! NOTE Also the commands that are not in a menu now
    for (const rcommand::CommandInfo& info : commandsRegister()->commandInfoList()) {
        keys.insert(QString::fromStdString(info.command.toString()));
    }

    m_sections = { aspects(keys.values()), panels(), settingsPages(), menus };
}

ArchivePreferencesModel::Section ArchivePreferencesModel::aspects(const QStringList& allKeys) const
{
    Section section { muse::qtrc("preferences", "Aspects of the program"), {} };

    QFile file(ASPECTS_PATH);
    if (!file.open(QIODevice::ReadOnly)) {
        LOGE() << "Couldn't read " << ASPECTS_PATH;
        return section;
    }

    for (const QJsonValue& value : QJsonDocument::fromJson(file.readAll()).array()) {
        const QJsonObject obj = value.toObject();
        Row row;
        row.title = muse::qtrc("preferences", obj.value("title").toString().toUtf8().constData());
        row.description = muse::qtrc("preferences", obj.value("description").toString().toUtf8().constData());

        for (const QJsonValue& keyValue : obj.value("keys").toArray()) {
            const QString key = keyValue.toString();
            if (!key.contains('*')) {
                row.keys << key;
                continue;
            }
            const QRegularExpression pattern(QRegularExpression::anchoredPattern(QRegularExpression::escape(key).replace("\\*", ".*")));
            for (const QString& candidate : allKeys) {
                if (pattern.match(candidate).hasMatch()) {
                    row.keys << candidate;
                }
            }
        }

        row.keys.removeIf([this](const QString& key) { return !customization()->canBeArchived(key); });
        row.keys.removeDuplicates();
        if (!row.keys.isEmpty()) {
            section.rows << row;
        }
    }

    return section;
}

ArchivePreferencesModel::Section ArchivePreferencesModel::panels() const
{
    auto row = [](const QString& title, const DockName& name) {
        return Row { title, QString(), { IUiCustomization::ARCHIVE_PANEL_PREFIX + name } };
    };

    return {
        muse::qtrc("preferences", "Panels and toolbars"),
        {
            row(muse::qtrc("preferences", "Tracks panel"), TRACKS_PANEL_NAME),
            row(muse::qtrc("preferences", "History panel"), HISTORY_PANEL_NAME),
            row(muse::qtrc("preferences", "Playback meter panel"), PLAYBACK_METER_PANEL_NAME),
            row(muse::qtrc("preferences", "Macros panel"), MACRO_MANAGER_PANEL_NAME),
            row(muse::qtrc("preferences", "Project toolbar"), PROJECT_TOOLBAR_NAME),
            row(muse::qtrc("preferences", "Playback toolbar"), PLAYBACK_TOOLBAR_NAME),
            row(muse::qtrc("preferences", "Undo and redo toolbar"), UNDO_REDO_TOOLBAR_NAME),
            row(muse::qtrc("preferences", "Workspaces toolbar"), WORKSPACES_TOOLBAR_NAME),
            row(muse::qtrc("preferences", "Status bar"), PROJECT_STATUSBAR_NAME),
        }
    };
}

ArchivePreferencesModel::Section ArchivePreferencesModel::settingsPages() const
{
    auto row = [](const QString& title, const QString& pageId) {
        return Row { title, QString(), { IUiCustomization::ARCHIVE_SETTINGS_PREFIX + pageId } };
    };

    return {
        muse::qtrc("preferences", "Settings pages"),
        {
            row(muse::qtrc("preferences", "General"), "general"),
            row(muse::qtrc("preferences", "Appearance"), "appearance"),
            row(muse::qtrc("preferences", "Colors"), "colors"),
            row(muse::qtrc("preferences", "Audio settings"), "audio-settings"),
            row(muse::qtrc("preferences", "Audio editing"), "editing"),
            row(muse::qtrc("preferences", "Tracks"), "tracks"),
            row(muse::qtrc("preferences", "Playback/Recording"), "playback-recording"),
            row(muse::qtrc("preferences", "Spectral display"), "spectral-display"),
            row(muse::qtrc("preferences", "Music"), "music"),
            row(muse::qtrc("preferences", "Shortcuts"), "shortcuts"),
            row(muse::qtrc("preferences", "Menus and toolbars"), "menus"),
            row(muse::qtrc("preferences", "Plugins"), "plugin"),
        }
    };
}

ArchivePreferencesModel::Section ArchivePreferencesModel::menuItems() const
{
    Section section { muse::qtrc("preferences", "Menus, commands and buttons"), {} };
    QSet<QString> known;

    std::function<void(const QList<MenuNode>&, const QString&)> collect;
    collect = [&](const QList<MenuNode>& items, const QString& path) {
        for (const MenuNode& node : items) {
            const QString title = path.isEmpty() ? node.title : path + " › " + node.title;
            if (!node.title.isEmpty() && customization()->canBeArchived(node.id) && !known.contains(node.id)) {
                known.insert(node.id);
                section.rows << Row { title, QString(), { node.id } };
            }
            collect(node.items, title);
        }
    };

    //! NOTE The menu bar first: what is in it gets its path from there
    QStringList modelIds = customization()->modelIds();
    std::stable_partition(modelIds.begin(), modelIds.end(), [](const QString& id) { return id.endsWith("AppMenu"); });
    for (const QString& modelId : modelIds) {
        collect(customization()->modelItems(modelId), QString());
    }

    return section;
}

void ArchivePreferencesModel::updateRows()
{
    const QStringList words = m_searchText.toLower().split(' ', Qt::SkipEmptyParts);

    QList<Row> visibleRows;
    for (const Section& section : m_sections) {
        QList<Row> rows;
        for (const Row& row : section.rows) {
            if (m_onlyArchived && archivedCount(row) == 0) {
                continue;
            }
            const QString haystack = (section.title + ' ' + row.title + ' ' + row.description).toLower();
            if (std::all_of(words.begin(), words.end(), [&haystack](const QString& w) { return haystack.contains(w); })) {
                rows << row;
            }
        }
        if (!rows.isEmpty()) {
            visibleRows << Row { section.title, QString(), {} } << rows;
        }
    }

    replaceRows(m_rows, visibleRows, [](const Row& a, const Row& b) { return a.title == b.title && a.keys == b.keys; });
}

int ArchivePreferencesModel::archivedCount(const Row& row) const
{
    return static_cast<int>(std::count_if(row.keys.begin(), row.keys.end(), [this](const QString& key) {
        return customization()->isArchived(key);
    }));
}

QVariant ArchivePreferencesModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) {
        return QVariant();
    }

    const Row& row = m_rows.at(index.row());
    switch (role) {
    case TitleRole: return row.title;
    case DescriptionRole: return row.description;
    case IsSectionRole: return row.keys.isEmpty();
    case IsArchivedRole: return !row.keys.isEmpty() && archivedCount(row) == row.keys.size();
    case IsPartlyArchivedRole: {
        const int count = archivedCount(row);
        return count > 0 && count < row.keys.size();
    }
    }
    return QVariant();
}

int ArchivePreferencesModel::rowCount(const QModelIndex&) const
{
    return static_cast<int>(m_rows.size());
}

QHash<int, QByteArray> ArchivePreferencesModel::roleNames() const
{
    return {
        { TitleRole, "titleRole" },
        { DescriptionRole, "descriptionRole" },
        { IsSectionRole, "isSectionRole" },
        { IsArchivedRole, "isArchivedRole" },
        { IsPartlyArchivedRole, "isPartlyArchivedRole" },
    };
}

void ArchivePreferencesModel::toggle(int rowIndex)
{
    if (rowIndex < 0 || rowIndex >= m_rows.size()) {
        return;
    }

    const Row row = m_rows.at(rowIndex);
    const bool archive = archivedCount(row) < row.keys.size();

    //! NOTE All at once, so that the menus are rebuilt only once
    QStringList keys = customization()->archivedKeys();
    for (const QString& key : row.keys) {
        if (!archive) {
            keys.removeAll(key);
        } else if (!keys.contains(key)) {
            keys << key;
        }
    }
    customization()->setArchivedKeys(keys);
}

void ArchivePreferencesModel::startPicking()
{
    customization()->setIsPicking(true);
}

void ArchivePreferencesModel::emptyArchive()
{
    customization()->setArchivedKeys({});
}

bool ArchivePreferencesModel::isArchiveOpen() const
{
    return customization()->isArchiveOpen();
}

void ArchivePreferencesModel::setIsArchiveOpen(bool open)
{
    customization()->setIsArchiveOpen(open);
}

int ArchivePreferencesModel::archivedCount() const
{
    return static_cast<int>(customization()->archivedKeys().size());
}

QString ArchivePreferencesModel::searchText() const
{
    return m_searchText;
}

void ArchivePreferencesModel::setSearchText(const QString& text)
{
    if (m_searchText == text) {
        return;
    }
    m_searchText = text;
    updateRows();
    emit searchTextChanged();
}

bool ArchivePreferencesModel::onlyArchived() const
{
    return m_onlyArchived;
}

void ArchivePreferencesModel::setOnlyArchived(bool only)
{
    if (m_onlyArchived == only) {
        return;
    }
    m_onlyArchived = only;
    updateRows();
    emit onlyArchivedChanged();
}

/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "commandlistmodel.h"

#include <algorithm>

using namespace au::appshell;
using namespace muse::rcommand;

CommandListModel::CommandListModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

void CommandListModel::load()
{
    m_all.clear();
    for (const CommandInfo& info : commandsRegister()->commandInfoList()) {
        const QString title = info.title.qTranslatedWithoutMnemonic();
        if (!title.isEmpty()) {
            m_all << Row { QString::fromStdString(info.command.toString()), title, static_cast<int>(info.decoration.iconCode) };
        }
    }
    std::sort(m_all.begin(), m_all.end(), [](const Row& a, const Row& b) {
        const int order = QString::localeAwareCompare(a.title, b.title);
        return order != 0 ? order < 0 : a.command < b.command;
    });
    updateRows();
}

void CommandListModel::updateRows()
{
    const QStringList words = m_searchText.toLower().split(' ', Qt::SkipEmptyParts);

    beginResetModel();
    m_rows.clear();
    for (const Row& row : m_all) {
        const QString haystack = (row.title + ' ' + row.command).toLower();
        if (std::all_of(words.begin(), words.end(), [&haystack](const QString& w) { return haystack.contains(w); })) {
            m_rows << row;
        }
    }
    endResetModel();
}

bool CommandListModel::isCommand(const QString& text) const
{
    return text.startsWith("command://")
           && commandsRegister()->commandInfo(CommandQuery(text.trimmed().toStdString()).uri()).isValid();
}

QVariant CommandListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) {
        return QVariant();
    }

    const Row& row = m_rows.at(index.row());
    switch (role) {
    case CommandRole: return row.command;
    case TitleRole: return row.title;
    case IconRole: return row.icon;
    }
    return QVariant();
}

QString CommandListModel::firstCommand() const
{
    return m_rows.isEmpty() ? QString() : m_rows.first().command;
}

int CommandListModel::rowCount(const QModelIndex&) const
{
    return static_cast<int>(m_rows.size());
}

QHash<int, QByteArray> CommandListModel::roleNames() const
{
    return {
        { CommandRole, "commandRole" },
        { TitleRole, "titleRole" },
        { IconRole, "iconRole" },
    };
}

QString CommandListModel::searchText() const
{
    return m_searchText;
}

void CommandListModel::setSearchText(const QString& text)
{
    if (m_searchText == text) {
        return;
    }
    m_searchText = text;
    updateRows();
    emit searchTextChanged();
}

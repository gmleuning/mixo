/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "interfacesourcemodel.h"

#include <algorithm>

using namespace au::appshell;

InterfaceSourceModel::InterfaceSourceModel(QObject* parent)
    : QAbstractListModel(parent)
{
}

void InterfaceSourceModel::load()
{
    m_files = overrides()->files();
    updateRows();
}

void InterfaceSourceModel::updateRows()
{
    const QStringList words = m_searchText.toLower().split(' ', Qt::SkipEmptyParts);

    beginResetModel();
    m_rows.clear();
    for (const QString& file : m_files) {
        if (m_onlyChanged && !overrides()->isOverridden(file)) {
            continue;
        }

        //! NOTE In the contents too: a text that is visible in the interface leads to the file that shows it
        const bool matches = std::all_of(words.begin(), words.end(), [this, &file](const QString& word) {
            if (file.toLower().contains(word)) {
                return true;
            }
            if (word.size() < 3) {
                return false;
            }
            auto it = m_searchable.constFind(file);
            if (it == m_searchable.constEnd()) {
                it = m_searchable.insert(file, overrides()->text(file).toLower());
            }
            return it.value().contains(word);
        });
        if (matches) {
            m_rows << file;
        }
    }
    endResetModel();
}

QVariant InterfaceSourceModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) {
        return QVariant();
    }

    const QString& file = m_rows.at(index.row());
    switch (role) {
    case FileRole: return file;
    case NameRole: return file.section('/', -1);
    case FolderRole: return file.section('/', 0, -2);
    case IsChangedRole: return overrides()->isOverridden(file);
    }
    return QVariant();
}

int InterfaceSourceModel::rowCount(const QModelIndex&) const
{
    return static_cast<int>(m_rows.size());
}

QHash<int, QByteArray> InterfaceSourceModel::roleNames() const
{
    return {
        { FileRole, "fileRole" },
        { NameRole, "nameRole" },
        { FolderRole, "folderRole" },
        { IsChangedRole, "isChangedRole" },
    };
}

void InterfaceSourceModel::open(int row)
{
    if (row >= 0 && row < m_rows.size()) {
        m_currentFile = m_rows.at(row);
        emit currentFileChanged();
    }
}

QString InterfaceSourceModel::currentText() const
{
    return m_currentFile.isEmpty() ? QString() : overrides()->text(m_currentFile);
}

QString InterfaceSourceModel::save(const QString& text)
{
    if (m_currentFile.isEmpty()) {
        return QString();
    }

    const QString mistakes = overrides()->check(m_currentFile, text);
    if (!mistakes.isEmpty()) {
        return mistakes;
    }

    const muse::Ret ret = overrides()->save(m_currentFile, text);
    m_searchable.remove(m_currentFile);
    m_isRestartNeeded = m_isRestartNeeded || ret;
    emit dataChanged(index(0), index(rowCount() - 1));
    emit currentFileChanged();
    return ret ? QString() : QString::fromStdString(ret.toString());
}

QString InterfaceSourceModel::resetCurrent()
{
    const muse::Ret ret = overrides()->reset(m_currentFile);
    m_searchable.remove(m_currentFile);
    m_isRestartNeeded = m_isRestartNeeded || ret;
    emit dataChanged(index(0), index(rowCount() - 1));
    emit currentFileChanged();
    return ret ? QString() : QString::fromStdString(ret.toString());
}

QString InterfaceSourceModel::resetAll()
{
    const muse::Ret ret = overrides()->resetAll();
    m_searchable.clear();
    m_isRestartNeeded = m_isRestartNeeded || ret;
    updateRows();
    emit currentFileChanged();
    return ret ? QString() : QString::fromStdString(ret.toString());
}

QString InterfaceSourceModel::searchText() const
{
    return m_searchText;
}

void InterfaceSourceModel::setSearchText(const QString& text)
{
    if (m_searchText == text) {
        return;
    }
    m_searchText = text;
    updateRows();
    emit searchTextChanged();
}

bool InterfaceSourceModel::onlyChanged() const
{
    return m_onlyChanged;
}

void InterfaceSourceModel::setOnlyChanged(bool only)
{
    if (m_onlyChanged == only) {
        return;
    }
    m_onlyChanged = only;
    updateRows();
    emit onlyChangedChanged();
}

QString InterfaceSourceModel::currentFile() const
{
    return m_currentFile;
}

bool InterfaceSourceModel::isCurrentChanged() const
{
    return overrides()->isOverridden(m_currentFile);
}

bool InterfaceSourceModel::isRestartNeeded() const
{
    return m_isRestartNeeded;
}

bool InterfaceSourceModel::isSuspended() const
{
    return overrides()->isSuspended();
}

QString InterfaceSourceModel::folder() const
{
    return overrides()->folder().toQString();
}

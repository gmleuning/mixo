/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "interfacesourcemodel.h"

#include <algorithm>

#include <QRegularExpression>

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
    const QString phrase = m_searchText.toLower().trimmed();
    const QStringList words = phrase.split(' ', Qt::SkipEmptyParts);

    auto contents = [this](const QString& file) {
        auto it = m_searchable.constFind(file);
        if (it == m_searchable.constEnd()) {
            it = m_searchable.insert(file, overrides()->text(file).toLower());
        }
        return it.value();
    };

    beginResetModel();
    m_rows.clear();
    for (const QString& file : m_files) {
        if (m_onlyChanged && !overrides()->isOverridden(file)) {
            continue;
        }

        //! NOTE In the contents too: a text that is visible in the interface leads to the file that shows it
        const bool matches = std::all_of(words.begin(), words.end(), [&contents, &file](const QString& word) {
            return file.toLower().contains(word) || (word.size() >= 3 && contents(file).contains(word));
        });
        if (matches) {
            m_rows << file;
        }
    }

    //! NOTE First the files with this name, then those with exactly this text, then those that have the words somewhere
    auto rank = [&contents, &phrase](const QString& file) {
        return file.section('/', -1).toLower().contains(phrase) ? 0 : contents(file).contains(phrase) ? 1 : 2;
    };
    if (!phrase.isEmpty()) {
        std::stable_sort(m_rows.begin(), m_rows.end(), [&rank](const QString& a, const QString& b) { return rank(a) < rank(b); });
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
    case FolderRole: {
        //! NOTE The own modules go without their common prefix
        const QString folder = file.section('/', 0, -2);
        return folder.startsWith("Audacity/") ? folder.section('/', 1) : folder;
    }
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

int InterfaceSourceModel::openStartupError()
{
    setOnlyChanged(true);

    static const QRegularExpression place("^(.+\\.qml):(\\d+)");
    const QRegularExpressionMatch match = place.match(startupError());
    const int row = match.hasMatch() ? m_rows.indexOf(match.captured(1)) : -1;
    if (row < 0) {
        open(0);
        return 0;
    }
    open(row);
    return match.captured(2).toInt();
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

QString InterfaceSourceModel::startupError() const
{
    return overrides()->startupError();
}

QString InterfaceSourceModel::folder() const
{
    return overrides()->folder().toQString();
}

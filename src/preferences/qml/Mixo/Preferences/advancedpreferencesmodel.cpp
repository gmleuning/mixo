/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "advancedpreferencesmodel.h"

#include <algorithm>

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

using namespace au::appshell;
using namespace muse;

static QString typeName(Val::Type type)
{
    switch (type) {
    case Val::Type::Undefined: return "?";
    case Val::Type::Bool: return "bool";
    case Val::Type::Int: return "int";
    case Val::Type::Int64: return "int64";
    case Val::Type::Double: return "double";
    case Val::Type::String: return "string";
    case Val::Type::Color: return "color";
    case Val::Type::List: return "list";
    case Val::Type::Map: return "map";
    }
    return "?";
}

AdvancedPreferencesModel::AdvancedPreferencesModel(QObject* parent)
    : RowsListModel(parent)
{
}

QString AdvancedPreferencesModel::toText(const Val& value)
{
    switch (value.type()) {
    case Val::Type::List:
        return QString::fromUtf8(QJsonDocument(QJsonArray::fromVariantList(value.toQVariant().toList())).toJson(QJsonDocument::Compact));
    case Val::Type::Map:
        return QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(value.toQVariant().toMap())).toJson(QJsonDocument::Compact));
    default:
        return value.isNull() ? QString() : value.toQString();
    }
}

Val AdvancedPreferencesModel::fromText(const QString& text, Val::Type type, bool& ok)
{
    ok = true;
    const QString trimmed = text.trimmed();

    switch (type) {
    case Val::Type::Bool:
        ok = trimmed == "true" || trimmed == "false" || trimmed == "1" || trimmed == "0";
        return Val(trimmed == "true" || trimmed == "1");
    case Val::Type::Int: {
        const int number = trimmed.toInt(&ok);
        return Val(number);
    }
    case Val::Type::Int64: {
        const qlonglong number = trimmed.toLongLong(&ok);
        return Val(static_cast<int64_t>(number));
    }
    case Val::Type::Double: {
        const double number = QString(trimmed).replace(',', '.').toDouble(&ok);
        return Val(number);
    }
    case Val::Type::List: {
        const QJsonDocument doc = QJsonDocument::fromJson(trimmed.toUtf8());
        ok = doc.isArray();
        return Val::fromQVariant(doc.array().toVariantList());
    }
    case Val::Type::Map: {
        const QJsonDocument doc = QJsonDocument::fromJson(trimmed.toUtf8());
        ok = doc.isObject();
        return Val::fromQVariant(doc.object().toVariantMap());
    }
    case Val::Type::Color: {
        Val value(text.toStdString());
        value.setType(Val::Type::Color);
        return value;
    }
    case Val::Type::String:
        return Val(text.toStdString());
    case Val::Type::Undefined:
        break;
    }

    //! NOTE A value without a type: take what it looks like
    if (trimmed == "true" || trimmed == "false") {
        return Val(trimmed == "true");
    }
    bool isNumber = false;
    if (const int number = trimmed.toInt(&isNumber); isNumber) {
        return Val(number);
    }
    if (const double number = trimmed.toDouble(&isNumber); isNumber) {
        return Val(number);
    }
    return Val(text.toStdString());
}

bool AdvancedPreferencesModel::isModified(const Settings::Item& item)
{
    if (item.defaultValue.isNull()) {
        return !item.value.isNull() && !isBookkeeping(item.key);
    }
    return item.value != item.defaultValue;
}

//! Kept by the program for itself, says nothing about how it is set up
bool AdvancedPreferencesModel::isBookkeeping(const Settings::Key& key)
{
    return key.key.starts_with("ActiveProjects/");
}

static bool isSet(const Settings::Items& items, const Settings::Key& key)
{
    const auto it = items.find(key);
    return it != items.end() && !(it->second.value.isNull() && it->second.defaultValue.isNull());
}

void AdvancedPreferencesModel::load()
{
    updateRows();
}

void AdvancedPreferencesModel::updateRows()
{
    const QStringList words = m_searchText.toLower().split(' ', Qt::SkipEmptyParts);
    auto matches = [&words](const Settings::Item& item) {
        const QString haystack = QString::fromStdString(item.key.key + ' ' + item.description).toLower()
                                 + ' ' + toText(item.value).toLower();
        return std::all_of(words.begin(), words.end(), [&haystack](const QString& w) { return haystack.contains(w); });
    };

    QList<Row> visibleRows;

    const Settings::Items& items = settings()->items();
    for (const auto& [key, item] : items) {
        if (isSet(items, key) && (!m_onlyModified || isModified(item)) && matches(item)) {
            const Val::Type type = item.defaultValue.isNull() ? item.value.type() : item.defaultValue.type();
            visibleRows << Row { item, false, type };
        }
    }

    if (!m_onlyModified) {
        for (const auto& [key, type] : settings()->missing()) {
            if (isSet(items, key)) {
                continue;
            }
            Settings::Item item;
            item.key = key;
            if (matches(item)) {
                visibleRows << Row { item, true, type };
            }
        }
        std::stable_sort(visibleRows.begin(), visibleRows.end(),
                         [](const Row& a, const Row& b) { return a.item.key.key < b.item.key.key; });
    }

    replaceRows(m_rows, visibleRows, [](const Row& a, const Row& b) { return a.item.key == b.item.key; });
}

QVariant AdvancedPreferencesModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount()) {
        return QVariant();
    }

    const Row& row = m_rows.at(index.row());
    switch (role) {
    case KeyRole: return QString::fromStdString(row.item.key.key);
    case DescriptionRole: return QString::fromStdString(row.item.description);
    case TypeRole: return typeName(row.type);
    case ValueRole: return toText(row.item.value);
    case DefaultRole: return toText(row.item.defaultValue);
    case IsBoolRole: return row.type == Val::Type::Bool && !row.isMissing;
    case IsModifiedRole: return isModified(row.item);
    case IsMissingRole: return row.isMissing;
    }
    return QVariant();
}

int AdvancedPreferencesModel::rowCount(const QModelIndex&) const
{
    return static_cast<int>(m_rows.size());
}

QHash<int, QByteArray> AdvancedPreferencesModel::roleNames() const
{
    return {
        { KeyRole, "keyRole" },
        { DescriptionRole, "descriptionRole" },
        { TypeRole, "typeRole" },
        { ValueRole, "valueRole" },
        { DefaultRole, "defaultRole" },
        { IsBoolRole, "isBoolRole" },
        { IsModifiedRole, "isModifiedRole" },
        { IsMissingRole, "isMissingRole" },
    };
}

void AdvancedPreferencesModel::refresh(int rowIndex)
{
    Row& row = m_rows[rowIndex];
    const Settings::Items& items = settings()->items();
    const auto it = items.find(row.item.key);
    if (it != items.end()) {
        row.item = it->second;
        row.isMissing = false;
    }
    emit dataChanged(index(rowIndex), index(rowIndex));
}

bool AdvancedPreferencesModel::setValue(int rowIndex, const QString& text)
{
    if (rowIndex < 0 || rowIndex >= m_rows.size()) {
        return false;
    }

    const Row row = m_rows.at(rowIndex);
    bool ok = false;
    const Val value = fromText(text, row.type, ok);
    if (ok) {
        settings()->setSharedValue(row.item.key, value);
    }
    refresh(rowIndex);
    return ok;
}

void AdvancedPreferencesModel::resetValue(int rowIndex)
{
    if (rowIndex < 0 || rowIndex >= m_rows.size()) {
        return;
    }

    const Settings::Item item = m_rows.at(rowIndex).item;
    settings()->setSharedValue(item.key, item.defaultValue);
    if (item.defaultValue.isNull()) {
        updateRows();
    } else {
        refresh(rowIndex);
    }
}

bool AdvancedPreferencesModel::addValue(const QString& key, const QString& text)
{
    if (key.trimmed().isEmpty()) {
        return false;
    }

    bool ok = false;
    const Settings::Key settingsKey(std::string(), key.trimmed().toStdString());
    const Settings::Items& items = settings()->items();
    const auto it = items.find(settingsKey);
    const Val value = fromText(text, it != items.end() ? it->second.value.type() : Val::Type::Undefined, ok);
    if (ok) {
        settings()->setSharedValue(settingsKey, value);
        updateRows();
    }
    return ok;
}

int AdvancedPreferencesModel::rowOf(const QString& key) const
{
    const std::string name = key.trimmed().toStdString();
    for (int i = 0; i < static_cast<int>(m_rows.size()); ++i) {
        if (m_rows.at(i).item.key.key == name) {
            return i;
        }
    }
    return -1;
}

QString AdvancedPreferencesModel::searchText() const
{
    return m_searchText;
}

void AdvancedPreferencesModel::setSearchText(const QString& text)
{
    if (m_searchText == text) {
        return;
    }
    m_searchText = text;
    updateRows();
    emit searchTextChanged();
}

bool AdvancedPreferencesModel::onlyModified() const
{
    return m_onlyModified;
}

void AdvancedPreferencesModel::setOnlyModified(bool only)
{
    if (m_onlyModified == only) {
        return;
    }
    m_onlyModified = only;
    updateRows();
    emit onlyModifiedChanged();
}

QString AdvancedPreferencesModel::filePath() const
{
    return settings()->filePath().toQString();
}

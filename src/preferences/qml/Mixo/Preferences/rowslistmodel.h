/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include <algorithm>

#include <QAbstractListModel>

namespace au::appshell {
//! A list whose rows are worked out anew after every change. Only the part that differs is replaced,
//! so the view keeps its place instead of jumping to the top
class RowsListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    using QAbstractListModel::QAbstractListModel;

protected:
    //! \param isSame says if two rows are about the same thing, whatever they show at the moment
    template<typename Row, typename IsSame>
    void replaceRows(QList<Row>& rows, const QList<Row>& newRows, IsSame isSame)
    {
        const int oldSize = static_cast<int>(rows.size());
        const int newSize = static_cast<int>(newRows.size());
        const int minSize = std::min(oldSize, newSize);

        int head = 0;
        while (head < minSize && isSame(rows.at(head), newRows.at(head))) {
            ++head;
        }
        int tail = 0;
        while (tail < minSize - head && isSame(rows.at(oldSize - 1 - tail), newRows.at(newSize - 1 - tail))) {
            ++tail;
        }

        if (const int removed = oldSize - head - tail; removed > 0) {
            beginRemoveRows(QModelIndex(), head, head + removed - 1);
            rows.remove(head, removed);
            endRemoveRows();
        }
        if (const int inserted = newSize - head - tail; inserted > 0) {
            beginInsertRows(QModelIndex(), head, head + inserted - 1);
            rows = newRows;
            endInsertRows();
        } else {
            rows = newRows;
        }

        if (!rows.isEmpty()) {
            emit dataChanged(index(0), index(newSize - 1));
        }
    }
};
}

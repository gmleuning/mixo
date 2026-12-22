/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "bevelrectangle.h"

#include <algorithm>
#include <cmath>

#include <QQuickWindow>
#include <QSGRectangleNode>
#include <QVarLengthArray>

using namespace muse::uicomponents;

BevelRectangle::BevelRectangle(QQuickItem* parent)
    : QQuickItem(parent)
{
    setFlag(ItemHasContents);
}

QSGNode* BevelRectangle::updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData*)
{
    //! NOTE Plain rectangle nodes, because they are drawn by the software renderer too
    struct Line {
        QRectF rect;
        QColor color;
    };
    QVarLengthArray<Line, 13> lines;

    const qreal dpr = window()->effectiveDevicePixelRatio();
    const qreal line = std::max(1.0, std::round(dpr)) / dpr;
    const auto snapped = [dpr](qreal v) { return std::round(v * dpr) / dpr; };

    QRectF r(0, 0, snapped(width()), snapped(height()));
    const auto add = [&lines](const QRectF& rect, const QColor& color) {
        if (rect.width() > 0 && rect.height() > 0 && color.alpha() > 0) {
            lines.append({ rect, color });
        }
    };
    const auto edge = [&](const QColor& topLeft, const QColor& bottomRight) {
        add({ r.left(), r.top(), r.width() - line, line }, topLeft);
        add({ r.left(), r.top() + line, line, r.height() - 2 * line }, topLeft);
        add({ r.left(), r.bottom() - line, r.width(), line }, bottomRight);
        add({ r.right() - line, r.top(), line, r.height() - line }, bottomRight);
        r.adjust(line, line, -line, -line);
    };

    if (m_framed) {
        edge(m_frameColor, m_frameColor);
    }

    switch (m_shape) {
    case Flat:
        break;
    case Raised: {
        // the dark line first, then light above and shadow below, inside of it
        const QRectF outer = r;
        add({ outer.left(), outer.bottom() - line, outer.width(), line }, m_darkColor);
        add({ outer.right() - line, outer.top(), line, outer.height() - line }, m_darkColor);
        r.adjust(0, 0, -line, -line);
        edge(m_lightColor, m_shadowColor);
    } break;
    case Sunken:
        edge(m_darkColor, m_lightColor);
        add({ r.left(), r.top(), r.width(), line }, m_shadowColor);
        add({ r.left(), r.top() + line, line, r.height() - line }, m_shadowColor);
        r.adjust(line, line, 0, 0);
        break;
    case Field:
        edge(m_shadowColor, m_lightColor);
        add({ r.left(), r.bottom() - line, r.width(), line }, m_innerColor);
        add({ r.right() - line, r.top(), line, r.height() - line }, m_innerColor);
        r.adjust(0, 0, -line, -line);
        break;
    case Etched:
        edge(m_shadowColor, m_shadowColor);
        break;
    case Outlined:
        edge(m_darkColor, m_darkColor);
        break;
    }

    add(r, m_color);

    QSGNode* root = oldNode ? oldNode : new QSGNode();
    while (root->childCount() > lines.size()) {
        QSGNode* last = root->lastChild();
        root->removeChildNode(last);
        delete last;
    }
    while (root->childCount() < lines.size()) {
        root->appendChildNode(window()->createRectangleNode());
    }

    QSGNode* child = root->firstChild();
    for (const Line& l : lines) {
        auto* node = static_cast<QSGRectangleNode*>(child);
        node->setRect(l.rect);
        node->setColor(l.color);
        child = child->nextSibling();
    }

    return root;
}

void BevelRectangle::geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry)
{
    QQuickItem::geometryChange(newGeometry, oldGeometry);
    if (newGeometry.size() != oldGeometry.size()) {
        update();
    }
}

void BevelRectangle::itemChange(ItemChange change, const ItemChangeData& value)
{
    QQuickItem::itemChange(change, value);
    if (change == ItemDevicePixelRatioHasChanged) {
        update();
    }
}

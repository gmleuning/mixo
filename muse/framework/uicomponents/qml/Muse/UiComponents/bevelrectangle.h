/*
 * SPDX-License-Identifier: GPL-3.0-only
 * mixo: the raised and sunken rectangles that every button, field and frame is made of
 */
#pragma once

#include <QColor>
#include <QQuickItem>
#include <qqmlintegration.h>

namespace muse::uicomponents {
//! A rectangle with the two-line bevel of 1990s Windows controls, always one device-independent pixel per line
//! and snapped to physical pixels, so that it stays sharp at any display scale.
class BevelRectangle : public QQuickItem
{
    Q_OBJECT

    Q_PROPERTY(Shape shape MEMBER m_shape WRITE setShape NOTIFY changed FINAL)
    Q_PROPERTY(QColor color MEMBER m_color WRITE setColor NOTIFY changed FINAL)
    Q_PROPERTY(QColor lightColor MEMBER m_lightColor WRITE setLightColor NOTIFY changed FINAL)
    Q_PROPERTY(QColor shadowColor MEMBER m_shadowColor WRITE setShadowColor NOTIFY changed FINAL)
    Q_PROPERTY(QColor darkColor MEMBER m_darkColor WRITE setDarkColor NOTIFY changed FINAL)

    //! An extra line around the whole, as on the default button of a dialog
    Q_PROPERTY(bool framed MEMBER m_framed WRITE setFramed NOTIFY changed FINAL)
    Q_PROPERTY(QColor frameColor MEMBER m_frameColor WRITE setFrameColor NOTIFY changed FINAL)

    QML_ELEMENT

public:
    enum Shape {
        Flat,     // only the face
        Raised,   // a button: light above, shadow and dark line below
        Sunken,   // a pressed button
        Field,    // the hollow of a text field or a meter
        Etched,   // a one-line frame around a group
        Outlined, // a one-line dark frame
    };
    Q_ENUM(Shape)

    explicit BevelRectangle(QQuickItem* parent = nullptr);

    void setShape(Shape v) { set(m_shape, v); }
    void setColor(const QColor& v) { set(m_color, v); }
    void setLightColor(const QColor& v) { set(m_lightColor, v); }
    void setShadowColor(const QColor& v) { set(m_shadowColor, v); }
    void setDarkColor(const QColor& v) { set(m_darkColor, v); }
    void setFramed(bool v) { set(m_framed, v); }
    void setFrameColor(const QColor& v) { set(m_frameColor, v); }

signals:
    void changed();

protected:
    QSGNode* updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData*) override;
    void geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData& value) override;

private:
    template<typename T>
    void set(T& member, const T& value)
    {
        if (member != value) {
            member = value;
            emit changed();
            update();
        }
    }

    Shape m_shape = Raised;
    QColor m_color = Qt::transparent;
    QColor m_lightColor = Qt::white;
    QColor m_shadowColor = Qt::gray;
    QColor m_darkColor = Qt::black;
    bool m_framed = false;
    QColor m_frameColor = Qt::black;
};
}

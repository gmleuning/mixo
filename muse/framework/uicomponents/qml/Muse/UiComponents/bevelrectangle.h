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

    Q_PROPERTY(Shape shape MEMBER m_shape WRITE setShape NOTIFY shapeChanged FINAL)
    Q_PROPERTY(QColor color MEMBER m_color WRITE setColor NOTIFY colorChanged FINAL)
    Q_PROPERTY(QColor lightColor MEMBER m_lightColor WRITE setLightColor NOTIFY lightColorChanged FINAL)
    Q_PROPERTY(QColor shadowColor MEMBER m_shadowColor WRITE setShadowColor NOTIFY shadowColorChanged FINAL)
    Q_PROPERTY(QColor darkColor MEMBER m_darkColor WRITE setDarkColor NOTIFY darkColorChanged FINAL)

    //! The line inside of the light edge of a field, which keeps it visible on a light surface
    Q_PROPERTY(QColor innerColor MEMBER m_innerColor WRITE setInnerColor NOTIFY innerColorChanged FINAL)

    //! An extra line around the whole, as on the default button of a dialog
    Q_PROPERTY(bool framed MEMBER m_framed WRITE setFramed NOTIFY framedChanged FINAL)
    Q_PROPERTY(QColor frameColor MEMBER m_frameColor WRITE setFrameColor NOTIFY frameColorChanged FINAL)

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

    void setShape(Shape v) { if (set(m_shape, v)) { emit shapeChanged(); } }
    void setColor(const QColor& v) { if (set(m_color, v)) { emit colorChanged(); } }
    void setLightColor(const QColor& v) { if (set(m_lightColor, v)) { emit lightColorChanged(); } }
    void setShadowColor(const QColor& v) { if (set(m_shadowColor, v)) { emit shadowColorChanged(); } }
    void setDarkColor(const QColor& v) { if (set(m_darkColor, v)) { emit darkColorChanged(); } }
    void setInnerColor(const QColor& v) { if (set(m_innerColor, v)) { emit innerColorChanged(); } }
    void setFramed(bool v) { if (set(m_framed, v)) { emit framedChanged(); } }
    void setFrameColor(const QColor& v) { if (set(m_frameColor, v)) { emit frameColorChanged(); } }

signals:
    void shapeChanged();
    void colorChanged();
    void lightColorChanged();
    void shadowColorChanged();
    void darkColorChanged();
    void innerColorChanged();
    void framedChanged();
    void frameColorChanged();

protected:
    QSGNode* updatePaintNode(QSGNode* oldNode, UpdatePaintNodeData*) override;
    void geometryChange(const QRectF& newGeometry, const QRectF& oldGeometry) override;
    void itemChange(ItemChange change, const ItemChangeData& value) override;

private:
    template<typename T>
    bool set(T& member, const T& value)
    {
        if (member == value) {
            return false;
        }
        member = value;
        update();
        return true;
    }

    Shape m_shape = Raised;
    QColor m_color = Qt::transparent;
    QColor m_lightColor = Qt::white;
    QColor m_shadowColor = Qt::gray;
    QColor m_darkColor = Qt::black;
    QColor m_innerColor = Qt::transparent;
    bool m_framed = false;
    QColor m_frameColor = Qt::black;
};
}

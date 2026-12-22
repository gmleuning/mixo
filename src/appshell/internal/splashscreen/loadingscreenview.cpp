/*
 * SPDX-License-Identifier: GPL-3.0-only
 * MuseScore-CLA-applies
 *
 * MuseScore
 * Music Composition & Notation
 *
 * Copyright (C) 2022 MuseScore BVBA and others
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 3 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "loadingscreenview.h"

#include <QEvent>
#include <QPainter>

#include <cmath>

#include "framework/ui/themecolor.h"
#include "translation.h"

using namespace au::appshell;
using namespace muse;
using namespace muse::ui;

//! A drawing sheet: a frame, a waveform with a cursor, and a title block with the name and the version
static constexpr QSize SHEET_SIZE(560, 260);
static constexpr int MARGIN = 10;
static constexpr int TITLE_HEIGHT = 56;
static constexpr int TITLE_WIDTH = 176;

LoadingScreenView::LoadingScreenView(const muse::modularity::ContextPtr& ctx, QWidget* parent)
    : QWidget(parent), muse::Contextable(ctx)
{
    resize(SHEET_SIZE);
}

bool LoadingScreenView::event(QEvent* event)
{
    if (event->type() == QEvent::Paint) {
        QPainter painter(this);
        draw(&painter);
    }

    return QWidget::event(event);
}

void LoadingScreenView::draw(QPainter* painter)
{
    const QColor paper = themeColor("canvas_color", QColor("#FFFFFF"));
    const QColor ink = themeColor("bevel_dark_color", QColor("#1E1A16"));
    const QColor cursor = themeColor("accent_color", QColor("#B4442C"));

    painter->fillRect(rect(), paper);
    painter->setPen(ink);
    painter->drawRect(rect().adjusted(0, 0, -1, -1));

    const QRect frame = rect().adjusted(MARGIN, MARGIN, -MARGIN - 1, -MARGIN - 1);
    const QRect title(frame.left(), frame.bottom() - TITLE_HEIGHT, frame.width(), TITLE_HEIGHT);
    painter->drawRect(frame);
    painter->drawRect(title);
    painter->drawLine(title.left() + TITLE_WIDTH, title.top(), title.left() + TITLE_WIDTH, title.bottom());

    // The waveform
    const QRect wave = frame.adjusted(16, 16, -16, -TITLE_HEIGHT - 16);
    for (int x = 0; x < wave.width(); x += 3) {
        const double t = double(x) / wave.width();
        const double envelope = std::sin(t * 3.14159) * (0.35 + 0.65 * std::fabs(std::sin(t * 17.0) * std::cos(t * 5.3)));
        const int h = std::max(1, int(envelope * (0.6 + 0.4 * std::sin(x * 2.4)) * wave.height() / 2));
        painter->drawLine(wave.left() + x, wave.center().y() - h, wave.left() + x, wave.center().y() + h);
    }
    painter->setPen(cursor);
    painter->drawLine(wave.left() + wave.width() * 5 / 8, frame.top() + 1, wave.left() + wave.width() * 5 / 8, title.top() - 1);

    // The title block
    painter->setPen(ink);
    painter->setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing);
    QFont font(QString::fromStdString(uiConfiguration()->fontFamily()));
    font.setPixelSize(36);
    painter->setFont(font);
    painter->drawText(title.adjusted(12, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft, "mixo");

    font.setPixelSize(uiConfiguration()->fontSize());
    painter->setFont(font);
    painter->drawText(title.adjusted(TITLE_WIDTH + 12, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft,
                      qtrc("appshell", "Version %1").arg(application()->fullVersion().toString()) + "\n"
                      + qtrc("appshell", "Loading…\u200e"));
}

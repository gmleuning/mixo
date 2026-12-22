/*
 * SPDX-License-Identifier: GPL-3.0-only
 * mixo: colours for code that paints by itself
 */
#pragma once

#include <QColor>
#include <QString>

#include "global/modularity/ioc.h"
#include "iuiconfiguration.h"

namespace muse::ui {
//! The colour a key of the current theme's .cfg file has now. Painters must ask each time they paint, or keep
//! the result only until IUiConfiguration::currentThemeChanged
inline QColor themeColor(const QString& key, const QColor& fallback = QColor())
{
    static GlobalInject<IUiConfiguration> configuration;
    if (!configuration()) {
        return fallback;
    }

    const QColor color = configuration()->currentTheme().extra.value(key).value<QColor>();
    return color.isValid() ? color : fallback;
}
}

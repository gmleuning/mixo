/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#pragma once

#include <QString>
#include <QStringList>

#include "global/io/path.h"
#include "global/modularity/imoduleinterface.h"
#include "global/types/ret.h"

class QQmlEngine;

//! The interface of the program is written in QML, and its files are built into the program.
//! A file with the same relative path in the overrides folder is used instead of the built-in one,
//! so the interface can be changed without building the program again.
//!
//! The overrides are read once, when the program starts. If the main window can't be loaded with them, or if the program
//! didn't get that far the last time, it goes on without them (see isSuspended), so that a mistake can be corrected.
//!
//! File ids are relative paths: "Audacity/AppShell/Main.qml"

namespace muse::ui {
class IQmlOverrides : MODULE_GLOBAL_INTERFACE
{
    INTERFACE_ID(IQmlOverrides)

public:
    virtual ~IQmlOverrides() = default;

    virtual io::path_t folder() const = 0;

    virtual QStringList files() const = 0;
    virtual QString builtInText(const QString& file) const = 0;

    //! The override if there is one, else the built-in text
    virtual QString text(const QString& file) const = 0;
    virtual bool isOverridden(const QString& file) const = 0;
    virtual Ret save(const QString& file, const QString& text) = 0;
    virtual Ret reset(const QString& file) = 0;
    virtual Ret resetAll() = 0;

    //! What is wrong with the text, or nothing. Finds the mistakes in the language, not the ones in the meaning.
    virtual QString check(const QString& file, const QString& text) const = 0;

    //! There are overrides, but they were left out this time
    virtual bool isSuspended() const = 0;
    //! Leave the overrides out this time. Must be called before the first window is made
    virtual void suspend() = 0;

    virtual void install(QQmlEngine* engine) = 0;

    //! The interface couldn't be loaded. If overrides are in use, they are taken out, and it is worth another try
    virtual bool giveUp(QQmlEngine* engine, const QString& error) = 0;
    //! Why the overrides were left out. Empty if they are in use or were left out on request
    virtual QString startupError() const = 0;

    //! The main window is there, so the overrides are fit to be used
    virtual void confirmStartup() = 0;
};
}

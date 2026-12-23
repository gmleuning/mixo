/*
 * mixo: A Digital Audio Editor
 */
#pragma once

#include <QtQml/qqml.h>

#include "effectsviewtypes.h"

#include "framework/uicomponents/qml/Muse/UiComponents/menuitem.h"

#define REGISTER_MIXO_EFFECTS_SINGLETON_TYPE_AS(Factory, name) \
    qmlRegisterSingletonType<Factory>("Mixo.Effects", 1, 0, name, \
                                      [] (QQmlEngine*, QJSEngine*) -> QObject* { \
        return new Factory(); \
    });

#define REGISTER_MIXO_EFFECTS_SINGLETON_TYPE(Factory) REGISTER_MIXO_EFFECTS_SINGLETON_TYPE_AS(Factory, #Factory)

namespace au::effects::utils {
muse::uicomponents::MenuItemList toMenuItemList(const std::vector<DropdownOption>&, int selectedIndex, QObject* parent = nullptr);
}

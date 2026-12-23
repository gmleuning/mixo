/*
 * mixo: A Digital Audio Editor
 */
#pragma once

#include "modularity/imodulesetup.h"

namespace au::extensions {
class MixoExtensionsModule final : public muse::modularity::IModuleSetup
{
public:
    std::string moduleName() const override;
};
} // namespace au::extensions

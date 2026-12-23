/*
 * mixo: A Digital Audio Editor
 */
#include "mixoextensionsmodule.h"

#include "framework/extensions/extensionscommands.h"
#include "framework/global/api/iapiregister.h"

#include "context/shortcutscopes.h"

#include "api/audiotransformapi.h"
#include "api/nativeapi.h"
#include "api/preferencesapi.h"
#include "extensionpreferences.h"

namespace au::extensions {
namespace {
const std::string mname = "mixo_extensions";
}

std::string MixoExtensionsModule::moduleName() const
{
    return mname;
}

void MixoExtensionsModule::registerApi()
{
    auto registry = muse::modularity::globalIoc()->resolve<muse::api::IApiRegister>(mname);
    if (registry) {
        registry->regApiCreator(mname, "MuseApi.Native", new muse::api::ApiCreator<NativeApi>());
        registry->regApiCreator(mname, "Mixo.AudioTransform", new muse::api::ApiCreator<AudioTransformApi>());
        registry->regApiCreator(mname, "Mixo.Preferences", new muse::api::ApiCreator<PreferencesApi>());
    }
}

muse::modularity::IContextSetup* MixoExtensionsModule::newContext(const muse::modularity::ContextPtr& context) const
{
    return new MixoExtensionsContext(context);
}

MixoExtensionsContext::MixoExtensionsContext(const muse::modularity::ContextPtr& context)
    : IContextSetup(context)
{
}

void MixoExtensionsContext::onInit(const muse::IApplication::RunMode&)
{
    m_extensions = ioc()->resolve<muse::extensions::IExtensionsProvider>(mname);
    enableExtensionsByDefault();
    registerPreferenceDefaults();
    setShortcutScopes();
    if (m_extensions) {
        m_extensions->manifestListChanged().onNotify(this, [this] {
            enableExtensionsByDefault();
            registerPreferenceDefaults();
            setShortcutScopes();
        });
    }
}

void MixoExtensionsContext::enableExtensionsByDefault() const
{
    if (!m_extensions) {
        return;
    }
    for (const auto& manifest : m_extensions->manifestList()) {
        m_extensions->setEnabled(manifest.uri, true);
    }
}

void MixoExtensionsContext::registerPreferenceDefaults() const
{
    if (!m_extensions) {
        return;
    }
    for (const auto& manifest : m_extensions->manifestList()) {
        registerExtensionPreferenceDefaults(manifest);
    }
}

void MixoExtensionsContext::setShortcutScopes() const
{
    if (!m_extensions) {
        return;
    }
    for (const auto& manifest : m_extensions->manifestList()) {
        for (const auto& action : manifest.actions) {
            const std::string& scope = action.context == muse::extensions::ANY_CONTEXT
                                       ? au::context::APP_SHORTCUT_SCOPE
                                       : au::context::PROJECT_PAGE_SHORTCUT_SCOPE;
            commandShortcutsRegister()->setCommandScope(muse::extensions::makeCommand(manifest.uri, action.code), scope);
        }
    }
    commandShortcutsRegister()->reload();
}
} // namespace au::extensions

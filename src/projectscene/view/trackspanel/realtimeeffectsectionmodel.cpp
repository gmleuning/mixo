/*
 * Audacity: A Digital Audio Editor
 */
#include "realtimeeffectsectionmodel.h"

#include <algorithm>
#include <utility>

#include "../../projectscenecommands.h"

using namespace muse;
using namespace au::projectscene;

RealtimeEffectSectionModel::RealtimeEffectSectionModel(QObject* parent)
    : QObject(parent), muse::Contextable(muse::iocCtxForQmlObject(this))
{
}

void RealtimeEffectSectionModel::load()
{
    configuration()->isEffectsPanelVisibleChanged().onNotify(this, [this]() {
        if (configuration()->isEffectsPanelVisible()) {
            savePreviouslyFocusedControl();
        } else {
            restorePreviouslyFocusedControl();
        }

        emit showEffectsSectionChanged();
    });

    projectSceneActionsController()->effectsPanelFocusRequested().onNotify(this, [this]() {
        emit focusEffectsPanelRequested();
    });

    customization()->archiveChanged().onNotify(this, [this]() {
        applyArchive();
    });
    applyArchive();

    emit showEffectsSectionChanged();
}

void RealtimeEffectSectionModel::applyArchive()
{
    //! NOTE As with the other panels: archiving closes it, but its shortcut can still open it
    const bool isArchived = customization()->isHidden(QString::fromStdString(PROJECTSCENE_TOGGLE_EFFECTS_PANEL_COMMAND.toString()));
    if (m_isArchived == isArchived) {
        return;
    }

    m_isArchived = isArchived;
    if (isArchived) {
        m_wasVisibleBeforeArchiving = configuration()->isEffectsPanelVisible();
        configuration()->setIsEffectsPanelVisible(false);
    } else if (m_wasVisibleBeforeArchiving) {
        configuration()->setIsEffectsPanelVisible(true);
    }
}

bool RealtimeEffectSectionModel::prop_showEffectsSection() const
{
    return configuration()->isEffectsPanelVisible();
}

void RealtimeEffectSectionModel::prop_setShowEffectsSection(bool show)
{
    configuration()->setIsEffectsPanelVisible(show);
}

bool RealtimeEffectSectionModel::prop_navigationFocusInsideEffectsPanel() const
{
    return m_navigationFocusInsideEffectsPanel;
}

void RealtimeEffectSectionModel::prop_setNavigationFocusInsideEffectsPanel(bool inside)
{
    if (m_navigationFocusInsideEffectsPanel == inside) {
        return;
    }

    m_navigationFocusInsideEffectsPanel = inside;
    emit navigationFocusInsideEffectsPanelChanged();
}

void RealtimeEffectSectionModel::savePreviouslyFocusedControl()
{
    m_previouslyFocusedControl = navigationController()->activeControl();
}

void RealtimeEffectSectionModel::restorePreviouslyFocusedControl()
{
    muse::ui::INavigationControl* const control = std::exchange(m_previouslyFocusedControl, nullptr);
    if (!control || !m_navigationFocusInsideEffectsPanel) {
        return;
    }

    const std::set<muse::ui::INavigationSection*>& sections = navigationController()->sections();
    const bool isRegistered = std::any_of(sections.cbegin(), sections.cend(), [control](const muse::ui::INavigationSection* section) {
        const std::set<muse::ui::INavigationPanel*>& panels = section->panels();

        return std::any_of(panels.cbegin(), panels.cend(), [control](const muse::ui::INavigationPanel* panel) {
            return panel->controls().count(control) > 0;
        });
    });

    if (!isRegistered) {
        return;
    }

    control->requestActive();
}

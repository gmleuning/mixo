/*
* Audacity: A Digital Audio Editor
*/
#include "projectpagemodel.h"

#include "framework/global/log.h"
#include "framework/global/async/async.h"
#include "framework/dockwindow/dockcommands.h"
#include "framework/dockwindow/idockwindow.h"

#include "playback/playbackcommands.h"
#include "projectscene/view/toolbars/playbacktoolbarconfig.h"

using namespace au::appshell;
using namespace muse;

ProjectPageModel::ProjectPageModel(QObject* parent)
    : QObject(parent), muse::Contextable(muse::iocCtxForQmlObject(this))
{
}

void ProjectPageModel::init()
{
    TRACEFUNC;

    if (!m_inited) {
        applicationActionController()->dockToggleRequested().onReceive(this, [this](const DockName& dockName) {
            toggleDock(dockName);
        });

        uiState()->toolConfigChanged(playbackToolBarName()).onNotify(this, [this]() {
            updatePlaybackMeterVisibility();
        });

        playbackUiState()->playbackMeterPositionChanged().onNotify(this, [this]() {
            updatePlaybackMeterVisibility();
        });

        customization()->archiveChanged().onNotify(this, [this]() {
            updateArchivedDocks();
        });

        m_inited = true;
    }

    updatePlaybackMeterVisibility();
    updateArchivedDocks();
}

void ProjectPageModel::updateArchivedDocks()
{
    //! NOTE What is open when the program runs for the first time
    static const std::map<DockName, bool> docks {
        { TRACKS_PANEL_NAME, true },
        { HISTORY_PANEL_NAME, false },
        { PLAYBACK_METER_PANEL_NAME, false },
        { MACRO_MANAGER_PANEL_NAME, false },
        { PROJECT_TOOLBAR_NAME, true },
        { UNDO_REDO_TOOLBAR_NAME, true },
        { PLAYBACK_TOOLBAR_NAME, true },
        { WORKSPACES_TOOLBAR_NAME, true },
        { PROJECT_STATUSBAR_NAME, true },
    };

    const muse::dock::IDockWindow* window = dockWindowProvider()->window();
    if (!window) {
        return;
    }

    for (const auto& [dockName, isOpenByDefault] : docks) {
        const bool isHidden = customization()->isHidden(muse::ui::IUiCustomization::ARCHIVE_PANEL_PREFIX + dockName);
        const bool wasHidden = m_archivedDocks.contains(dockName);

        if (isHidden && !wasHidden) {
            const bool isOpen = window->isDockOpen(dockName);
            m_archivedDocks.insert(dockName, isOpen || isOpenByDefault);
            setDockOpen(dockName, false);
        } else if (!isHidden && wasHidden) {
            setDockOpen(dockName, m_archivedDocks.take(dockName));
        }
    }
}

void ProjectPageModel::setDockOpen(const DockName& dockName, bool open)
{
    //! NOTE Later, because the docks don't expect to be closed while the page is still being built
    muse::async::Async::call(this, [this, dockName, open]() {
        commandDispatcher()->dispatch(dock::DOCK_SET_OPEN_COMMAND, {
            { "dock_name", Val(dockName.toStdString()) },
            { "open", Val(open) },
        });
    });
}

void ProjectPageModel::updatePlaybackMeterVisibility()
{
    const auto toolConfig = uiState()->toolConfig(playbackToolBarName(), projectscene::defaultPlaybackToolBarConfig());
    const auto it = std::find_if(toolConfig.items.begin(), toolConfig.items.end(),
                                 [](const muse::ui::ToolConfig::Item& item) {
        return item.intent == playback::PLAYBACK_LEVEL_COMMAND.toString();
    });

    if (it != toolConfig.items.end()) {
        const bool meterPanelVisible = it->show
                                       && (playbackUiState()->playbackMeterPosition()
                                           == playback::PlaybackMeterPosition::MeterPosition::SideBar);
        const bool isArchived = customization()->isHidden(muse::ui::IUiCustomization::ARCHIVE_PANEL_PREFIX + PLAYBACK_METER_PANEL_NAME);
        setDockOpen(PLAYBACK_METER_PANEL_NAME, meterPanelVisible && !isArchived);
    }
}

QString ProjectPageModel::projectToolBarName() const
{
    return PROJECT_TOOLBAR_NAME;
}

QString ProjectPageModel::playbackToolBarName() const
{
    return PLAYBACK_TOOLBAR_NAME;
}

QString ProjectPageModel::undoRedoToolBarName() const
{
    return UNDO_REDO_TOOLBAR_NAME;
}

QString ProjectPageModel::workspacesToolBarName() const
{
    return WORKSPACES_TOOLBAR_NAME;
}

QString ProjectPageModel::tracksPanelName() const
{
    return TRACKS_PANEL_NAME;
}

QString ProjectPageModel::historyPanelName() const
{
    return HISTORY_PANEL_NAME;
}

QString ProjectPageModel::playbackMeterPanelName() const
{
    return PLAYBACK_METER_PANEL_NAME;
}

QString ProjectPageModel::macroManagerPanelName() const
{
    return MACRO_MANAGER_PANEL_NAME;
}

QString ProjectPageModel::statusBarName() const
{
    return PROJECT_STATUSBAR_NAME;
}

void ProjectPageModel::toggleDock(const QString& name)
{
    commandDispatcher()->dispatch(dock::DOCK_TOGGLE_COMMAND, { { "dock_name", Val(name.toStdString()) } });
}

/*
* Audacity: A Digital Audio Editor
*/
#include "playbacktoolbarmodel.h"

#include "framework/global/containers.h"
#include "framework/global/log.h"

#include "playback/view/toolbars/playbacktoolbarlevelitem.h"
#include "playback/view/toolbars/playbacktoolbarcontrolitem.h"
#include "playback/view/toolbars/playbacktoolbartimeitem.h"
#include "playback/view/toolbars/playbacktoolbarbpmitem.h"
#include "playback/view/toolbars/playbacktoolbarspeeditem.h"
#include "playback/view/toolbars/playbacktoolbartimesignatureitem.h"
#include "record/qml/Audacity/Record/playbacktoolbarrecordlevelitem.h"
#include "record/recordcommands.h"
#include "projectscene/view/toolbars/snaptoolbaritem.h"

#include "playbacktoolbarconfig.h"

using namespace muse::uicomponents;
using namespace muse::ui;
using namespace muse::rcommand;
using namespace au::projectscene;
using namespace au::playback;

static const QString TOOLBAR_NAME("playbackToolBar");

static PlaybackToolBarModel::ItemType itemType(const Command& command)
{
    static const std::map<Command, PlaybackToolBarModel::ItemType> types = {
        { PLAYBACK_LEVEL_COMMAND, PlaybackToolBarModel::PLAYBACK_LEVEL },
        { PLAYBACK_TIME_COMMAND, PlaybackToolBarModel::PLAYBACK_TIME },
        { PLAYBACK_BPM_COMMAND, PlaybackToolBarModel::PLAYBACK_BPM },
        { PLAYBACK_SPEED_COMMAND, PlaybackToolBarModel::PLAYBACK_SPEED },
        { PLAYBACK_TIME_SIGNATURE_COMMAND, PlaybackToolBarModel::PLAYBACK_TIME_SIGNATURE },
        { au::record::RECORD_LEVEL_COMMAND, PlaybackToolBarModel::RECORD_LEVEL },
        { PLAYBACK_TOGGLE_PLAY_PAUSE_COMMAND, PlaybackToolBarModel::PLAYBACK_CONTROL },
        { PLAYBACK_STOP_COMMAND, PlaybackToolBarModel::PLAYBACK_CONTROL },
        { au::record::RECORD_START_COMMAND, PlaybackToolBarModel::PLAYBACK_CONTROL },
        { PLAYBACK_REWIND_START_COMMAND, PlaybackToolBarModel::PLAYBACK_CONTROL },
        { PLAYBACK_REWIND_END_COMMAND, PlaybackToolBarModel::PLAYBACK_CONTROL },
        { PLAYBACK_TOGGLE_LOOP_REGION_COMMAND, PlaybackToolBarModel::PLAYBACK_CONTROL },
        { PROJECTSCENE_TOGGLE_CLIP_GAIN_AUTOMATION_COMMAND, PlaybackToolBarModel::PLAYBACK_CONTROL },
        { PROJECTSCENE_TOGGLE_SPLIT_TOOL_COMMAND, PlaybackToolBarModel::PLAYBACK_CONTROL },
        { au::trackedit::TRACKEDIT_GLOBAL_VIEW_SPECTROGRAM_COMMAND, PlaybackToolBarModel::PLAYBACK_CONTROL },
        { PROJECTSCENE_SNAP_COMMAND, PlaybackToolBarModel::SNAP }
    };

    return muse::value(types, command, PlaybackToolBarModel::PROJECT_CONTROL);
}

//! The panels of the toolbar, by the commands that are on them
static QString groupTitleOf(const Command& command)
{
    static const std::map<Command, muse::TranslatableString> titles = {
        //: Title of a group of toolbar buttons; keep it to one short word
        { PLAYBACK_TIME_COMMAND, muse::TranslatableString("projectscene", "Time") },
        { PLAYBACK_BPM_COMMAND, muse::TranslatableString("projectscene", "Time") },
        { PLAYBACK_SPEED_COMMAND, muse::TranslatableString("projectscene", "Time") },
        { PLAYBACK_TIME_SIGNATURE_COMMAND, muse::TranslatableString("projectscene", "Time") },
        { PROJECTSCENE_SNAP_COMMAND, muse::TranslatableString("projectscene", "Grid") },
        { PLAYBACK_LEVEL_COMMAND, muse::TranslatableString("projectscene", "Level") },
        { au::record::RECORD_LEVEL_COMMAND, muse::TranslatableString("projectscene", "Level") },
        { PROJECTSCENE_TOGGLE_CLIP_GAIN_AUTOMATION_COMMAND, muse::TranslatableString("projectscene", "Tools") },
        { PROJECTSCENE_TOGGLE_SPLIT_TOOL_COMMAND, muse::TranslatableString("projectscene", "Tools") },
        { au::trackedit::TRACKEDIT_GLOBAL_VIEW_SPECTROGRAM_COMMAND, muse::TranslatableString("projectscene", "View") },
        { PROJECTSCENE_COLLAPSE_ALL_TRACKS_COMMAND, muse::TranslatableString("projectscene", "Tracks") },
        { PROJECTSCENE_EXPAND_ALL_TRACKS_COMMAND, muse::TranslatableString("projectscene", "Tracks") },
        { PROJECTSCENE_FIT_ALL_TRACKS_TO_HEIGHT_COMMAND, muse::TranslatableString("projectscene", "Tracks") },
    };
    if (const auto it = titles.find(command); it != titles.end()) {
        return it->second.qTranslated();
    }

    static const std::map<QString, muse::TranslatableString> moduleTitles = {
        { "playback", muse::TranslatableString("projectscene", "Transport") },
        { "record", muse::TranslatableString("projectscene", "Transport") },
        { "projectscene", muse::TranslatableString("projectscene", "View") },
        { "trackedit", muse::TranslatableString("projectscene", "Edit") },
        { "project", muse::TranslatableString("projectscene", "File") },
        { "effects", muse::TranslatableString("projectscene", "Effects") },
    };
    const QString module = QString::fromStdString(command.toString()).section('/', 2, 2);
    if (const auto it = moduleTitles.find(module); it != moduleTitles.end()) {
        return it->second.qTranslated();
    }
    return module;
}

PlaybackToolBarModel::PlaybackToolBarModel(QObject* parent)
    : AbstractToolBarModel(parent)
{
}

void PlaybackToolBarModel::load()
{
    if (!m_inited) {
        uiState()->toolConfigChanged(TOOLBAR_NAME).onNotify(this, [this]() {
            reload();
        });

        projectSceneConfiguration()->toolBarCaptionsEnabledChanged().onNotify(this, [this]() {
            emit captionsEnabledChanged();
        });

        uiConfiguration()->currentThemeChanged().onNotify(this, [this]() {
            reload();
        });

        context()->currentProjectChanged().onNotify(this, [this]() {
            reload();
            emit isEnabledChanged();
            if (context()->currentProject()) {
                setupProjectConnections(*context()->currentProject());
            }
        });
        if (context()->currentProject()) {
            setupProjectConnections(*context()->currentProject());
        }

        playbackUiState()->playbackMeterPositionChanged().onNotify(this, [this]() {
            reload();
        });

        playbackController()->isPlayingChanged().onNotify(this, [this]() {
            updatePlayState();
        });

        playbackController()->loopRegionChanged().onNotify(this, [this]() {
            updateLoopState();
        });

        recordController()->isRecordingChanged().onNotify(this, [this]() {
            updatePlayState();
            updateRecordState();
        });

        m_inited = true;
    }

    updateActions();

    AbstractToolBarModel::load();
    updateStates();
}

void PlaybackToolBarModel::reload()
{
    load();
}

void PlaybackToolBarModel::setupProjectConnections(project::IAudacityProject& project)
{
    const auto vs = project.viewState();
    vs->clipGainAutomationEnabled().ch.onReceive(this, [this](bool){ updateClipGainAutomationState(); });
    vs->splitToolEnabled().ch.onReceive(this, [this](bool){ updateSplitState(); });
    vs->globalSpectrogramToggleIsOnChanged().onNotify(this, [this] { updateGlobalSpectrogramViewState(); });
}

void PlaybackToolBarModel::onCommandStateChanged(const Command& command, const CommandState& state)
{
    if (uicontextResolver()->currentUiContext() == context::UiCtxDialogOpened) {
        return;
    }

    AbstractToolBarModel::onCommandStateChanged(command, state);
}

void PlaybackToolBarModel::updateStates()
{
    updatePlayState();
    updateStopState();
    updateRecordState();
    updateLoopState();
    updateClipGainAutomationState();
    updateSplitState();
    updateGlobalSpectrogramViewState();
}

void PlaybackToolBarModel::updatePlayState()
{
    PlaybackToolBarControlItem* item = dynamic_cast<PlaybackToolBarControlItem*>(findItemPtr(PLAYBACK_TOGGLE_PLAY_PAUSE_COMMAND));

    if (item == nullptr) {
        return;
    }

    bool isPlaying = playbackController()->isPlaying();
    bool isPaused = playbackController()->isPaused();
    bool isRecording = recordController()->isRecording();
    bool isLeadIn = recordController()->isLeadInRecording();

    // During recording it pauses the recorder
    CommandInfo info = commandsRegister()->commandInfo(PLAYBACK_TOGGLE_PLAY_PAUSE_COMMAND);

    // During lead-in, show as playing (green background) since audio is playing back
    bool showAsPlaying = isPlaying || isLeadIn;

    bool leadInPaused = isLeadIn && isPaused;
    if ((showAsPlaying && !leadInPaused) || (isRecording && !isLeadIn)) {
        info.decoration.iconCode = IconCode::Code::PAUSE_FILL;
    }
    item->setCommandInfo(info);
    item->setSelected(showAsPlaying);

    QColor iconColor = themeColor(PLAY_COLOR);
    QColor backgroundColor = themeColor(BUTTON_COLOR);
    if (showAsPlaying) {
        iconColor = themeColor(FONT_PRIMARY_COLOR);
        backgroundColor = themeColor(PLAY_COLOR);
    } else if (isRecording) {
        iconColor = themeColor(FONT_PRIMARY_COLOR);
    }

    item->setIconColor(iconColor);
    item->setBackgroundColor(backgroundColor);
}

void PlaybackToolBarModel::updateStopState()
{
    PlaybackToolBarControlItem* item = dynamic_cast<PlaybackToolBarControlItem*>(findItemPtr(PLAYBACK_STOP_COMMAND));

    if (item == nullptr) {
        return;
    }

    item->setCommandInfo(commandsRegister()->commandInfo(PLAYBACK_STOP_COMMAND));
    const QColor iconColor = themeColor(FONT_PRIMARY_COLOR);
    item->setIconColor(iconColor);
}

void PlaybackToolBarModel::updateRecordState()
{
    PlaybackToolBarControlItem* item = dynamic_cast<PlaybackToolBarControlItem*>(findItemPtr(record::RECORD_START_COMMAND));

    if (item == nullptr) {
        return;
    }

    bool isRecording = recordController()->isRecording();
    bool isLeadIn = recordController()->isLeadInRecording();

    // During lead-in pre-roll, the button should not appear as actively recording
    item->setSelected(isRecording && !isLeadIn);

    QColor iconColor = themeColor(RECORD_COLOR);
    QColor backgroundColor = themeColor(BUTTON_COLOR);
    if (isRecording && !isLeadIn) {
        iconColor = themeColor(BACKGROUND_PRIMARY_COLOR);
        backgroundColor = themeColor(RECORD_COLOR);
    }

    item->setIconColor(iconColor);
    item->setBackgroundColor(backgroundColor);

    item->setCommand(record::RECORD_SECOND_CHOICE_COMMAND, Qt::ShiftModifier);
}

void PlaybackToolBarModel::updateLoopState()
{
    PlaybackToolBarControlItem* item = dynamic_cast<PlaybackToolBarControlItem*>(findItemPtr(PLAYBACK_TOGGLE_LOOP_REGION_COMMAND));

    if (item == nullptr) {
        return;
    }

    bool isLooping = playbackController()->isLoopRegionActive();
    item->setSelected(isLooping);

    item->setIconColor(themeColor(FONT_PRIMARY_COLOR));
    item->setBackgroundColor(themeColor(isLooping ? ACCENT_COLOR : BUTTON_COLOR));
}

void PlaybackToolBarModel::updateToggleState(const Command& command, bool isOn)
{
    PlaybackToolBarControlItem* item = dynamic_cast<PlaybackToolBarControlItem*>(findItemPtr(command));

    if (item == nullptr) {
        return;
    }

    item->setSelected(isOn);
    item->setBackgroundColor(themeColor(isOn ? ACCENT_COLOR : BUTTON_COLOR));
}

void PlaybackToolBarModel::updateClipGainAutomationState()
{
    auto prj = context()->currentProject();

    if (!prj) {
        return;
    }

    updateToggleState(PROJECTSCENE_TOGGLE_CLIP_GAIN_AUTOMATION_COMMAND, prj->viewState()->clipGainAutomationEnabled().val);
}

void PlaybackToolBarModel::updateSplitState()
{
    auto prj = context()->currentProject();

    if (!prj) {
        return;
    }

    updateToggleState(PROJECTSCENE_TOGGLE_SPLIT_TOOL_COMMAND, prj->viewState()->splitToolEnabled().val);
}

void PlaybackToolBarModel::updateGlobalSpectrogramViewState()
{
    auto prj = context()->currentProject();

    if (!prj) {
        return;
    }

    updateToggleState(trackedit::TRACKEDIT_GLOBAL_VIEW_SPECTROGRAM_COMMAND, prj->viewState()->globalSpectrogramToggleIsOn());
}

QColor PlaybackToolBarModel::themeColor(muse::ui::ThemeStyleKey key) const
{
    return uiConfiguration()->currentTheme().values.value(key).value<QColor>();
}

void PlaybackToolBarModel::updateActions()
{
    ToolBarItemList items;

    muse::ui::ToolConfig playbackConfig = uiState()->toolConfig(TOOLBAR_NAME, defaultPlaybackToolBarConfig());

    for (const muse::ui::ToolConfig::Item& citem : playbackConfig.items) {
        if (!citem.show) {
            continue;
        }

        if (citem.intent == PLAYBACK_LEVEL_COMMAND.toString()) {
            if (playbackUiState()->playbackMeterPosition() == playback::PlaybackMeterPosition::MeterPosition::SideBar) {
                // Skip playback meter item if it is set to be displayed in the sidebar
                continue;
            }
        }

        if (citem.isSeparator()) {
            if (!items.isEmpty() && items.last()->type() != ToolBarItemType::SEPARATOR) {
                items << AbstractToolBarModel::makeSeparator();
            }
            continue;
        }

        ToolBarItem* item = makeLocalItem(Command(citem.intent));
        if (!item) {
            continue;
        }

        item->setIsTransparent(false);

        items << item;
    }

    setItems(items);
}

ToolBarItem* PlaybackToolBarModel::makeAddedItem(const CommandQuery& query)
{
    ToolBarItem* item = query.params().empty() ? makeLocalItem(query.uri()) : AbstractToolBarModel::makeAddedItem(query);
    if (item) {
        item->setIsTransparent(false);
    }
    return item;
}

ToolBarItem* PlaybackToolBarModel::makeLocalItem(const Command& command)
{
    PlaybackToolBarModel::ItemType type = itemType(command);

    if (type == PlaybackToolBarModel::PROJECT_CONTROL) {
        ToolBarItem* item = AbstractToolBarModel::makeItem(command);
        if (item) {
            item->setType(static_cast<ToolBarItemType::Type>(type));
        }
        return item;
    }

    const CommandInfo& info = commandsRegister()->commandInfo(command);
    if (!info.isValid()) {
        LOGW() << "not found command: " << command;
        return nullptr;
    }

    ToolBarItem* result = nullptr;

    switch (type) {
    case PlaybackToolBarModel::PLAYBACK_LEVEL:
        result = new PlaybackToolBarLevelItem(info, static_cast<ToolBarItemType::Type>(type), this);
        break;
    case PlaybackToolBarModel::PLAYBACK_TIME:
        result = new PlaybackToolBarTimeItem(info, static_cast<ToolBarItemType::Type>(type), this);
        break;
    case PlaybackToolBarModel::PLAYBACK_BPM:
        result = new PlaybackToolBarBPMItem(info, static_cast<ToolBarItemType::Type>(type), this);
        break;
    case PlaybackToolBarModel::PLAYBACK_SPEED:
        result = new PlaybackToolBarSpeedItem(info, static_cast<ToolBarItemType::Type>(type), this);
        break;
    case PlaybackToolBarModel::PLAYBACK_TIME_SIGNATURE:
        result = new PlaybackToolBarTimeSignatureItem(info, static_cast<ToolBarItemType::Type>(type), this);
        break;
    case PlaybackToolBarModel::RECORD_LEVEL:
        result = new record::PlaybackToolBarRecordLevelItem(info, static_cast<ToolBarItemType::Type>(type), this);
        break;
    case PlaybackToolBarModel::PLAYBACK_CONTROL: {
        PlaybackToolBarControlItem* item = new PlaybackToolBarControlItem(info, static_cast<ToolBarItemType::Type>(type), this);
        item->setIconColor(themeColor(FONT_PRIMARY_COLOR));
        item->setBackgroundColor(themeColor(BUTTON_COLOR));
        result = std::move(item);
        break;
    }
    case PlaybackToolBarModel::SNAP:
        result = new projectscene::SnapToolBarItem(info, static_cast<ToolBarItemType::Type>(type), this);
        break;
    default:
        break;
    }

    if (result) {
        result->setCommandState(commandsState()->commandState(command));
    }

    return result;
}

bool PlaybackToolBarModel::isEnabled() const
{
    return context()->currentProject() != nullptr;
}

bool PlaybackToolBarModel::captionsEnabled() const
{
    return projectSceneConfiguration()->toolBarCaptionsEnabled();
}

QString PlaybackToolBarModel::caption(ToolBarItem* item) const
{
    if (!item) {
        return QString();
    }

    //! NOTE The name that the user gave it goes first
    const QString title = item->translatedTitle();
    if (title != item->originalTitle()) {
        return title;
    }

    static const std::map<Command, muse::TranslatableString> captions = {
        //: Caption on a toolbar button; keep it to one or two short words
        { PLAYBACK_TOGGLE_PLAY_PAUSE_COMMAND, muse::TranslatableString("projectscene", "Play") },
        { PLAYBACK_STOP_COMMAND, muse::TranslatableString("projectscene", "Stop") },
        { au::record::RECORD_START_COMMAND, muse::TranslatableString("projectscene", "Record") },
        { PLAYBACK_REWIND_START_COMMAND, muse::TranslatableString("projectscene", "Start") },
        { PLAYBACK_REWIND_END_COMMAND, muse::TranslatableString("projectscene", "End") },
        { PLAYBACK_TOGGLE_LOOP_REGION_COMMAND, muse::TranslatableString("projectscene", "Loop") },
        { PROJECTSCENE_TOGGLE_CLIP_GAIN_AUTOMATION_COMMAND, muse::TranslatableString("projectscene", "Gain") },
        { PROJECTSCENE_TOGGLE_SPLIT_TOOL_COMMAND, muse::TranslatableString("projectscene", "Split") },
        { au::trackedit::TRACKEDIT_GLOBAL_VIEW_SPECTROGRAM_COMMAND, muse::TranslatableString("projectscene", "Spectrum") },
        { PROJECTSCENE_ZOOM_IN_COMMAND, muse::TranslatableString("projectscene", "Zoom in") },
        { PROJECTSCENE_ZOOM_OUT_COMMAND, muse::TranslatableString("projectscene", "Zoom out") },
        { PROJECTSCENE_ZOOM_TO_SELECTION_COMMAND, muse::TranslatableString("projectscene", "Selection") },
        { PROJECTSCENE_ZOOM_TO_FIT_PROJECT_COMMAND, muse::TranslatableString("projectscene", "Zoom all") },
        { PROJECTSCENE_ZOOM_TOGGLE_COMMAND, muse::TranslatableString("projectscene", "Toggle") },
        { PROJECTSCENE_COLLAPSE_ALL_TRACKS_COMMAND, muse::TranslatableString("projectscene", "Collapse") },
        { PROJECTSCENE_EXPAND_ALL_TRACKS_COMMAND, muse::TranslatableString("projectscene", "Expand") },
        { PROJECTSCENE_FIT_ALL_TRACKS_TO_HEIGHT_COMMAND, muse::TranslatableString("projectscene", "Fit") },
        { au::trackedit::TRACKEDIT_CUT_COMMAND, muse::TranslatableString("projectscene", "Cut") },
        { au::trackedit::TRACKEDIT_COPY_COMMAND, muse::TranslatableString("projectscene", "Copy") },
        { au::trackedit::TRACKEDIT_PASTE_DEFAULT_COMMAND, muse::TranslatableString("projectscene", "Paste") },
        { au::trackedit::TRACKEDIT_TRIM_AUDIO_OUTSIDE_SELECTION_COMMAND, muse::TranslatableString("projectscene", "Trim") },
        { au::trackedit::TRACKEDIT_SILENCE_AUDIO_SELECTION_COMMAND, muse::TranslatableString("projectscene", "Silence") },
        { PLAYBACK_TIME_COMMAND, muse::TranslatableString("projectscene", "Position") },
        { PLAYBACK_BPM_COMMAND, muse::TranslatableString("projectscene", "Tempo") },
        { PLAYBACK_SPEED_COMMAND, muse::TranslatableString("projectscene", "Speed") },
        { PLAYBACK_TIME_SIGNATURE_COMMAND, muse::TranslatableString("projectscene", "Signature") },
        { PROJECTSCENE_SNAP_COMMAND, muse::TranslatableString("projectscene", "Snap") },
        { au::record::RECORD_LEVEL_COMMAND, muse::TranslatableString("projectscene", "Input") },
        { PLAYBACK_LEVEL_COMMAND, muse::TranslatableString("projectscene", "Output") },
    };
    if (const auto it = captions.find(item->command()); it != captions.end()) {
        return it->second.qTranslated();
    }
    return title;
}

QString PlaybackToolBarModel::groupTitle(const QVariantList& items) const
{
    //! NOTE What most of the group is, and of two that are as many the first
    QStringList titles;
    for (const QVariant& value : items) {
        if (const ToolBarItem* item = value.value<ToolBarItem*>()) {
            titles << groupTitleOf(item->command());
        }
    }

    QString result;
    for (const QString& title : std::as_const(titles)) {
        if (result.isEmpty() || titles.count(title) > titles.count(result)) {
            result = title;
        }
    }
    return result;
}

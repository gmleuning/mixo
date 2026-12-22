/*
 * Audacity: A Digital Audio Editor
 */
#include "spectrogramactionscontroller.h"
#include "spectrogramtypes.h"

#include "trackedit/dom/track.h"

#include "../spectrogramcommands.h"

namespace au::spectrogram {
void SpectrogramActionsController::init()
{
    commandDispatcher()->onRequest(this, TRACK_SPECTROGRAM_SETTINGS_COMMAND, [this](const muse::rcommand::Params& params) {
        return openTrackSpectrogramSettings(params);
    });
}

muse::Ret SpectrogramActionsController::openTrackSpectrogramSettings(const muse::rcommand::Params& params)
{
    //! NOTE Without a track in the parameters: the selected track, so that the command works from a shortcut
    int trackId = trackedit::INVALID_TRACK;
    if (params.contains(TRACK_SPECTROGRAM_SETTINGS_TRACK_ID_PARAM)) {
        trackId = params.at(TRACK_SPECTROGRAM_SETTINGS_TRACK_ID_PARAM).toInt();
    } else if (const trackedit::TrackIdList tracks = selectionController()->selectedTracks(); !tracks.empty()) {
        trackId = static_cast<int>(tracks.front());
    } else {
        return muse::make_ret(muse::Ret::Code::BadArgs);
    }

    const auto project = globalContext()->currentProject();
    if (!project) {
        return muse::make_ret(muse::Ret::Code::InternalError);
    }

    const auto track = project->trackeditProject()->track(trackId);
    if (!track) {
        return muse::make_ret(muse::Ret::Code::BadArgs);
    }

    muse::UriQuery uriQuery{ TRACK_SPECTROGRAM_SETTINGS_URI };
    uriQuery.addParam("trackId", muse::Val(trackId));
    uriQuery.addParam("trackTitle", muse::Val(track->title.toStdString()));
    interactive()->open(uriQuery);

    return muse::make_ok();
}
}

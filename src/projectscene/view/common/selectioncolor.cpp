/*
* Audacity: A Digital Audio Editor
*/
#include "selectioncolor.h"

#include "global/types/color.h"
#include "ui/themecolor.h"

QColor au::projectscene::timeSelectionColor(const QColor& originalColor)
{
    constexpr float SELECTION_PART = 0.6f;
    return muse::blendQColors(originalColor, muse::ui::themeColor("waveform_time_selection_color", Qt::white), SELECTION_PART);
}

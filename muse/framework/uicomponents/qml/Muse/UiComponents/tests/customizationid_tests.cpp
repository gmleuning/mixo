/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include <gtest/gtest.h>

#include "menuitem.h"

using namespace muse;
using namespace muse::uicomponents;

namespace muse::uicomponents {
TEST(CustomizationIdTests, KeepsWhatTellsItemsApart)
{
    const std::string color = "command://trackedit/clip/change-color";
    EXPECT_NE(MenuItem::commandCustomizationId(color, { { "colorindex", Val(1) } }),
              MenuItem::commandCustomizationId(color, { { "colorindex", Val(2) } }));
}

TEST(CustomizationIdTests, IsTheSameForEveryClipAndTrack)
{
    const std::string render = "command://trackedit/clip-render-pitch-speed";
    EXPECT_EQ(MenuItem::commandCustomizationId(render, { { "clipId", Val(2) }, { "trackId", Val(0) } }), QString::fromStdString(render));
    EXPECT_EQ(MenuItem::commandCustomizationId(render, {}), QString::fromStdString(render));
}
}

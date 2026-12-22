/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include <gtest/gtest.h>

#include <QTemporaryDir>

#include "framework/global/settings.h"

using namespace muse;

namespace {
const Settings::Key KEY(std::string(), "tests/added_by_hand");

class Preferences_RawSettingsTests : public ::testing::Test
{
public:
    static void SetUpTestSuite()
    {
        static QTemporaryDir dir;
        settings()->setDataPath(dir.path());
        settings()->load();
    }

    void TearDown() override
    {
        settings()->setSharedValue(KEY, Val());
    }
};
}

TEST_F(Preferences_RawSettingsTests, NullValueRemovesTheSetting)
{
    settings()->setSharedValue(KEY, Val(5));
    EXPECT_EQ(settings()->value(KEY).toInt(), 5);

    settings()->setSharedValue(KEY, Val());
    EXPECT_TRUE(settings()->value(KEY).isNull());

    settings()->load();
    EXPECT_EQ(settings()->items().count(KEY), 0U);
}

TEST_F(Preferences_RawSettingsTests, FirstValueIsNotTheDefault)
{
    settings()->setSharedValue(KEY, Val(5));
    EXPECT_TRUE(settings()->defaultValue(KEY).isNull());
}

TEST_F(Preferences_RawSettingsTests, RemovingInATransactionCanBeTakenBack)
{
    settings()->setSharedValue(KEY, Val(5));

    settings()->beginTransaction();
    settings()->setSharedValue(KEY, Val());
    EXPECT_TRUE(settings()->value(KEY).isNull());
    settings()->rollbackTransaction();
    EXPECT_EQ(settings()->value(KEY).toInt(), 5);

    settings()->beginTransaction();
    settings()->setSharedValue(KEY, Val());
    settings()->commitTransaction();
    EXPECT_TRUE(settings()->value(KEY).isNull());
}

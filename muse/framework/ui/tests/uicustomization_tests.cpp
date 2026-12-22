/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include <gtest/gtest.h>

#include "framework/global/settings.h"
#include "framework/ui/internal/uicustomization.h"

using namespace muse;
using namespace muse::ui;

namespace {
const QString MENU("AppMenu/menu-edit");
const QString CUT("command://edit/cut");
const QString COPY("command://edit/copy");
const QString PASTE("command://edit/paste");
const QString UNDO("command://edit/undo");
const QString SEP = IUiCustomization::SEPARATOR;
const QStringList SOURCE { UNDO, SEP, CUT, COPY, PASTE };
}

class UiCustomizationTests : public ::testing::Test
{
public:
    void SetUp() override
    {
        //! NOTE Nothing is written to the disk in a transaction
        settings()->beginTransaction(false);
        m_customization = std::make_unique<UiCustomization>();
        m_customization->init();
    }

    void TearDown() override
    {
        m_customization.reset();
        settings()->rollbackTransaction(false);
    }

    std::unique_ptr<UiCustomization> m_customization;
};

TEST_F(UiCustomizationTests, UnchangedMenuStaysAsItIs)
{
    EXPECT_EQ(m_customization->arrange(MENU, SOURCE), SOURCE);
    EXPECT_FALSE(m_customization->isLayoutModified(MENU));
}

TEST_F(UiCustomizationTests, LayoutIsKept)
{
    const QStringList layout { PASTE, SEP, CUT, UNDO };
    m_customization->setLayout(MENU, layout, SOURCE);

    EXPECT_TRUE(m_customization->isLayoutModified(MENU));
    EXPECT_TRUE(m_customization->isModelModified("AppMenu"));
    EXPECT_FALSE(m_customization->isModelModified("ClipContextMenu"));
    // Copy was taken out, and doesn't come back
    EXPECT_EQ(m_customization->arrange(MENU, SOURCE), layout);

    // Read back from the settings
    UiCustomization other;
    other.init();
    EXPECT_EQ(other.arrange(MENU, SOURCE), layout);
}

TEST_F(UiCustomizationTests, NewItemOfTheProgramGoesAfterItsNeighbour)
{
    m_customization->setLayout(MENU, { PASTE, CUT, UNDO }, SOURCE);

    const QString trim("command://edit/trim");
    const QStringList newSource { UNDO, SEP, CUT, trim, COPY, PASTE };
    EXPECT_EQ(m_customization->arrange(MENU, newSource), QStringList({ PASTE, CUT, trim, UNDO }));
}

TEST_F(UiCustomizationTests, ItemFromAnotherMenuIsAdded)
{
    const QString stop("command://playback/stop");
    m_customization->setLayout(MENU, { UNDO, stop, SEP, CUT, COPY, PASTE }, SOURCE);

    EXPECT_EQ(m_customization->arrange(MENU, SOURCE), QStringList({ UNDO, stop, SEP, CUT, COPY, PASTE }));
}

TEST_F(UiCustomizationTests, SettingTheOriginalLayoutIsAReset)
{
    m_customization->setLayout(MENU, { CUT }, SOURCE);
    m_customization->setLayout(MENU, SOURCE, SOURCE);
    EXPECT_FALSE(m_customization->isLayoutModified(MENU));

    m_customization->setLayout(MENU, { CUT }, SOURCE);
    m_customization->resetModel("AppMenu");
    EXPECT_EQ(m_customization->arrange(MENU, SOURCE), SOURCE);
}

TEST_F(UiCustomizationTests, ArchivedItemsAreHiddenUntilTheArchiveIsOpen)
{
    m_customization->setIsArchived(UNDO, true);
    m_customization->setIsArchived(COPY, true);

    // The separator has nothing to separate any more
    EXPECT_EQ(m_customization->arrange(MENU, SOURCE), QStringList({ CUT, PASTE }));
    // The editor of the menus still sees them
    EXPECT_EQ(m_customization->layout(MENU, SOURCE), SOURCE);

    m_customization->setIsArchiveOpen(true);
    EXPECT_TRUE(m_customization->isArchived(UNDO));
    EXPECT_FALSE(m_customization->isHidden(UNDO));
    EXPECT_EQ(m_customization->arrange(MENU, SOURCE), SOURCE);
}

TEST_F(UiCustomizationTests, ArchiveIsClosedAtTheNextStart)
{
    m_customization->setIsArchived(UNDO, true);
    m_customization->setIsArchiveOpen(true);
    EXPECT_FALSE(m_customization->isHidden(UNDO));

    UiCustomization next;
    next.init();
    EXPECT_FALSE(next.isArchiveOpen());
    EXPECT_TRUE(next.isHidden(UNDO));
}

TEST_F(UiCustomizationTests, TheWayBackCannotBeArchived)
{
    for (const QString& key : { "command://app/preferences", "command://app/toggle-archive", "settings:archive" }) {
        EXPECT_FALSE(m_customization->canBeArchived(key));
        m_customization->setIsArchived(key, true);
        EXPECT_FALSE(m_customization->isHidden(key));
    }

    m_customization->setArchivedKeys({ "command://app/preferences", CUT });
    EXPECT_EQ(m_customization->archivedKeys(), QStringList({ CUT }));
}

TEST_F(UiCustomizationTests, TheMenuWithTheSettingsCannotBeArchived)
{
    const MenuNode settingsItem { "command://app/preferences", "Settings", false, {} };
    const MenuNode cutItem { CUT, "Cut", false, {} };
    m_customization->registerModel("AppMenu", {
        MenuNode { "menu-edit", "Edit", true, { cutItem, settingsItem } },
        MenuNode { "menu-clip", "Clip", true, { cutItem } },
    }, false);

    EXPECT_FALSE(m_customization->canBeArchived("menu-edit"));
    EXPECT_TRUE(m_customization->canBeArchived("menu-clip"));
}

TEST_F(UiCustomizationTests, Titles)
{
    m_customization->setTitle("AppMenu", CUT, "Snip");
    EXPECT_EQ(m_customization->title("AppMenu", CUT), "Snip");
    EXPECT_EQ(m_customization->title("ClipContextMenu", CUT), QString());

    m_customization->setTitle("AppMenu", CUT, "");
    EXPECT_FALSE(m_customization->isModelModified("AppMenu"));
}

TEST_F(UiCustomizationTests, CustomMenusHaveDifferentIds)
{
    const QString first = m_customization->addCustomMenu("Mine");
    const QString second = m_customization->addCustomMenu("Also mine");
    EXPECT_NE(first, second);
    EXPECT_EQ(m_customization->customMenuTitle(first), "Mine");
    EXPECT_EQ(m_customization->customMenuTitle(second), "Also mine");
}

TEST_F(UiCustomizationTests, MenusAsText)
{
    m_customization->setLayout(MENU, { PASTE, CUT }, SOURCE);
    m_customization->setTitle("AppMenu", CUT, "Snip");
    const QString text = m_customization->menusAsText();

    m_customization->resetMenus();
    EXPECT_FALSE(m_customization->isModelModified("AppMenu"));

    EXPECT_TRUE(m_customization->setMenusFromText(text));
    EXPECT_EQ(m_customization->arrange(MENU, SOURCE), QStringList({ PASTE, CUT }));
    EXPECT_EQ(m_customization->title("AppMenu", CUT), "Snip");

    // Broken text changes nothing
    EXPECT_FALSE(m_customization->setMenusFromText("{ \"layouts\": "));
    EXPECT_EQ(m_customization->arrange(MENU, SOURCE), QStringList({ PASTE, CUT }));
}

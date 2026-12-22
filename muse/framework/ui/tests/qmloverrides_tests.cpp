/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include <gtest/gtest.h>

#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QRegularExpression>
#include <QSet>
#include <QTemporaryDir>

#include "framework/global/tests/mocks/globalconfigurationmock.h"
#include "framework/ui/internal/qmloverrides.h"

using ::testing::NiceMock;
using ::testing::Return;

using namespace muse;
using namespace muse::ui;

class QmlOverridesTests : public ::testing::Test
{
public:
    void SetUp() override
    {
        ASSERT_TRUE(m_dir.isValid());
        m_globalConfiguration = std::make_shared<NiceMock<GlobalConfigurationMock> >();
        ON_CALL(*m_globalConfiguration, userAppDataPath()).WillByDefault(Return(io::path_t(m_dir.path())));
    }

    std::unique_ptr<QmlOverrides> make()
    {
        auto overrides = std::make_unique<QmlOverrides>();
        overrides->globalConfiguration.set(m_globalConfiguration);
        overrides->init();
        return overrides;
    }

    //! Where the overrides are used from
    QUrl urlInUse(const QString& file) const
    {
        return QUrl::fromLocalFile(m_dir.path() + "/override_in_use/" + file);
    }

    QTemporaryDir m_dir;
    std::shared_ptr<NiceMock<GlobalConfigurationMock> > m_globalConfiguration;
};

TEST_F(QmlOverridesTests, SaveAndReset)
{
    const auto overrides = make();
    const QStringList files = overrides->files();
    ASSERT_FALSE(files.isEmpty());

    const QString file = files.first();
    const QString original = overrides->builtInText(file);
    ASSERT_FALSE(original.isEmpty());

    EXPECT_FALSE(overrides->isOverridden(file));
    EXPECT_TRUE(overrides->save(file, original + "\n// changed\n"));
    EXPECT_TRUE(overrides->isOverridden(file));
    EXPECT_EQ(overrides->text(file), original + "\n// changed\n");
    EXPECT_EQ(overrides->builtInText(file), original);

    EXPECT_TRUE(overrides->reset(file));
    EXPECT_FALSE(overrides->isOverridden(file));
    EXPECT_EQ(overrides->text(file), original);

    // The original text is not an override
    EXPECT_TRUE(overrides->save(file, original));
    EXPECT_FALSE(overrides->isOverridden(file));
}

TEST_F(QmlOverridesTests, FindsMistakesInTheLanguageOnly)
{
    const auto overrides = make();
    EXPECT_EQ(overrides->check("Audacity/A.qml", "import No.Such.Module\nItem { width: 5 }\n"), QString());

    const QString mistakes = overrides->check("Audacity/A.qml", "import QtQuick\nItem {\n    width: 5 +\n}\n");
    EXPECT_FALSE(mistakes.isEmpty());

    EXPECT_EQ(overrides->check("Audacity/a.js", "function f() { return 1 }"), QString());
    EXPECT_FALSE(overrides->check("Audacity/a.js", "function f() { return 1 +* }").isEmpty());

    // All that is built in must pass, or it could not be saved with a small change
    for (const QString& file : overrides->files()) {
        EXPECT_EQ(overrides->check(file, overrides->builtInText(file)), QString()) << file.toStdString();
    }
}

TEST_F(QmlOverridesTests, FailedStartIsFollowedByOneWithoutOverrides)
{
    QString file;
    {
        const auto overrides = make();
        ASSERT_FALSE(overrides->files().isEmpty());
        file = overrides->files().first();
        EXPECT_TRUE(overrides->save(file, overrides->builtInText(file) + "\n// changed\n"));
    }
    {
        // The start that fails: nobody confirms it
        const auto overrides = make();
        EXPECT_FALSE(overrides->isSuspended());
        QQmlEngine engine;
        overrides->install(&engine);
        EXPECT_FALSE(engine.urlInterceptors().isEmpty());
    }
    {
        const auto overrides = make();
        EXPECT_TRUE(overrides->isSuspended());
        QQmlEngine engine;
        overrides->install(&engine);
        EXPECT_TRUE(engine.urlInterceptors().isEmpty());

        // A corrected version gets a new chance
        EXPECT_TRUE(overrides->save(file, overrides->builtInText(file) + "\n// better\n"));
    }
    {
        const auto overrides = make();
        EXPECT_FALSE(overrides->isSuspended());
        QQmlEngine engine;
        overrides->install(&engine);
        overrides->confirmStartup();
    }
    EXPECT_FALSE(make()->isSuspended());
}

TEST_F(QmlOverridesTests, OnlyChangedFilesAreRedirected)
{
    const auto overrides = make();
    const QStringList files = overrides->files().filter(QRegularExpression("^Muse/"));
    ASSERT_FALSE(files.isEmpty());
    const QString neighbour = files.at(0).section('/', 0, -2) + "/NotChanged.qml";
    EXPECT_TRUE(overrides->save(files.at(0), overrides->builtInText(files.at(0)) + "\n// changed\n"));

    QQmlEngine engine;
    overrides->install(&engine);
    ASSERT_EQ(engine.urlInterceptors().size(), 1);
    QQmlAbstractUrlInterceptor* interceptor = engine.urlInterceptors().first();

    const QUrl changed = urlInUse(files.at(0));
    const QUrl changedNeighbour = urlInUse(neighbour);
    EXPECT_EQ(interceptor->intercept(QUrl("qrc:/qt/qml/" + files.at(0)), QQmlAbstractUrlInterceptor::QmlFile), changed);
    EXPECT_EQ(interceptor->intercept(changed, QQmlAbstractUrlInterceptor::QmlFile), changed);

    const QUrl other("qrc:/qt/qml/" + neighbour);
    EXPECT_EQ(interceptor->intercept(other, QQmlAbstractUrlInterceptor::QmlFile), other);
    // A changed file looks for its neighbours next to itself
    EXPECT_EQ(interceptor->intercept(changedNeighbour, QQmlAbstractUrlInterceptor::QmlFile), other);
}

//! The files are in three places inside the program, but in one folder outside of it
TEST_F(QmlOverridesTests, KnowsAllThePlacesInTheProgram)
{
    const auto overrides = make();
    const QStringList files = overrides->files();
    EXPECT_EQ(QSet<QString>(files.begin(), files.end()).size(), files.size());
    EXPECT_FALSE(files.filter(QRegularExpression("^Muse/")).isEmpty()); // from a QML module

    const std::map<QString, QUrl> places {
        { "Audacity/OldModule/Panel.qml", QUrl("qrc:/qml/Audacity/OldModule/Panel.qml") },
        { "testeffect/EffectView.qml", QUrl("qrc:/testeffect/EffectView.qml") },
    };
    for (const auto& [file, url] : places) {
        ASSERT_TRUE(files.contains(file)) << file.toStdString();
        EXPECT_FALSE(overrides->builtInText(file).isEmpty());
        EXPECT_TRUE(overrides->save(file, overrides->builtInText(file) + "\n// changed\n"));
    }

    QQmlEngine engine;
    overrides->install(&engine);
    ASSERT_EQ(engine.urlInterceptors().size(), 1);
    QQmlAbstractUrlInterceptor* interceptor = engine.urlInterceptors().first();

    for (const auto& [file, url] : places) {
        EXPECT_EQ(interceptor->intercept(url, QQmlAbstractUrlInterceptor::QmlFile), urlInUse(file));
    }

    // What the changed file refers to is still in the same place inside the program, also a folder without a qmldir
    const QString internal = "Audacity/OldModule/internal/";
    EXPECT_EQ(interceptor->intercept(urlInUse(internal + "Part.qml"), QQmlAbstractUrlInterceptor::QmlFile),
              QUrl("qrc:/qml/" + internal + "Part.qml"));
    EXPECT_EQ(interceptor->intercept(urlInUse(internal + "qmldir"), QQmlAbstractUrlInterceptor::QmldirFile),
              QUrl("qrc:/qml/" + internal + "qmldir"));
}

//! A changed file has to find the types next to it and in the folders it imports
TEST_F(QmlOverridesTests, ChangedFileCanBeLoaded)
{
    const QString file = "Audacity/OldModule/Panel.qml";
    const QUrl url("qrc:/qml/" + file);

    const auto overrides = make();
    const QString original = overrides->builtInText(file);
    ASSERT_TRUE(original.contains("width: 1"));
    EXPECT_TRUE(overrides->save(file, QString(original).replace("width: 1", "width: 2")));

    QQmlEngine engine;
    overrides->install(&engine);
    QQmlComponent component(&engine, url);
    ASSERT_TRUE(component.isReady()) << component.errorString().toStdString();
    const std::unique_ptr<QObject> panel(component.create());
    ASSERT_TRUE(panel);
    EXPECT_EQ(panel->property("width").toInt(), 2);
    EXPECT_EQ(panel->property("part").value<QObject*>()->property("text").toString(), "built-in part");
    EXPECT_EQ(panel->property("neighbour").value<QObject*>()->property("text").toString(), "built-in neighbour");
}

//! With a mistake that only shows when the file is used, the interface is loaded without the changes
TEST_F(QmlOverridesTests, GivesUpWhenAFileCanNotBeLoaded)
{
    const QString file = "Audacity/OldModule/Panel.qml";
    const QUrl url("qrc:/qml/" + file);
    {
        const auto overrides = make();
        const QString wrong = overrides->builtInText(file).replace("Neighbour {}", "NoSuchType {}");
        EXPECT_EQ(overrides->check(file, wrong), QString());
        EXPECT_TRUE(overrides->save(file, wrong));

        QQmlEngine engine;
        overrides->install(&engine);
        auto component = std::make_unique<QQmlComponent>(&engine, url);
        ASSERT_TRUE(component->isError());
        const QString error = component->errorString();
        component.reset();

        EXPECT_TRUE(overrides->giveUp(&engine, error));
        EXPECT_TRUE(overrides->isSuspended());
        EXPECT_TRUE(overrides->startupError().startsWith(file)) << overrides->startupError().toStdString();
        EXPECT_TRUE(overrides->startupError().contains("NoSuchType"));

        component = std::make_unique<QQmlComponent>(&engine, url);
        EXPECT_TRUE(component->isReady()) << component->errorString().toStdString();

        // The second time there is nothing left to give up
        EXPECT_FALSE(overrides->giveUp(&engine, error));
        overrides->confirmStartup();
    }

    // The next start knows it, until the file is corrected
    EXPECT_TRUE(make()->isSuspended());
    EXPECT_TRUE(make()->startupError().contains("NoSuchType"));
    EXPECT_TRUE(make()->reset(file));
    EXPECT_FALSE(make()->isSuspended());
    EXPECT_TRUE(make()->startupError().isEmpty());
}

/*
 * SPDX-License-Identifier: GPL-3.0-only
 */
#include "qmloverrides.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QJSEngine>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QSaveFile>

#include "global/translation.h"

#include "log.h"

using namespace muse;
using namespace muse::ui;

//! NOTE Where the QML modules are inside the program, and what they are called in the overrides folder
static const QString RESOURCES_ROOT(":/qt/qml/");
static const QString RESOURCES_URL("qrc:/qt/qml/");
static const QStringList OWN_MODULES { "Audacity", "Muse" };

static QString readText(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

QmlOverrides::Interceptor::Interceptor(const QString& folder, const QStringList& files)
    : m_folderUrl(QUrl::fromLocalFile(folder + '/').toString())
{
    for (const QString& file : files) {
        m_toOverride.insert(RESOURCES_URL + file, QUrl::fromLocalFile(folder + '/' + file));
    }
}

QUrl QmlOverrides::Interceptor::intercept(const QUrl& path, DataType)
{
    const QString url = path.toString();

    const auto it = m_toOverride.constFind(url);
    if (it != m_toOverride.constEnd()) {
        return it.value();
    }

    //! NOTE An override looks for its neighbours next to itself. They are still inside the program
    if (url.startsWith(m_folderUrl)) {
        const QString file = url.mid(m_folderUrl.size());
        if (!m_toOverride.contains(RESOURCES_URL + file)) {
            return QUrl(RESOURCES_URL + file);
        }
    }

    return path;
}

void QmlOverrides::init()
{
    if (overriddenFiles().isEmpty()) {
        QFile::remove(markerPath());
        return;
    }

    if (QFile::exists(markerPath())) {
        LOGW() << "The program didn't start the last time with the files from " << folder() << ", starting without them";
        m_isSuspended = true;
    }
}

io::path_t QmlOverrides::folder() const
{
    return globalConfiguration()->userAppDataPath() + "/override";
}

QString QmlOverrides::filePath(const QString& file) const
{
    return QDir::cleanPath(folder().toQString() + '/' + file);
}

QString QmlOverrides::markerPath() const
{
    return folder().toQString() + "/.starting";
}

QStringList QmlOverrides::files() const
{
    QStringList result;
    for (const QString& module : OWN_MODULES) {
        QDirIterator it(RESOURCES_ROOT + module, { "*.qml", "*.js" }, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            result << it.next().mid(RESOURCES_ROOT.size());
        }
    }
    result.sort();
    return result;
}

QStringList QmlOverrides::overriddenFiles() const
{
    const QString root = QDir::cleanPath(folder().toQString());
    QStringList result;
    QDirIterator it(root, { "*.qml", "*.js" }, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QString file = it.next().mid(root.size() + 1);
        if (QFile::exists(RESOURCES_ROOT + file)) {
            result << file;
        } else {
            LOGW() << "There is no such file in the program: " << file;
        }
    }
    return result;
}

QString QmlOverrides::builtInText(const QString& file) const
{
    return readText(RESOURCES_ROOT + file);
}

QString QmlOverrides::text(const QString& file) const
{
    return isOverridden(file) ? readText(filePath(file)) : builtInText(file);
}

bool QmlOverrides::isOverridden(const QString& file) const
{
    return !file.isEmpty() && QFile::exists(filePath(file));
}

Ret QmlOverrides::save(const QString& file, const QString& text)
{
    IF_ASSERT_FAILED(QFile::exists(RESOURCES_ROOT + file)) {
        return make_ret(Ret::Code::BadArgs);
    }

    if (text == builtInText(file)) {
        return reset(file);
    }

    const QString path = filePath(file);
    QDir().mkpath(QFileInfo(path).absolutePath());

    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly) || out.write(text.toUtf8()) < 0 || !out.commit()) {
        return make_ret(static_cast<int>(Ret::Code::UnknownError), out.errorString().toStdString());
    }

    //! NOTE A new version deserves a new try
    QFile::remove(markerPath());
    return make_ok();
}

Ret QmlOverrides::reset(const QString& file)
{
    QFile::remove(markerPath());

    if (isOverridden(file) && !QFile::remove(filePath(file))) {
        return make_ret(static_cast<int>(Ret::Code::UnknownError),
                        muse::trc("ui", "The file could not be deleted: ") + filePath(file).toStdString());
    }
    return make_ok();
}

Ret QmlOverrides::resetAll()
{
    Ret result = make_ok();
    for (const QString& file : overriddenFiles()) {
        const Ret ret = reset(file);
        result = ret ? result : ret;
    }
    return result;
}

QString QmlOverrides::check(const QString& file, const QString& text) const
{
    if (file.endsWith(".js")) {
        //! NOTE Wrapped in a function so that it is only read, not run
        QString code = text;
        code.replace(".pragma", "//").replace(".import", "//");
        QJSEngine engine; // has to live as long as its result
        const QJSValue result = engine.evaluate("(function() {" + code + "\n})", file);
        return result.isError() ? QString("%1: %2").arg(result.property("lineNumber").toInt()).arg(result.toString()) : QString();
    }

    //! NOTE An engine of its own, without the modules: only the language is checked
    QQmlEngine engine;
    engine.setOutputWarningsToStandardError(false);
    engine.setImportPathList({});
    engine.setPluginPathList({});
    QQmlComponent component(&engine);
    component.setData(text.toUtf8(), QUrl("check:/" + file));

    QStringList messages;
    for (const QQmlError& error : component.errors()) {
        //! NOTE The parser says what it found: "Expected token `}'". Everything else is about the missing modules
        const QString description = error.description();
        if (description.startsWith("Expected token") || description.startsWith("Syntax error")
            || description.startsWith("Unexpected token") || description.contains("Unterminated")
            || description.contains("Unclosed") || description.contains("Illegal")) {
            messages << QString("%1:%2: %3").arg(error.line()).arg(error.column()).arg(description);
        }
    }
    return messages.join('\n');
}

bool QmlOverrides::isSuspended() const
{
    return m_isSuspended;
}

void QmlOverrides::suspend()
{
    m_isSuspended = !overriddenFiles().isEmpty();
}

void QmlOverrides::install(QQmlEngine* engine)
{
    if (m_isSuspended) {
        return;
    }

    if (!m_interceptor) {
        const QStringList files = overriddenFiles();
        if (files.isEmpty()) {
            return;
        }

        LOGI() << "Using " << files.size() << " files from " << folder();
        m_interceptor = std::make_unique<Interceptor>(QDir::cleanPath(folder().toQString()), files);

        QFile marker(markerPath());
        if (!marker.open(QIODevice::WriteOnly)) {
            LOGW() << "Couldn't write " << markerPath();
        }
    }

    engine->addUrlInterceptor(m_interceptor.get());
}

void QmlOverrides::confirmStartup()
{
    if (!m_isSuspended) {
        QFile::remove(markerPath());
    }
}

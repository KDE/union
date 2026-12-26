// SPDX-License-Identifier: LGPL-2.1-only OR LGPL-3.0-only OR LicenseRef-KDE-Accepted-LGPL
// SPDX-FileCopyrightText: 2024 Arjen Hiemstra <ahiemstra@heimr.nl>

#include "StyleRegistry.h"

#include <filesystem>

#include <QGuiApplication>
#include <QJsonArray>
#include <QPluginLoader>
#include <QThread>

#include "PackageHandler.h"
#include "PluginRegistry.h"
#include "Style.h"
#include "StyleCache_p.h"
#include "Style_p.h"

#include "union_logging.h"

using namespace Union;
using namespace Qt::StringLiterals;

namespace fs = std::filesystem;

static const QString DefaultFallbackStyle = u"breeze"_s;

// This is implements the most minimal of PlatformPlugin that can be used as a
// fallback if we have no existing platform plugin for the current platform.
class FallbackPlatformPlugin : public PlatformPlugin
{
    Q_OBJECT

public:
    QString defaultStyleName() override
    {
        return DefaultFallbackStyle;
    }
};

class Union::StyleRegistryPrivate
{
public:
    StyleRegistryPrivate()
        : platformRegistry{std::make_shared<PluginRegistry<PlatformPlugin>>(u"platform"_s)}
    {
    }

    void loadPlatform()
    {
        const auto forcedPlatform = qEnvironmentVariable("UNION_FORCE_PLATFORM", QString{});
        if (!forcedPlatform.isEmpty()) {
            platform = std::shared_ptr<PlatformPlugin>(platformRegistry->pluginObject(forcedPlatform));
            if (platform) {
                return;
            }
        }

        const auto platformName = QGuiApplication::platformName();
        const auto desktopNames = qEnvironmentVariable("XDG_CURRENT_DESKTOP", QString{}).split(u':');

        if (platformName.isEmpty()) {
            platform = std::make_shared<FallbackPlatformPlugin>();
            return;
        }

        const auto plugins = platformRegistry->plugins();
        for (const auto &plugin : plugins) {
            const auto supportedPlatforms = plugin.metaData.value(u"union-supported-platforms").toArray().toVariantList();
            auto platformItr = std::ranges::find_if(supportedPlatforms, [platformName](const QVariant &platform) {
                return platformName.compare(platform.toString(), Qt::CaseInsensitive) == 0;
            });
            if (platformItr == supportedPlatforms.end()) {
                continue;
            }

            const auto supportedSessions = plugin.metaData.value(u"union-supported-sessions").toArray().toVariantList();
            if (!supportedSessions.isEmpty()) {
                auto sessionItr = std::ranges::find_if(supportedSessions, [&desktopNames](const QVariant &session) {
                    return desktopNames.contains(session.toString(), Qt::CaseSensitivity::CaseInsensitive);
                });
                if (sessionItr == supportedSessions.end()) {
                    continue;
                }
            }

            platform = std::shared_ptr<PlatformPlugin>(platformRegistry->pluginObject(plugin.name));
            if (platform) {
                break;
            }
        }

        if (!platform) {
            qCCritical(UNION_GENERAL) << "Could not find a supported platform plugin for platform" << platformName << "and session names" << desktopNames;
            qCCritical(UNION_GENERAL) << "Creating a default fallback platform plugin";
            platform = std::make_shared<FallbackPlatformPlugin>();
        }
    }

    std::unique_ptr<StyleCache> styleCache;

    QHash<fs::path, Style::Ptr> styles;
    QSet<QString> missingStyles;

    std::shared_ptr<PluginRegistry<PlatformPlugin>> platformRegistry;
    std::shared_ptr<PlatformPlugin> platform;

    std::shared_ptr<PackageHandler> packageHandler;
};

StyleRegistry::StyleRegistry(std::unique_ptr<StyleRegistryPrivate> &&_d)
    : QObject(nullptr)
    , d(std::move(_d))
{
    // Ensure we execute cleanup during QCoreApplication shutdown instead of
    // static variable cleanup so that any resources that require a valid
    // application are handled properly.
    qAddPostRoutine(StyleRegistry::cleanup);

    d->loadPlatform();
    d->packageHandler = std::make_shared<PackageHandler>(d->platform);
}

StyleRegistry::~StyleRegistry() = default;

void StyleRegistry::load()
{
    if (!d->styleCache) {
        d->styleCache = std::make_unique<StyleCache>();
    }
}

void StyleRegistry::save()
{
    for (const auto &style : std::as_const(d->styles)) {
        if (style->d->modified) {
            d->styleCache->save(style->d.get());
        }
    }
}

std::shared_ptr<Style> StyleRegistry::defaultStyle()
{
    static auto environmentName = qEnvironmentVariable("UNION_STYLE_NAME", QString{});

    auto name = environmentName;
    if (name.isEmpty()) {
        name = platform()->defaultStyleName();
    }

    auto defaultStyle = style(name);
    if (defaultStyle) {
        return defaultStyle;
    }

    return style(DefaultFallbackStyle);
}

std::shared_ptr<Style> StyleRegistry::style(const QString &styleId)
{
    auto itr = std::ranges::find_if(d->styles, [styleId](const Style::Ptr &style) {
        return style->id() == styleId;
    });
    if (itr != d->styles.end()) {
        return itr.value();
    }

    if (d->missingStyles.contains(styleId)) {
        return nullptr;
    }

    if (!d->styleCache) {
        return nullptr;
    }

    auto stylePackage = d->packageHandler->package(styleId);
    if (!stylePackage.isValid()) {
        qCWarning(UNION_GENERAL) << "Could not find style" << styleId;
        d->missingStyles.insert(styleId);
        return nullptr;
    }

    if (d->styleCache->hasEntry(stylePackage.path())) {
        if (auto data = d->styleCache->load(stylePackage.path()); data) {
            auto style = std::make_shared<Style>(std::move(data));
            qCDebug(UNION_GENERAL) << "Loaded style" << styleId << "from cached data";
            d->styles.insert(stylePackage.path(), style);
            return style;
        }
    }

    auto style = stylePackage.load();
    if (!style) {
        qCWarning(UNION_GENERAL) << "Style" << styleId << "failed to load";
        return nullptr;
    }

    if (!style->load()) {
        qCWarning(UNION_GENERAL) << "Style" << styleId << "failed to load";
        return nullptr;
    }

    d->styles.insert(stylePackage.path(), style);
    qCDebug(UNION_GENERAL) << "Loaded style" << styleId << "from" << stylePackage.path().string();
    return style;
}

void Union::StyleRegistry::addStyle(const std::shared_ptr<Style> &style)
{
    if (d->styles.contains(style->path())) {
        qCWarning(UNION_GENERAL) << "A style with path" << style->path().string() << "is already registered";
        return;
    }

    d->styles.insert(style->path(), style);
}

std::shared_ptr<PlatformPlugin> StyleRegistry::platform() const
{
    return d->platform;
}

std::shared_ptr<PackageHandler> StyleRegistry::packageHandler() const
{
    return d->packageHandler;
}

void StyleRegistry::cleanup()
{
    auto instance = StyleRegistry::instance();

    instance->save();

    instance->d->styles.clear();

    instance->d->packageHandler.reset();

    instance->d->platform.reset();
    instance->d->platformRegistry.reset();
}

std::shared_ptr<StyleRegistry> StyleRegistry::instance()
{
    static std::shared_ptr<StyleRegistry> inst;
    if (!inst) {
        Q_ASSERT_X(QThread::currentThread() == QCoreApplication::instance()->thread(),
                   "Union::StyleRegistry",
                   "StyleRegistry cannot be instantiated on a different thread than the main thread");
        inst = std::make_shared<StyleRegistry>(std::make_unique<StyleRegistryPrivate>());
    }
    return inst;
}

QString Union::StyleRegistry::applicationId()
{
    auto applicationId = QCoreApplication::applicationName();
    if (!QCoreApplication::organizationDomain().isEmpty()) {
        applicationId = u"%1.%2"_s.arg(QCoreApplication::organizationDomain(), applicationId);
    }
    // KAboutData sets the application ID as "desktopFileName" custom property on
    // the application instance, prefer using that if it is set.
    if (auto id = QCoreApplication::instance()->property("desktopFileName").toString(); !id.isEmpty()) {
        applicationId = id;
    }

    return applicationId;
}

#include "StyleRegistry.moc"

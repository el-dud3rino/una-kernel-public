/**
 ******************************************************************************
 * @file    NotificationRulesJson.cpp
 * @brief   JSON form of the per-app notification rules.
 ******************************************************************************
 */

#include "NotificationRulesJson.hpp"

#define LOG_MODULE_PRX      "Settings.NotifRules"
#define LOG_MODULE_LEVEL    LOG_LEVEL_INFO
#include "Logger.h"

#include <cstdio>
#include <cstring>
#include <string_view>

#include "SDK/JSON/JsonStreamReader.hpp"
#include "SDK/JSON/JsonStreamWriter.hpp"

namespace Settings
{
namespace NotificationRulesJson
{

bool Parse(const char *buff, size_t length, WatchNotificationRules &rules)
{
    SDK::JsonStreamReader r {buff, length};
    if (!r.validate()) {
        LOG_ERROR("JSON is invalid\n");
        return false;
    }

    uint32_t fileVersion = 0;
    if (r.get("version", fileVersion) &&
            fileVersion > WatchNotificationRules::kVersion) {
        LOG_WARNING("notification rules v%u newer than supported v%u; best-effort parse\n",
                (unsigned)fileVersion, (unsigned)WatchNotificationRules::kVersion);
    }

    rules = WatchNotificationRules {};

    std::string_view sv;
    if (r.get("default", sv) &&
            !NotificationModeName::FromString(sv, rules.defaultMode)) {
        LOG_WARNING("unknown default mode [%.*s]\n", (int)sv.size(), sv.data());
        rules.defaultMode = NotificationMode::Default;
    }

    size_t count = 0;
    if (!r.getArrayLength("rules", count)) {
        return true;
    }

    for (size_t idx = 0; idx < count; ++idx) {
        if (rules.rules.size() >= WatchNotificationRules::kMaxRules) {
            LOG_WARNING("more than %u rules; the rest are ignored\n",
                    (unsigned)WatchNotificationRules::kMaxRules);
            break;
        }

        char query[32];
        std::string_view app;
        std::string_view mode;

        snprintf(query, sizeof(query), "rules[%u].app", (unsigned)idx);
        if (!r.get(query, app) || app.empty() ||
                app.size() > WatchNotificationRules::kMaxAppIdLen) {
            LOG_WARNING("rule %u: missing or over-long app, skipped\n", (unsigned)idx);
            continue;
        }

        NotificationRule rule {};
        snprintf(query, sizeof(query), "rules[%u].mode", (unsigned)idx);
        if (!r.get(query, mode) || !NotificationModeName::FromString(mode, rule.mode)) {
            LOG_WARNING("rule %u [%.*s]: unknown mode, skipped\n",
                    (unsigned)idx, (int)app.size(), app.data());
            continue;
        }

        rule.app.assign(app.data(), app.size());
        rules.rules.push_back(std::move(rule));
    }

    return true;
}

size_t Create(const WatchNotificationRules &rules, char *buff, size_t length)
{
    if (length == 0) {
        return 0;
    }

    SDK::JsonStreamWriter w {buff, length};
    w.startMap();

    w.add("version", static_cast<uint32_t>(WatchNotificationRules::kVersion));
    w.add("default", NotificationModeName::ToString(rules.defaultMode));

    w.startArray("rules", rules.rules.size());
    for (const NotificationRule &rule : rules.rules) {
        SDK::JsonStreamWriter::MapScope m {w};
        w.add("app", rule.app.c_str());
        w.add("mode", NotificationModeName::ToString(rule.mode));
    }
    w.endArray();

    w.endMap();

    if (w.isError()) {
        LOG_ERROR("Failed to create JSON\n");
        return 0;
    }

    return strlen(buff);
}

} /* namespace NotificationRulesJson */
} /* namespace Settings */

/**
 ******************************************************************************
 * @file    WatchNotificationRules.hpp
 * @brief   Per-app phone notification rules.
 ******************************************************************************
 * Decides, per phone app, whether a notification reaches the watch and how it
 * alerts. The rules live in "2:/notification_rules.json". The watch writes
 * them from Settings -> Notifications; a phone app can also write the file
 * over BLE FTS, or it can be copied over USB, and it is reloaded as soon as
 * the write completes:
 *
 * @code{.json}
 * {
 *   "version": 1,
 *   "default": "default",
 *   "rules": [
 *     { "app": "com.whatsapp",          "mode": "vibrate" },
 *     { "app": "com.google.android.gm", "mode": "silent"  },
 *     { "app": "com.facebook.*",        "mode": "block"   }
 *   ]
 * }
 * @endcode
 *
 * "app" is the Android package name (or the iOS bundle identifier). A trailing
 * '*' makes it a prefix match. An exact match wins over a prefix match, and a
 * longer prefix wins over a shorter one. Apps with no rule use "default".
 *
 * The watch also adds a "default" rule for every app it receives a
 * notification from, so Settings -> Notifications can list them. A rule whose
 * mode is "default" is a placeholder: matching skips it, and the app follows
 * the prefix rules and the top-level "default" like an app with no rule.
 *
 * Modes:
 *  - "default"  Top level: the watch's own settings decide (Settings ->
 *               vibration/sound for messages and calls), the same behaviour
 *               as without this file. On a rule: no rule, as above.
 *  - "block"    Dropped. Not shown, not stored in the notification list.
 *  - "silent"   Stored in the notification list only: no popup, no alert.
 *  - "display"  Popup and backlight, no vibration or sound.
 *  - "vibrate"  Popup and vibration.
 *  - "sound"    Popup and sound.
 *  - "all"      Popup, vibration and sound.
 *
 * Muting on the watch (alert mute / sleep) still silences everything; the
 * rules choose among the alerts the watch is allowed to make.
 *
 * Calls: an incoming or active call always gets its popup so it can be
 * answered or declined; "silent" on a call app only stops it alerting.
 */

#ifndef __WATCH_NOTIFICATION_RULES_HPP
#define __WATCH_NOTIFICATION_RULES_HPP

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

/**
 * @brief   How a notification from one app is handled.
 * @note    Values are stable: they are not persisted numerically (the file
 *          uses names), but keep the order to avoid surprising old builds.
 */
enum class NotificationMode : uint8_t {
    Default      = 0,   ///< Follow the watch's global vibration/sound settings.
    Block        = 1,   ///< Drop the notification entirely.
    Silent       = 2,   ///< Store in the list, no popup, no alert.
    Display      = 3,   ///< Popup and backlight only.
    Vibrate      = 4,   ///< Popup and vibration.
    Sound        = 5,   ///< Popup and sound.
    VibrateSound = 6,   ///< Popup, vibration and sound.
};

namespace NotificationModeName
{

/// Name used in the JSON file for each mode, indexed by NotificationMode.
constexpr std::string_view kNames[] = {
    "default", "block", "silent", "display", "vibrate", "sound", "all",
};

constexpr size_t kCount = sizeof(kNames) / sizeof(kNames[0]);

/**
 * @brief   Mode for a name from the JSON file.
 * @return  true and sets 'out' when the name is known.
 */
inline bool FromString(std::string_view name, NotificationMode &out)
{
    for (size_t i = 0; i < kCount; ++i) {
        if (kNames[i] == name) {
            out = static_cast<NotificationMode>(i);
            return true;
        }
    }
    return false;
}

inline const char *ToString(NotificationMode mode)
{
    const size_t i = static_cast<size_t>(mode);
    return (i < kCount) ? kNames[i].data() : kNames[0].data();
}

} /* namespace NotificationModeName */

/**
 * @brief   One rule: an app (exact, or prefix with a trailing '*') and a mode.
 */
struct NotificationRule {
    std::string app;
    NotificationMode mode = NotificationMode::Default;

    bool operator==(const NotificationRule &o) const
    {
        return app == o.app && mode == o.mode;
    }
    bool operator!=(const NotificationRule &o) const { return !(*this == o); }
};

/**
 * @brief   The whole rule set.
 */
struct WatchNotificationRules {
    static constexpr uint8_t kVersion = 1;

    /// Bound on stored rules, so a huge file cannot exhaust the heap. At the
    /// longest app id every rule still fits the 8 KiB file buffer
    /// (Settings::NotificationRules), which the watch now writes itself.
    static constexpr size_t kMaxRules = 64;

    /// Longest app identifier kept. Matches the attribute length the watch
    /// asks the phone for (NotificationService).
    static constexpr size_t kMaxAppIdLen = 64;

    uint32_t version = kVersion;
    NotificationMode defaultMode = NotificationMode::Default;
    std::vector<NotificationRule> rules;

    /**
     * @brief   Mode for a notification from 'appId'.
     *
     * An exact rule wins. Otherwise the longest matching prefix rule
     * ("com.google.*") wins. Otherwise the default mode applies.
     */
    NotificationMode lookup(std::string_view appId) const
    {
        const NotificationRule *best = nullptr;
        size_t bestLen = 0;

        for (const NotificationRule &r : rules) {
            std::string_view pattern { r.app };
            if (pattern.empty() || r.mode == NotificationMode::Default) {
                continue;   // a placeholder, as if there were no rule
            }
            if (pattern.back() == '*') {
                pattern.remove_suffix(1);
                if (appId.size() >= pattern.size() &&
                        appId.substr(0, pattern.size()) == pattern &&
                        (best == nullptr || pattern.size() > bestLen)) {
                    best = &r;
                    bestLen = pattern.size();
                }
            } else if (pattern == appId) {
                return r.mode;
            }
        }

        return best ? best->mode : defaultMode;
    }

    /// The rule written for exactly 'app' (a pattern counts only as itself).
    NotificationRule *find(std::string_view app)
    {
        for (NotificationRule &r : rules) {
            if (r.app == app) {
                return &r;
            }
        }
        return nullptr;
    }

    const NotificationRule *find(std::string_view app) const
    {
        return const_cast<WatchNotificationRules *>(this)->find(app);
    }

    /**
     * @brief   Remember an app that sent a notification, so it can be listed.
     * @details Adds a "default" placeholder for it, at the end (the list runs
     *          oldest first). When the list is full the oldest placeholder
     *          makes room; rules the user chose are never dropped.
     * @retval  'true' if the rules changed.
     */
    bool noteSeen(std::string_view app)
    {
        if (app.empty() || app.size() > kMaxAppIdLen || find(app) != nullptr) {
            return false;
        }
        if (rules.size() >= kMaxRules) {
            auto it = rules.begin();
            while (it != rules.end() && it->mode != NotificationMode::Default) {
                ++it;
            }
            if (it == rules.end()) {
                return false;
            }
            rules.erase(it);
        }
        rules.push_back(NotificationRule {std::string(app), NotificationMode::Default});
        return true;
    }

    /**
     * @brief   Set the mode of the rule for exactly 'app', adding it if needed.
     * @retval  'true' if the rules changed.
     */
    bool setMode(std::string_view app, NotificationMode mode)
    {
        if (app.empty() || app.size() > kMaxAppIdLen) {
            return false;
        }
        if (NotificationRule *r = find(app)) {
            if (r->mode == mode) {
                return false;
            }
            r->mode = mode;
            return true;
        }
        if (rules.size() >= kMaxRules && !noteSeen(app)) {
            return false;   // full of chosen rules: nothing to make room with
        }
        if (NotificationRule *r = find(app)) {
            r->mode = mode;
        } else {
            rules.push_back(NotificationRule {std::string(app), mode});
        }
        return true;
    }

    bool operator==(const WatchNotificationRules &o) const
    {
        return version == o.version && defaultMode == o.defaultMode &&
                rules == o.rules;
    }
    bool operator!=(const WatchNotificationRules &o) const { return !(*this == o); }
};

#endif // __WATCH_NOTIFICATION_RULES_HPP

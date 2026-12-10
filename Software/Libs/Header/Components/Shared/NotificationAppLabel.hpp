/**
 ******************************************************************************
 * @file    NotificationAppLabel.hpp
 * @brief   A short, readable name for a phone app, from its package name.
 ******************************************************************************
 * The phone sends only the app's identifier with a notification
 * ("com.google.android.gm"), so Settings -> Notifications names the app from
 * that: a table of common apps first, then the last part of the identifier
 * that is not a generic word ("com", "android", "app", ...), capitalised.
 * A prefix rule ("com.facebook.*") is named for its prefix, with " (all)".
 */

#ifndef __NOTIFICATION_APP_LABEL_HPP
#define __NOTIFICATION_APP_LABEL_HPP

#include <string>
#include <string_view>

namespace NotificationAppLabel
{

struct Known {
    std::string_view app;
    std::string_view label;
};

constexpr Known kKnown[] = {
    {"com.whatsapp",                        "WhatsApp"},
    {"com.whatsapp.w4b",                    "WhatsApp Biz"},
    {"com.google.android.gm",               "Gmail"},
    {"com.google.android.apps.messaging",   "Messages"},
    {"com.samsung.android.messaging",       "Messages"},
    {"com.android.mms",                     "Messages"},
    {"com.google.android.dialer",           "Phone"},
    {"com.samsung.android.dialer",          "Phone"},
    {"com.samsung.android.incallui",        "Phone"},
    {"com.android.server.telecom",          "Phone"},
    {"com.google.android.calendar",         "Calendar"},
    {"com.samsung.android.calendar",        "Calendar"},
    {"com.google.android.deskclock",        "Clock"},
    {"com.sec.android.app.clockpackage",    "Clock"},
    {"com.google.android.keep",             "Keep"},
    {"com.google.android.apps.tasks",       "Tasks"},
    {"com.google.android.apps.photos",      "Photos"},
    {"com.google.android.apps.maps",        "Maps"},
    {"com.google.android.apps.dynamite",    "Google Chat"},
    {"com.google.android.apps.googlevoice", "Voice"},
    {"com.google.android.youtube",          "YouTube"},
    {"com.google.android.gms",              "Play Services"},
    {"com.android.vending",                 "Play Store"},
    {"com.android.systemui",                "System"},
    {"org.thoughtcrime.securesms",          "Signal"},
    {"org.telegram.messenger",              "Telegram"},
    {"com.facebook.orca",                   "Messenger"},
    {"com.facebook.katana",                 "Facebook"},
    {"com.instagram.android",               "Instagram"},
    {"com.snapchat.android",                "Snapchat"},
    {"com.zhiliaoapp.musically",            "TikTok"},
    {"com.twitter.android",                 "X"},
    {"com.reddit.frontpage",                "Reddit"},
    {"com.linkedin.android",                "LinkedIn"},
    {"com.discord",                         "Discord"},
    {"com.Slack",                           "Slack"},
    {"com.microsoft.office.outlook",        "Outlook"},
    {"com.microsoft.teams",                 "Teams"},
    {"com.spotify.music",                   "Spotify"},
    {"com.amazon.mShop.android.shopping",   "Amazon"},
    {"com.ubercab",                         "Uber"},
    {"com.venmo",                           "Venmo"},
    {"com.paypal.android.p2pmobile",        "PayPal"},
};

/// Identifier parts that say nothing about which app it is.
constexpr std::string_view kGeneric[] = {
    "com", "org", "net", "io", "co", "de", "uk", "me", "app", "apps",
    "android", "mobile", "client", "main", "google", "samsung", "sec",
};

inline bool isGeneric(std::string_view part)
{
    for (std::string_view g : kGeneric) {
        if (part.size() == g.size()) {
            bool same = true;
            for (size_t i = 0; i < part.size() && same; ++i) {
                char c = part[i];
                if (c >= 'A' && c <= 'Z') {
                    c = static_cast<char>(c - 'A' + 'a');
                }
                same = (c == g[i]);
            }
            if (same) {
                return true;
            }
        }
    }
    return false;
}

/**
 * @brief   The name to show for 'app', a package name or a prefix rule.
 * @param   maxLen: Longest name returned; a longer one is cut.
 */
inline std::string For(std::string_view app, size_t maxLen = 24)
{
    bool prefix = false;
    if (!app.empty() && app.back() == '*') {
        prefix = true;
        app.remove_suffix(1);
        if (!app.empty() && app.back() == '.') {
            app.remove_suffix(1);
        }
    }

    std::string label;
    for (const Known &k : kKnown) {
        if (k.app == app) {
            label = std::string(k.label);
            break;
        }
    }

    if (label.empty()) {
        // The last part that is not generic, else the last part.
        std::string_view pick;
        std::string_view last;
        size_t end = app.size();
        while (end > 0) {
            const size_t dot = app.rfind('.', end - 1);
            const size_t start = (dot == std::string_view::npos) ? 0 : dot + 1;
            const std::string_view part = app.substr(start, end - start);
            if (!part.empty()) {
                if (last.empty()) {
                    last = part;
                }
                if (!isGeneric(part)) {
                    pick = part;
                    break;
                }
            }
            if (dot == std::string_view::npos) {
                break;
            }
            end = dot;
        }
        if (pick.empty()) {
            pick = last;
        }

        label = std::string(pick);
        if (!label.empty() && label[0] >= 'a' && label[0] <= 'z') {
            label[0] = static_cast<char>(label[0] - 'a' + 'A');
        }
    }

    if (label.empty()) {
        label = prefix ? "Everything" : "?";
    } else if (prefix) {
        label += " (all)";
    }

    if (label.size() > maxLen) {
        label.resize(maxLen);
    }
    return label;
}

} // namespace NotificationAppLabel

#endif // __NOTIFICATION_APP_LABEL_HPP

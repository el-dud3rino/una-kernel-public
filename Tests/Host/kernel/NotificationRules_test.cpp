// Host unit tests for the per-app phone notification rules: matching
// (WatchNotificationRules::lookup) and the JSON file the phone writes
// (Settings::NotificationRulesJson).

#include <gtest/gtest.h>

#include <cstring>
#include <string>

#include "Components/Shared/WatchNotificationRules.hpp"
#include "Components/Shared/PhoneNotification.hpp"
#include "Components/Settings/NotificationRulesJson.hpp"

namespace {

using Mode = NotificationMode;

WatchNotificationRules Rules(std::initializer_list<NotificationRule> list,
        Mode def = Mode::Default)
{
    WatchNotificationRules r {};
    r.defaultMode = def;
    r.rules = list;
    return r;
}

bool Parse(const std::string &json, WatchNotificationRules &out)
{
    return Settings::NotificationRulesJson::Parse(json.data(), json.size(), out);
}

} // namespace

// ---------------------------------------------------------------- lookup

TEST(NotificationRules, NoRulesKeepsWatchDefault)
{
    WatchNotificationRules r {};
    EXPECT_EQ(r.lookup("com.whatsapp"), Mode::Default);
    EXPECT_EQ(r.lookup(""), Mode::Default);
}

TEST(NotificationRules, ExactMatch)
{
    auto r = Rules({{"com.whatsapp", Mode::Vibrate}, {"com.google.android.gm", Mode::Block}});
    EXPECT_EQ(r.lookup("com.whatsapp"), Mode::Vibrate);
    EXPECT_EQ(r.lookup("com.google.android.gm"), Mode::Block);
    // Not a prefix match without '*'.
    EXPECT_EQ(r.lookup("com.whatsapp.w4b"), Mode::Default);
    EXPECT_EQ(r.lookup("com.whatsap"), Mode::Default);
}

TEST(NotificationRules, UnmatchedAppsUseConfiguredDefault)
{
    auto r = Rules({{"com.whatsapp", Mode::VibrateSound}}, Mode::Block);
    EXPECT_EQ(r.lookup("com.whatsapp"), Mode::VibrateSound);
    EXPECT_EQ(r.lookup("com.spam.app"), Mode::Block);
}

TEST(NotificationRules, PrefixMatchLongestWins)
{
    auto r = Rules({
        {"com.google.*", Mode::Silent},
        {"com.google.android.apps.*", Mode::Display},
        {"com.*", Mode::Block},
    });
    EXPECT_EQ(r.lookup("com.google.android.gm"), Mode::Silent);
    EXPECT_EQ(r.lookup("com.google.android.apps.messaging"), Mode::Display);
    EXPECT_EQ(r.lookup("com.example"), Mode::Block);
    EXPECT_EQ(r.lookup("org.example"), Mode::Default);
}

TEST(NotificationRules, ExactBeatsPrefixRegardlessOfOrder)
{
    auto r = Rules({
        {"com.google.*", Mode::Block},
        {"com.google.android.dialer", Mode::VibrateSound},
    });
    EXPECT_EQ(r.lookup("com.google.android.dialer"), Mode::VibrateSound);
    EXPECT_EQ(r.lookup("com.google.android.youtube"), Mode::Block);
}

TEST(NotificationRules, LoneStarMatchesEverything)
{
    auto r = Rules({{"*", Mode::Block}, {"com.whatsapp", Mode::Vibrate}}, Mode::Display);
    EXPECT_EQ(r.lookup("anything"), Mode::Block);
    EXPECT_EQ(r.lookup("com.whatsapp"), Mode::Vibrate);
}

TEST(NotificationRules, EmptyPatternIgnored)
{
    auto r = Rules({{"", Mode::Block}});
    EXPECT_EQ(r.lookup(""), Mode::Default);
    EXPECT_EQ(r.lookup("x"), Mode::Default);
}

// ---------------------------------------------------------------- names

TEST(NotificationRules, ModeNamesRoundTrip)
{
    for (size_t i = 0; i < NotificationModeName::kCount; ++i) {
        Mode m = static_cast<Mode>(i);
        Mode back = Mode::Block;
        ASSERT_TRUE(NotificationModeName::FromString(NotificationModeName::ToString(m), back));
        EXPECT_EQ(back, m);
    }
    Mode out = Mode::Silent;
    EXPECT_FALSE(NotificationModeName::FromString("loud", out));
    EXPECT_FALSE(NotificationModeName::FromString("", out));
    EXPECT_EQ(out, Mode::Silent);
}

// ---------------------------------------------------------------- JSON

TEST(NotificationRulesJson, ParsesFullFile)
{
    WatchNotificationRules r {};
    ASSERT_TRUE(Parse(R"({
        "version": 1,
        "default": "silent",
        "rules": [
            {"app": "com.whatsapp", "mode": "vibrate"},
            {"app": "com.google.android.gm", "mode": "block"},
            {"app": "com.facebook.*", "mode": "display"},
            {"app": "com.android.dialer", "mode": "all"},
            {"app": "org.thoughtcrime.securesms", "mode": "sound"},
            {"app": "com.example", "mode": "default"}
        ]
    })", r));

    EXPECT_EQ(r.defaultMode, Mode::Silent);
    ASSERT_EQ(r.rules.size(), 6u);
    EXPECT_EQ(r.lookup("com.whatsapp"), Mode::Vibrate);
    EXPECT_EQ(r.lookup("com.google.android.gm"), Mode::Block);
    EXPECT_EQ(r.lookup("com.facebook.orca"), Mode::Display);
    EXPECT_EQ(r.lookup("com.android.dialer"), Mode::VibrateSound);
    EXPECT_EQ(r.lookup("org.thoughtcrime.securesms"), Mode::Sound);
    // A "default" rule is a placeholder: the app follows the top-level default.
    EXPECT_EQ(r.lookup("com.example"), Mode::Silent);
    EXPECT_EQ(r.lookup("unlisted"), Mode::Silent);
}

TEST(NotificationRulesJson, InvalidJsonRejectedAndLeavesRulesAlone)
{
    WatchNotificationRules r = Rules({{"com.whatsapp", Mode::Vibrate}});
    EXPECT_FALSE(Parse(R"({"rules": [ {"app": "x", )", r));
    // The manager falls back to its backup on a failed parse, so the target
    // must not have been half-overwritten.
    ASSERT_EQ(r.rules.size(), 1u);
    EXPECT_EQ(r.lookup("com.whatsapp"), Mode::Vibrate);
}

TEST(NotificationRulesJson, EmptyObjectMeansNoRules)
{
    WatchNotificationRules r = Rules({{"com.whatsapp", Mode::Block}}, Mode::Block);
    ASSERT_TRUE(Parse("{}", r));
    EXPECT_TRUE(r.rules.empty());
    EXPECT_EQ(r.defaultMode, Mode::Default);
}

TEST(NotificationRulesJson, BadEntriesSkippedOthersKept)
{
    const std::string longApp(WatchNotificationRules::kMaxAppIdLen + 1, 'a');
    const std::string maxApp(WatchNotificationRules::kMaxAppIdLen, 'b');

    WatchNotificationRules r {};
    ASSERT_TRUE(Parse(std::string(R"({
        "default": "shout",
        "rules": [
            {"app": "ok.one", "mode": "silent"},
            {"mode": "block"},
            {"app": "", "mode": "block"},
            {"app": "bad.mode", "mode": "loud"},
            {"app": "no.mode"},
            {"app": ")") + longApp + R"(", "mode": "block"},
            {"app": ")" + maxApp + R"(", "mode": "display"},
            {"app": "ok.two", "mode": "vibrate"}
        ]
    })", r));

    EXPECT_EQ(r.defaultMode, Mode::Default);  // unknown default falls back
    ASSERT_EQ(r.rules.size(), 3u);
    EXPECT_EQ(r.lookup("ok.one"), Mode::Silent);
    EXPECT_EQ(r.lookup(maxApp), Mode::Display);
    EXPECT_EQ(r.lookup("ok.two"), Mode::Vibrate);
    EXPECT_EQ(r.lookup("bad.mode"), Mode::Default);
}

TEST(NotificationRulesJson, RuleCountIsBounded)
{
    std::string json = R"({"rules":[)";
    for (size_t i = 0; i < WatchNotificationRules::kMaxRules + 10; ++i) {
        if (i) json += ",";
        json += R"({"app":"app.)" + std::to_string(i) + R"(","mode":"block"})";
    }
    json += "]}";

    WatchNotificationRules r {};
    ASSERT_TRUE(Parse(json, r));
    EXPECT_EQ(r.rules.size(), WatchNotificationRules::kMaxRules);
    EXPECT_EQ(r.lookup("app.0"), Mode::Block);
    EXPECT_EQ(r.lookup("app." + std::to_string(WatchNotificationRules::kMaxRules)),
            Mode::Default);
}

TEST(NotificationRulesJson, CreateThenParseRoundTrips)
{
    WatchNotificationRules in = Rules({
        {"com.whatsapp", Mode::Vibrate},
        {"com.google.*", Mode::Silent},
        {"com.android.dialer", Mode::VibrateSound},
    }, Mode::Display);

    char buf[1024] {};
    size_t len = Settings::NotificationRulesJson::Create(in, buf, sizeof(buf));
    ASSERT_GT(len, 0u);
    EXPECT_EQ(len, strlen(buf));

    WatchNotificationRules out {};
    ASSERT_TRUE(Settings::NotificationRulesJson::Parse(buf, len, out));
    EXPECT_EQ(out, in);
}

TEST(NotificationRulesJson, CreateFailsWhenBufferTooSmall)
{
    WatchNotificationRules in = Rules({{"com.whatsapp", Mode::Vibrate}});
    char buf[16] {};
    EXPECT_EQ(Settings::NotificationRulesJson::Create(in, buf, sizeof(buf)), 0u);
}

// ---------------------------------------------------------------- PhoneNotification

TEST(NotificationRules, PhoneNotificationCarriesModeThroughCopy)
{
    std::tm ts {};
    PhoneNotification a(1, PhoneNotification::Platform::ANDROID, 7,
            PhoneNotification::Category::MESSAGE, ts, "t", "s", "m",
            "com.whatsapp", "", "");
    EXPECT_EQ(a.getMode(), Mode::Default);
    a.setMode(Mode::Silent);

    PhoneNotification b;
    b = a;
    EXPECT_EQ(b.getMode(), Mode::Silent);

    // The mode is how to alert, not content: an identical re-post under a
    // different rule is not a meaningful update.
    PhoneNotification c;
    c = a;
    c.setMode(Mode::VibrateSound);
    EXPECT_TRUE(a.hasSameContent(c));
}

// ---------------------------------------------------------------- placeholders

TEST(NotificationRules, DefaultRuleIsAPlaceholder)
{
    // A "default" rule (one the watch added for an app it saw) matches nothing:
    // the app follows prefix rules and the top-level default.
    auto r = Rules({
        {"com.facebook.*", Mode::Block},
        {"com.facebook.orca", Mode::Default},
        {"com.whatsapp", Mode::Default},
    }, Mode::Silent);
    EXPECT_EQ(r.lookup("com.facebook.orca"), Mode::Block);
    EXPECT_EQ(r.lookup("com.whatsapp"), Mode::Silent);
}

TEST(NotificationRules, NoteSeenAddsOnceAtTheEnd)
{
    auto r = Rules({{"com.whatsapp", Mode::Vibrate}});
    EXPECT_TRUE(r.noteSeen("com.google.android.gm"));
    EXPECT_FALSE(r.noteSeen("com.google.android.gm"));
    EXPECT_FALSE(r.noteSeen("com.whatsapp"));
    EXPECT_FALSE(r.noteSeen(""));
    EXPECT_FALSE(r.noteSeen(std::string(WatchNotificationRules::kMaxAppIdLen + 1, 'a')));
    ASSERT_EQ(r.rules.size(), 2u);
    EXPECT_EQ(r.rules.back().app, "com.google.android.gm");
    EXPECT_EQ(r.rules.back().mode, Mode::Default);
    // Seeing an app changes nothing about how it alerts.
    EXPECT_EQ(r.lookup("com.google.android.gm"), Mode::Default);
}

TEST(NotificationRules, NoteSeenWhenFullDropsOldestPlaceholderOnly)
{
    WatchNotificationRules r {};
    r.rules.push_back({"chosen.first", Mode::Block});
    for (size_t i = 1; i < WatchNotificationRules::kMaxRules; ++i) {
        r.rules.push_back({"seen." + std::to_string(i), Mode::Default});
    }
    ASSERT_EQ(r.rules.size(), WatchNotificationRules::kMaxRules);

    EXPECT_TRUE(r.noteSeen("new.app"));
    EXPECT_EQ(r.rules.size(), WatchNotificationRules::kMaxRules);
    EXPECT_NE(r.find("chosen.first"), nullptr);
    EXPECT_EQ(r.find("seen.1"), nullptr);
    EXPECT_NE(r.find("new.app"), nullptr);

    // All chosen: nothing can make room.
    for (auto &rule : r.rules) {
        rule.mode = Mode::Silent;
    }
    EXPECT_FALSE(r.noteSeen("another.app"));
    EXPECT_FALSE(r.setMode("another.app", Mode::Vibrate));
    EXPECT_EQ(r.rules.size(), WatchNotificationRules::kMaxRules);
}

TEST(NotificationRules, SetModeEditsOrAdds)
{
    auto r = Rules({{"com.whatsapp", Mode::Default}});
    EXPECT_TRUE(r.setMode("com.whatsapp", Mode::Silent));
    EXPECT_FALSE(r.setMode("com.whatsapp", Mode::Silent));
    EXPECT_EQ(r.lookup("com.whatsapp"), Mode::Silent);

    EXPECT_TRUE(r.setMode("org.telegram.messenger", Mode::Block));
    EXPECT_EQ(r.lookup("org.telegram.messenger"), Mode::Block);
    EXPECT_EQ(r.rules.size(), 2u);

    // Back to default: kept as a placeholder, so the app stays listed.
    EXPECT_TRUE(r.setMode("com.whatsapp", Mode::Default));
    EXPECT_EQ(r.lookup("com.whatsapp"), Mode::Default);
    EXPECT_NE(r.find("com.whatsapp"), nullptr);
}

TEST(NotificationRulesJson, FullListOfLongestIdsFitsTheFileBuffer)
{
    WatchNotificationRules in {};
    for (size_t i = 0; i < WatchNotificationRules::kMaxRules; ++i) {
        std::string app = std::to_string(i) + ".";
        app.resize(WatchNotificationRules::kMaxAppIdLen, 'x');
        in.rules.push_back({app, Mode::VibrateSound});
    }
    static char buf[8 * 1024];
    EXPECT_GT(Settings::NotificationRulesJson::Create(in, buf, sizeof(buf)), 0u);
}

// ---------------------------------------------------------------- labels

#include "Components/Shared/NotificationAppLabel.hpp"

TEST(NotificationAppLabel, KnownApps)
{
    EXPECT_EQ(NotificationAppLabel::For("com.google.android.gm"), "Gmail");
    EXPECT_EQ(NotificationAppLabel::For("com.whatsapp"), "WhatsApp");
    EXPECT_EQ(NotificationAppLabel::For("org.thoughtcrime.securesms"), "Signal");
}

TEST(NotificationAppLabel, UnknownAppsUseTheLastMeaningfulPart)
{
    EXPECT_EQ(NotificationAppLabel::For("com.example.someshop"), "Someshop");
    EXPECT_EQ(NotificationAppLabel::For("com.acme.weather.android"), "Weather");
    EXPECT_EQ(NotificationAppLabel::For("com.google.android.apps.fitness"), "Fitness");
    EXPECT_EQ(NotificationAppLabel::For("com.android"), "Android");
    EXPECT_EQ(NotificationAppLabel::For("single"), "Single");
}

TEST(NotificationAppLabel, PrefixRules)
{
    EXPECT_EQ(NotificationAppLabel::For("com.facebook.*"), "Facebook (all)");
    EXPECT_EQ(NotificationAppLabel::For("*"), "Everything");
}

TEST(NotificationAppLabel, CutToLength)
{
    EXPECT_EQ(NotificationAppLabel::For("com.example.averyveryverylongappname", 10).size(), 10u);
}

/**
 ******************************************************************************
 * @file    SettingsNotificationRules.hpp
 * @brief   Persistent per-app phone notification rules.
 ******************************************************************************
 * Stored in "2:/notification_rules.json", which the phone writes over BLE FTS.
 * A missing file means no rules: every notification behaves as before.
 * Format: see WatchNotificationRules.hpp.
 */

#ifndef __SETTINGS_NOTIFICATION_RULES_HPP
#define __SETTINGS_NOTIFICATION_RULES_HPP

#include "SettingsManagerBase.hpp"
#include "WatchNotificationRules.hpp"

namespace Settings
{

/// Room for kMaxRules entries at the longest app id: about 100 bytes each.
static constexpr size_t kNotificationRulesBufferSize = 8 * 1024;

class NotificationRules
    : public Settings::ManagerBase<WatchNotificationRules, kNotificationRulesBufferSize> {
public:
    static NotificationRules& GetInstance()
    {
        static NotificationRules sInstance;
        return sInstance;
    }

protected:
    bool parse(const char*             buff,
               size_t                  length,
               WatchNotificationRules& rules) override;

    size_t create(const WatchNotificationRules& rules,
                  char*                         buff,
                  size_t                        length) override;

private:
    NotificationRules();
};

} /* namespace Settings */

#endif /* __SETTINGS_NOTIFICATION_RULES_HPP */

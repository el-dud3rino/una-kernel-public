/**
 ******************************************************************************
 * @file    SettingsNotificationRules.cpp
 * @brief   Persistent per-app phone notification rules.
 ******************************************************************************
 */

#include "SettingsNotificationRules.hpp"
#include "NotificationRulesJson.hpp"

#include "main.h"

namespace Settings
{

NotificationRules::NotificationRules()
    : Settings::ManagerBase<WatchNotificationRules, kNotificationRulesBufferSize>(
            NOTIFICATION_RULES_FILE_FULL_PATH)
{
}

bool NotificationRules::parse(const char*             buff,
                              size_t                  length,
                              WatchNotificationRules& rules)
{
    return NotificationRulesJson::Parse(buff, length, rules);
}

size_t NotificationRules::create(const WatchNotificationRules& rules,
                                 char*                         buff,
                                 size_t                        length)
{
    return NotificationRulesJson::Create(rules, buff, length);
}

} /* namespace Settings */

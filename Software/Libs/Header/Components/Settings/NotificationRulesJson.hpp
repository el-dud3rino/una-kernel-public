/**
 ******************************************************************************
 * @file    NotificationRulesJson.hpp
 * @brief   JSON form of the per-app notification rules.
 ******************************************************************************
 * Kept apart from the file manager so it can be tested on the host without a
 * file system. Format: see WatchNotificationRules.hpp.
 */

#ifndef __NOTIFICATION_RULES_JSON_HPP
#define __NOTIFICATION_RULES_JSON_HPP

#include <cstddef>
#include "WatchNotificationRules.hpp"

namespace Settings
{
namespace NotificationRulesJson
{

/**
 * @brief   Parse the rules file.
 *
 * Lenient per entry: a rule with no app, an over-long app or an unknown mode
 * is skipped and the rest are kept, so one bad entry written by a newer phone
 * app does not discard the user's whole configuration. An unknown "default"
 * falls back to NotificationMode::Default.
 *
 * @return  false only when the buffer is not valid JSON.
 */
bool Parse(const char *buff, size_t length, WatchNotificationRules &rules);

/**
 * @brief   Serialise the rules.
 * @return  Bytes written (without the terminator), or 0 when it did not fit.
 */
size_t Create(const WatchNotificationRules &rules, char *buff, size_t length);

} /* namespace NotificationRulesJson */
} /* namespace Settings */

#endif /* __NOTIFICATION_RULES_JSON_HPP */

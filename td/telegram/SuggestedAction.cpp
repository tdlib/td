//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/SuggestedAction.h"

#include "td/telegram/ChannelId.h"
#include "td/telegram/Global.h"
#include "td/telegram/misc.h"
#include "td/telegram/SuggestedActionManager.h"
#include "td/telegram/Td.h"

#include "td/actor/actor.h"

#include "td/utils/algorithm.h"
#include "td/utils/logging.h"
#include "td/utils/misc.h"

#include <algorithm>

namespace td {

void SuggestedAction::init(Type type) {
  type_ = type;
}

SuggestedAction::SuggestedAction(Slice action_str) {
  if (action_str == Slice("AUTOARCHIVE_POPULAR")) {
    init(Type::EnableArchiveAndMuteNewChats);
  } else if (action_str == Slice("VALIDATE_PASSWORD")) {
    init(Type::CheckPassword);
  } else if (action_str == Slice("VALIDATE_PHONE_NUMBER")) {
    init(Type::CheckPhoneNumber);
  } else if (action_str == Slice("NEWCOMER_TICKS")) {
    init(Type::ViewChecksHint);
  } else if (action_str == Slice("SETUP_PASSWORD")) {
    init(Type::SetPassword);
  } else if (action_str == Slice("PREMIUM_UPGRADE")) {
    init(Type::UpgradePremium);
  } else if (action_str == Slice("PREMIUM_ANNUAL")) {
    init(Type::SubscribeToAnnualPremium);
  } else if (action_str == Slice("PREMIUM_RESTORE")) {
    init(Type::RestorePremium);
  } else if (action_str == Slice("PREMIUM_CHRISTMAS")) {
    init(Type::GiftPremiumForChristmas);
  } else if (action_str == Slice("BIRTHDAY_SETUP")) {
    init(Type::BirthdaySetup);
  } else if (action_str == Slice("PREMIUM_GRACE")) {
    init(Type::PremiumGrace);
  } else if (action_str == Slice("STARS_SUBSCRIPTION_LOW_BALANCE")) {
    init(Type::StarsSubscriptionLowBalance);
  } else if (action_str == Slice("USERPIC_SETUP")) {
    init(Type::UserpicSetup);
  } else if (action_str == Slice("SETUP_LOGIN_EMAIL")) {
    init(Type::SetupLoginEmail);
  } else if (action_str == Slice("SETUP_LOGIN_EMAIL_NOSKIP")) {
    init(Type::SetupLoginEmailNoskip);
  } else if (action_str == Slice("SETUP_PASSKEY")) {
    init(Type::SetupPasskey);
  } else if (action_str == Slice("WALLET_FIRST_INCOMING_TRANSFER")) {
    init(Type::WalletFirstIncomingTransfer);
  }
}

SuggestedAction::SuggestedAction(const UserManager *user_manager,
                                 telegram_api::object_ptr<telegram_api::pendingSuggestion> action) {
  CHECK(action != nullptr);
  if (action->suggestion_.empty() || action->url_.empty()) {
    return;
  }
  type_ = Type::Custom;
  custom_type_ = std::move(action->suggestion_);
  title_ = get_formatted_text(user_manager, std::move(action->title_), true, false, "SuggestedAction");
  description_ = get_formatted_text(user_manager, std::move(action->description_), true, false, "SuggestedAction");
  url_ = std::move(action->url_);
}

SuggestedAction::SuggestedAction(Slice action_str, DialogId dialog_id) {
  CHECK(dialog_id.is_valid());
  if (action_str == Slice("CONVERT_GIGAGROUP")) {
    type_ = Type::ConvertToGigagroup;
    dialog_id_ = dialog_id;
  }
}

SuggestedAction::SuggestedAction(td_api::object_ptr<td_api::SuggestedAction> &&suggested_action) {
  if (suggested_action == nullptr) {
    return;
  }
  switch (suggested_action->get_id()) {
    case td_api::suggestedActionEnableArchiveAndMuteNewChats::ID:
      init(Type::EnableArchiveAndMuteNewChats);
      break;
    case td_api::suggestedActionCheckPassword::ID:
      init(Type::CheckPassword);
      break;
    case td_api::suggestedActionCheckPhoneNumber::ID:
      init(Type::CheckPhoneNumber);
      break;
    case td_api::suggestedActionViewChecksHint::ID:
      init(Type::ViewChecksHint);
      break;
    case td_api::suggestedActionConvertToBroadcastGroup::ID: {
      auto action = static_cast<const td_api::suggestedActionConvertToBroadcastGroup *>(suggested_action.get());
      ChannelId channel_id(action->supergroup_id_);
      if (channel_id.is_valid()) {
        type_ = Type::ConvertToGigagroup;
        dialog_id_ = DialogId(channel_id);
      }
      break;
    }
    case td_api::suggestedActionSetPassword::ID: {
      const auto *action = static_cast<const td_api::suggestedActionSetPassword *>(suggested_action.get());
      type_ = Type::SetPassword;
      otherwise_relogin_days_ = action->authorization_delay_;
      break;
    }
    case td_api::suggestedActionUpgradePremium::ID:
      init(Type::UpgradePremium);
      break;
    case td_api::suggestedActionSubscribeToAnnualPremium::ID:
      init(Type::SubscribeToAnnualPremium);
      break;
    case td_api::suggestedActionRestorePremium::ID:
      init(Type::RestorePremium);
      break;
    case td_api::suggestedActionGiftPremiumForChristmas::ID:
      init(Type::GiftPremiumForChristmas);
      break;
    case td_api::suggestedActionSetBirthdate::ID:
      init(Type::BirthdaySetup);
      break;
    case td_api::suggestedActionExtendPremium::ID:
      init(Type::PremiumGrace);
      break;
    case td_api::suggestedActionExtendStarSubscriptions::ID:
      init(Type::StarsSubscriptionLowBalance);
      break;
    case td_api::suggestedActionSetProfilePhoto::ID:
      init(Type::UserpicSetup);
      break;
    case td_api::suggestedActionCustom::ID: {
      auto *action = static_cast<td_api::suggestedActionCustom *>(suggested_action.get());
      if (!clean_input_string(action->name_) || !clean_input_string(action->url_)) {
        break;
      }
      type_ = Type::Custom;
      custom_type_ = std::move(action->name_);
      url_ = std::move(action->url_);
      break;
    }
    case td_api::suggestedActionSetLoginEmailAddress::ID: {
      auto *action = static_cast<td_api::suggestedActionSetLoginEmailAddress *>(suggested_action.get());
      if (action->can_be_hidden_) {
        init(Type::SetupLoginEmail);
      } else {
        init(Type::SetupLoginEmailNoskip);
      }
      break;
    }
    case td_api::suggestedActionAddLoginPasskey::ID:
      init(Type::SetupPasskey);
      break;
    case td_api::suggestedActionViewFirstTonWalletTransferHint::ID:
      init(Type::WalletFirstIncomingTransfer);
      break;
    default:
      UNREACHABLE();
  }
}

string SuggestedAction::get_suggested_action_str() const {
  switch (type_) {
    case Type::EnableArchiveAndMuteNewChats:
      return "AUTOARCHIVE_POPULAR";
    case Type::CheckPassword:
      return "VALIDATE_PASSWORD";
    case Type::CheckPhoneNumber:
      return "VALIDATE_PHONE_NUMBER";
    case Type::ViewChecksHint:
      return "NEWCOMER_TICKS";
    case Type::ConvertToGigagroup:
      return "CONVERT_GIGAGROUP";
    case Type::SetPassword:
      return "SETUP_PASSWORD";
    case Type::UpgradePremium:
      return "PREMIUM_UPGRADE";
    case Type::SubscribeToAnnualPremium:
      return "PREMIUM_ANNUAL";
    case Type::RestorePremium:
      return "PREMIUM_RESTORE";
    case Type::GiftPremiumForChristmas:
      return "PREMIUM_CHRISTMAS";
    case Type::BirthdaySetup:
      return "BIRTHDAY_SETUP";
    case Type::PremiumGrace:
      return "PREMIUM_GRACE";
    case Type::StarsSubscriptionLowBalance:
      return "STARS_SUBSCRIPTION_LOW_BALANCE";
    case Type::UserpicSetup:
      return "USERPIC_SETUP";
    case Type::Custom:
      return custom_type_;
    case Type::SetupLoginEmail:
      return "SETUP_LOGIN_EMAIL";
    case Type::SetupLoginEmailNoskip:
      return "SETUP_LOGIN_EMAIL_NOSKIP";
    case Type::SetupPasskey:
      return "SETUP_PASSKEY";
    case Type::WalletFirstIncomingTransfer:
      return "WALLET_FIRST_INCOMING_TRANSFER";
    default:
      return string();
  }
}

td_api::object_ptr<td_api::SuggestedAction> SuggestedAction::get_suggested_action_object(
    const UserManager *user_manager) const {
  switch (type_) {
    case Type::Empty:
      return nullptr;
    case Type::EnableArchiveAndMuteNewChats:
      return td_api::make_object<td_api::suggestedActionEnableArchiveAndMuteNewChats>();
    case Type::CheckPassword:
      return td_api::make_object<td_api::suggestedActionCheckPassword>();
    case Type::CheckPhoneNumber:
      return td_api::make_object<td_api::suggestedActionCheckPhoneNumber>();
    case Type::ViewChecksHint:
      return td_api::make_object<td_api::suggestedActionViewChecksHint>();
    case Type::ConvertToGigagroup:
      return td_api::make_object<td_api::suggestedActionConvertToBroadcastGroup>(dialog_id_.get_channel_id().get());
    case Type::SetPassword:
      return td_api::make_object<td_api::suggestedActionSetPassword>(otherwise_relogin_days_);
    case Type::UpgradePremium:
      return td_api::make_object<td_api::suggestedActionUpgradePremium>();
    case Type::SubscribeToAnnualPremium:
      return td_api::make_object<td_api::suggestedActionSubscribeToAnnualPremium>();
    case Type::RestorePremium:
      return td_api::make_object<td_api::suggestedActionRestorePremium>();
    case Type::GiftPremiumForChristmas:
      return td_api::make_object<td_api::suggestedActionGiftPremiumForChristmas>();
    case Type::BirthdaySetup:
      return td_api::make_object<td_api::suggestedActionSetBirthdate>();
    case Type::PremiumGrace:
      return td_api::make_object<td_api::suggestedActionExtendPremium>(
          G()->get_option_string("premium_manage_subscription_url", "https://t.me/premiumbot?start=status"));
    case Type::StarsSubscriptionLowBalance:
      return td_api::make_object<td_api::suggestedActionExtendStarSubscriptions>();
    case Type::UserpicSetup:
      return td_api::make_object<td_api::suggestedActionSetProfilePhoto>();
    case Type::Custom:
      return td_api::make_object<td_api::suggestedActionCustom>(
          custom_type_, get_formatted_text_object(user_manager, title_, true, -1),
          get_formatted_text_object(user_manager, description_, true, -1), url_);
    case Type::SetupLoginEmail:
      return td_api::make_object<td_api::suggestedActionSetLoginEmailAddress>(true);
    case Type::SetupLoginEmailNoskip:
      return td_api::make_object<td_api::suggestedActionSetLoginEmailAddress>(false);
    case Type::SetupPasskey:
      return td_api::make_object<td_api::suggestedActionAddLoginPasskey>();
    case Type::WalletFirstIncomingTransfer:
      return td_api::make_object<td_api::suggestedActionViewFirstTonWalletTransferHint>();
    default:
      UNREACHABLE();
      return nullptr;
  }
}

td_api::object_ptr<td_api::updateSuggestedActions> get_update_suggested_actions_object(
    const UserManager *user_manager, const vector<SuggestedAction> &added_actions,
    const vector<SuggestedAction> &removed_actions, const char *source) {
  LOG(INFO) << "Get updateSuggestedActions from " << source;
  auto get_object = [user_manager](const SuggestedAction &action) {
    return action.get_suggested_action_object(user_manager);
  };
  return td_api::make_object<td_api::updateSuggestedActions>(transform(added_actions, get_object),
                                                             transform(removed_actions, get_object));
}

// operator== compares only the fields, which identify an action
static bool is_suggested_action_changed(const SuggestedAction &old_action, const SuggestedAction &new_action) {
  return old_action.otherwise_relogin_days_ != new_action.otherwise_relogin_days_ ||
         old_action.title_ != new_action.title_ || old_action.description_ != new_action.description_;
}

bool update_suggested_actions(const UserManager *user_manager, vector<SuggestedAction> &suggested_actions,
                              vector<SuggestedAction> &&new_suggested_actions) {
  td::unique(new_suggested_actions);

  vector<SuggestedAction> added_actions;
  vector<SuggestedAction> removed_actions;
  vector<SuggestedAction> changed_actions;
  auto old_it = suggested_actions.begin();
  auto new_it = new_suggested_actions.begin();
  while (old_it != suggested_actions.end() || new_it != new_suggested_actions.end()) {
    if (old_it != suggested_actions.end() && (new_it == new_suggested_actions.end() || *old_it < *new_it)) {
      removed_actions.push_back(*old_it++);
    } else if (old_it == suggested_actions.end() || *new_it < *old_it) {
      added_actions.push_back(*new_it++);
    } else {
      if (is_suggested_action_changed(*old_it, *new_it)) {
        // remove the old version of the action and add the new version in a separate update
        removed_actions.push_back(*old_it);
        changed_actions.push_back(*new_it);
      }
      ++old_it;
      ++new_it;
    }
  }
  if (added_actions.empty() && removed_actions.empty()) {
    return false;
  }
  suggested_actions = std::move(new_suggested_actions);
  send_closure(
      G()->td(), &Td::send_update,
      get_update_suggested_actions_object(user_manager, added_actions, removed_actions, "update_suggested_actions"));
  if (!changed_actions.empty()) {
    send_closure(G()->td(), &Td::send_update,
                 get_update_suggested_actions_object(user_manager, changed_actions, {}, "update_suggested_actions 2"));
  }
  return true;
}

bool remove_suggested_action(const UserManager *user_manager, vector<SuggestedAction> &suggested_actions,
                             SuggestedAction suggested_action) {
  if (td::remove(suggested_actions, suggested_action)) {
    send_closure(G()->td(), &Td::send_update,
                 get_update_suggested_actions_object(user_manager, {}, {suggested_action}, "remove_suggested_action"));
    return true;
  }
  return false;
}

void dismiss_suggested_action(SuggestedAction action, Promise<Unit> &&promise) {
  switch (action.type_) {
    case SuggestedAction::Type::Empty:
      return promise.set_error(400, "Action must be non-empty");
    case SuggestedAction::Type::SetupLoginEmailNoskip:
      return promise.set_error(400, "The action can't be hidden");
    case SuggestedAction::Type::EnableArchiveAndMuteNewChats:
    case SuggestedAction::Type::CheckPassword:
    case SuggestedAction::Type::CheckPhoneNumber:
    case SuggestedAction::Type::ViewChecksHint:
    case SuggestedAction::Type::UpgradePremium:
    case SuggestedAction::Type::SubscribeToAnnualPremium:
    case SuggestedAction::Type::RestorePremium:
    case SuggestedAction::Type::GiftPremiumForChristmas:
    case SuggestedAction::Type::BirthdaySetup:
    case SuggestedAction::Type::PremiumGrace:
    case SuggestedAction::Type::StarsSubscriptionLowBalance:
    case SuggestedAction::Type::ConvertToGigagroup:
    case SuggestedAction::Type::UserpicSetup:
    case SuggestedAction::Type::Custom:
    case SuggestedAction::Type::SetupLoginEmail:
    case SuggestedAction::Type::SetupPasskey:
    case SuggestedAction::Type::WalletFirstIncomingTransfer:
      return send_closure_later(G()->suggested_action_manager(), &SuggestedActionManager::dismiss_suggested_action,
                                std::move(action), std::move(promise));
    case SuggestedAction::Type::SetPassword: {
      if (action.otherwise_relogin_days_ < 0) {
        return promise.set_error(400, "Invalid authorization_delay specified");
      }
      if (action.otherwise_relogin_days_ == 0) {
        return send_closure_later(G()->suggested_action_manager(), &SuggestedActionManager::dismiss_suggested_action,
                                  std::move(action), std::move(promise));
      }
      auto days = narrow_cast<int32>(G()->get_option_integer("otherwise_relogin_days"));
      if (days == action.otherwise_relogin_days_) {
        vector<SuggestedAction> removed_actions{SuggestedAction{SuggestedAction::Type::SetPassword, DialogId(), days}};
        send_closure(G()->td(), &Td::send_update,
                     get_update_suggested_actions_object(nullptr, {}, removed_actions, "dismiss_suggested_action"));
        G()->set_option_empty("otherwise_relogin_days");
      }
      return promise.set_value(Unit());
    }
    default:
      UNREACHABLE();
      return;
  }
}

}  // namespace td

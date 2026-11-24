//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/BotProfileWidget.h"

#include "td/telegram/WidgetManager.h"

#include "td/utils/logging.h"

namespace td {

BotProfileWidget::BotProfileWidget(telegram_api::object_ptr<telegram_api::botProfileWidget> &&widget)
    : html_(WidgetManager::get_widget_html(widget->payload_.as_slice()))
    , public_data_(std::move(widget->public_data_))
    , public_data_hash_(widget->public_data_hash_)
    , chat_data_(std::move(widget->chat_data_))
    , can_query_(widget->can_query_)
    , background_query_(widget->background_query_) {
}

unique_ptr<BotProfileWidget> BotProfileWidget::get_bot_profile_widget(
    telegram_api::object_ptr<telegram_api::botProfileWidget> &&widget) {
  if (widget == nullptr) {
    return nullptr;
  }
  auto result = unique_ptr<BotProfileWidget>(new BotProfileWidget(std::move(widget)));
  if (result->html_.empty()) {
    LOG(ERROR) << "Receive invalid bot profile widget payload";
    return nullptr;
  }
  return result;
}

td_api::object_ptr<td_api::botProfileWidget> BotProfileWidget::get_bot_profile_widget_object(
    bool is_bot_started) const {
  return td_api::make_object<td_api::botProfileWidget>(html_, public_data_, chat_data_, is_bot_started,
                                                       can_query_ && is_bot_started,
                                                       background_query_ && is_bot_started);
}

void BotProfileWidget::update_public_data(string &&public_data, int64 public_data_hash, bool &is_changed,
                                          bool &need_update) {
  if (public_data_ != public_data) {
    public_data_ = std::move(public_data);
    is_changed = true;
    need_update = true;
  }
  if (public_data_hash_ != public_data_hash) {
    public_data_hash_ = public_data_hash;
    is_changed = true;
  }
}

bool BotProfileWidget::set_chat_data(string &&chat_data) {
  if (chat_data_ == chat_data) {
    return false;
  }
  chat_data_ = std::move(chat_data);
  return true;
}

bool operator==(const BotProfileWidget &lhs, const BotProfileWidget &rhs) {
  return lhs.html_ == rhs.html_ && lhs.public_data_ == rhs.public_data_ &&
         lhs.public_data_hash_ == rhs.public_data_hash_ && lhs.chat_data_ == rhs.chat_data_ &&
         lhs.can_query_ == rhs.can_query_ && lhs.background_query_ == rhs.background_query_;
}

bool operator!=(const BotProfileWidget &lhs, const BotProfileWidget &rhs) {
  return !(lhs == rhs);
}

bool need_update_bot_profile_widget(const unique_ptr<BotProfileWidget> &old_widget,
                                    const unique_ptr<BotProfileWidget> &new_widget) {
  if (old_widget == nullptr || new_widget == nullptr) {
    return (old_widget == nullptr) != (new_widget == nullptr);
  }
  return old_widget->html_ != new_widget->html_ || old_widget->public_data_ != new_widget->public_data_ ||
         old_widget->chat_data_ != new_widget->chat_data_ || old_widget->can_query_ != new_widget->can_query_ ||
         old_widget->background_query_ != new_widget->background_query_;
}

}  // namespace td

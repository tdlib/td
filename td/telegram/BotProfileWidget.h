//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/telegram/td_api.h"
#include "td/telegram/telegram_api.h"

#include "td/utils/common.h"

#include <utility>

namespace td {

class BotProfileWidget {
  string html_;
  string public_data_;
  int64 public_data_hash_ = 0;
  string chat_data_;
  bool can_query_ = false;
  bool background_query_ = false;

  friend bool operator==(const BotProfileWidget &lhs, const BotProfileWidget &rhs);

  friend bool need_update_bot_profile_widget(const unique_ptr<BotProfileWidget> &old_widget,
                                             const unique_ptr<BotProfileWidget> &new_widget);

  explicit BotProfileWidget(telegram_api::object_ptr<telegram_api::botProfileWidget> &&widget);

 public:
  BotProfileWidget() = default;

  static unique_ptr<BotProfileWidget> get_bot_profile_widget(
      telegram_api::object_ptr<telegram_api::botProfileWidget> &&widget);

  td_api::object_ptr<td_api::botProfileWidget> get_bot_profile_widget_object(bool is_bot_started) const;

  std::pair<string, int64> get_public_data() const {
    return {public_data_, public_data_hash_};
  }

  void update_public_data(string &&public_data, int64 public_data_hash, bool &is_changed, bool &need_update);

  // returns true, if the chat data has changed
  bool set_chat_data(string &&chat_data);

  template <class StorerT>
  void store(StorerT &storer) const;

  template <class ParserT>
  void parse(ParserT &parser);
};

bool operator==(const BotProfileWidget &lhs, const BotProfileWidget &rhs);
bool operator!=(const BotProfileWidget &lhs, const BotProfileWidget &rhs);

// returns false, if the widgets differ only in public data hash
bool need_update_bot_profile_widget(const unique_ptr<BotProfileWidget> &old_widget,
                                    const unique_ptr<BotProfileWidget> &new_widget);

}  // namespace td

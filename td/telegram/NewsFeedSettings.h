//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/telegram/DialogFilterId.h"
#include "td/telegram/td_api.h"
#include "td/telegram/telegram_api.h"

#include "td/utils/common.h"
#include "td/utils/StringBuilder.h"

namespace td {

class NewsFeedSettings {
  vector<DialogFilterId> dialog_filter_ids_;
  string translation_language_code_;
  vector<string> do_not_translate_language_codes_;
  bool exclude_archived_ = false;
  bool is_recommended_news_feed_selected_ = true;
  bool use_expanded_view_ = false;

  friend bool operator==(const NewsFeedSettings &lhs, const NewsFeedSettings &rhs);

  friend StringBuilder &operator<<(StringBuilder &string_builder, const NewsFeedSettings &news_feed_settings);

 public:
  NewsFeedSettings() = default;

  explicit NewsFeedSettings(telegram_api::object_ptr<telegram_api::feedSettings> &&settings);

  td_api::object_ptr<td_api::newsfeedSettings> get_newsfeed_settings_object() const;

  template <class StorerT>
  void store(StorerT &storer) const;

  template <class ParserT>
  void parse(ParserT &parser);
};

bool operator==(const NewsFeedSettings &lhs, const NewsFeedSettings &rhs);

bool operator!=(const NewsFeedSettings &lhs, const NewsFeedSettings &rhs);

StringBuilder &operator<<(StringBuilder &string_builder, const NewsFeedSettings &news_feed_settings);

}  // namespace td

//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/NewsFeedSettings.h"

#include "td/utils/algorithm.h"
#include "td/utils/logging.h"

#include <utility>

namespace td {

NewsFeedSettings::NewsFeedSettings(telegram_api::object_ptr<telegram_api::feedSettings> &&settings) {
  CHECK(settings != nullptr);
  for (auto filter_id : settings->filter_ids_) {
    DialogFilterId dialog_filter_id(filter_id);
    if (!dialog_filter_id.is_valid()) {
      LOG(ERROR) << "Receive invalid " << dialog_filter_id << " in newsfeed settings";
      continue;
    }
    if (!td::contains(dialog_filter_ids_, dialog_filter_id)) {
      dialog_filter_ids_.push_back(dialog_filter_id);
    }
  }
  translation_language_code_ = std::move(settings->for_you_translate_to_lang_);
  do_not_translate_language_codes_ = std::move(settings->for_you_do_not_translate_langs_);
  exclude_archived_ = settings->exclude_archive_;
  is_recommended_news_feed_selected_ = !settings->open_added_;
  use_expanded_view_ = settings->expanded_view_;
}

td_api::object_ptr<td_api::newsfeedSettings> NewsFeedSettings::get_newsfeed_settings_object() const {
  return td_api::make_object<td_api::newsfeedSettings>(
      exclude_archived_, transform(dialog_filter_ids_, [](auto dialog_filter_id) { return dialog_filter_id.get(); }),
      is_recommended_news_feed_selected_, use_expanded_view_, translation_language_code_,
      vector<string>(do_not_translate_language_codes_));
}

bool operator==(const NewsFeedSettings &lhs, const NewsFeedSettings &rhs) {
  return lhs.dialog_filter_ids_ == rhs.dialog_filter_ids_ &&
         lhs.translation_language_code_ == rhs.translation_language_code_ &&
         lhs.do_not_translate_language_codes_ == rhs.do_not_translate_language_codes_ &&
         lhs.exclude_archived_ == rhs.exclude_archived_ &&
         lhs.is_recommended_news_feed_selected_ == rhs.is_recommended_news_feed_selected_ &&
         lhs.use_expanded_view_ == rhs.use_expanded_view_;
}

bool operator!=(const NewsFeedSettings &lhs, const NewsFeedSettings &rhs) {
  return !(lhs == rhs);
}

StringBuilder &operator<<(StringBuilder &string_builder, const NewsFeedSettings &news_feed_settings) {
  return string_builder << "NewsFeedSettings[" << news_feed_settings.dialog_filter_ids_
                        << ", exclude archived = " << news_feed_settings.exclude_archived_
                        << ", recommended selected = " << news_feed_settings.is_recommended_news_feed_selected_
                        << ", expanded view = " << news_feed_settings.use_expanded_view_ << ", translate to "
                        << news_feed_settings.translation_language_code_ << " except "
                        << news_feed_settings.do_not_translate_language_codes_ << ']';
}

}  // namespace td

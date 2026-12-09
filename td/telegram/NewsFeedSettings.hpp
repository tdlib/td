//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/telegram/NewsFeedSettings.h"

#include "td/utils/tl_helpers.h"

namespace td {

template <class StorerT>
void NewsFeedSettings::store(StorerT &storer) const {
  bool has_dialog_filter_ids = !dialog_filter_ids_.empty();
  bool has_translation_language_code = !translation_language_code_.empty();
  bool has_do_not_translate_language_codes = !do_not_translate_language_codes_.empty();
  BEGIN_STORE_FLAGS();
  STORE_FLAG(exclude_archived_);
  STORE_FLAG(is_recommended_news_feed_selected_);
  STORE_FLAG(use_expanded_view_);
  STORE_FLAG(has_dialog_filter_ids);
  STORE_FLAG(has_translation_language_code);
  STORE_FLAG(has_do_not_translate_language_codes);
  END_STORE_FLAGS();
  if (has_dialog_filter_ids) {
    td::store(dialog_filter_ids_, storer);
  }
  if (has_translation_language_code) {
    td::store(translation_language_code_, storer);
  }
  if (has_do_not_translate_language_codes) {
    td::store(do_not_translate_language_codes_, storer);
  }
}

template <class ParserT>
void NewsFeedSettings::parse(ParserT &parser) {
  bool has_dialog_filter_ids;
  bool has_translation_language_code;
  bool has_do_not_translate_language_codes;
  BEGIN_PARSE_FLAGS();
  PARSE_FLAG(exclude_archived_);
  PARSE_FLAG(is_recommended_news_feed_selected_);
  PARSE_FLAG(use_expanded_view_);
  PARSE_FLAG(has_dialog_filter_ids);
  PARSE_FLAG(has_translation_language_code);
  PARSE_FLAG(has_do_not_translate_language_codes);
  END_PARSE_FLAGS();
  if (has_dialog_filter_ids) {
    td::parse(dialog_filter_ids_, parser);
  }
  if (has_translation_language_code) {
    td::parse(translation_language_code_, parser);
  }
  if (has_do_not_translate_language_codes) {
    td::parse(do_not_translate_language_codes_, parser);
  }
}

}  // namespace td

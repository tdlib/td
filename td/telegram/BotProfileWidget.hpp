//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/telegram/BotProfileWidget.h"

#include "td/utils/common.h"
#include "td/utils/tl_helpers.h"

namespace td {

template <class StorerT>
void BotProfileWidget::store(StorerT &storer) const {
  bool has_public_data = !public_data_.empty();
  bool has_public_data_hash = public_data_hash_ != 0;
  bool has_chat_data = !chat_data_.empty();
  BEGIN_STORE_FLAGS();
  STORE_FLAG(can_query_);
  STORE_FLAG(background_query_);
  STORE_FLAG(has_public_data);
  STORE_FLAG(has_public_data_hash);
  STORE_FLAG(has_chat_data);
  END_STORE_FLAGS();
  td::store(html_, storer);
  if (has_public_data) {
    td::store(public_data_, storer);
  }
  if (has_public_data_hash) {
    td::store(public_data_hash_, storer);
  }
  if (has_chat_data) {
    td::store(chat_data_, storer);
  }
}

template <class ParserT>
void BotProfileWidget::parse(ParserT &parser) {
  bool has_public_data;
  bool has_public_data_hash;
  bool has_chat_data;
  BEGIN_PARSE_FLAGS();
  PARSE_FLAG(can_query_);
  PARSE_FLAG(background_query_);
  PARSE_FLAG(has_public_data);
  PARSE_FLAG(has_public_data_hash);
  PARSE_FLAG(has_chat_data);
  END_PARSE_FLAGS();
  td::parse(html_, parser);
  if (has_public_data) {
    td::parse(public_data_, parser);
  }
  if (has_public_data_hash) {
    td::parse(public_data_hash_, parser);
  }
  if (has_chat_data) {
    td::parse(chat_data_, parser);
  }
}

}  // namespace td

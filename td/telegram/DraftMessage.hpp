//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/telegram/DraftMessage.h"

#include "td/telegram/InputMessageText.hpp"
#include "td/telegram/MessageContent.h"
#include "td/telegram/MessageId.h"
#include "td/telegram/MessageInputReplyTo.hpp"
#include "td/telegram/RichMessage.h"
#include "td/telegram/RichMessage.hpp"
#include "td/telegram/SuggestedPost.hpp"
#include "td/telegram/Version.h"

#include "td/utils/tl_helpers.h"

namespace td {

template <class StorerT>
void DraftMessage::store(StorerT &storer) const {
  bool has_input_message_text = !input_message_text_.is_empty();
  bool has_message_input_reply_to = !message_input_reply_to_.is_empty();
  bool has_local_content = local_content_ != nullptr;
  bool has_message_effect_id = message_effect_id_.is_valid();
  bool has_suggested_post = suggested_post_ != nullptr;
  bool is_rich = rich_message_content_ != nullptr;
  BEGIN_STORE_FLAGS();
  STORE_FLAG(has_input_message_text);
  STORE_FLAG(has_message_input_reply_to);
  STORE_FLAG(has_local_content);
  STORE_FLAG(has_message_effect_id);
  STORE_FLAG(has_suggested_post);
  STORE_FLAG(false);
  STORE_FLAG(is_rich);
  END_STORE_FLAGS();
  td::store(date_, storer);
  if (has_input_message_text) {
    td::store(input_message_text_, storer);
  }
  if (has_message_input_reply_to) {
    td::store(message_input_reply_to_, storer);
  }
  if (has_local_content) {
    store_draft_message_content(local_content_.get(), storer);
  }
  if (has_message_effect_id) {
    td::store(message_effect_id_, storer);
  }
  if (has_suggested_post) {
    td::store(suggested_post_, storer);
  }
  if (is_rich) {
    store_message_content(rich_message_content_.get(), storer);
  }
}

template <class ParserT>
void DraftMessage::parse(ParserT &parser) {
  bool has_legacy_reply_to_message_id;
  bool has_input_message_text;
  bool has_message_input_reply_to = false;
  bool has_local_content = false;
  bool has_message_effect_id = false;
  bool has_suggested_post = false;
  bool is_rich_legacy = false;
  bool is_rich = false;
  if (parser.version() >= static_cast<int32>(Version::SupportRepliesInOtherChats)) {
    has_legacy_reply_to_message_id = false;
    BEGIN_PARSE_FLAGS();
    PARSE_FLAG(has_input_message_text);
    PARSE_FLAG(has_message_input_reply_to);
    PARSE_FLAG(has_local_content);
    PARSE_FLAG(has_message_effect_id);
    PARSE_FLAG(has_suggested_post);
    PARSE_FLAG(is_rich_legacy);
    PARSE_FLAG(is_rich);
    END_PARSE_FLAGS();
  } else {
    has_legacy_reply_to_message_id = true;
    has_input_message_text = true;
  }
  td::parse(date_, parser);
  if (has_legacy_reply_to_message_id) {
    MessageId legacy_reply_to_message_id;
    td::parse(legacy_reply_to_message_id, parser);
    message_input_reply_to_ = MessageInputReplyTo::regular(legacy_reply_to_message_id);
  }
  if (has_input_message_text) {
    td::parse(input_message_text_, parser);
  }
  if (has_message_input_reply_to) {
    td::parse(message_input_reply_to_, parser);

    auto message_id = message_input_reply_to_.get_same_chat_reply_to_message_id();
    if (message_id.is_valid() && (message_id.is_yet_unsent() || message_id.is_local())) {
      message_input_reply_to_ = {};
    }
  }
  if (has_local_content) {
    parse_draft_message_content(local_content_, parser);
  }
  if (has_message_effect_id) {
    td::parse(message_effect_id_, parser);
  }
  if (has_suggested_post) {
    td::parse(suggested_post_, parser);
    if (suggested_post_->has_gram_price()) {
      suggested_post_ = nullptr;
    }
  }
  if (is_rich_legacy) {
    RichMessage rich_message;
    td::parse(rich_message, parser);
    rich_message_content_ = create_rich_message_content(std::move(rich_message));
  }
  if (is_rich) {
    parse_message_content(rich_message_content_, parser);
  }
}

}  // namespace td

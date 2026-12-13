//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/telegram/td_api.h"

#include "td/utils/common.h"
#include "td/utils/Slice.h"
#include "td/utils/Status.h"
#include "td/utils/StringBuilder.h"

namespace td {

class NewsFeedAction {
  enum class Type : int32 { Share, CopyLink, OpenLink, OpenMedia, HideChat, OpenChat, OpenMessage, OpenInstantView };
  Type type_ = Type::Share;
  Slice kind_;

  NewsFeedAction(Type type, Slice kind) : type_(type), kind_(kind) {
  }

  friend StringBuilder &operator<<(StringBuilder &string_builder, const NewsFeedAction &action);

 public:
  static Result<NewsFeedAction> get_news_feed_action(const td_api::object_ptr<td_api::NewsfeedAction> &action);

  bool is_chat_action() const {
    return type_ == Type::HideChat || type_ == Type::OpenChat;
  }

  Slice get_action() const;

  Slice get_kind() const {
    return kind_;
  }
};

StringBuilder &operator<<(StringBuilder &string_builder, const NewsFeedAction &action);

}  // namespace td

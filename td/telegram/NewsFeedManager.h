//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/telegram/td_api.h"
#include "td/telegram/telegram_api.h"

#include "td/actor/actor.h"

#include "td/utils/common.h"
#include "td/utils/FlatHashMap.h"
#include "td/utils/Promise.h"
#include "td/utils/Status.h"

namespace td {

class Td;

class NewsFeedManager final : public Actor {
 public:
  NewsFeedManager(Td *td, ActorShared<> parent);

  void get_news_feed(int32 chat_folder_id, td_api::object_ptr<td_api::newsFeedPosition> &&from_position,
                     bool from_read_position, int32 offset, int32 limit,
                     Promise<td_api::object_ptr<td_api::newsFeed>> &&promise);

  void get_channel_differences_if_needed(telegram_api::object_ptr<telegram_api::feed_feedMessages> &&feed_messages,
                                         Promise<td_api::object_ptr<td_api::newsFeed>> &&promise);

  void read_news_feed(int32 chat_folder_id, td_api::object_ptr<td_api::newsFeedPosition> &&position,
                      Promise<Unit> &&promise);

  void on_update_read_feed(telegram_api::object_ptr<telegram_api::updateReadFeed> &&update);

 private:
  static constexpr int32 MAX_GET_NEWS_FEED = 100;

  void tear_down() final;

  static Status check_chat_folder_id(int32 chat_folder_id);

  void on_get_feed_messages(telegram_api::object_ptr<telegram_api::feed_feedMessages> &&feed_messages,
                            Promise<td_api::object_ptr<td_api::newsFeed>> &&promise);

  static Result<telegram_api::object_ptr<telegram_api::feedPosition>> get_input_feed_position(
      const td_api::object_ptr<td_api::newsFeedPosition> &position);

  td_api::object_ptr<td_api::newsFeedPosition> get_news_feed_position_object(
      const telegram_api::object_ptr<telegram_api::feedPosition> &position) const;

  struct UnreadCounts {
    int32 unread_count_ = -1;
    int32 unread_muted_count_ = -1;
  };

  Td *td_;
  ActorShared<> parent_;

  FlatHashMap<int32, UnreadCounts> unread_counts_;
};

}  // namespace td

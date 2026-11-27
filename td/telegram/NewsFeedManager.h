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
#include "td/utils/Status.h"

namespace td {

class Td;

class NewsFeedManager final : public Actor {
 public:
  NewsFeedManager(Td *td, ActorShared<> parent);

 private:
  void tear_down() final;

  static Result<telegram_api::object_ptr<telegram_api::feedPosition>> get_input_feed_position(
      const td_api::object_ptr<td_api::newsFeedPosition> &position);

  td_api::object_ptr<td_api::newsFeedPosition> get_news_feed_position_object(
      const telegram_api::object_ptr<telegram_api::feedPosition> &position) const;

  Td *td_;
  ActorShared<> parent_;
};

}  // namespace td

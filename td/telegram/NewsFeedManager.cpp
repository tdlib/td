//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/NewsFeedManager.h"

#include "td/telegram/ChannelId.h"
#include "td/telegram/DialogId.h"
#include "td/telegram/DialogManager.h"
#include "td/telegram/MessageId.h"
#include "td/telegram/ServerMessageId.h"
#include "td/telegram/Td.h"

#include "td/utils/logging.h"

namespace td {

NewsFeedManager::NewsFeedManager(Td *td, ActorShared<> parent) : td_(td), parent_(std::move(parent)) {
}

void NewsFeedManager::tear_down() {
  parent_.reset();
}

Result<telegram_api::object_ptr<telegram_api::feedPosition>> NewsFeedManager::get_input_feed_position(
    const td_api::object_ptr<td_api::newsFeedPosition> &position) {
  if (position == nullptr) {
    return Status::Error(400, "News feed position must be non-empty");
  }
  DialogId dialog_id(position->chat_id_);
  if (dialog_id.get_type() != DialogType::Channel) {
    return Status::Error(400, "Invalid news feed position chat specified");
  }
  MessageId message_id(position->message_id_);
  if (!message_id.is_server()) {
    return Status::Error(400, "Invalid news feed position message specified");
  }
  return telegram_api::make_object<telegram_api::feedPosition>(
      position->date_, telegram_api::make_object<telegram_api::peerChannel>(dialog_id.get_channel_id().get()),
      message_id.get_server_message_id().get());
}

td_api::object_ptr<td_api::newsFeedPosition> NewsFeedManager::get_news_feed_position_object(
    const telegram_api::object_ptr<telegram_api::feedPosition> &position) const {
  if (position == nullptr) {
    return nullptr;
  }
  DialogId dialog_id(position->peer_);
  MessageId message_id(ServerMessageId(position->id_));
  if (dialog_id.get_type() != DialogType::Channel || !message_id.is_valid() || position->date_ <= 0) {
    LOG(ERROR) << "Receive invalid " << to_string(position);
    return nullptr;
  }
  td_->dialog_manager_->force_create_dialog(dialog_id, "get_news_feed_position_object", true);
  return td_api::make_object<td_api::newsFeedPosition>(
      position->date_, td_->dialog_manager_->get_chat_id_object(dialog_id, "newsFeedPosition"), message_id.get());
}

}  // namespace td

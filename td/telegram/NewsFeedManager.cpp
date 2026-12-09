//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/NewsFeedManager.h"

#include "td/telegram/AccessRights.h"
#include "td/telegram/AuthManager.h"
#include "td/telegram/ChannelId.h"
#include "td/telegram/ChatManager.h"
#include "td/telegram/DialogFilterId.h"
#include "td/telegram/DialogId.h"
#include "td/telegram/DialogManager.h"
#include "td/telegram/Global.h"
#include "td/telegram/logevent/LogEvent.h"
#include "td/telegram/logevent/LogEventHelper.h"
#include "td/telegram/MessageFullId.h"
#include "td/telegram/MessageId.h"
#include "td/telegram/MessagesManager.h"
#include "td/telegram/misc.h"
#include "td/telegram/NewsFeedAction.h"
#include "td/telegram/NewsFeedSettings.hpp"
#include "td/telegram/OptionManager.h"
#include "td/telegram/ServerMessageId.h"
#include "td/telegram/Td.h"
#include "td/telegram/TdDb.h"
#include "td/telegram/UpdatesManager.h"
#include "td/telegram/UserManager.h"

#include "td/db/binlog/BinlogEvent.h"
#include "td/db/binlog/BinlogHelper.h"

#include "td/utils/algorithm.h"
#include "td/utils/buffer.h"
#include "td/utils/logging.h"
#include "td/utils/Random.h"
#include "td/utils/tl_helpers.h"

#include <type_traits>
#include <utility>

namespace td {

class GetFeedQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::messages>> promise_;
  DialogFilterId dialog_filter_id_;

 public:
  explicit GetFeedQuery(Promise<td_api::object_ptr<td_api::messages>> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogFilterId dialog_filter_id, telegram_api::object_ptr<telegram_api::feedSourcesSettings> &&settings,
            telegram_api::object_ptr<telegram_api::feedPosition> &&offset_position, bool offset_to_max_read,
            int32 offset, int32 limit) {
    dialog_filter_id_ = dialog_filter_id;
    send_query(G()->net_query_creator().create(
        telegram_api::feed_getFeed(0, offset_to_max_read, dialog_filter_id.get(), std::move(settings),
                                   std::move(offset_position), offset, limit, nullptr, nullptr, 0)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::feed_getFeed>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for GetFeedQuery: " << to_string(ptr);
    switch (ptr->get_id()) {
      case telegram_api::feed_feedMessagesNotModified::ID: {
        auto feed_messages = telegram_api::move_object_as<telegram_api::feed_feedMessagesNotModified>(ptr);
        if (dialog_filter_id_ == DialogFilterId()) {
          td_->news_feed_manager_->on_get_news_feed_settings(std::move(feed_messages->settings_));
        }
        return on_error(Status::Error(500, "Receive unexpected response"));
      }
      case telegram_api::feed_feedMessages::ID: {
        auto feed_messages = telegram_api::move_object_as<telegram_api::feed_feedMessages>(ptr);
        if (dialog_filter_id_ == DialogFilterId()) {
          td_->news_feed_manager_->on_get_news_feed_settings(std::move(feed_messages->settings_));
        }
        return td_->news_feed_manager_->get_channel_differences_if_needed(dialog_filter_id_, std::move(feed_messages),
                                                                          std::move(promise_));
      }
      default:
        UNREACHABLE();
    }
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class ReadFeedQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;

 public:
  explicit ReadFeedQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(int32 filter_id, telegram_api::object_ptr<telegram_api::feedPosition> &&max_position) {
    send_query(G()->net_query_creator().create(telegram_api::feed_readFeed(filter_id, std::move(max_position))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::feed_readFeed>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for ReadFeedQuery: " << to_string(ptr);
    td_->updates_manager_->on_get_updates(std::move(ptr), std::move(promise_));
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class GetForYouQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::newsfeedRecommendations>> promise_;

 public:
  explicit GetForYouQuery(Promise<td_api::object_ptr<td_api::newsfeedRecommendations>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(bool refresh, const string &query, int32 limit) {
    send_query(G()->net_query_creator().create(telegram_api::feed_getForYou(0, refresh, query, limit)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::feed_getForYou>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for GetForYouQuery: " << to_string(ptr);
    td_->news_feed_manager_->get_channel_differences_if_needed(std::move(ptr), std::move(promise_));
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class GetFeedSettingsQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;

 public:
  explicit GetFeedSettingsQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send() {
    send_query(G()->net_query_creator().create(telegram_api::feed_getSettings()));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::feed_getSettings>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for GetFeedSettingsQuery: " << to_string(ptr);
    td_->news_feed_manager_->on_get_news_feed_settings(std::move(ptr));
    promise_.set_value(Unit());
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class SetFeedSelectedTabQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;

 public:
  explicit SetFeedSelectedTabQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(bool open_added) {
    send_query(G()->net_query_creator().create(telegram_api::feed_setSelectedTab(open_added)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::feed_setSelectedTab>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for SetFeedSelectedTabQuery: " << to_string(ptr);
    td_->news_feed_manager_->on_get_news_feed_settings(std::move(ptr));
    promise_.set_value(Unit());
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class SetFeedExpandedViewQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;

 public:
  explicit SetFeedExpandedViewQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(bool expanded_view) {
    send_query(G()->net_query_creator().create(telegram_api::feed_setExpandedView(expanded_view)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::feed_setExpandedView>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for SetFeedExpandedViewQuery: " << to_string(ptr);
    td_->news_feed_manager_->on_get_news_feed_settings(std::move(ptr));
    promise_.set_value(Unit());
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class SetForYouSettingsQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;

 public:
  explicit SetForYouSettingsQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(const string &language_code, vector<string> &&do_not_translate_language_codes) {
    send_query(G()->net_query_creator().create(
        telegram_api::feed_setForYouSettings(telegram_api::feed_setForYouSettings::DO_NOT_TRANSLATE_LANGS_MASK,
                                             language_code, std::move(do_not_translate_language_codes))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::feed_setForYouSettings>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for SetForYouSettingsQuery: " << to_string(ptr);
    td_->news_feed_manager_->on_get_news_feed_settings(std::move(ptr));
    promise_.set_value(Unit());
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class GetHiddenChannelsQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::newsfeedHiddenChats>> promise_;

 public:
  explicit GetHiddenChannelsQuery(Promise<td_api::object_ptr<td_api::newsfeedHiddenChats>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(const string &query, const string &offset, int32 limit) {
    send_query(G()->net_query_creator().create(telegram_api::feed_getHiddenChannels(0, query, offset, limit)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::feed_getHiddenChannels>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for GetHiddenChannelsQuery: " << to_string(ptr);
    td_->user_manager_->on_get_users(std::move(ptr->users_), "GetHiddenChannelsQuery");
    td_->chat_manager_->on_get_chats(std::move(ptr->chats_), "GetHiddenChannelsQuery");

    auto total_count = ptr->count_;
    if (total_count < static_cast<int32>(ptr->items_.size())) {
      LOG(ERROR) << "Receive " << ptr->items_.size() << " hidden channels with total count " << total_count;
      total_count = static_cast<int32>(ptr->items_.size());
    }
    vector<td_api::object_ptr<td_api::newsfeedHiddenChat>> chats;
    for (auto &item : ptr->items_) {
      DialogId dialog_id(item->peer_);
      if (dialog_id.get_type() != DialogType::Channel) {
        LOG(ERROR) << "Receive " << to_string(item);
        total_count--;
        continue;
      }
      td_->dialog_manager_->force_create_dialog(dialog_id, "GetHiddenChannelsQuery", true);
      chats.push_back(td_api::make_object<td_api::newsfeedHiddenChat>(
          td_->dialog_manager_->get_chat_id_object(dialog_id, "newsfeedHiddenChat"), item->hidden_at_));
    }
    promise_.set_value(
        td_api::make_object<td_api::newsfeedHiddenChats>(total_count, std::move(chats), std::move(ptr->next_offset_)));
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class SetChannelHiddenQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  ChannelId channel_id_;

 public:
  explicit SetChannelHiddenQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(ChannelId channel_id, telegram_api::object_ptr<telegram_api::InputChannel> &&input_channel,
            bool is_hidden) {
    channel_id_ = channel_id;
    send_query(
        G()->net_query_creator().create(telegram_api::feed_setChannelHidden(std::move(input_channel), is_hidden)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::feed_setChannelHidden>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    LOG(INFO) << "Receive result for SetChannelHiddenQuery: " << result_ptr.ok();
    promise_.set_value(Unit());
  }

  void on_error(Status status) final {
    td_->chat_manager_->on_get_channel_error(channel_id_, status, "SetChannelHiddenQuery");
    promise_.set_error(std::move(status));
  }
};

class GetInterestCategoriesQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::newsfeedInterestCategories>> promise_;

 public:
  explicit GetInterestCategoriesQuery(Promise<td_api::object_ptr<td_api::newsfeedInterestCategories>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send() {
    send_query(G()->net_query_creator().create(telegram_api::feed_getInterestCategories(0)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::feed_getInterestCategories>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for GetInterestCategoriesQuery: " << to_string(ptr);
    switch (ptr->get_id()) {
      case telegram_api::feed_interestCategoriesNotModified::ID:
        return on_error(Status::Error(500, "Receive unexpected response"));
      case telegram_api::feed_interestCategories::ID: {
        auto interest_categories = telegram_api::move_object_as<telegram_api::feed_interestCategories>(ptr);
        auto categories = transform(std::move(interest_categories->categories_), [](auto &&category) {
          return td_api::make_object<td_api::newsfeedInterestCategory>(
              category->id_, std::move(category->title_), std::move(category->emoji_), category->emoji_document_id_);
        });
        return promise_.set_value(td_api::make_object<td_api::newsfeedInterestCategories>(
            std::move(categories), std::move(interest_categories->selected_)));
      }
      default:
        UNREACHABLE();
    }
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class SetInterestCategoriesQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;

 public:
  explicit SetInterestCategoriesQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(vector<int32> &&category_ids) {
    send_query(G()->net_query_creator().create(telegram_api::feed_setInterestCategories(std::move(category_ids))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::feed_setInterestCategories>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    LOG(INFO) << "Receive result for SetInterestCategoriesQuery: " << result_ptr.ok();
    promise_.set_value(Unit());
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class SetPostInterestQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  DialogId dialog_id_;

 public:
  explicit SetPostInterestQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(MessageFullId message_full_id, bool is_interesting) {
    dialog_id_ = message_full_id.get_dialog_id();
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id_, AccessRights::Read);
    CHECK(input_peer != nullptr);
    auto message_id = message_full_id.get_message_id().get_server_message_id().get();
    if (is_interesting) {
      send_query(G()->net_query_creator().create(telegram_api::feed_likePost(std::move(input_peer), message_id)));
    } else {
      send_query(G()->net_query_creator().create(telegram_api::feed_dislikePost(std::move(input_peer), message_id)));
    }
  }

  void on_result(BufferSlice packet) final {
    static_assert(
        std::is_same<telegram_api::feed_likePost::ReturnType, telegram_api::feed_dislikePost::ReturnType>::value);
    auto result_ptr = fetch_result<telegram_api::feed_likePost>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    LOG(INFO) << "Receive result for SetPostInterestQuery: " << result_ptr.ok();
    promise_.set_value(Unit());
  }

  void on_error(Status status) final {
    td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "SetPostInterestQuery");
    promise_.set_error(std::move(status));
  }
};

class ReportFeedEventsQuery final : public Td::ResultHandler {
 public:
  void send(vector<telegram_api::object_ptr<telegram_api::inputFeedEvent>> &&input_events) {
    send_query(G()->net_query_creator().create(telegram_api::messages_reportFeedEvents(std::move(input_events))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_reportFeedEvents>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }
  }

  void on_error(Status status) final {
    LOG(INFO) << "Failed to report feed events: " << status;
  }
};

NewsFeedManager::NewsFeedManager(Td *td, ActorShared<> parent) : td_(td), parent_(std::move(parent)) {
}

void NewsFeedManager::start_up() {
  load_news_feed_settings();
}

void NewsFeedManager::on_authorization_success() {
  if (td_->auth_manager_->is_bot()) {
    return;
  }
  send_closure(G()->td(), &Td::send_update, get_update_newsfeed_settings_object());
}

void NewsFeedManager::tear_down() {
  parent_.reset();
}

Status NewsFeedManager::check_chat_folder_id(int32 chat_folder_id) {
  if (chat_folder_id != 0 && !DialogFilterId(chat_folder_id).is_valid()) {
    return Status::Error(400, "Invalid chat folder identifier specified");
  }
  return Status::OK();
}

Result<NewsFeedManager::ReadState> NewsFeedManager::check_feed_position(
    const td_api::object_ptr<td_api::newsfeedPosition> &position) const {
  if (position == nullptr) {
    return Status::Error(400, "Newsfeed position must be non-empty");
  }
  if (position->date_ <= 0) {
    return Status::Error(400, "Invalid newsfeed position date specified");
  }
  DialogId dialog_id(position->chat_id_);
  if (!td_->dialog_manager_->have_dialog_force(dialog_id, "check_feed_position")) {
    return Status::Error(400, "Chat not found");
  }
  if (!td_->dialog_manager_->is_broadcast_channel(dialog_id)) {
    return Status::Error(400, "Invalid newsfeed position chat specified");
  }
  if (!MessageId(position->message_id_).is_server()) {
    return Status::Error(400, "Invalid newsfeed position message specified");
  }
  return ReadState(position);
}

telegram_api::object_ptr<telegram_api::feedPosition> NewsFeedManager::get_input_feed_position(
    const ReadState &read_state) {
  CHECK(read_state.dialog_id_.get_type() == DialogType::Channel);
  CHECK(read_state.message_id_.is_server());
  return telegram_api::make_object<telegram_api::feedPosition>(
      read_state.date_,
      telegram_api::make_object<telegram_api::peerChannel>(read_state.dialog_id_.get_channel_id().get()),
      read_state.message_id_.get_server_message_id().get());
}

td_api::object_ptr<td_api::newsfeedPosition> NewsFeedManager::get_news_feed_position_object(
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
  return td_api::make_object<td_api::newsfeedPosition>(
      position->date_, td_->dialog_manager_->get_chat_id_object(dialog_id, "newsfeedPosition"), message_id.get());
}

void NewsFeedManager::get_news_feed(int32 chat_folder_id, td_api::object_ptr<td_api::newsfeedPosition> &&from_position,
                                    bool from_read_position, int32 offset, int32 limit,
                                    Promise<td_api::object_ptr<td_api::messages>> &&promise) {
  TRY_STATUS_PROMISE(promise, check_chat_folder_id(chat_folder_id));
  TRY_STATUS_PROMISE(promise, check_limit(limit, false, MAX_GET_NEWS_FEED, true));
  if (offset > 0) {
    return promise.set_error(400, "Parameter offset must be non-positive");
  }
  if (offset <= -MAX_GET_NEWS_FEED) {
    return promise.set_error(400, "Parameter offset must be greater than -100");
  }
  if (offset < -limit) {
    return promise.set_error(400, "Parameter limit must be greater than or equal to -offset");
  }

  telegram_api::object_ptr<telegram_api::feedPosition> offset_position;
  if (!from_read_position && from_position != nullptr) {
    TRY_RESULT_PROMISE(promise, read_state, check_feed_position(from_position));
    offset_position = get_input_feed_position(read_state);
  }
  td_->create_handler<GetFeedQuery>(std::move(promise))
      ->send(DialogFilterId(chat_folder_id), nullptr, std::move(offset_position), from_read_position, offset, limit);
}

void NewsFeedManager::get_channel_differences_if_needed(
    DialogFilterId dialog_filter_id, telegram_api::object_ptr<telegram_api::feed_feedMessages> &&feed_messages,
    Promise<td_api::object_ptr<td_api::messages>> &&promise) {
  td_->user_manager_->on_get_users(std::move(feed_messages->users_), "feed_feedMessages");
  td_->chat_manager_->on_get_chats(std::move(feed_messages->chats_), "feed_feedMessages");

  vector<const telegram_api::object_ptr<telegram_api::Message> *> messages;
  for (const auto &message : feed_messages->messages_) {
    messages.push_back(&message);
  }
  td_->messages_manager_->get_channel_differences_if_needed(
      messages,
      PromiseCreator::lambda([actor_id = actor_id(this), dialog_filter_id, feed_messages = std::move(feed_messages),
                              promise = std::move(promise)](Result<Unit> &&result) mutable {
        if (result.is_error()) {
          promise.set_error(result.move_as_error());
        } else {
          send_closure(actor_id, &NewsFeedManager::on_get_feed_messages, dialog_filter_id, std::move(feed_messages),
                       std::move(promise));
        }
      }),
      "get_news_feed");
}

void NewsFeedManager::read_news_feed(int32 chat_folder_id, td_api::object_ptr<td_api::newsfeedPosition> &&position,
                                     Promise<Unit> &&promise) {
  TRY_STATUS_PROMISE(promise, check_chat_folder_id(chat_folder_id));
  TRY_RESULT_PROMISE(promise, new_read_state, check_feed_position(position));
  DialogFilterId dialog_filter_id(chat_folder_id);
  on_update_read_state(dialog_filter_id, new_read_state);
  read_news_feed_on_server(dialog_filter_id, new_read_state, 0, std::move(promise));
}

template <class StorerT>
void NewsFeedManager::ReadState::store(StorerT &storer) const {
  td::store(date_, storer);
  td::store(dialog_id_, storer);
  td::store(message_id_, storer);
}

template <class ParserT>
void NewsFeedManager::ReadState::parse(ParserT &parser) {
  td::parse(date_, parser);
  td::parse(dialog_id_, parser);
  td::parse(message_id_, parser);
}

class NewsFeedManager::ReadNewsfeedOnServerLogEvent {
 public:
  DialogFilterId dialog_filter_id_;
  ReadState read_state_;

  template <class StorerT>
  void store(StorerT &storer) const {
    BEGIN_STORE_FLAGS();
    END_STORE_FLAGS();
    td::store(dialog_filter_id_, storer);
    td::store(read_state_, storer);
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    BEGIN_PARSE_FLAGS();
    END_PARSE_FLAGS();
    td::parse(dialog_filter_id_, parser);
    td::parse(read_state_, parser);
  }
};

uint64 NewsFeedManager::save_read_news_feed_on_server_log_event(DialogFilterId dialog_filter_id,
                                                                const ReadState &read_state) {
  ReadNewsfeedOnServerLogEvent log_event{dialog_filter_id, read_state};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::ReadNewsfeedOnServer,
                    get_log_event_storer(log_event));
}

void NewsFeedManager::read_news_feed_on_server(DialogFilterId dialog_filter_id, const ReadState &read_state,
                                               uint64 log_event_id, Promise<Unit> &&promise) {
  if (log_event_id == 0 && G()->use_message_database()) {
    log_event_id = save_read_news_feed_on_server_log_event(dialog_filter_id, read_state);
  }

  td_->create_handler<ReadFeedQuery>(get_erase_log_event_promise(log_event_id, std::move(promise)))
      ->send(dialog_filter_id.get(), get_input_feed_position(read_state));
}

void NewsFeedManager::on_binlog_events(vector<BinlogEvent> &&events) {
  if (G()->close_flag()) {
    return;
  }
  for (auto &event : events) {
    CHECK(event.id_ != 0);
    switch (event.type_) {
      case LogEvent::HandlerType::ReadNewsfeedOnServer: {
        ReadNewsfeedOnServerLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        read_news_feed_on_server(log_event.dialog_filter_id_, log_event.read_state_, event.id_, Auto());
        break;
      }
      default:
        LOG(FATAL) << "Unsupported log event type " << event.type_;
    }
  }
}

void NewsFeedManager::get_recommended_news_feed(
    int32 limit, bool refresh, Promise<td_api::object_ptr<td_api::newsfeedRecommendations>> &&promise) {
  TRY_STATUS_PROMISE(promise, check_limit(limit, false, MAX_GET_RECOMMENDED_NEWS_FEED, true));
  td_->create_handler<GetForYouQuery>(std::move(promise))->send(refresh, string(), limit);
}

void NewsFeedManager::search_recommended_news_feed(
    const string &query, int32 limit, Promise<td_api::object_ptr<td_api::newsfeedRecommendations>> &&promise) {
  if (query.empty()) {
    return promise.set_error(400, "Query must be non-empty");
  }
  TRY_STATUS_PROMISE(promise, check_limit(limit, false, MAX_GET_RECOMMENDED_NEWS_FEED, true));
  td_->create_handler<GetForYouQuery>(std::move(promise))->send(false, query, limit);
}

void NewsFeedManager::get_channel_differences_if_needed(
    telegram_api::object_ptr<telegram_api::feed_forYouFeed> &&for_you_feed,
    Promise<td_api::object_ptr<td_api::newsfeedRecommendations>> &&promise) {
  td_->user_manager_->on_get_users(std::move(for_you_feed->users_), "feed_forYouFeed");
  td_->chat_manager_->on_get_chats(std::move(for_you_feed->chats_), "feed_forYouFeed");

  vector<const telegram_api::object_ptr<telegram_api::Message> *> messages;
  for (const auto &item : for_you_feed->items_) {
    CHECK(item != nullptr);
    switch (item->get_id()) {
      case telegram_api::feedItemMessage::ID:
        messages.push_back(&static_cast<const telegram_api::feedItemMessage *>(item.get())->message_);
        break;
      case telegram_api::feedItemMessageGroup::ID:
        for (const auto &message : static_cast<const telegram_api::feedItemMessageGroup *>(item.get())->messages_) {
          messages.push_back(&message);
        }
        break;
      case telegram_api::feedItemInterestCategories::ID:
        break;
      default:
        UNREACHABLE();
    }
  }
  td_->messages_manager_->get_channel_differences_if_needed(
      messages,
      PromiseCreator::lambda([actor_id = actor_id(this), for_you_feed = std::move(for_you_feed),
                              promise = std::move(promise)](Result<Unit> &&result) mutable {
        if (result.is_error()) {
          promise.set_error(result.move_as_error());
        } else {
          send_closure(actor_id, &NewsFeedManager::on_get_for_you_feed, std::move(for_you_feed), std::move(promise));
        }
      }),
      "get_recommended_news_feed");
}

void NewsFeedManager::get_news_feed_interest_categories(
    Promise<td_api::object_ptr<td_api::newsfeedInterestCategories>> &&promise) {
  td_->create_handler<GetInterestCategoriesQuery>(std::move(promise))->send();
}

void NewsFeedManager::set_news_feed_interest_categories(vector<int32> &&category_ids, Promise<Unit> &&promise) {
  td_->create_handler<SetInterestCategoriesQuery>(std::move(promise))->send(std::move(category_ids));
}

void NewsFeedManager::set_news_feed_sources(bool exclude_archived_chats, const vector<int32> &chat_folder_ids,
                                            Promise<Unit> &&promise) {
  vector<int32> filter_ids;
  for (auto chat_folder_id : chat_folder_ids) {
    if (!DialogFilterId(chat_folder_id).is_valid()) {
      return promise.set_error(400, "Invalid chat folder identifier specified");
    }
    if (!td::contains(filter_ids, chat_folder_id)) {
      filter_ids.push_back(chat_folder_id);
    }
  }
  auto settings = telegram_api::make_object<telegram_api::feedSourcesSettings>(
      telegram_api::feedSourcesSettings::FILTER_IDS_MASK, exclude_archived_chats, std::move(filter_ids));
  auto query_promise = PromiseCreator::lambda(
      [promise = std::move(promise)](Result<td_api::object_ptr<td_api::messages>> result) mutable {
        if (result.is_error()) {
          promise.set_error(result.move_as_error());
        } else {
          promise.set_value(Unit());
        }
      });
  td_->create_handler<GetFeedQuery>(std::move(query_promise))
      ->send(DialogFilterId(), std::move(settings), nullptr, false, 0, 1);
}

void NewsFeedManager::get_news_feed_hidden_chats(const string &query, const string &offset, int32 limit,
                                                 Promise<td_api::object_ptr<td_api::newsfeedHiddenChats>> &&promise) {
  TRY_STATUS_PROMISE(promise, check_limit(limit, false, MAX_GET_NEWS_FEED_HIDDEN_CHATS, true));
  td_->create_handler<GetHiddenChannelsQuery>(std::move(promise))->send(query, offset, limit);
}

void NewsFeedManager::set_news_feed_chat_is_hidden(DialogId dialog_id, bool is_hidden, Promise<Unit> &&promise) {
  TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, false, AccessRights::Read,
                                                                        "set_news_feed_chat_is_hidden"));
  if (!td_->dialog_manager_->is_broadcast_channel(dialog_id)) {
    return promise.set_error(400, "The chat must be a channel");
  }
  auto channel_id = dialog_id.get_channel_id();
  auto input_channel = td_->chat_manager_->get_input_channel(channel_id);
  if (input_channel == nullptr) {
    return promise.set_error(400, "Chat info not found");
  }
  td_->create_handler<SetChannelHiddenQuery>(std::move(promise))->send(channel_id, std::move(input_channel), is_hidden);
}

void NewsFeedManager::set_news_feed_recommended_tab_selected(bool is_selected, Promise<Unit> &&promise) {
  td_->create_handler<SetFeedSelectedTabQuery>(std::move(promise))->send(!is_selected);
}

void NewsFeedManager::set_news_feed_expanded_view(bool use_expanded_view, Promise<Unit> &&promise) {
  td_->create_handler<SetFeedExpandedViewQuery>(std::move(promise))->send(use_expanded_view);
}

void NewsFeedManager::set_recommended_news_feed_translation_settings(const string &language_code,
                                                                     vector<string> &&do_not_translate_language_codes,
                                                                     Promise<Unit> &&promise) {
  td_->create_handler<SetForYouSettingsQuery>(std::move(promise))
      ->send(language_code, std::move(do_not_translate_language_codes));
}

void NewsFeedManager::reload_news_feed_settings() {
  if (!td_->option_manager_->get_option_boolean("is_newsfeed_available")) {
    return;
  }
  auto promise = PromiseCreator::lambda([](Result<Unit> result) {
    if (result.is_error()) {
      LOG(INFO) << "Failed to reload newsfeed settings: " << result.error();
    }
  });
  td_->create_handler<GetFeedSettingsQuery>(std::move(promise))->send();
}

void NewsFeedManager::on_get_news_feed_settings(telegram_api::object_ptr<telegram_api::feedSettings> &&settings) {
  NewsFeedSettings news_feed_settings(std::move(settings));
  if (news_feed_settings_ == news_feed_settings) {
    return;
  }
  LOG(INFO) << "Receive " << news_feed_settings;
  news_feed_settings_ = std::move(news_feed_settings);
  save_news_feed_settings();
  send_closure(G()->td(), &Td::send_update, get_update_newsfeed_settings_object());
}

string NewsFeedManager::get_news_feed_settings_database_key() {
  return "newsfeed_settings";
}

void NewsFeedManager::load_news_feed_settings() {
  if (!td_->auth_manager_->is_authorized() || td_->auth_manager_->is_bot()) {
    return;
  }

  auto log_event_string = G()->td_db()->get_binlog_pmc()->get(get_news_feed_settings_database_key());
  if (!log_event_string.empty()) {
    auto status = log_event_parse(news_feed_settings_, log_event_string);
    if (status.is_error()) {
      LOG(ERROR) << "Failed to parse newsfeed settings from binlog: " << status;
      news_feed_settings_ = NewsFeedSettings();
    }
  }
  send_closure(G()->td(), &Td::send_update, get_update_newsfeed_settings_object());
}

void NewsFeedManager::save_news_feed_settings() const {
  G()->td_db()->get_binlog_pmc()->set(get_news_feed_settings_database_key(),
                                      log_event_store(news_feed_settings_, false).as_slice().str());
}

td_api::object_ptr<td_api::newsfeedSettings> NewsFeedManager::get_newsfeed_settings_object() const {
  return news_feed_settings_.get_newsfeed_settings_object();
}

td_api::object_ptr<td_api::updateNewsfeedSettings> NewsFeedManager::get_update_newsfeed_settings_object() const {
  return td_api::make_object<td_api::updateNewsfeedSettings>(get_newsfeed_settings_object());
}

void NewsFeedManager::set_news_feed_message_interest(MessageFullId message_full_id, bool is_interesting,
                                                     Promise<Unit> &&promise) {
  auto dialog_id = message_full_id.get_dialog_id();
  TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, false, AccessRights::Read,
                                                                        "set_news_feed_message_interest"));
  if (!td_->dialog_manager_->is_broadcast_channel(dialog_id)) {
    return promise.set_error(400, "The chat must be a channel");
  }
  if (!message_full_id.get_message_id().is_server()) {
    return promise.set_error(400, "Invalid message identifier specified");
  }
  td_->create_handler<SetPostInterestQuery>(std::move(promise))->send(message_full_id, is_interesting);
}

void NewsFeedManager::send_news_feed_event(MessageFullId message_full_id,
                                           const td_api::object_ptr<td_api::NewsfeedAction> &action, int32 duration_ms,
                                           MessageSource source,
                                           td_api::object_ptr<td_api::newsfeedRecommendation> &&recommendation,
                                           Promise<Unit> &&promise) {
  TRY_RESULT_PROMISE(promise, news_feed_action, NewsFeedAction::get_news_feed_action(action));
  TRY_STATUS_PROMISE(promise, check_news_feed_recommendation(recommendation));
  auto dialog_id = message_full_id.get_dialog_id();
  TRY_STATUS_PROMISE(
      promise, td_->dialog_manager_->check_dialog_access(dialog_id, false, AccessRights::Read, "send_news_feed_event"));
  if (!td_->dialog_manager_->is_broadcast_channel(dialog_id)) {
    return promise.set_error(400, "The chat must be a channel");
  }
  auto message_id = message_full_id.get_message_id();
  if (!message_id.is_server() && !(message_id == MessageId() && news_feed_action.is_chat_action())) {
    return promise.set_error(400, "Invalid message identifier specified");
  }
  if (duration_ms < 0) {
    return promise.set_error(400, "Invalid duration specified");
  }

  FeedEvent event;
  event.dialog_id_ = dialog_id;
  event.message_id_ = message_id;
  event.action_ = news_feed_action.get_action();
  event.kind_ = news_feed_action.get_kind();
  event.surface_ = get_surface(dialog_id, source);
  if (recommendation != nullptr) {
    event.recommendation_id_ = recommendation->recommendation_id_;
    event.recommendation_rank_ = recommendation->rank_;
    event.recommendation_role_ =
        get_recommendation_role(message_full_id, source, event.recommendation_id_, event.recommendation_rank_);
  }
  event.duration_ms_ = duration_ms;
  event.event_time_ = G()->unix_time();
  do {
    event.random_id_ = Random::secure_int64();
  } while (event.random_id_ == 0);
  pending_feed_events_.push_back(std::move(event));

  if (pending_feed_events_.size() >= MAX_PENDING_FEED_EVENTS) {
    cancel_timeout();
    send_pending_feed_events();
  } else if (!has_timeout()) {
    set_timeout_in(FEED_EVENTS_SEND_DELAY);
  }
  promise.set_value(Unit());
}

void NewsFeedManager::timeout_expired() {
  send_pending_feed_events();
}

void NewsFeedManager::send_pending_feed_events() {
  if (G()->close_flag() || pending_feed_events_.empty()) {
    return;
  }

  vector<telegram_api::object_ptr<telegram_api::inputFeedEvent>> input_events;
  for (const auto &event : pending_feed_events_) {
    auto input_peer = td_->dialog_manager_->get_input_peer(event.dialog_id_, AccessRights::Read);
    if (input_peer == nullptr) {
      continue;
    }
    int32 flags = telegram_api::inputFeedEvent::EVENT_TIME_MASK | telegram_api::inputFeedEvent::RANDOM_ID_MASK;
    if (event.recommendation_id_ != 0) {
      flags |=
          telegram_api::inputFeedEvent::RECOMMENDATION_ID_MASK | telegram_api::inputFeedEvent::RECOMMENDATION_RANK_MASK;
    }
    if (event.duration_ms_ > 0) {
      flags |= telegram_api::inputFeedEvent::DURATION_MS_MASK;
    }
    input_events.push_back(telegram_api::make_object<telegram_api::inputFeedEvent>(
        std::move(input_peer), event.message_id_.get_server_message_id().get(), event.action_.str(), event.surface_,
        flags, event.recommendation_id_, event.recommendation_rank_, event.recommendation_role_, event.kind_.str(),
        event.duration_ms_, event.event_time_, event.random_id_));
  }
  pending_feed_events_.clear();

  if (!input_events.empty()) {
    td_->create_handler<ReportFeedEventsQuery>()->send(std::move(input_events));
  }
}

void NewsFeedManager::on_update_read_feed(telegram_api::object_ptr<telegram_api::updateReadFeed> &&update) {
  if (td_->auth_manager_->is_bot()) {
    return;
  }
  auto chat_folder_id = update->filter_id_;
  if (check_chat_folder_id(chat_folder_id).is_error()) {
    LOG(ERROR) << "Receive " << to_string(update);
    return;
  }
  if (get_news_feed_position_object(update->max_position_) == nullptr) {
    return;
  }
  on_update_read_state(DialogFilterId(chat_folder_id), ReadState(update->max_position_));
}

void NewsFeedManager::on_update_for_you_settings(
    telegram_api::object_ptr<telegram_api::updateForYouSettings> &&update) {
  if (td_->auth_manager_->is_bot()) {
    return;
  }
  on_get_news_feed_settings(std::move(update->settings_));
}

void NewsFeedManager::on_update_read_state(DialogFilterId dialog_filter_id, const ReadState &new_read_state) {
  auto &read_state = read_states_[dialog_filter_id];
  if (!read_state.is_before(new_read_state)) {
    // the new read state is outdated or doesn't change anything
    return;
  }
  read_state = new_read_state;
  send_closure(G()->td(), &Td::send_update, get_update_news_feed_read_position_object(dialog_filter_id, read_state));
}

td_api::object_ptr<td_api::updateNewsfeedReadPosition> NewsFeedManager::get_update_news_feed_read_position_object(
    DialogFilterId dialog_filter_id, const ReadState &read_state) const {
  return td_api::make_object<td_api::updateNewsfeedReadPosition>(
      dialog_filter_id.get(),
      td_api::make_object<td_api::newsfeedPosition>(
          read_state.date_,
          td_->dialog_manager_->get_chat_id_object(read_state.dialog_id_, "updateNewsfeedReadPosition"),
          read_state.message_id_.get()));
}

void NewsFeedManager::get_current_state(vector<td_api::object_ptr<td_api::Update>> &updates) const {
  if (td_->auth_manager_->is_bot()) {
    return;
  }

  updates.push_back(get_update_newsfeed_settings_object());
  for (const auto &it : read_states_) {
    updates.push_back(get_update_news_feed_read_position_object(it.first, it.second));
  }
}

void NewsFeedManager::on_get_feed_messages(DialogFilterId dialog_filter_id,
                                           telegram_api::object_ptr<telegram_api::feed_feedMessages> &&feed_messages,
                                           Promise<td_api::object_ptr<td_api::messages>> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());

  vector<MessageFullId> message_full_ids;
  for (auto &message : feed_messages->messages_) {
    auto message_full_id =
        td_->messages_manager_->on_get_message(DialogId(), std::move(message), false, false, "on_get_feed_messages");
    if (message_full_id != MessageFullId()) {
      message_full_ids.push_back(message_full_id);
    }
  }
  if (get_news_feed_position_object(feed_messages->read_max_position_) != nullptr) {
    on_update_read_state(dialog_filter_id, ReadState(feed_messages->read_max_position_));
  }
  promise.set_value(td_->messages_manager_->get_messages_object(-1, message_full_ids, true, "on_get_feed_messages"));
}

td_api::object_ptr<td_api::message> NewsFeedManager::get_feed_message_object(
    telegram_api::object_ptr<telegram_api::Message> &&message, const char *source) {
  auto message_full_id = td_->messages_manager_->on_get_message(DialogId(), std::move(message), false, false, source);
  if (message_full_id == MessageFullId()) {
    return nullptr;
  }
  return td_->messages_manager_->get_message_object(message_full_id, source);
}

void NewsFeedManager::on_get_for_you_feed(telegram_api::object_ptr<telegram_api::feed_forYouFeed> &&for_you_feed,
                                          Promise<td_api::object_ptr<td_api::newsfeedRecommendations>> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());

  vector<td_api::object_ptr<td_api::NewsfeedItem>> items;
  vector<MessageFullId> message_full_ids;
  int32 rank = 0;
  auto get_message_full_id = [](const td_api::object_ptr<td_api::message> &message) {
    if (message == nullptr) {
      return MessageFullId();
    }
    return MessageFullId(DialogId(message->chat_id_), MessageId(message->id_));
  };
  for (auto &item_ptr : for_you_feed->items_) {
    CHECK(item_ptr != nullptr);
    switch (item_ptr->get_id()) {
      case telegram_api::feedItemMessage::ID: {
        auto item = telegram_api::move_object_as<telegram_api::feedItemMessage>(item_ptr);
        rank++;
        auto post = get_feed_message_object(std::move(item->message_), "on_get_for_you_feed");
        message_full_ids.push_back(get_message_full_id(post));
        if (post != nullptr) {
          items.push_back(td_api::make_object<td_api::newsfeedItemMessage>(std::move(post), rank));
        }
        break;
      }
      case telegram_api::feedItemMessageGroup::ID: {
        auto item = telegram_api::move_object_as<telegram_api::feedItemMessageGroup>(item_ptr);
        auto first_rank = rank + 1;
        vector<std::pair<int32, td_api::object_ptr<td_api::message>>> posts;
        for (auto &message : item->messages_) {
          rank++;
          auto post = get_feed_message_object(std::move(message), "on_get_for_you_feed");
          message_full_ids.push_back(get_message_full_id(post));
          if (post != nullptr) {
            posts.emplace_back(rank, std::move(post));
          }
        }
        if (posts.empty()) {
          break;
        }
        if (static_cast<int32>(posts.size()) == rank - first_rank + 1) {
          items.push_back(td_api::make_object<td_api::newsfeedItemMessageAlbum>(
              transform(std::move(posts), [](auto &&post) { return std::move(post.second); }), first_rank));
        } else {
          // some posts of the album are unavailable; return the remaining posts separately to keep their ranks
          for (auto &post : posts) {
            items.push_back(td_api::make_object<td_api::newsfeedItemMessage>(std::move(post.second), post.first));
          }
        }
        break;
      }
      case telegram_api::feedItemInterestCategories::ID:
        items.push_back(td_api::make_object<td_api::newsfeedItemInterestCategories>());
        break;
      default:
        UNREACHABLE();
    }
  }
  CHECK(static_cast<int32>(message_full_ids.size()) == rank);
  add_recommendation(for_you_feed->recommendation_id_, std::move(message_full_ids));
  promise.set_value(
      td_api::make_object<td_api::newsfeedRecommendations>(for_you_feed->recommendation_id_, std::move(items)));
}

void NewsFeedManager::add_recommendation(int64 recommendation_id, vector<MessageFullId> &&message_full_ids) {
  if (recommendation_id == 0) {
    return;
  }
  td::remove_if(recommendations_, [recommendation_id](const Recommendation &recommendation) {
    return recommendation.recommendation_id_ == recommendation_id;
  });
  if (recommendations_.size() >= MAX_SAVED_RECOMMENDATIONS) {
    recommendations_.erase(recommendations_.begin());
  }
  Recommendation recommendation;
  recommendation.recommendation_id_ = recommendation_id;
  recommendation.message_full_ids_ = std::move(message_full_ids);
  recommendations_.push_back(std::move(recommendation));
}

Status NewsFeedManager::check_news_feed_recommendation(
    const td_api::object_ptr<td_api::newsfeedRecommendation> &recommendation) {
  if (recommendation != nullptr && (recommendation->recommendation_id_ == 0 || recommendation->rank_ < 0)) {
    return Status::Error(400, "Invalid recommendation specified");
  }
  return Status::OK();
}

string NewsFeedManager::get_recommendation_role(MessageFullId message_full_id, MessageSource source,
                                                int64 recommendation_id, int32 rank) const {
  if (rank == 0) {
    // the message isn't from the list of recommendations
    return string();
  }
  if (source == MessageSource::NewsFeed) {
    return "preview";
  }
  auto recommended_message_full_id = get_recommended_message_full_id(recommendation_id, rank);
  if (recommended_message_full_id == message_full_id) {
    return "opened";
  }
  if (recommended_message_full_id.get_dialog_id() == message_full_id.get_dialog_id()) {
    return "neighbour";
  }
  return string();
}

string NewsFeedManager::get_surface(DialogId dialog_id, MessageSource source) const {
  switch (source) {
    case MessageSource::DialogHistory:
      if (dialog_id == td_->dialog_manager_->get_my_dialog_id()) {
        return "saved";
      }
      if (td_->dialog_manager_->is_broadcast_channel(dialog_id)) {
        return "channel";
      }
      return "chat";
    case MessageSource::MessageThreadHistory:
      return "discussion";
    case MessageSource::ForumTopicHistory:
    case MessageSource::MonoforumHistory:
      return "chat";
    case MessageSource::Search:
      return "search";
    case MessageSource::NewsFeed:
      return "feed";
    case MessageSource::Story:
      return "story";
    default:
      return string();
  }
}

MessageFullId NewsFeedManager::get_recommended_message_full_id(int64 recommendation_id, int32 rank) const {
  for (const auto &recommendation : recommendations_) {
    if (recommendation.recommendation_id_ == recommendation_id) {
      if (rank <= 0 || static_cast<size_t>(rank) > recommendation.message_full_ids_.size()) {
        return MessageFullId();
      }
      return recommendation.message_full_ids_[rank - 1];
    }
  }
  return MessageFullId();
}

}  // namespace td

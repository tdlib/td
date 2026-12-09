//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/telegram/DialogFilterId.h"
#include "td/telegram/DialogId.h"
#include "td/telegram/MessageFullId.h"
#include "td/telegram/MessageId.h"
#include "td/telegram/MessageSource.h"
#include "td/telegram/NewsFeedSettings.h"
#include "td/telegram/ServerMessageId.h"
#include "td/telegram/td_api.h"
#include "td/telegram/telegram_api.h"

#include "td/actor/actor.h"

#include "td/utils/common.h"
#include "td/utils/Promise.h"
#include "td/utils/Slice.h"
#include "td/utils/Status.h"

#include <unordered_map>

namespace td {

struct BinlogEvent;

class Td;

class NewsFeedManager final : public Actor {
 public:
  NewsFeedManager(Td *td, ActorShared<> parent);

  void on_authorization_success();

  void get_news_feed(int32 chat_folder_id, td_api::object_ptr<td_api::newsfeedPosition> &&from_position,
                     bool from_read_position, int32 offset, int32 limit,
                     Promise<td_api::object_ptr<td_api::messages>> &&promise);

  void get_channel_differences_if_needed(DialogFilterId dialog_filter_id,
                                         telegram_api::object_ptr<telegram_api::feed_feedMessages> &&feed_messages,
                                         Promise<td_api::object_ptr<td_api::messages>> &&promise);

  void read_news_feed(int32 chat_folder_id, td_api::object_ptr<td_api::newsfeedPosition> &&position,
                      Promise<Unit> &&promise);

  void get_recommended_news_feed(int32 limit, bool refresh,
                                 Promise<td_api::object_ptr<td_api::newsfeedRecommendations>> &&promise);

  void search_recommended_news_feed(const string &query, int32 limit,
                                    Promise<td_api::object_ptr<td_api::newsfeedRecommendations>> &&promise);

  void get_channel_differences_if_needed(telegram_api::object_ptr<telegram_api::feed_forYouFeed> &&for_you_feed,
                                         Promise<td_api::object_ptr<td_api::newsfeedRecommendations>> &&promise);

  void get_news_feed_interest_categories(Promise<td_api::object_ptr<td_api::newsfeedInterestCategories>> &&promise);

  void set_news_feed_interest_categories(vector<int32> &&category_ids, Promise<Unit> &&promise);

  void set_news_feed_sources(bool exclude_archived_chats, const vector<int32> &chat_folder_ids,
                             Promise<Unit> &&promise);

  void set_news_feed_recommended_tab_selected(bool is_selected, Promise<Unit> &&promise);

  void set_news_feed_expanded_view(bool use_expanded_view, Promise<Unit> &&promise);

  void set_recommended_news_feed_translation_settings(const string &language_code,
                                                      vector<string> &&do_not_translate_language_codes,
                                                      Promise<Unit> &&promise);

  void get_news_feed_hidden_chats(const string &query, const string &offset, int32 limit,
                                  Promise<td_api::object_ptr<td_api::newsfeedHiddenChats>> &&promise);

  void set_news_feed_chat_is_hidden(DialogId dialog_id, bool is_hidden, Promise<Unit> &&promise);

  void reload_news_feed_settings();

  void on_get_news_feed_settings(telegram_api::object_ptr<telegram_api::feedSettings> &&settings);

  void set_news_feed_message_interest(MessageFullId message_full_id, bool is_interesting, Promise<Unit> &&promise);

  void send_news_feed_event(MessageFullId message_full_id, const td_api::object_ptr<td_api::NewsfeedAction> &action,
                            int32 duration_ms, MessageSource source,
                            td_api::object_ptr<td_api::newsfeedRecommendation> &&recommendation,
                            Promise<Unit> &&promise);

  void on_update_read_feed(telegram_api::object_ptr<telegram_api::updateReadFeed> &&update);

  void on_update_for_you_settings(telegram_api::object_ptr<telegram_api::updateForYouSettings> &&update);

  void on_binlog_events(vector<BinlogEvent> &&events);

  void get_current_state(vector<td_api::object_ptr<td_api::Update>> &updates) const;

  MessageFullId get_recommended_message_full_id(int64 recommendation_id, int32 rank) const;

  static Status check_news_feed_recommendation(
      const td_api::object_ptr<td_api::newsfeedRecommendation> &recommendation);

  string get_recommendation_role(MessageFullId message_full_id, MessageSource source, int64 recommendation_id,
                                 int32 rank) const;

  string get_surface(DialogId dialog_id, MessageSource source) const;

 private:
  static constexpr int32 MAX_GET_NEWS_FEED = 100;
  static constexpr int32 MAX_GET_RECOMMENDED_NEWS_FEED = 200;
  static constexpr int32 MAX_GET_NEWS_FEED_HIDDEN_CHATS = 100;
  static constexpr size_t MAX_SAVED_RECOMMENDATIONS = 100;
  static constexpr size_t MAX_PENDING_FEED_EVENTS = 100;
  static constexpr double FEED_EVENTS_SEND_DELAY = 5.0;

  void start_up() final;

  void tear_down() final;

  void timeout_expired() final;

  struct ReadState {
    int32 date_ = 0;
    DialogId dialog_id_;
    MessageId message_id_;

    ReadState() = default;

    explicit ReadState(const td_api::object_ptr<td_api::newsfeedPosition> &position)
        : date_(position->date_), dialog_id_(position->chat_id_), message_id_(position->message_id_) {
    }

    explicit ReadState(const telegram_api::object_ptr<telegram_api::feedPosition> &position)
        : date_(position->date_), dialog_id_(position->peer_), message_id_(ServerMessageId(position->id_)) {
    }

    // returns true, if the read position is older than the other position
    bool is_before(const ReadState &other) const {
      if (dialog_id_ == other.dialog_id_) {
        return message_id_ < other.message_id_;
      }
      if (date_ != other.date_) {
        return date_ < other.date_;
      }
      return dialog_id_.get() < other.dialog_id_.get();
    }

    template <class StorerT>
    void store(StorerT &storer) const;

    template <class ParserT>
    void parse(ParserT &parser);
  };

  void send_pending_feed_events();

  static Status check_chat_folder_id(int32 chat_folder_id);

  class ReadNewsfeedOnServerLogEvent;

  static uint64 save_read_news_feed_on_server_log_event(DialogFilterId dialog_filter_id, const ReadState &read_state);

  void read_news_feed_on_server(DialogFilterId dialog_filter_id, const ReadState &read_state, uint64 log_event_id,
                                Promise<Unit> &&promise);

  void on_update_read_state(DialogFilterId dialog_filter_id, const ReadState &new_read_state);

  void on_get_feed_messages(DialogFilterId dialog_filter_id,
                            telegram_api::object_ptr<telegram_api::feed_feedMessages> &&feed_messages,
                            Promise<td_api::object_ptr<td_api::messages>> &&promise);

  td_api::object_ptr<td_api::message> get_feed_message_object(telegram_api::object_ptr<telegram_api::Message> &&message,
                                                              const char *source);

  void on_get_for_you_feed(telegram_api::object_ptr<telegram_api::feed_forYouFeed> &&for_you_feed,
                           Promise<td_api::object_ptr<td_api::newsfeedRecommendations>> &&promise);

  Result<ReadState> check_feed_position(const td_api::object_ptr<td_api::newsfeedPosition> &position) const;

  static telegram_api::object_ptr<telegram_api::feedPosition> get_input_feed_position(const ReadState &read_state);

  td_api::object_ptr<td_api::newsfeedPosition> get_news_feed_position_object(
      const telegram_api::object_ptr<telegram_api::feedPosition> &position) const;

  td_api::object_ptr<td_api::updateNewsfeedReadPosition> get_update_news_feed_read_position_object(
      DialogFilterId dialog_filter_id, const ReadState &read_state) const;

  static string get_news_feed_settings_database_key();

  void load_news_feed_settings();

  void save_news_feed_settings() const;

  td_api::object_ptr<td_api::newsfeedSettings> get_newsfeed_settings_object() const;

  td_api::object_ptr<td_api::updateNewsfeedSettings> get_update_newsfeed_settings_object() const;

  struct Recommendation {
    int64 recommendation_id_ = 0;
    vector<MessageFullId> message_full_ids_;  // by rank - 1; empty if the message is unavailable
  };

  void add_recommendation(int64 recommendation_id, vector<MessageFullId> &&message_full_ids);

  struct FeedEvent {
    DialogId dialog_id_;
    MessageId message_id_;
    Slice action_;
    Slice kind_;
    string surface_;
    int64 recommendation_id_ = 0;
    int32 recommendation_rank_ = 0;
    string recommendation_role_;
    int32 duration_ms_ = 0;
    int32 event_time_ = 0;
    int64 random_id_ = 0;
  };

  Td *td_;
  ActorShared<> parent_;

  std::unordered_map<DialogFilterId, ReadState, DialogFilterIdHash> read_states_;

  NewsFeedSettings news_feed_settings_;

  vector<Recommendation> recommendations_;  // the most recent recommendations are at the end

  vector<FeedEvent> pending_feed_events_;
};

}  // namespace td

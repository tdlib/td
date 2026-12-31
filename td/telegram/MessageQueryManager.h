//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2027
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/telegram/AccessRights.h"
#include "td/telegram/AffectedHistory.h"
#include "td/telegram/BusinessConnectionId.h"
#include "td/telegram/ChannelId.h"
#include "td/telegram/DialogId.h"
#include "td/telegram/DialogListId.h"
#include "td/telegram/EmojiGameInfo.h"
#include "td/telegram/EphemeralMessageId.h"
#include "td/telegram/files/FileId.h"
#include "td/telegram/files/FileSourceId.h"
#include "td/telegram/files/FileUploadId.h"
#include "td/telegram/ForumTopicId.h"
#include "td/telegram/MessageContentType.h"
#include "td/telegram/MessageContentUploadId.h"
#include "td/telegram/MessageCover.h"
#include "td/telegram/MessageFullId.h"
#include "td/telegram/MessageId.h"
#include "td/telegram/MessageSearchFilter.h"
#include "td/telegram/MessageSelfDestructType.h"
#include "td/telegram/MessageSource.h"
#include "td/telegram/MessageThreadInfo.h"
#include "td/telegram/MessageTopic.h"
#include "td/telegram/MessageViewer.h"
#include "td/telegram/SavedMessagesTopicId.h"
#include "td/telegram/td_api.h"
#include "td/telegram/telegram_api.h"
#include "td/telegram/UserId.h"

#include "td/actor/actor.h"
#include "td/actor/MultiTimeout.h"

#include "td/utils/common.h"
#include "td/utils/FlatHashMap.h"
#include "td/utils/FlatHashSet.h"
#include "td/utils/HashTableUtils.h"
#include "td/utils/Promise.h"
#include "td/utils/Status.h"
#include "td/utils/WaitFreeHashMap.h"

#include <array>
#include <functional>
#include <memory>

namespace td {

struct BinlogEvent;
struct FormattedText;
struct InputMedia;
class MessageContent;
struct MessageDbCallsResult;
struct MessageDbDialogMessage;
struct MessageSearchOffset;
struct ReplyMarkup;
class RichMessage;
class Td;

class MessageQueryManager final : public Actor {
 public:
  MessageQueryManager(Td *td, ActorShared<> parent);
  MessageQueryManager(const MessageQueryManager &) = delete;
  MessageQueryManager &operator=(const MessageQueryManager &) = delete;
  MessageQueryManager(MessageQueryManager &&) = delete;
  MessageQueryManager &operator=(MessageQueryManager &&) = delete;
  ~MessageQueryManager() final;

  using AffectedHistoryQuery = std::function<void(DialogId, Promise<AffectedHistory>)>;

  void run_affected_history_query_until_complete(DialogId dialog_id, AffectedHistoryQuery query,
                                                 bool get_affected_messages, Promise<Unit> &&promise);

  void get_full_rich_message(MessageFullId message_full_id, Promise<td_api::object_ptr<td_api::richMessage>> &&promise);

  void reload_full_rich_message(MessageFullId message_full_id, Promise<Unit> &&promise);

  const RichMessage *get_cached_full_rich_message(MessageFullId message_full_id, int32 edit_date) const;

  void delete_cached_full_rich_message(MessageFullId message_full_id);

  void on_full_rich_message_edited(MessageFullId message_full_id);

  FileSourceId get_rich_message_file_source_id(MessageFullId message_full_id);

  void upload_message_covers(BusinessConnectionId business_connection_id, DialogId dialog_id,
                             vector<MessageCover> covers, Promise<Unit> &&promise);

  void upload_message_cover(BusinessConnectionId business_connection_id, DialogId dialog_id, MessageCover message_cover,
                            FileUploadId file_upload_id, Promise<Unit> &&promise, vector<int> bad_parts = {});

  void complete_upload_message_cover(BusinessConnectionId business_connection_id, DialogId dialog_id,
                                     MessageCover cover, FileUploadId file_upload_id,
                                     telegram_api::object_ptr<telegram_api::MessageMedia> &&media_ptr,
                                     Promise<Unit> &&promise);

  class UploadMessageContentCallback {
   public:
    UploadMessageContentCallback() = default;
    UploadMessageContentCallback(const UploadMessageContentCallback &) = delete;
    UploadMessageContentCallback &operator=(const UploadMessageContentCallback &) = delete;
    virtual ~UploadMessageContentCallback() = default;

    virtual void on_message_content_uploaded(MessageContentUploadId upload_id, InputMedia &&input_media) = 0;

    virtual void on_message_content_force_uploaded(MessageContentUploadId upload_id, Status status) = 0;

    virtual void on_uploaded_message_content_updated(MessageContentUploadId upload_id,
                                                     unique_ptr<MessageContent> &&content, bool need_merge_files,
                                                     bool is_content_changed, bool need_update) = 0;

    // called at most once
    virtual void on_failed_to_upload_message_content(MessageContentUploadId upload_id, Status error) = 0;

    virtual void on_failed_to_upload_message_content_thumbnail(MessageContentUploadId upload_id, int32 media_pos) = 0;
  };
  MessageContentUploadId create_upload_message_content_query(DialogId dialog_id, const MessageContent *content,
                                                             MessageSelfDestructType ttl, const string &send_emoji,
                                                             bool force_remote, bool disallow_animation,
                                                             std::shared_ptr<UploadMessageContentCallback> &&callback);

  void start_upload_message_content(MessageContentUploadId upload_id, bool after_file_reference_error = false);

  void on_start_sending_message_content(MessageContentUploadId upload_id, const InputMedia &input_media);

  void process_send_message_content_error(MessageContentUploadId upload_id, Status error);

  void cancel_upload_message_content(MessageContentUploadId upload_id);

  void on_upload_message_media_success(MessageContentUploadId upload_id, int32 media_pos,
                                       telegram_api::object_ptr<telegram_api::MessageMedia> &&media);

  void on_upload_message_media_file_error(MessageContentUploadId upload_id, int32 media_pos, vector<int> &&bad_parts);

  void on_upload_message_media_fail(MessageContentUploadId upload_id, int32 media_pos, Status error);

  void report_message_delivery(MessageFullId message_full_id, int32 until_date, bool from_push);

  void share_dialogs_with_bot(const td_api::object_ptr<td_api::KeyboardButtonSource> &source_ptr, int32 button_id,
                              vector<DialogId> shared_dialog_ids, bool expect_user, bool only_check,
                              Promise<Unit> &&promise);

  void reload_message_extended_media(DialogId dialog_id, vector<MessageId> message_ids);

  void finish_get_message_extended_media(DialogId dialog_id, const vector<MessageId> &message_ids);

  void reload_message_fact_checks(DialogId dialog_id, vector<MessageId> message_ids);

  void set_message_fact_check(MessageFullId message_full_id, const FormattedText &fact_check_text,
                              Promise<Unit> &&promise);

  void toggle_suggested_post_approval(MessageFullId message_full_id, bool is_rejected, int32 schedule_date,
                                      const string &comment, Promise<Unit> &&promise);

  void search_messages(DialogListId dialog_list_id, bool ignore_folder_id, const string &query,
                       const string &offset_str, int32 limit, MessageSearchFilter filter,
                       td_api::object_ptr<td_api::SearchMessagesChatTypeFilter> &&dialog_type_filter, int32 min_date,
                       int32 max_date, Promise<td_api::object_ptr<td_api::foundMessages>> &&promise);

  void on_get_messages_search_result(const string &query, int32 offset_date, DialogId offset_dialog_id,
                                     MessageId offset_message_id, int32 limit, MessageSearchFilter filter,
                                     int32 min_date, int32 max_date, int32 total_count,
                                     vector<telegram_api::object_ptr<telegram_api::Message>> &&messages,
                                     int32 next_rate, Promise<td_api::object_ptr<td_api::foundMessages>> &&promise);

  void search_outgoing_document_messages(const string &query, int32 limit,
                                         Promise<td_api::object_ptr<td_api::foundMessages>> &&promise);

  void on_get_outgoing_document_messages(vector<telegram_api::object_ptr<telegram_api::Message>> &&messages,
                                         Promise<td_api::object_ptr<td_api::foundMessages>> &&promise);

  void search_call_messages(const string &offset, int32 limit, bool only_missed,
                            Promise<td_api::object_ptr<td_api::foundMessages>> &&promise);

  void on_get_call_messages(MessageId from_message_id, int32 limit, MessageSearchFilter filter, int32 total_count,
                            vector<telegram_api::object_ptr<telegram_api::Message>> &&messages,
                            Promise<td_api::object_ptr<td_api::foundMessages>> &&promise);

  void update_call_message_count_by_index(DialogId dialog_id, int diff, int32 index_mask);

  void check_search_posts_flood(const string &query,
                                Promise<td_api::object_ptr<td_api::publicPostSearchLimits>> promise);

  void search_public_posts(const string &query, const string &offset_str, int32 limit, int64 star_count,
                           Promise<td_api::object_ptr<td_api::foundPublicPosts>> &&promise);

  void on_get_public_post_search_result(const string &hashtag, const MessageSearchOffset &old_offset, int32 limit,
                                        int64 star_count,
                                        telegram_api::object_ptr<telegram_api::searchPostsFlood> flood,
                                        vector<telegram_api::object_ptr<telegram_api::Message>> &&messages,
                                        int32 next_rate,
                                        Promise<td_api::object_ptr<td_api::foundPublicPosts>> &&promise);

  void search_hashtag_posts(string hashtag, string offset_str, int32 limit,
                            Promise<td_api::object_ptr<td_api::foundMessages>> &&promise);

  void on_get_hashtag_search_result(const string &hashtag, const MessageSearchOffset &old_offset, int32 limit,
                                    int32 total_count,
                                    vector<telegram_api::object_ptr<telegram_api::Message>> &&messages, int32 next_rate,
                                    Promise<td_api::object_ptr<td_api::foundMessages>> &&promise);

  void search_dialog_recent_location_messages(DialogId dialog_id, int32 limit,
                                              Promise<td_api::object_ptr<td_api::messages>> &&promise);

  void on_get_recent_locations(DialogId dialog_id, int32 limit, int32 total_count,
                               vector<telegram_api::object_ptr<telegram_api::Message>> &&messages,
                               Promise<td_api::object_ptr<td_api::messages>> &&promise);

  void get_dialog_message_count(DialogId dialog_id, const td_api::object_ptr<td_api::MessageTopic> &topic_id,
                                MessageSearchFilter filter, bool return_local, Promise<int32> &&promise);

  void get_dialog_message_counts(DialogId dialog_id, const td_api::object_ptr<td_api::MessageTopic> &topic_id,
                                 vector<MessageSearchFilter> filters, bool return_local,
                                 Promise<vector<int32>> &&promise);

  void get_dialog_message_position_from_server(DialogId dialog_id, MessageTopic message_topic,
                                               MessageSearchFilter filter, MessageId message_id,
                                               Promise<int32> &&promise);

  void report_music_listen(FileId file_id, int32 duration, Promise<Unit> &&promise);

  void send_message_view_metrics(DialogId dialog_id, MessageId message_id, int32 time_in_view_ms,
                                 int32 active_time_in_view_ms, int32 height_to_viewport_ratio_per_mille,
                                 int32 seen_range_ratio_per_mille, MessageSource source,
                                 td_api::object_ptr<td_api::newsfeedRecommendation> &&recommendation,
                                 Promise<Unit> &&promise);

  void get_message_read_date_from_server(MessageFullId message_full_id,
                                         Promise<td_api::object_ptr<td_api::MessageReadDate>> &&promise);

  void get_message_viewers(MessageFullId message_full_id,
                           Promise<td_api::object_ptr<td_api::messageViewers>> &&promise);

  void view_messages(DialogId dialog_id, const vector<MessageId> &message_ids, bool increment_view_counter);

  void finish_get_message_views(DialogId dialog_id, const vector<MessageId> &message_ids);

  void queue_message_reactions_reload(MessageFullId message_full_id);

  void queue_message_reactions_reload(DialogId dialog_id, const vector<MessageId> &message_ids);

  void try_reload_message_reactions(DialogId dialog_id, bool is_finished);

  bool has_message_pending_read_reactions(MessageFullId message_full_id) const;

  bool has_message_pending_read_poll_votes(MessageFullId message_full_id) const;

  void get_paid_message_reaction_senders(DialogId dialog_id,
                                         Promise<td_api::object_ptr<td_api::messageSenders>> &&promise);

  void summarize_message_text(MessageFullId message_full_id, const string &to_language_code, string tone,
                              Promise<td_api::object_ptr<td_api::formattedText>> &&promise);

  void add_to_do_list_tasks(MessageFullId message_full_id,
                            vector<td_api::object_ptr<td_api::inputChecklistTask>> &&tasks, Promise<Unit> &&promise);

  void mark_to_do_list_tasks_as_done(MessageFullId message_full_id, vector<int32> done_task_ids,
                                     vector<int32> not_done_task_ids, Promise<Unit> &&promise);

  void get_discussion_message(DialogId dialog_id, MessageId message_id, DialogId expected_dialog_id,
                              MessageId expected_message_id, Promise<MessageThreadInfo> &&promise);

  void process_discussion_message(telegram_api::object_ptr<telegram_api::messages_discussionMessage> &&result,
                                  DialogId dialog_id, MessageId message_id, DialogId expected_dialog_id,
                                  MessageId expected_message_id, Promise<MessageThreadInfo> promise);

  void get_emoji_game_info(Promise<td_api::object_ptr<td_api::stakeDiceState>> &&promise);

  void block_message_sender_from_replies_on_server(MessageId message_id, bool need_delete_message,
                                                   bool need_delete_all_messages, bool report_spam, uint64 log_event_id,
                                                   Promise<Unit> &&promise);

  void edit_ephemeral_message(DialogId dialog_id, UserId receiver_user_id, EphemeralMessageId ephemeral_message_id,
                              td_api::object_ptr<td_api::ReplyMarkup> &&reply_markup,
                              td_api::object_ptr<td_api::InputMessageContent> &&input_message_content,
                              Promise<Unit> &&promise);

  void edit_ephemeral_message_caption(DialogId dialog_id, UserId receiver_user_id,
                                      EphemeralMessageId ephemeral_message_id,
                                      td_api::object_ptr<td_api::ReplyMarkup> &&reply_markup,
                                      td_api::object_ptr<td_api::formattedText> &&input_caption, bool invert_media,
                                      Promise<Unit> &&promise);

  void delete_ephemeral_message(DialogId dialog_id, UserId receiver_user_id, EphemeralMessageId ephemeral_message_id,
                                Promise<Unit> &&promise);

  void edit_callback_query_message(int64 callback_query_id, bool anchor, bool noforwards,
                                   td_api::object_ptr<td_api::ReplyMarkup> &&reply_markup,
                                   td_api::object_ptr<td_api::InputMessageContent> &&input_message_content,
                                   Promise<td_api::object_ptr<td_api::message>> &&promise);

  void cancel_edit_ephemeral_message(MessageContentUploadId upload_id, Status status);

  void on_edit_callback_query_message(MessageContentUploadId upload_id, DialogId dialog_id,
                                      EphemeralMessageId ephemeral_message_id);

  static telegram_api::object_ptr<telegram_api::InputPeer> get_ephemeral_message_input_peer(Td *td, DialogId dialog_id,
                                                                                            AccessRights access_rights);

  static Status process_send_message_fail_error(Status &&error, DialogId dialog_id, bool is_bot, bool is_ephemeral,
                                                MessageContentType content_type);

  void delete_dialog_messages_by_sender(DialogId dialog_id, DialogId sender_dialog_id, Promise<Unit> &&promise);

  void delete_dialog_messages_by_date(DialogId dialog_id, int32 min_date, int32 max_date, bool revoke,
                                      Promise<Unit> &&promise);

  void delete_all_call_messages(bool revoke, Promise<Unit> &&promise);

  void delete_dialog_history_on_server(DialogId dialog_id, MessageId max_message_id, bool remove_from_dialog_list,
                                       bool revoke, uint64 log_event_id, Promise<Unit> &&promise);

  static Status fix_delete_message_min_max_dates(int32 &min_date, int32 &max_date);

  void delete_messages_on_server(DialogId dialog_id, vector<MessageId> message_ids, bool revoke, uint64 log_event_id,
                                 Promise<Unit> &&promise);

  void delete_scheduled_messages_on_server(DialogId dialog_id, vector<MessageId> message_ids, uint64 log_event_id,
                                           Promise<Unit> &&promise);

  void delete_ephemeral_message_on_server(DialogId dialog_id, DialogId receiver_dialog_id,
                                          EphemeralMessageId ephemeral_message_id, uint64 log_event_id,
                                          Promise<Unit> &&promise);

  void delete_topic_history(DialogId dialog_id, ForumTopicId forum_topic_id, Promise<Unit> &&promise);

  void delete_reactions_by_sender(DialogId dialog_id, DialogId sender_dialog_id, Promise<Unit> &&promise);

  void delete_reaction_by_sender(DialogId dialog_id, MessageId message_id, DialogId sender_dialog_id,
                                 Promise<Unit> &&promise);

  void get_personal_chat_history(UserId user_id, int32 limit, Promise<td_api::object_ptr<td_api::messages>> &&promise);

  void read_all_dialog_mentions_on_server(DialogId dialog_id, uint64 log_event_id, Promise<Unit> &&promise);

  void read_all_dialog_reactions_on_server(DialogId dialog_id, uint64 log_event_id, Promise<Unit> &&promise);

  void read_all_topic_mentions_on_server(DialogId dialog_id, ForumTopicId forum_topic_id, uint64 log_event_id,
                                         Promise<Unit> &&promise);

  void read_all_topic_reactions_on_server(DialogId dialog_id, ForumTopicId forum_topic_id,
                                          SavedMessagesTopicId saved_messages_topic_id, uint64 log_event_id,
                                          Promise<Unit> &&promise);

  void read_all_dialog_poll_votes_on_server(DialogId dialog_id, ForumTopicId forum_topic_id, uint64 log_event_id,
                                            Promise<Unit> &&promise);

  void read_message_contents_on_server(DialogId dialog_id, vector<MessageId> message_ids, uint64 log_event_id,
                                       Promise<Unit> &&promise, bool skip_log_event = false);

  void read_message_reactions_on_server(DialogId dialog_id, vector<MessageId> message_ids);

  void read_message_poll_votes_on_server(DialogId dialog_id, vector<MessageId> message_ids);

  void unpin_all_dialog_messages_on_server(DialogId dialog_id, uint64 log_event_id, Promise<Unit> &&promise);

  void unpin_all_topic_messages_on_server(DialogId dialog_id, ForumTopicId forum_topic_id,
                                          SavedMessagesTopicId saved_messages_topic_id, uint64 log_event_id,
                                          Promise<Unit> &&promise);

  void set_dialog_text_composition_parameters(
      DialogId dialog_id, td_api::object_ptr<td_api::textCompositionParameters> &&text_composition_parameters,
      Promise<Unit> &&promise);

  void on_update_emoji_game_info(telegram_api::object_ptr<telegram_api::messages_EmojiGameInfo> &&game_info);

  void delete_dialog_messages_from_database(DialogId dialog_id, MessageId max_message_id, const char *source);

  void delete_dialog_messages_by_sender_from_database(DialogId dialog_id, DialogId sender_dialog_id,
                                                      MessageId max_message_id);

  void on_message_saved_to_database(DialogId dialog_id, MessageId message_id, DialogId sender_dialog_id);

  bool is_message_pending_database_deletion(DialogId dialog_id, MessageId message_id, DialogId sender_dialog_id) const;

  void get_current_state(vector<td_api::object_ptr<td_api::Update>> &updates) const;

  void on_binlog_events(vector<BinlogEvent> &&events);

 private:
  class BlockMessageSenderFromRepliesOnServerLogEvent;
  class DeleteAllCallMessagesOnServerLogEvent;
  class DeleteAllChannelMessagesFromSenderOnServerLogEvent;
  class DeleteDialogHistoryOnServerLogEvent;
  class DeleteDialogMessagesByDateOnServerLogEvent;
  class DeleteDialogMessagesFromDatabaseLogEvent;
  class DeleteMessagesOnServerLogEvent;
  class DeleteScheduledMessagesOnServerLogEvent;
  class DeleteEphemeralMessageOnServerLogEvent;
  class DeleteTopicHistoryOnServerLogEvent;
  class ReadAllDialogMentionsOnServerLogEvent;
  class ReadAllDialogReactionsOnServerLogEvent;
  class ReadAllPollVotesOnServerLogEvent;
  class ReadAllTopicMentionsOnServerLogEvent;
  class ReadAllTopicReactionsOnServerLogEvent;
  class ReadMessageContentsOnServerLogEvent;
  class UnpinAllDialogMessagesOnServerLogEvent;
  class UnpinAllTopicMessagesOnServerLogEvent;

  class GetRichMessageQuery;

  class UploadCoverCallback;
  class UploadMediaCallback;
  class UploadThumbnailCallback;

  class UploadEphemeralMessageContentCallback;

  static constexpr int32 MAX_SEARCH_MESSAGES = 100;  // server-side limit

  static constexpr int32 MAX_DATABASE_MESSAGE_DELETION_BATCH_SIZE = 100;

  static constexpr int32 MAX_TIME_IN_VIEW_MS = 1000000000;

  struct FullRichMessage;

  // deletion of messages sent by sender_dialog_id_ or of all messages if sender_dialog_id_ is invalid
  struct DatabaseMessageDeletionKey {
    DialogId dialog_id_;
    DialogId sender_dialog_id_;

    friend bool operator==(const DatabaseMessageDeletionKey &lhs, const DatabaseMessageDeletionKey &rhs) {
      return lhs.dialog_id_ == rhs.dialog_id_ && lhs.sender_dialog_id_ == rhs.sender_dialog_id_;
    }
  };
  struct DatabaseMessageDeletionKeyHash {
    uint32 operator()(DatabaseMessageDeletionKey key) const {
      return combine_hashes(DialogIdHash()(key.dialog_id_), DialogIdHash()(key.sender_dialog_id_));
    }
  };

  // all messages with identifier not bigger than max_message_id_ must be deleted, except kept_message_ids_
  struct DatabaseMessageDeletion {
    MessageId max_message_id_;
    vector<MessageId> kept_message_ids_;  // messages saved after the deletion was started
    uint64 log_event_id_ = 0;
    bool is_save_scheduled_ = false;
  };

  struct BeingUploadedCover {
    BusinessConnectionId business_connection_id_;
    DialogId dialog_id_;
    MessageCover cover_;
    telegram_api::object_ptr<telegram_api::InputFile> input_file_;
    Promise<Unit> promise_;
  };

  struct UploadMessageContentQuery {
    DialogId dialog_id_;
    unique_ptr<MessageContent> content_;
    MessageSelfDestructType ttl_;
    string send_emoji_;
    bool force_remote_ = false;
    bool disallow_animation_ = false;
    bool is_started_ = false;
    bool is_sending_started_ = false;
    bool was_uploaded_ = false;
    vector<string> file_references_;
    vector<string> cover_file_references_;
    vector<FileUploadId> file_upload_ids_;
    vector<FileUploadId> thumbnail_file_upload_ids_;
    std::shared_ptr<UploadMessageContentCallback> callback_;
  };

  void start_up() final;

  void init();

  void tear_down() final;

  void add_database_message_deletion(DatabaseMessageDeletionKey key, MessageId max_message_id);

  void on_message_saved_to_database(DatabaseMessageDeletionKey key, MessageId message_id);

  bool is_message_pending_database_deletion(DatabaseMessageDeletionKey key, MessageId message_id) const;

  void schedule_save_database_message_deletion(DatabaseMessageDeletionKey key);

  void save_database_message_deletion(DatabaseMessageDeletionKey key);

  void run_database_message_deletion();

  void on_get_database_messages_to_delete(DatabaseMessageDeletionKey key, MessageId max_message_id, double start_time,
                                          Result<vector<MessageDbDialogMessage>> r_messages);

  void on_database_message_deletion_pause_finished();

  static void on_send_message_view_metrics_timeout_callback(void *message_query_manager_ptr, int64 dialog_id_int);

  void send_message_view_metrics_timeout(DialogId dialog_id);

  void on_get_affected_history(DialogId dialog_id, AffectedHistoryQuery query, bool get_affected_messages,
                               AffectedHistory affected_history, Promise<Unit> &&promise);

  void send_get_rich_message_query(MessageFullId message_full_id);

  void on_get_full_rich_message(MessageFullId message_full_id, int32 old_edit_date,
                                Result<FullRichMessage> &&r_rich_message);

  void on_upload_cover(FileUploadId file_upload_id, telegram_api::object_ptr<telegram_api::InputFile> input_file);

  void on_upload_cover_error(FileUploadId file_upload_id, Status status);

  void do_upload_cover(FileUploadId file_upload_id, BeingUploadedCover &&being_uploaded_cover);

  void on_upload_message_content_file_error(MessageContentUploadId upload_id, UploadMessageContentQuery &query,
                                            size_t pos, vector<int> &&bad_parts);

  void on_failed_to_upload_message_content(MessageContentUploadId upload_id, UploadMessageContentQuery &query,
                                           Status &&error);

  void on_upload_media(FileUploadId file_upload_id, telegram_api::object_ptr<telegram_api::InputFile> input_file,
                       telegram_api::object_ptr<telegram_api::InputEncryptedFile> input_encrypted_file);

  void on_upload_media_error(FileUploadId file_upload_id, Status error);

  void on_upload_thumbnail(FileUploadId thumbnail_file_upload_id,
                           telegram_api::object_ptr<telegram_api::InputFile> thumbnail_input_file);

  void do_upload_message_content(MessageContentUploadId upload_id, int32 media_pos, vector<int> bad_parts,
                                 Result<Unit> result);

  void on_message_media_uploaded(MessageContentUploadId upload_id, UploadMessageContentQuery &query, int32 media_pos,
                                 InputMedia &&input_media);

  void on_upload_message_media_finished(MessageContentUploadId upload_id, int32 media_pos, Status status);

  void do_send_media(MessageContentUploadId upload_id, UploadMessageContentQuery &query, int32 media_pos,
                     telegram_api::object_ptr<telegram_api::InputFile> input_file,
                     telegram_api::object_ptr<telegram_api::InputFile> input_thumbnail);

  void do_send_internal_media_group(MessageContentUploadId upload_id, UploadMessageContentQuery &query);

  void on_reload_message_fact_checks(DialogId dialog_id, const vector<MessageId> &message_ids,
                                     Result<vector<telegram_api::object_ptr<telegram_api::factCheck>>> r_fact_checks);

  int32 get_dialog_message_count_local(DialogId dialog_id, const MessageTopic &message_topic,
                                       MessageSearchFilter filter) const;

  void get_topic_unread_message_counts(DialogId dialog_id, const MessageTopic &message_topic,
                                       vector<MessageSearchFilter> filters, Promise<vector<int32>> &&promise);

  void get_dialog_message_counts_from_server(DialogId dialog_id, MessageTopic message_topic,
                                             vector<MessageSearchFilter> filters, Promise<vector<int32>> &&promise);

  void on_get_message_viewers(DialogId dialog_id, MessageViewers message_viewers, bool is_recursive,
                              Promise<td_api::object_ptr<td_api::messageViewers>> &&promise);

  void on_read_message_reactions(DialogId dialog_id, vector<MessageId> &&message_ids, Result<Unit> &&result);

  void on_read_message_poll_votes(DialogId dialog_id, vector<MessageId> &&message_ids, Result<Unit> &&result);

  void do_get_paid_message_reaction_senders(DialogId dialog_id,
                                            Promise<td_api::object_ptr<td_api::messageSenders>> &&promise);

  void process_discussion_message_impl(telegram_api::object_ptr<telegram_api::messages_discussionMessage> &&result,
                                       DialogId dialog_id, MessageId message_id, DialogId expected_dialog_id,
                                       MessageId expected_message_id, Promise<MessageThreadInfo> promise);

  void on_get_emoji_game_info(telegram_api::object_ptr<telegram_api::messages_EmojiGameInfo> &&result,
                              Promise<td_api::object_ptr<td_api::stakeDiceState>> &&promise);

  void on_message_db_calls_result(Result<MessageDbCallsResult> result, MessageId first_db_message_id,
                                  MessageId offset_message_id, int32 limit, MessageSearchFilter filter,
                                  Promise<td_api::object_ptr<td_api::foundMessages>> &&promise);

  void load_calls_db_state();

  void save_calls_db_state();

  void erase_delete_messages_log_event(uint64 log_event_id);

  void delete_all_channel_messages_by_sender_on_server(ChannelId channel_id, DialogId sender_dialog_id,
                                                       uint64 log_event_id, Promise<Unit> &&promise);

  void delete_dialog_messages_by_date_on_server(DialogId dialog_id, int32 min_date, int32 max_date, bool revoke,
                                                uint64 log_event_id, Promise<Unit> &&promise);

  void delete_all_call_messages_on_server(bool revoke, uint64 log_event_id, Promise<Unit> &&promise);

  void delete_topic_history_on_server(DialogId dialog_id, ForumTopicId forum_topic_id, uint64 log_event_id,
                                      Promise<Unit> &&promise);

  static uint64 save_block_message_sender_from_replies_on_server_log_event(MessageId message_id,
                                                                           bool need_delete_message,
                                                                           bool need_delete_all_messages,
                                                                           bool report_spam);

  static uint64 save_delete_all_call_messages_on_server_log_event(bool revoke);

  static uint64 save_delete_all_channel_messages_by_sender_on_server_log_event(ChannelId channel_id,
                                                                               DialogId sender_dialog_id);

  static uint64 save_delete_dialog_history_on_server_log_event(DialogId dialog_id, MessageId max_message_id,
                                                               bool remove_from_dialog_list, bool revoke);

  static uint64 save_delete_dialog_messages_by_date_on_server_log_event(DialogId dialog_id, int32 min_date,
                                                                        int32 max_date, bool revoke);

  static uint64 save_delete_messages_on_server_log_event(DialogId dialog_id, const vector<MessageId> &message_ids,
                                                         bool revoke);

  static uint64 save_delete_scheduled_messages_on_server_log_event(DialogId dialog_id,
                                                                   const vector<MessageId> &message_ids);

  static uint64 save_delete_ephemeral_message_on_server_log_event(DialogId dialog_id, DialogId receiver_dialog_id,
                                                                  EphemeralMessageId ephemeral_message_id);

  static uint64 save_delete_topic_history_on_server_log_event(DialogId dialog_id, ForumTopicId forum_topic_id);

  static uint64 save_read_all_dialog_mentions_on_server_log_event(DialogId dialog_id);

  static uint64 save_read_all_topic_mentions_on_server_log_event(DialogId dialog_id, ForumTopicId forum_topic_id);

  static uint64 save_read_all_topic_reactions_on_server_log_event(DialogId dialog_id, ForumTopicId forum_topic_id,
                                                                  SavedMessagesTopicId saved_messages_topic_id);

  static uint64 save_read_all_dialog_reactions_on_server_log_event(DialogId dialog_id);

  static uint64 save_read_all_dialog_poll_votes_on_server_log_event(DialogId dialog_id, ForumTopicId forum_topic_id);

  static uint64 save_read_message_contents_on_server_log_event(DialogId dialog_id,
                                                               const vector<MessageId> &message_ids);

  static uint64 save_unpin_all_dialog_messages_on_server_log_event(DialogId dialog_id);

  static uint64 save_unpin_all_topic_messages_on_server_log_event(DialogId dialog_id, ForumTopicId forum_topic_id,
                                                                  SavedMessagesTopicId saved_messages_topic_id);

  FlatHashMap<FileUploadId, BeingUploadedCover, FileUploadIdHash> being_uploaded_covers_;

  FlatHashSet<MessageFullId, MessageFullIdHash> being_reloaded_extended_media_message_full_ids_;

  FlatHashSet<MessageFullId, MessageFullIdHash> being_reloaded_fact_checks_;

  FlatHashSet<MessageFullId, MessageFullIdHash> need_view_counter_increment_message_full_ids_;
  FlatHashSet<MessageFullId, MessageFullIdHash> being_reloaded_views_message_full_ids_;

  struct ReactionsToReload {
    FlatHashSet<MessageId, MessageIdHash> message_ids;
    bool is_request_sent = false;
  };
  FlatHashMap<DialogId, ReactionsToReload, DialogIdHash> being_reloaded_reactions_;

  FlatHashMap<MessageFullId, int32, MessageFullIdHash> pending_read_reactions_;

  FlatHashMap<MessageFullId, int32, MessageFullIdHash> pending_read_poll_votes_;

  struct MessageViewMetrics {
    MessageId message_id_;
    int32 time_in_view_ms_ = 0;
    int32 active_time_in_view_ms_ = 0;
    int32 height_to_viewport_ratio_per_mille_ = 0;
    int32 seen_range_ratio_per_mille_ = 0;
    int64 recommendation_id_ = 0;
    int32 recommendation_rank_ = 0;
    string recommendation_role_;
    string surface_;
    int32 event_time_ = 0;
  };
  FlatHashMap<DialogId, vector<MessageViewMetrics>, DialogIdHash> pending_message_view_metrics_;

  std::shared_ptr<UploadCoverCallback> upload_cover_callback_;
  std::shared_ptr<UploadMediaCallback> upload_media_callback_;
  std::shared_ptr<UploadThumbnailCallback> upload_thumbnail_callback_;

  uint64 current_upload_id_ = 0;

  FlatHashMap<MessageContentUploadId, UploadMessageContentQuery, MessageContentUploadIdHash>
      upload_message_content_queries_;

  struct PendingInternalMediaSend {
    size_t finished_count_ = 0;
    vector<bool> is_finished_;
    vector<Status> results_;
  };
  FlatHashMap<MessageContentUploadId, PendingInternalMediaSend, MessageContentUploadIdHash>
      pending_internal_media_sends_;

  struct UploadedFileInfo {
    MessageContentUploadId upload_id_;
    int32 media_pos_;
  };
  FlatHashMap<FileUploadId, UploadedFileInfo, FileUploadIdHash> being_uploaded_files_;

  struct UploadedThumbnailInfo {
    MessageContentUploadId upload_id_;
    telegram_api::object_ptr<telegram_api::InputFile> input_file_;  // original file InputFile
    int32 media_pos_;
  };
  FlatHashMap<FileUploadId, UploadedThumbnailInfo, FileUploadIdHash> being_uploaded_thumbnails_;

  bool is_emoji_game_info_inited_ = false;
  double emoji_game_info_receive_time_ = 0.0;
  EmojiGameInfo emoji_game_info_;

  FlatHashMap<MessageFullId, vector<Promise<td_api::object_ptr<td_api::richMessage>>>, MessageFullIdHash>
      get_full_rich_message_queries_;
  FlatHashSet<MessageFullId, MessageFullIdHash> edited_full_rich_messages_;
  FlatHashMap<MessageFullId, unique_ptr<FullRichMessage>, MessageFullIdHash> full_rich_messages_;
  FlatHashMap<MessageFullId, vector<FileId>, MessageFullIdHash> rich_message_file_ids_;

  WaitFreeHashMap<MessageFullId, FileSourceId, MessageFullIdHash> rich_message_full_id_to_file_source_id_;

  MultiTimeout send_message_view_metrics_timeout_{"SendMessageViewMetricsTimeout"};

  struct EditEphemeralMessageRequest {
    DialogId dialog_id_;
    UserId receiver_user_id_;
    EphemeralMessageId ephemeral_message_id_;
    unique_ptr<ReplyMarkup> reply_markup_;
    unique_ptr<MessageContent> content_;
    bool invert_media_ = false;

    bool is_send_ = false;
    bool anchor_ = false;
    bool noforwards_ = false;
    bool disable_web_page_preview_ = false;
    int64 callback_query_id_ = 0;

    Promise<Unit> promise_;
    Promise<td_api::object_ptr<td_api::message>> message_promise_;
  };
  FlatHashMap<MessageContentUploadId, EditEphemeralMessageRequest, MessageContentUploadIdHash>
      edit_ephemeral_message_queries_;

  std::shared_ptr<UploadEphemeralMessageContentCallback> upload_ephemeral_message_content_callback_;

  struct CallsDbState {
    std::array<MessageId, 2> first_calls_database_message_id_by_index;
    std::array<int32, 2> message_count_by_index{{-1, -1}};

    template <class StorerT>
    void store(StorerT &storer) const;

    template <class ParserT>
    void parse(ParserT &parser);
  };

  CallsDbState calls_db_state_;

  FlatHashMap<DatabaseMessageDeletionKey, unique_ptr<DatabaseMessageDeletion>, DatabaseMessageDeletionKeyHash>
      database_message_deletions_;
  bool is_database_message_deletion_running_ = false;  // a batch is being loaded or a pause after it hasn't ended

  Td *td_;
  ActorShared<> parent_;
};

}  // namespace td

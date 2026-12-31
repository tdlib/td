//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2027
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/MessageQueryManager.h"

#include "td/telegram/AccessRights.h"
#include "td/telegram/AiComposeStyle.h"
#include "td/telegram/AuthManager.h"
#include "td/telegram/ChannelParticipantFilter.h"
#include "td/telegram/ChatManager.h"
#include "td/telegram/CommunityId.h"
#include "td/telegram/CommunityManager.h"
#include "td/telegram/Dependencies.h"
#include "td/telegram/DialogId.h"
#include "td/telegram/DialogManager.h"
#include "td/telegram/DialogParticipant.h"
#include "td/telegram/DialogParticipantManager.h"
#include "td/telegram/FactCheck.h"
#include "td/telegram/FileReferenceManager.h"
#include "td/telegram/files/FileManager.h"
#include "td/telegram/files/FileType.h"
#include "td/telegram/FolderId.h"
#include "td/telegram/ForumTopicManager.h"
#include "td/telegram/Global.h"
#include "td/telegram/HashtagHints.h"
#include "td/telegram/InlineQueriesManager.h"
#include "td/telegram/InputMedia.h"
#include "td/telegram/InputMessageText.h"
#include "td/telegram/logevent/LogEvent.h"
#include "td/telegram/logevent/LogEventHelper.h"
#include "td/telegram/MessageContent.h"
#include "td/telegram/MessageContentDupType.h"
#include "td/telegram/MessageContentType.h"
#include "td/telegram/MessageCopyOptions.h"
#include "td/telegram/MessageDb.h"
#include "td/telegram/MessageEntity.h"
#include "td/telegram/MessageReaction.h"
#include "td/telegram/MessageSearchOffset.h"
#include "td/telegram/MessageSelfDestructType.h"
#include "td/telegram/MessageSender.h"
#include "td/telegram/MessagesInfo.h"
#include "td/telegram/MessagesManager.h"
#include "td/telegram/misc.h"
#include "td/telegram/NewsFeedManager.h"
#include "td/telegram/ReplyMarkup.h"
#include "td/telegram/RequestedDialogType.h"
#include "td/telegram/RichMessage.h"
#include "td/telegram/SavedMessagesManager.h"
#include "td/telegram/SearchPostsFlood.h"
#include "td/telegram/SecretChatsManager.h"
#include "td/telegram/ServerMessageId.h"
#include "td/telegram/StarManager.h"
#include "td/telegram/Td.h"
#include "td/telegram/TdDb.h"
#include "td/telegram/telegram_api.h"
#include "td/telegram/ToDoItem.h"
#include "td/telegram/TranslationManager.h"
#include "td/telegram/UpdatesManager.h"
#include "td/telegram/UserId.h"
#include "td/telegram/UserManager.h"
#include "td/telegram/Version.h"

#include "td/db/binlog/BinlogEvent.h"
#include "td/db/binlog/BinlogHelper.h"
#include "td/db/SqliteKeyValue.h"
#include "td/db/SqliteKeyValueAsync.h"

#include "td/actor/MultiPromise.h"
#include "td/actor/SleepActor.h"

#include "td/utils/algorithm.h"
#include "td/utils/buffer.h"
#include "td/utils/logging.h"
#include "td/utils/misc.h"
#include "td/utils/Random.h"
#include "td/utils/ScopeGuard.h"
#include "td/utils/SliceBuilder.h"
#include "td/utils/Status.h"
#include "td/utils/Time.h"
#include "td/utils/tl_helpers.h"

#include <algorithm>
#include <limits>
#include <map>
#include <type_traits>

namespace td {

struct MessageQueryManager::FullRichMessage {
  RichMessage message_;
  int32 edit_date_ = 0;
};

class MessageQueryManager::GetRichMessageQuery final : public Td::ResultHandler {
  Promise<FullRichMessage> promise_;
  DialogId dialog_id_;
  MessageId message_id_;

 public:
  explicit GetRichMessageQuery(Promise<FullRichMessage> &&promise) : promise_(std::move(promise)) {
  }

  void send(MessageFullId message_full_id) {
    dialog_id_ = message_full_id.get_dialog_id();
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id_, AccessRights::Read);
    if (input_peer == nullptr) {
      return on_error(Status::Error(400, "Chat not found"));
    }
    message_id_ = message_full_id.get_message_id();
    send_query(G()->net_query_creator().create(
        telegram_api::messages_getRichMessage(std::move(input_peer), message_id_.get_server_message_id().get())));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_getRichMessage>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for GetRichMessageQuery: " << to_string(ptr);
    auto info = get_messages_info(td_, dialog_id_, std::move(ptr), "GetRichMessageQuery");
    if (info.messages.size() != 1u || info.messages[0]->get_id() != telegram_api::message::ID) {
      return promise_.set_error(500, "Receive invalid response");
    }
    auto message = telegram_api::move_object_as<telegram_api::message>(info.messages[0]);
    if (message->rich_message_ == nullptr) {
      return promise_.set_error(500, "Receive invalid response");
    }
    FullRichMessage result;
    result.message_ = RichMessage(td_, std::move(message->rich_message_), dialog_id_);
    result.edit_date_ = message->edit_date_;
    promise_.set_value(std::move(result));
  }

  void on_error(Status status) final {
    td_->messages_manager_->on_get_message_error(dialog_id_, message_id_, status, "GetRichMessageQuery");
    promise_.set_error(std::move(status));
  }
};

class UploadCoverQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  BusinessConnectionId business_connection_id_;
  DialogId dialog_id_;
  MessageCover cover_;
  FileUploadId file_upload_id_;
  bool was_uploaded_ = false;

 public:
  explicit UploadCoverQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(BusinessConnectionId business_connection_id, DialogId dialog_id, MessageCover &&cover,
            FileUploadId file_upload_id, telegram_api::object_ptr<telegram_api::InputMedia> &&input_media) {
    CHECK(input_media != nullptr);
    business_connection_id_ = business_connection_id;
    dialog_id_ = dialog_id;
    cover_ = std::move(cover);
    file_upload_id_ = file_upload_id;
    was_uploaded_ = FileManager::extract_was_uploaded(input_media);

    if (was_uploaded_ && false) {
      return on_error(Status::Error(400, "FILE_PART_1_MISSING"));
    }

    auto input_peer = td_->dialog_manager_->get_input_peer(
        dialog_id, business_connection_id_.is_valid() ? AccessRights::Know : AccessRights::Write);
    if (input_peer == nullptr) {
      return on_error(Status::Error(400, "Have no access to the chat"));
    }

    send_query(G()->net_query_creator().create(telegram_api::messages_uploadMedia(
        0, business_connection_id_.get(), std::move(input_peer), std::move(input_media))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_uploadMedia>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for UploadCoverQuery: " << to_string(ptr);
    td_->message_query_manager_->complete_upload_message_cover(business_connection_id_, dialog_id_, std::move(cover_),
                                                               file_upload_id_, std::move(ptr), std::move(promise_));
  }

  void on_error(Status status) final {
    LOG(INFO) << "Receive error for UploadCoverQuery: " << status;

    if (was_uploaded_) {
      auto bad_parts = FileManager::get_missing_file_parts(status);
      if (!bad_parts.empty()) {
        td_->message_query_manager_->upload_message_cover(business_connection_id_, dialog_id_, std::move(cover_),
                                                          file_upload_id_, std::move(promise_), std::move(bad_parts));
        return;
      } else {
        td_->file_manager_->delete_partial_remote_location_if_needed(file_upload_id_, status);
      }
    }
    promise_.set_error(std::move(status));
  }
};

class UploadGenericMediaQuery final : public Td::ResultHandler {
  MessageContentUploadId upload_id_;
  DialogId dialog_id_;
  int32 media_pos_ = -1;
  FileUploadId file_upload_id_;
  FileUploadId thumbnail_file_upload_id_;
  FileId cover_file_id_;
  string cover_file_reference_;
  bool was_uploaded_ = false;
  bool was_thumbnail_uploaded_ = false;

 public:
  void send(MessageContentUploadId upload_id, DialogId dialog_id, int32 media_pos, FileUploadId file_upload_id,
            FileUploadId thumbnail_file_upload_id, FileId cover_file_id,
            telegram_api::object_ptr<telegram_api::InputMedia> &&input_media) {
    CHECK(input_media != nullptr);
    upload_id_ = upload_id;
    dialog_id_ = dialog_id;
    media_pos_ = media_pos;
    file_upload_id_ = file_upload_id;
    thumbnail_file_upload_id_ = thumbnail_file_upload_id;
    cover_file_id_ = cover_file_id;
    CHECK(FileManager::extract_file_reference(input_media).empty());
    cover_file_reference_ = FileManager::extract_cover_file_reference(input_media);
    was_uploaded_ = FileManager::extract_was_uploaded(input_media);
    was_thumbnail_uploaded_ = FileManager::extract_was_thumbnail_uploaded(input_media);

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Write);
    if (input_peer == nullptr) {
      return on_error(Status::Error(400, "Have no write access to the chat"));
    }

    send_query(G()->net_query_creator().create(
        telegram_api::messages_uploadMedia(0, string(), std::move(input_peer), std::move(input_media))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_uploadMedia>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    td_->file_manager_->delete_partial_remote_location_if_needed(thumbnail_file_upload_id_, was_thumbnail_uploaded_);

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for UploadGenericMediaQuery of media " << media_pos_ << " of " << upload_id_ << ": "
              << to_string(ptr);
    td_->message_query_manager_->on_upload_message_media_success(upload_id_, media_pos_, std::move(ptr));
  }

  void on_error(Status status) final {
    if (G()->close_flag() && G()->use_message_database()) {
      return;
    }
    LOG(INFO) << "Receive error for UploadGenericMediaQuery of media " << media_pos_ << " of " << upload_id_ << ": "
              << status;
    td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "UploadGenericMediaQuery");
    if (td_->file_reference_manager_->process_file_reference_error(
            status, true, {}, {}, {cover_file_id_}, {cover_file_reference_}, false, [&](size_t pos, FileId file_id) {
              td_->message_query_manager_->on_upload_message_media_file_error(upload_id_, media_pos_, {-1});
            })) {
      return;
    }
    if (was_uploaded_) {
      td_->file_manager_->delete_partial_remote_location_if_needed(thumbnail_file_upload_id_, was_thumbnail_uploaded_);

      CHECK(file_upload_id_.is_valid());
      auto bad_parts = FileManager::get_missing_file_parts(status);
      if (!bad_parts.empty()) {
        td_->message_query_manager_->on_upload_message_media_file_error(upload_id_, media_pos_, std::move(bad_parts));
        return;
      } else {
        td_->file_manager_->delete_partial_remote_location_if_needed(file_upload_id_, status);
      }
    }
    td_->message_query_manager_->on_upload_message_media_fail(upload_id_, media_pos_, std::move(status));
  }
};

class ReportMessageDeliveryQuery final : public Td::ResultHandler {
  DialogId dialog_id_;
  MessageId message_id_;

 public:
  void send(MessageFullId message_full_id, bool from_push) {
    dialog_id_ = message_full_id.get_dialog_id();
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id_, AccessRights::Read);
    if (input_peer == nullptr) {
      return;
    }
    message_id_ = message_full_id.get_message_id();
    CHECK(message_id_.is_server());
    send_query(G()->net_query_creator().create(telegram_api::messages_reportMessagesDelivery(
        0, from_push, std::move(input_peer), {message_id_.get_server_message_id().get()})));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_reportMessagesDelivery>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    // ok
  }

  void on_error(Status status) final {
    td_->messages_manager_->on_get_message_error(dialog_id_, message_id_, status, "ReportMessageDeliveryQuery");
  }
};

class SendBotRequestedPeerQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;

 public:
  explicit SendBotRequestedPeerQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(MessageFullId message_full_id, UserId bot_user_id, const string &request_id, int32 button_id,
            vector<DialogId> &&requested_dialog_ids) {
    auto dialog_id = message_full_id.get_dialog_id();
    int32 flags = 0;
    telegram_api::object_ptr<telegram_api::InputPeer> input_peer;
    if (bot_user_id == UserId() && request_id.empty()) {
      input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Write);
      flags |= telegram_api::messages_sendBotRequestedPeer::MSG_ID_MASK;
    } else {
      input_peer = td_->dialog_manager_->get_input_peer(DialogId(bot_user_id), AccessRights::Write);
    }
    if (input_peer == nullptr) {
      return on_error(Status::Error(400, "Can't access the chat"));
    }
    vector<telegram_api::object_ptr<telegram_api::InputPeer>> requested_peers;
    for (auto requested_dialog_id : requested_dialog_ids) {
      auto requested_peer = td_->dialog_manager_->get_input_peer(requested_dialog_id, AccessRights::Read);
      if (requested_peer == nullptr) {
        return on_error(Status::Error(400, "Can't access the chosen chat"));
      }
      requested_peers.push_back(std::move(requested_peer));
    }

    send_query(G()->net_query_creator().create(
        telegram_api::messages_sendBotRequestedPeer(flags, std::move(input_peer),
                                                    message_full_id.get_message_id().get_server_message_id().get(),
                                                    request_id, button_id, std::move(requested_peers)),
        {{dialog_id, MessageContentType::Text}}));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_sendBotRequestedPeer>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for SendBotRequestedPeerQuery: " << to_string(ptr);
    td_->updates_manager_->on_get_updates(std::move(ptr), std::move(promise_));
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class GetExtendedMediaQuery final : public Td::ResultHandler {
  DialogId dialog_id_;
  vector<MessageId> message_ids_;

 public:
  void send(DialogId dialog_id, vector<MessageId> &&message_ids) {
    dialog_id_ = dialog_id;
    message_ids_ = std::move(message_ids);

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    if (input_peer == nullptr) {
      return on_error(Status::Error(400, "Can't access the chat"));
    }

    send_query(G()->net_query_creator().create(telegram_api::messages_getExtendedMedia(
        std::move(input_peer), MessageId::get_server_message_ids(message_ids_))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_getExtendedMedia>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for GetExtendedMediaQuery: " << to_string(ptr);
    td_->updates_manager_->on_get_updates(std::move(ptr), Promise<Unit>());
    td_->message_query_manager_->finish_get_message_extended_media(dialog_id_, message_ids_);
  }

  void on_error(Status status) final {
    td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "GetExtendedMediaQuery");
    td_->message_query_manager_->finish_get_message_extended_media(dialog_id_, message_ids_);
  }
};

class GetFactCheckQuery final : public Td::ResultHandler {
  Promise<vector<telegram_api::object_ptr<telegram_api::factCheck>>> promise_;
  DialogId dialog_id_;

 public:
  explicit GetFactCheckQuery(Promise<vector<telegram_api::object_ptr<telegram_api::factCheck>>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, const vector<MessageId> &message_ids) {
    dialog_id_ = dialog_id;
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    if (input_peer == nullptr) {
      return promise_.set_error(400, "Can't access the chat");
    }
    send_query(G()->net_query_creator().create(
        telegram_api::messages_getFactCheck(std::move(input_peer), MessageId::get_server_message_ids(message_ids))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_getFactCheck>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for GetFactCheckQuery: " << to_string(ptr);
    promise_.set_value(std::move(ptr));
  }

  void on_error(Status status) final {
    td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "GetFactCheckQuery");
    promise_.set_error(std::move(status));
  }
};

class EditMessageFactCheckQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  DialogId dialog_id_;
  MessageId message_id_;

 public:
  explicit EditMessageFactCheckQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, MessageId message_id, const FormattedText &text) {
    dialog_id_ = dialog_id;
    message_id_ = message_id;
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    CHECK(input_peer != nullptr);
    CHECK(message_id.is_server());
    auto server_message_id = message_id.get_server_message_id().get();
    if (text.is_empty()) {
      send_query(G()->net_query_creator().create(
          telegram_api::messages_deleteFactCheck(std::move(input_peer), server_message_id)));
    } else {
      send_query(G()->net_query_creator().create(telegram_api::messages_editFactCheck(
          std::move(input_peer), server_message_id,
          get_input_text_with_entities(td_->user_manager_.get(), text, "messages_editFactCheck"))));
    }
  }

  void on_result(BufferSlice packet) final {
    static_assert(std::is_same<telegram_api::messages_deleteFactCheck::ReturnType,
                               telegram_api::messages_editFactCheck::ReturnType>::value);
    auto result_ptr = fetch_result<telegram_api::messages_editFactCheck>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for EditMessageFactCheckQuery: " << to_string(ptr);
    td_->updates_manager_->on_get_updates(std::move(ptr), std::move(promise_));
  }

  void on_error(Status status) final {
    td_->messages_manager_->on_get_message_error(dialog_id_, message_id_, status, "EditMessageFactCheckQuery");
    promise_.set_error(std::move(status));
  }
};

class ToggleSuggestedPostApprovalQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  DialogId dialog_id_;
  MessageId message_id_;

 public:
  explicit ToggleSuggestedPostApprovalQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, MessageId message_id, bool is_rejected, int32 schedule_date, const string &comment) {
    dialog_id_ = dialog_id;
    message_id_ = message_id;
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    CHECK(input_peer != nullptr);
    CHECK(message_id.is_server());
    auto server_message_id = message_id.get_server_message_id().get();
    int32 flags = 0;
    if (schedule_date) {
      flags |= telegram_api::messages_toggleSuggestedPostApproval::SCHEDULE_DATE_MASK;
    }
    send_query(G()->net_query_creator().create(telegram_api::messages_toggleSuggestedPostApproval(
        flags, is_rejected, std::move(input_peer), server_message_id, schedule_date, comment)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_toggleSuggestedPostApproval>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for ToggleSuggestedPostApprovalQuery: " << to_string(ptr);
    td_->updates_manager_->on_get_updates(std::move(ptr), std::move(promise_));
  }

  void on_error(Status status) final {
    td_->messages_manager_->on_get_message_error(dialog_id_, message_id_, status, "ToggleSuggestedPostApprovalQuery");
    promise_.set_error(std::move(status));
  }
};

class SearchMessagesGlobalQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::foundMessages>> promise_;
  string query_;
  int32 offset_date_;
  DialogId offset_dialog_id_;
  MessageId offset_message_id_;
  int32 limit_;
  MessageSearchFilter filter_;
  int32 min_date_;
  int32 max_date_;

 public:
  explicit SearchMessagesGlobalQuery(Promise<td_api::object_ptr<td_api::foundMessages>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(FolderId folder_id, bool ignore_folder_id, const string &query, int32 offset_date,
            DialogId offset_dialog_id, MessageId offset_message_id, int32 limit, MessageSearchFilter filter,
            const td_api::object_ptr<td_api::SearchMessagesChatTypeFilter> &dialog_type_filter, int32 min_date,
            int32 max_date) {
    query_ = query;
    offset_date_ = offset_date;
    offset_dialog_id_ = offset_dialog_id;
    offset_message_id_ = offset_message_id;
    limit_ = limit;
    filter_ = filter;
    min_date_ = min_date;
    max_date_ = max_date;

    auto input_peer = DialogManager::get_input_peer_force(offset_dialog_id);
    CHECK(input_peer != nullptr);

    int32 flags = 0;
    if (!ignore_folder_id) {
      flags |= telegram_api::messages_searchGlobal::FOLDER_ID_MASK;
    }
    bool users_only = false;
    bool groups_only = false;
    bool broadcasts_only = false;
    telegram_api::object_ptr<telegram_api::InputChannel> community;
    if (dialog_type_filter != nullptr) {
      switch (dialog_type_filter->get_id()) {
        case td_api::searchMessagesChatTypeFilterPrivate::ID:
          users_only = true;
          break;
        case td_api::searchMessagesChatTypeFilterGroup::ID:
          groups_only = true;
          break;
        case td_api::searchMessagesChatTypeFilterChannel::ID:
          broadcasts_only = true;
          break;
        case td_api::searchMessagesChatTypeFilterCommunity::ID: {
          auto community_id =
              CommunityId(static_cast<const td_api::searchMessagesChatTypeFilterCommunity *>(dialog_type_filter.get())
                              ->community_id_);
          community = td_->community_manager_->get_input_community(community_id);
          if (community == nullptr) {
            return on_error(Status::Error(400, "Invalid community specified"));
          }
          break;
        }
        default:
          UNREACHABLE();
      }
    }
    send_query(G()->net_query_creator().create(telegram_api::messages_searchGlobal(
        flags, broadcasts_only, groups_only, users_only, folder_id.get(), std::move(community), query,
        get_input_messages_filter(filter), min_date_, max_date_, offset_date_, std::move(input_peer),
        offset_message_id.get_server_message_id().get(), limit)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_searchGlobal>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto info = get_messages_info(td_, DialogId(), result_ptr.move_as_ok(), "SearchMessagesGlobalQuery");
    td_->messages_manager_->get_channel_differences_if_needed(
        std::move(info),
        PromiseCreator::lambda([actor_id = td_->message_query_manager_actor_.get(), query = std::move(query_),
                                offset_date = offset_date_, offset_dialog_id = offset_dialog_id_,
                                offset_message_id = offset_message_id_, limit = limit_, filter = std::move(filter_),
                                min_date = min_date_, max_date = max_date_,
                                promise = std::move(promise_)](Result<MessagesInfo> &&result) mutable {
          if (result.is_error()) {
            promise.set_error(result.move_as_error());
          } else {
            auto info = result.move_as_ok();
            send_closure(actor_id, &MessageQueryManager::on_get_messages_search_result, query, offset_date,
                         offset_dialog_id, offset_message_id, limit, filter, min_date, max_date, info.total_count,
                         std::move(info.messages), info.next_rate, std::move(promise));
          }
        }),
        "SearchMessagesGlobalQuery");
  }

  void on_error(Status status) final {
    if (status.message() == "SEARCH_QUERY_EMPTY") {
      return promise_.set_value(td_->messages_manager_->get_found_messages_object({}, "SearchMessagesGlobalQuery"));
    }
    promise_.set_error(std::move(status));
  }
};

class SearchSentMediaQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::foundMessages>> promise_;

 public:
  explicit SearchSentMediaQuery(Promise<td_api::object_ptr<td_api::foundMessages>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(const string &query, int32 limit) {
    send_query(G()->net_query_creator().create(telegram_api::messages_searchSentMedia(
        query, telegram_api::make_object<telegram_api::inputMessagesFilterDocument>(), limit)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_searchSentMedia>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto info = get_messages_info(td_, DialogId(), result_ptr.move_as_ok(), "SearchSentMediaQuery");
    td_->messages_manager_->get_channel_differences_if_needed(
        std::move(info),
        PromiseCreator::lambda([actor_id = td_->message_query_manager_actor_.get(),
                                promise = std::move(promise_)](Result<MessagesInfo> &&result) mutable {
          if (result.is_error()) {
            promise.set_error(result.move_as_error());
          } else {
            auto info = result.move_as_ok();
            send_closure(actor_id, &MessageQueryManager::on_get_outgoing_document_messages, std::move(info.messages),
                         std::move(promise));
          }
        }),
        "SearchSentMediaQuery");
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class SearchCallMessagesQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::foundMessages>> promise_;
  MessageId from_message_id_;
  int32 limit_;
  MessageSearchFilter filter_;

 public:
  explicit SearchCallMessagesQuery(Promise<td_api::object_ptr<td_api::foundMessages>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(MessageId from_message_id, int32 limit, MessageSearchFilter filter) {
    from_message_id_ = from_message_id;
    limit_ = limit;
    filter_ = filter;

    auto offset_id = from_message_id.get_server_message_id().get();
    send_query(G()->net_query_creator().create(telegram_api::messages_search(
        0, telegram_api::make_object<telegram_api::inputPeerEmpty>(), string(), nullptr, nullptr,
        vector<telegram_api::object_ptr<telegram_api::Reaction>>(), 0, get_input_messages_filter(filter), 0,
        std::numeric_limits<int32>::max(), offset_id, 0, limit, std::numeric_limits<int32>::max(), 0, 0)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_search>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto info = get_messages_info(td_, DialogId(), result_ptr.move_as_ok(), "SearchCallMessagesQuery");
    td_->messages_manager_->get_channel_differences_if_needed(
        std::move(info),
        PromiseCreator::lambda([actor_id = td_->message_query_manager_actor_.get(), from_message_id = from_message_id_,
                                limit = limit_, filter = filter_,
                                promise = std::move(promise_)](Result<MessagesInfo> &&result) mutable {
          if (result.is_error()) {
            promise.set_error(result.move_as_error());
          } else {
            auto info = result.move_as_ok();
            send_closure(actor_id, &MessageQueryManager::on_get_call_messages, from_message_id, limit, filter,
                         info.total_count, std::move(info.messages), std::move(promise));
          }
        }),
        "SearchCallMessagesQuery");
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class CheckSearchPostsFloodQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::publicPostSearchLimits>> promise_;

 public:
  explicit CheckSearchPostsFloodQuery(Promise<td_api::object_ptr<td_api::publicPostSearchLimits>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(const string &query) {
    send_query(G()->net_query_creator().create(telegram_api::channels_checkSearchPostsFlood(0, query)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::channels_checkSearchPostsFlood>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    promise_.set_value(SearchPostsFlood(result_ptr.move_as_ok()).get_public_post_search_limits_object());
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class SearchPublicPostsQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::foundPublicPosts>> promise_;
  string query_;
  MessageSearchOffset offset_;
  int32 limit_;
  int64 star_count_;

 public:
  explicit SearchPublicPostsQuery(Promise<td_api::object_ptr<td_api::foundPublicPosts>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(const string &query, MessageSearchOffset offset, int32 limit, int64 star_count) {
    query_ = query;
    offset_ = offset;
    limit_ = limit;
    star_count_ = star_count;

    auto input_peer = DialogManager::get_input_peer_force(offset.dialog_id_);
    CHECK(input_peer != nullptr);

    int32 flags = 0;
    if (star_count > 0) {
      td_->star_manager_->add_pending_owned_star_count(-star_count, false);
      flags |= telegram_api::channels_searchPosts::ALLOW_PAID_STARS_MASK;
    }

    send_query(G()->net_query_creator().create(
        telegram_api::channels_searchPosts(flags, string(), query, offset.date_, std::move(input_peer),
                                           offset.message_id_.get_server_message_id().get(), limit, star_count)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::channels_searchPosts>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    telegram_api::object_ptr<telegram_api::searchPostsFlood> flood;
    if (ptr->get_id() == telegram_api::messages_messagesSlice::ID) {
      flood = std::move(static_cast<telegram_api::messages_messagesSlice *>(ptr.get())->search_flood_);
      LOG(INFO) << "Receive " << to_string(flood);
    }
    if (flood == nullptr) {
      LOG(ERROR) << "Receive " << to_string(ptr);
      return on_error(Status::Error(500, "Failed to receive search limits"));
    }
    auto info = get_messages_info(td_, DialogId(), std::move(ptr), "SearchPublicPostsQuery");
    td_->messages_manager_->get_channel_differences_if_needed(
        std::move(info),
        PromiseCreator::lambda([actor_id = td_->message_query_manager_actor_.get(), query = std::move(query_),
                                offset = offset_, limit = limit_, star_count = star_count_, flood = std::move(flood),
                                promise = std::move(promise_)](Result<MessagesInfo> &&result) mutable {
          if (result.is_error()) {
            send_closure(G()->star_manager(), &StarManager::add_pending_owned_star_count, star_count, false);
            promise.set_error(result.move_as_error());
          } else {
            auto info = result.move_as_ok();
            send_closure(actor_id, &MessageQueryManager::on_get_public_post_search_result, query, offset, limit,
                         star_count, std::move(flood), std::move(info.messages), info.next_rate, std::move(promise));
          }
        }),
        "SearchPublicPostsQuery");
  }

  void on_error(Status status) final {
    td_->star_manager_->add_pending_owned_star_count(star_count_, false);

    auto message = status.message();
    if (begins_with(message, "FLOOD_WAIT_")) {
      auto second_part_pos = message.str().find("_OR_STARS_");
      if (second_part_pos != string::npos) {
        auto wait_time = max(1, to_integer<int32>(message.substr(11)));
        auto star_count = max(static_cast<int64>(1),
                              StarManager::get_star_count(to_integer<int64>(message.substr(second_part_pos + 10))));
        return promise_.set_value(td_api::make_object<td_api::foundPublicPosts>(
            vector<td_api::object_ptr<td_api::message>>(), string(),
            td_api::make_object<td_api::publicPostSearchLimits>(0, 0, wait_time, star_count, true), true));
      }
    }
    if (message == "QUERY_EMPTY") {
      return promise_.set_value(td_api::make_object<td_api::foundPublicPosts>(
          vector<td_api::object_ptr<td_api::message>>(), string(), nullptr, false));
    }
    promise_.set_error(std::move(status));
  }
};

class SearchPostsQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::foundMessages>> promise_;
  string hashtag_;
  MessageSearchOffset offset_;
  int32 limit_;

 public:
  explicit SearchPostsQuery(Promise<td_api::object_ptr<td_api::foundMessages>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(const string &hashtag, MessageSearchOffset offset, int32 limit) {
    hashtag_ = hashtag;
    offset_ = offset;
    limit_ = limit;

    auto input_peer = DialogManager::get_input_peer_force(offset.dialog_id_);
    CHECK(input_peer != nullptr);

    send_query(G()->net_query_creator().create(
        telegram_api::channels_searchPosts(0, hashtag, string(), offset.date_, std::move(input_peer),
                                           offset.message_id_.get_server_message_id().get(), limit, 0)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::channels_searchPosts>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto info = get_messages_info(td_, DialogId(), result_ptr.move_as_ok(), "SearchPostsQuery");
    td_->messages_manager_->get_channel_differences_if_needed(
        std::move(info),
        PromiseCreator::lambda([actor_id = td_->message_query_manager_actor_.get(), hashtag = std::move(hashtag_),
                                offset = offset_, limit = limit_,
                                promise = std::move(promise_)](Result<MessagesInfo> &&result) mutable {
          if (result.is_error()) {
            promise.set_error(result.move_as_error());
          } else {
            auto info = result.move_as_ok();
            send_closure(actor_id, &MessageQueryManager::on_get_hashtag_search_result, hashtag, offset, limit,
                         info.total_count, std::move(info.messages), info.next_rate, std::move(promise));
          }
        }),
        "SearchPostsQuery");
  }

  void on_error(Status status) final {
    if (status.message() == "SEARCH_QUERY_EMPTY") {
      return promise_.set_value(td_->messages_manager_->get_found_messages_object({}, "SearchPostsQuery"));
    }
    promise_.set_error(std::move(status));
  }
};

class GetRecentLocationsQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::messages>> promise_;
  DialogId dialog_id_;
  int32 limit_;

 public:
  explicit GetRecentLocationsQuery(Promise<td_api::object_ptr<td_api::messages>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, int32 limit) {
    dialog_id_ = dialog_id;
    limit_ = limit;

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    CHECK(input_peer != nullptr);

    send_query(
        G()->net_query_creator().create(telegram_api::messages_getRecentLocations(std::move(input_peer), limit, 0)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_getRecentLocations>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto info = get_messages_info(td_, dialog_id_, result_ptr.move_as_ok(), "GetRecentLocationsQuery");
    td_->messages_manager_->get_channel_difference_if_needed(
        dialog_id_, std::move(info),
        PromiseCreator::lambda([actor_id = td_->message_query_manager_actor_.get(), dialog_id = dialog_id_,
                                limit = limit_, promise = std::move(promise_)](Result<MessagesInfo> &&result) mutable {
          if (result.is_error()) {
            promise.set_error(result.move_as_error());
          } else {
            auto info = result.move_as_ok();
            send_closure(actor_id, &MessageQueryManager::on_get_recent_locations, dialog_id, limit, info.total_count,
                         std::move(info.messages), std::move(promise));
          }
        }),
        "GetRecentLocationsQuery");
  }

  void on_error(Status status) final {
    td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "GetRecentLocationsQuery");
    promise_.set_error(std::move(status));
  }
};

class GetSearchCountersQuery final : public Td::ResultHandler {
  Promise<vector<int32>> promise_;
  DialogId dialog_id_;
  MessageTopic message_topic_;
  vector<MessageSearchFilter> filters_;

 public:
  explicit GetSearchCountersQuery(Promise<vector<int32>> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, MessageTopic message_topic, vector<MessageSearchFilter> filters) {
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    if (input_peer == nullptr) {
      return promise_.set_error(400, "Can't access the chat");
    }
    if (!message_topic.is_accessible(td_)) {
      return promise_.set_error(400, "Can't access the topic");
    }

    dialog_id_ = dialog_id;
    message_topic_ = message_topic;
    filters_ = std::move(filters);

    auto input_filters = transform(filters_, [](MessageSearchFilter filter) {
      CHECK(filter != MessageSearchFilter::Empty);
      CHECK(filter != MessageSearchFilter::UnreadMention);
      CHECK(filter != MessageSearchFilter::FailedToSend);
      CHECK(filter != MessageSearchFilter::UnreadReaction);
      CHECK(filter != MessageSearchFilter::UnreadPollVote);
      return get_input_messages_filter(filter);
    });

    auto saved_input_peer = message_topic.get_saved_input_peer(td_);
    auto top_msg_id = message_topic.get_input_top_msg_id();
    int32 flags = 0;
    if (top_msg_id != 0) {
      flags |= telegram_api::messages_getSearchCounters::TOP_MSG_ID_MASK;
    }
    send_query(G()->net_query_creator().create(telegram_api::messages_getSearchCounters(
        flags, std::move(input_peer), std::move(saved_input_peer), top_msg_id, std::move(input_filters))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_getSearchCounters>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto result = result_ptr.move_as_ok();
    bool is_valid = result.size() == filters_.size();
    for (size_t i = 0; is_valid && i < result.size(); i++) {
      is_valid = result[i]->filter_->get_id() == get_input_messages_filter(filters_[i])->get_id();
    }
    if (!is_valid) {
      LOG(ERROR) << "Receive unexpected response for get message count in " << dialog_id_ << " with filters "
                 << filters_ << ": " << to_string(result);
      return on_error(Status::Error(500, "Receive wrong response"));
    }

    vector<int32> counts;
    for (size_t i = 0; i < result.size(); i++) {
      auto filter = filters_[i];
      auto total_count = result[i]->count_;
      LOG(INFO) << "Receive " << total_count << " message count in " << dialog_id_ << " with filter " << filter;
      if (total_count < 0) {
        LOG(ERROR) << "Receive total message count = " << total_count << " in " << dialog_id_ << " with "
                   << message_topic_ << " and filter " << filter;
        total_count = 0;
      }
      if (message_topic_.is_empty()) {
        td_->messages_manager_->on_get_dialog_message_count(dialog_id_, filter, total_count);
      }
      counts.push_back(total_count);
    }
    promise_.set_value(std::move(counts));
  }

  void on_error(Status status) final {
    td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "GetSearchCountersQuery");
    promise_.set_error(std::move(status));
  }
};

class GetMessagePositionQuery final : public Td::ResultHandler {
  Promise<int32> promise_;
  DialogId dialog_id_;
  MessageId message_id_;
  MessageSearchFilter filter_;
  MessageTopic message_topic_;

 public:
  explicit GetMessagePositionQuery(Promise<int32> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, MessageId message_id, MessageSearchFilter filter, MessageTopic message_topic) {
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    CHECK(input_peer != nullptr);
    if (!message_topic.is_accessible(td_)) {
      return promise_.set_error(400, "Can't access the topic");
    }

    dialog_id_ = dialog_id;
    message_id_ = message_id;
    message_topic_ = message_topic;
    filter_ = filter;

    auto saved_input_peer = message_topic.get_saved_input_peer(td_);
    auto top_msg_id = message_topic.get_input_top_msg_id();
    if (filter == MessageSearchFilter::Empty && top_msg_id == 0) {
      if (saved_input_peer != nullptr) {
        if (!message_topic_.is_monoforum()) {
          input_peer = nullptr;
        }
        send_query(G()->net_query_creator().create(
            telegram_api::messages_getSavedHistory(0, std::move(input_peer), std::move(saved_input_peer),
                                                   message_id.get_server_message_id().get(), 0, -1, 1, 0, 0, 0)));
      } else {
        send_query(G()->net_query_creator().create(telegram_api::messages_getHistory(
            std::move(input_peer), message_id.get_server_message_id().get(), 0, -1, 1, 0, 0, 0)));
      }
    } else {
      int32 flags = 0;
      if (top_msg_id != 0) {
        flags |= telegram_api::messages_search::TOP_MSG_ID_MASK;
      }
      send_query(G()->net_query_creator().create(telegram_api::messages_search(
          flags, std::move(input_peer), string(), nullptr, std::move(saved_input_peer), Auto(), top_msg_id,
          get_input_messages_filter(filter), 0, std::numeric_limits<int32>::max(),
          message_id.get_server_message_id().get(), -1, 1, std::numeric_limits<int32>::max(), 0, 0)));
    }
  }

  void on_result(BufferSlice packet) final {
    static_assert(
        std::is_same<telegram_api::messages_getHistory::ReturnType, telegram_api::messages_search::ReturnType>::value);
    static_assert(std::is_same<telegram_api::messages_getSavedHistory::ReturnType,
                               telegram_api::messages_search::ReturnType>::value);
    auto result_ptr = fetch_result<telegram_api::messages_search>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto messages_ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for GetMessagePositionQuery: " << to_string(messages_ptr);
    switch (messages_ptr->get_id()) {
      case telegram_api::messages_messages::ID: {
        auto messages = telegram_api::move_object_as<telegram_api::messages_messages>(messages_ptr);
        if (messages->messages_.size() != 1 ||
            MessageId::get_message_id(messages->messages_[0], false) != message_id_) {
          return promise_.set_error(400, "Message not found by the filter");
        }
        return promise_.set_value(narrow_cast<int32>(messages->messages_.size()));
      }
      case telegram_api::messages_messagesSlice::ID: {
        auto messages = telegram_api::move_object_as<telegram_api::messages_messagesSlice>(messages_ptr);
        if (messages->messages_.size() != 1 ||
            MessageId::get_message_id(messages->messages_[0], false) != message_id_) {
          return promise_.set_error(400, "Message not found by the filter");
        }
        if (messages->offset_id_offset_ <= 0) {
          LOG(ERROR) << "Failed to receive position for " << message_id_ << " in " << message_topic_ << " in "
                     << dialog_id_ << " by " << filter_;
          return promise_.set_error(400, "Message position is unknown");
        }
        return promise_.set_value(std::move(messages->offset_id_offset_));
      }
      case telegram_api::messages_channelMessages::ID: {
        auto messages = telegram_api::move_object_as<telegram_api::messages_channelMessages>(messages_ptr);
        if (messages->messages_.size() != 1 ||
            MessageId::get_message_id(messages->messages_[0], false) != message_id_) {
          return promise_.set_error(400, "Message not found by the filter");
        }
        if (messages->offset_id_offset_ <= 0) {
          LOG(ERROR) << "Failed to receive position for " << message_id_ << " in " << dialog_id_ << " by " << filter_;
          return promise_.set_error(500, "Message position is unknown");
        }
        return promise_.set_value(std::move(messages->offset_id_offset_));
      }
      case telegram_api::messages_messagesNotModified::ID:
        LOG(ERROR) << "Server returned messagesNotModified in response to GetMessagePositionQuery";
        return promise_.set_error(500, "Receive invalid response");
      default:
        UNREACHABLE();
        break;
    }
  }

  void on_error(Status status) final {
    td_->messages_manager_->on_get_message_error(dialog_id_, message_id_, status, "GetMessagePositionQuery");
    promise_.set_error(std::move(status));
  }
};

class ReportMusicListenQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;

 public:
  explicit ReportMusicListenQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(telegram_api::object_ptr<telegram_api::inputDocument> input_document, int32 duration) {
    send_query(
        G()->net_query_creator().create(telegram_api::messages_reportMusicListen(std::move(input_document), duration)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_reportMusicListen>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    promise_.set_value(Unit());
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class ReportReadMetricsQuery final : public Td::ResultHandler {
 public:
  void send(DialogId dialog_id,
            vector<telegram_api::object_ptr<telegram_api::inputMessageReadMetric>> &&input_metrics) {
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    if (input_peer == nullptr) {
      return;
    }
    send_query(G()->net_query_creator().create(
        telegram_api::messages_reportReadMetrics(std::move(input_peer), std::move(input_metrics))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_reportReadMetrics>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }
  }

  void on_error(Status status) final {
  }
};

class GetOutboxReadDateQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::MessageReadDate>> promise_;
  DialogId dialog_id_;
  MessageId message_id_;

 public:
  explicit GetOutboxReadDateQuery(Promise<td_api::object_ptr<td_api::MessageReadDate>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, MessageId message_id) {
    dialog_id_ = dialog_id;
    message_id_ = message_id;
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    CHECK(input_peer != nullptr);
    send_query(G()->net_query_creator().create(
        telegram_api::messages_getOutboxReadDate(std::move(input_peer), message_id.get_server_message_id().get())));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_getOutboxReadDate>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    promise_.set_value(td_api::make_object<td_api::messageReadDateRead>(ptr->date_));
  }

  void on_error(Status status) final {
    if (status.message() == "USER_PRIVACY_RESTRICTED") {
      return promise_.set_value(td_api::make_object<td_api::messageReadDateUserPrivacyRestricted>());
    }
    if (status.message() == "YOUR_PRIVACY_RESTRICTED") {
      return promise_.set_value(td_api::make_object<td_api::messageReadDateMyPrivacyRestricted>());
    }
    if (status.message() == "MESSAGE_TOO_OLD") {
      return promise_.set_value(td_api::make_object<td_api::messageReadDateTooOld>());
    }

    td_->messages_manager_->on_get_message_error(dialog_id_, message_id_, status, "GetOutboxReadDateQuery");
    promise_.set_error(std::move(status));
  }
};

class GetMessageReadParticipantsQuery final : public Td::ResultHandler {
  Promise<MessageViewers> promise_;
  DialogId dialog_id_;
  MessageId message_id_;

 public:
  explicit GetMessageReadParticipantsQuery(Promise<MessageViewers> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, MessageId message_id) {
    dialog_id_ = dialog_id;
    message_id_ = message_id;
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    CHECK(input_peer != nullptr);
    send_query(G()->net_query_creator().create(telegram_api::messages_getMessageReadParticipants(
        std::move(input_peer), message_id.get_server_message_id().get())));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_getMessageReadParticipants>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    promise_.set_value(MessageViewers(result_ptr.move_as_ok()));
  }

  void on_error(Status status) final {
    td_->messages_manager_->on_get_message_error(dialog_id_, message_id_, status, "GetMessageReadParticipantsQuery");
    promise_.set_error(std::move(status));
  }
};

class GetMessagesViewsQuery final : public Td::ResultHandler {
  DialogId dialog_id_;
  vector<MessageId> message_ids_;

 public:
  void send(DialogId dialog_id, vector<MessageId> &&message_ids, bool increment_view_counter) {
    dialog_id_ = dialog_id;
    message_ids_ = std::move(message_ids);

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    if (input_peer == nullptr) {
      return on_error(Status::Error(400, "Can't access the chat"));
    }

    send_query(G()->net_query_creator().create(telegram_api::messages_getMessagesViews(
        std::move(input_peer), MessageId::get_server_message_ids(message_ids_), increment_view_counter)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_getMessagesViews>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto result = result_ptr.move_as_ok();
    auto interaction_infos = std::move(result->views_);
    if (message_ids_.size() != interaction_infos.size()) {
      return on_error(Status::Error(500, "Wrong number of message views returned"));
    }
    td_->user_manager_->on_get_users(std::move(result->users_), "GetMessagesViewsQuery");
    td_->chat_manager_->on_get_chats(std::move(result->chats_), "GetMessagesViewsQuery");
    for (size_t i = 0; i < message_ids_.size(); i++) {
      MessageFullId message_full_id{dialog_id_, message_ids_[i]};
      auto *info = interaction_infos[i].get();
      td_->messages_manager_->on_update_message_interaction_info(message_full_id, info->views_, info->forwards_, true,
                                                                 std::move(info->replies_));
    }
    td_->message_query_manager_->finish_get_message_views(dialog_id_, message_ids_);
  }

  void on_error(Status status) final {
    if (!td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "GetMessagesViewsQuery")) {
      LOG(ERROR) << "Receive error for GetMessagesViewsQuery: " << status;
    }
    td_->message_query_manager_->finish_get_message_views(dialog_id_, message_ids_);
  }
};

class GetMessagesReactionsQuery final : public Td::ResultHandler {
  DialogId dialog_id_;
  vector<MessageId> message_ids_;

 public:
  void send(DialogId dialog_id, vector<MessageId> &&message_ids) {
    dialog_id_ = dialog_id;
    message_ids_ = std::move(message_ids);

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id_, AccessRights::Read);
    CHECK(input_peer != nullptr);

    send_query(
        G()->net_query_creator().create(telegram_api::messages_getMessagesReactions(
                                            std::move(input_peer), MessageId::get_server_message_ids(message_ids_)),
                                        {{dialog_id_}}));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_getMessagesReactions>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for GetMessagesReactionsQuery: " << to_string(ptr);
    if (ptr->get_id() == telegram_api::updates::ID) {
      auto &updates = static_cast<telegram_api::updates *>(ptr.get())->updates_;
      FlatHashSet<MessageId, MessageIdHash> skipped_message_ids;
      for (auto message_id : message_ids_) {
        skipped_message_ids.insert(message_id);
      }
      for (const auto &update : updates) {
        if (update->get_id() == telegram_api::updateMessageReactions::ID) {
          auto update_message_reactions = static_cast<const telegram_api::updateMessageReactions *>(update.get());
          if (DialogId(update_message_reactions->peer_) == dialog_id_) {
            skipped_message_ids.erase(MessageId(ServerMessageId(update_message_reactions->msg_id_)));
          }
        }
      }
      for (auto message_id : skipped_message_ids) {
        td_->messages_manager_->update_message_reactions({dialog_id_, message_id}, nullptr);
      }
    }
    td_->updates_manager_->on_get_updates(std::move(ptr), Promise<Unit>());
    td_->message_query_manager_->try_reload_message_reactions(dialog_id_, true);
  }

  void on_error(Status status) final {
    td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "GetMessagesReactionsQuery");
    td_->message_query_manager_->try_reload_message_reactions(dialog_id_, true);
  }
};

class SummarizeTextQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::formattedText>> promise_;

 public:
  explicit SummarizeTextQuery(Promise<td_api::object_ptr<td_api::formattedText>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, MessageId message_id, const string &to_language_code, const string &tone) {
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    if (input_peer == nullptr) {
      return promise_.set_error(400, "Chat is not accessible");
    }
    send_query(G()->net_query_creator().create(telegram_api::messages_summarizeText(
        0, std::move(input_peer), message_id.get_server_message_id().get(), to_language_code, tone)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_summarizeText>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for SummarizeTextQuery: " << to_string(ptr);
    auto formatted_text =
        get_formatted_text(td_->user_manager_.get(), std::move(ptr), true, true, "SummarizeTextQuery");
    promise_.set_value(get_formatted_text_object(td_->user_manager_.get(), formatted_text, true, -1));
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class AppendToDoListQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  DialogId dialog_id_;
  MessageId message_id_;

 public:
  explicit AppendToDoListQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, MessageId message_id, const vector<ToDoItem> &items) {
    dialog_id_ = dialog_id;
    message_id_ = message_id;
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    CHECK(input_peer != nullptr);
    send_query(G()->net_query_creator().create(telegram_api::messages_appendTodoList(
        std::move(input_peer), message_id.get_server_message_id().get(),
        transform(items, [user_manager = td_->user_manager_.get()](const auto &item) {
          return item.get_input_todo_item(user_manager);
        }))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_appendTodoList>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for AppendToDoListQuery: " << to_string(ptr);
    td_->updates_manager_->on_get_updates(std::move(ptr), std::move(promise_));
  }

  void on_error(Status status) final {
    td_->messages_manager_->on_get_message_error(dialog_id_, message_id_, status, "AppendToDoListQuery");
    promise_.set_error(std::move(status));
  }
};

class ToggleToDoCompletedQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  DialogId dialog_id_;
  MessageId message_id_;

 public:
  explicit ToggleToDoCompletedQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, MessageId message_id, vector<int32> &&done_task_ids,
            vector<int32> &&not_done_task_ids) {
    dialog_id_ = dialog_id;
    message_id_ = message_id;
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    CHECK(input_peer != nullptr);
    send_query(G()->net_query_creator().create(
        telegram_api::messages_toggleTodoCompleted(std::move(input_peer), message_id.get_server_message_id().get(),
                                                   std::move(done_task_ids), std::move(not_done_task_ids))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_toggleTodoCompleted>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for ToggleToDoCompletedQuery: " << to_string(ptr);
    td_->updates_manager_->on_get_updates(std::move(ptr), std::move(promise_));
  }

  void on_error(Status status) final {
    td_->messages_manager_->on_get_message_error(dialog_id_, message_id_, status, "ToggleToDoCompletedQuery");
    promise_.set_error(std::move(status));
  }
};

class GetDiscussionMessageQuery final : public Td::ResultHandler {
  Promise<MessageThreadInfo> promise_;
  DialogId dialog_id_;
  MessageId message_id_;
  DialogId expected_dialog_id_;
  MessageId expected_message_id_;

 public:
  explicit GetDiscussionMessageQuery(Promise<MessageThreadInfo> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, MessageId message_id, DialogId expected_dialog_id, MessageId expected_message_id) {
    dialog_id_ = dialog_id;
    message_id_ = message_id;
    expected_dialog_id_ = expected_dialog_id;
    expected_message_id_ = expected_message_id;
    CHECK(expected_dialog_id_.is_valid());
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    if (input_peer == nullptr) {
      return on_error(Status::Error(400, "Can't access the chat"));
    }
    send_query(G()->net_query_creator().create(
        telegram_api::messages_getDiscussionMessage(std::move(input_peer), message_id.get_server_message_id().get())));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_getDiscussionMessage>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    td_->message_query_manager_->process_discussion_message(result_ptr.move_as_ok(), dialog_id_, message_id_,
                                                            expected_dialog_id_, expected_message_id_,
                                                            std::move(promise_));
  }

  void on_error(Status status) final {
    td_->messages_manager_->on_get_message_error(dialog_id_, message_id_, status, "GetDiscussionMessageQuery");
    promise_.set_error(std::move(status));
  }
};

class GetEmojiGameInfoQuery final : public Td::ResultHandler {
  Promise<telegram_api::object_ptr<telegram_api::messages_EmojiGameInfo>> promise_;

 public:
  explicit GetEmojiGameInfoQuery(Promise<telegram_api::object_ptr<telegram_api::messages_EmojiGameInfo>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send() {
    send_query(G()->net_query_creator().create(telegram_api::messages_getEmojiGameInfo()));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_getEmojiGameInfo>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for GetEmojiGameInfoQuery: " << to_string(ptr);
    promise_.set_value(std::move(ptr));
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class BlockFromRepliesQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;

 public:
  explicit BlockFromRepliesQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(MessageId message_id, bool need_delete_message, bool need_delete_all_messages, bool report_spam) {
    send_query(G()->net_query_creator().create(telegram_api::contacts_blockFromReplies(
        0, need_delete_message, need_delete_all_messages, report_spam, message_id.get_server_message_id().get())));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::contacts_blockFromReplies>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for BlockFromRepliesQuery: " << to_string(ptr);
    td_->updates_manager_->on_get_updates(std::move(ptr), std::move(promise_));
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class EditEphemeralMessageQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  DialogId dialog_id_;
  MessageContentUploadId upload_id_;

 public:
  explicit EditEphemeralMessageQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, UserId receiver_user_id, EphemeralMessageId ephemeral_message_id, bool force_edit_text,
            const FormattedText *text, bool disable_web_page_preview, MessageContentUploadId upload_id,
            InputMedia &&input_media, bool invert_media, const unique_ptr<ReplyMarkup> &reply_markup) {
    dialog_id_ = dialog_id;
    upload_id_ = upload_id;
    if (upload_id != MessageContentUploadId()) {
      td_->message_query_manager_->on_start_sending_message_content(upload_id_, input_media);
    }

    int32 flags = 0;
    auto input_peer = MessageQueryManager::get_ephemeral_message_input_peer(td_, dialog_id, AccessRights::Write);
    if (input_peer == nullptr) {
      return on_error(Status::Error(400, "Can't access the chat"));
    }
    auto r_input_user = td_->user_manager_->get_input_user(receiver_user_id);
    if (r_input_user.is_error()) {
      return on_error(Status::Error(400, "Can't access the user"));
    }
    auto input_reply_markup = get_input_reply_markup(td_, reply_markup);
    vector<telegram_api::object_ptr<telegram_api::MessageEntity>> entities;
    if (force_edit_text || (text != nullptr && !text->is_empty())) {
      flags |= telegram_api::ephemeral_editMessage::MESSAGE_MASK;

      entities = get_input_message_entities(td_->user_manager_.get(), text, "EditEphemeralMessageQuery");
    }
    send_query(G()->net_query_creator().create(telegram_api::ephemeral_editMessage(
        flags, invert_media, false, std::move(input_peer), r_input_user.move_as_ok(), ephemeral_message_id.get(),
        text == nullptr ? string() : text->text, std::move(input_media.media_), std::move(entities),
        std::move(input_reply_markup), std::move(input_media.rich_message_))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::ephemeral_editMessage>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for EditEphemeralMessageQuery: " << to_string(ptr);
    if (upload_id_ != MessageContentUploadId()) {
      promise_ = PromiseCreator::lambda([actor_id = G()->message_query_manager(), upload_id = upload_id_](Unit) {
        send_closure(actor_id, &MessageQueryManager::cancel_edit_ephemeral_message, upload_id, Status::OK());
      });
    }
    td_->updates_manager_->on_get_updates(std::move(ptr), std::move(promise_));
  }

  void on_error(Status status) final {
    LOG(INFO) << "Receive error for EditEphemeralMessageQuery: " << status;
    if (upload_id_ != MessageContentUploadId()) {
      td_->message_query_manager_->process_send_message_content_error(upload_id_, std::move(status));
    } else {
      promise_.set_error(MessageQueryManager::process_send_message_fail_error(
          std::move(status), dialog_id_, td_->auth_manager_->is_bot(), true, MessageContentType::None));
    }
  }
};

class EditCallbackQueryMessageQuery final : public Td::ResultHandler {
  MessageContentUploadId upload_id_;

 public:
  void send(int64 callback_query_id, bool anchor, bool noforwards, const FormattedText *text,
            bool disable_web_page_preview, MessageContentUploadId upload_id, InputMedia &&input_media,
            bool invert_media, const unique_ptr<ReplyMarkup> &reply_markup) {
    upload_id_ = upload_id;
    int32 flags = telegram_api::ephemeral_sendMessage::QUERY_ID_MASK;
    auto entities = get_input_message_entities(td_->user_manager_.get(), text, "EditCallbackQueryMessageQuery");
    auto input_reply_markup = get_input_reply_markup(td_, reply_markup);
    td_->message_query_manager_->on_start_sending_message_content(upload_id_, input_media);
    send_query(G()->net_query_creator().create(telegram_api::ephemeral_sendMessage(
        flags, invert_media, false, anchor, noforwards, nullptr,
        telegram_api::make_object<telegram_api::inputUserEmpty>(), callback_query_id,
        text == nullptr ? string() : text->text, std::move(entities), std::move(input_media.media_),
        std::move(input_reply_markup), std::move(input_media.rich_message_), Random::secure_int64(), nullptr)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::ephemeral_sendMessage>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for EditCallbackQueryMessageQuery: " << to_string(ptr);
    DialogId dialog_id;
    EphemeralMessageId ephemeral_message_id;
    auto sent_messages = UpdatesManager::get_new_ephemeral_messages(ptr.get());
    if (sent_messages.size() != 1u || sent_messages[0]->peer_id_ == nullptr) {
      LOG(ERROR) << "Receive wrong result for EditCallbackQueryMessageQuery: " << oneline(to_string(ptr));
    } else {
      dialog_id = DialogId(sent_messages[0]->peer_id_);
      ephemeral_message_id = EphemeralMessageId(sent_messages[0]->id_);
    }
    auto promise = PromiseCreator::lambda(
        [actor_id = G()->message_query_manager(), upload_id = upload_id_, dialog_id, ephemeral_message_id](Unit) {
          send_closure(actor_id, &MessageQueryManager::on_edit_callback_query_message, upload_id, dialog_id,
                       ephemeral_message_id);
        });
    td_->updates_manager_->on_get_updates(std::move(ptr), std::move(promise));
  }

  void on_error(Status status) final {
    LOG(INFO) << "Receive error for EditCallbackQueryMessageQuery: " << status;
    td_->message_query_manager_->process_send_message_content_error(upload_id_, std::move(status));
  }
};

class DeletePhoneCallHistoryQuery final : public Td::ResultHandler {
  Promise<AffectedHistory> promise_;

 public:
  explicit DeletePhoneCallHistoryQuery(Promise<AffectedHistory> &&promise) : promise_(std::move(promise)) {
  }

  void send(bool revoke) {
    send_query(G()->net_query_creator().create(telegram_api::messages_deletePhoneCallHistory(0, revoke)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_deletePhoneCallHistory>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto affected_messages = result_ptr.move_as_ok();
    auto message_ids = std::move(affected_messages->messages_);
    AffectedHistory affected_history(std::move(affected_messages));
    if (message_ids.empty() || affected_history.pts_count_ <= 0) {
      return promise_.set_value(std::move(affected_history));
    }

    // the messages must be deleted only after all previous updates are processed
    auto pts = affected_history.pts_;
    auto pts_count = affected_history.pts_count_;
    affected_history.pts_count_ = 0;
    td_->updates_manager_->add_pending_pts_update(
        telegram_api::make_object<telegram_api::updateDeleteMessages>(std::move(message_ids), pts, pts_count), pts,
        pts_count, Time::now(),
        PromiseCreator::lambda([affected_history, promise = std::move(promise_)](Result<Unit> &&result) mutable {
          if (result.is_error()) {
            return promise.set_error(result.move_as_error());
          }
          promise.set_value(std::move(affected_history));
        }),
        "DeletePhoneCallHistoryQuery");
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class DeleteParticipantHistoryQuery final : public Td::ResultHandler {
  Promise<AffectedHistory> promise_;
  ChannelId channel_id_;
  DialogId sender_dialog_id_;

 public:
  explicit DeleteParticipantHistoryQuery(Promise<AffectedHistory> &&promise) : promise_(std::move(promise)) {
  }

  void send(ChannelId channel_id, DialogId sender_dialog_id) {
    channel_id_ = channel_id;
    sender_dialog_id_ = sender_dialog_id;

    auto input_channel = td_->chat_manager_->get_input_channel(channel_id);
    if (input_channel == nullptr) {
      return promise_.set_error(400, "Chat is not accessible");
    }
    auto input_peer = td_->dialog_manager_->get_input_peer(sender_dialog_id, AccessRights::Know);
    if (input_peer == nullptr) {
      return promise_.set_error(400, "Message sender is not accessible");
    }

    send_query(G()->net_query_creator().create(
        telegram_api::channels_deleteParticipantHistory(std::move(input_channel), std::move(input_peer))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::channels_deleteParticipantHistory>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    promise_.set_value(AffectedHistory(result_ptr.move_as_ok()));
  }

  void on_error(Status status) final {
    if (sender_dialog_id_.get_type() != DialogType::Channel) {
      td_->chat_manager_->on_get_channel_error(channel_id_, status, "DeleteParticipantHistoryQuery");
    }
    promise_.set_error(std::move(status));
  }
};

class DeleteHistoryQuery final : public Td::ResultHandler {
  Promise<AffectedHistory> promise_;
  DialogId dialog_id_;

 public:
  explicit DeleteHistoryQuery(Promise<AffectedHistory> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, MessageId max_message_id, bool remove_from_dialog_list, bool revoke) {
    dialog_id_ = dialog_id;

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id_, AccessRights::Read);
    if (input_peer == nullptr) {
      return promise_.set_error(400, "Chat is not accessible");
    }

    send_query(G()->net_query_creator().create(
        telegram_api::messages_deleteHistory(0, !remove_from_dialog_list, revoke, std::move(input_peer),
                                             max_message_id.get_server_message_id().get(), 0, 0)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_deleteHistory>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    promise_.set_value(AffectedHistory(result_ptr.move_as_ok()));
  }

  void on_error(Status status) final {
    td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "DeleteHistoryQuery");
    promise_.set_error(std::move(status));
  }
};

class DeleteChannelHistoryQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  ChannelId channel_id_;

 public:
  explicit DeleteChannelHistoryQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(ChannelId channel_id, MessageId max_message_id, bool revoke) {
    channel_id_ = channel_id;
    auto input_channel = td_->chat_manager_->get_input_channel(channel_id);
    if (input_channel == nullptr) {
      return on_error(Status::Error(400, "Can't access the chat"));
    }

    send_query(G()->net_query_creator().create(telegram_api::channels_deleteHistory(
        0, revoke, std::move(input_channel), max_message_id.get_server_message_id().get())));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::channels_deleteHistory>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for DeleteChannelHistoryQuery: " << to_string(ptr);
    td_->updates_manager_->on_get_updates(std::move(ptr), std::move(promise_));
  }

  void on_error(Status status) final {
    if (!td_->chat_manager_->on_get_channel_error(channel_id_, status, "DeleteChannelHistoryQuery")) {
      LOG(ERROR) << "Receive error for DeleteChannelHistoryQuery: " << status;
    }
    promise_.set_error(std::move(status));
  }
};

class DeleteMessagesByDateQuery final : public Td::ResultHandler {
  Promise<AffectedHistory> promise_;
  DialogId dialog_id_;

 public:
  explicit DeleteMessagesByDateQuery(Promise<AffectedHistory> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, int32 min_date, int32 max_date, bool revoke) {
    dialog_id_ = dialog_id;

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id_, AccessRights::Read);
    if (input_peer == nullptr) {
      return promise_.set_error(400, "Chat is not accessible");
    }

    int32 flags =
        telegram_api::messages_deleteHistory::MIN_DATE_MASK | telegram_api::messages_deleteHistory::MAX_DATE_MASK;
    bool just_clear = true;
    send_query(G()->net_query_creator().create(
        telegram_api::messages_deleteHistory(flags, just_clear, revoke, std::move(input_peer), 0, min_date, max_date)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_deleteHistory>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    promise_.set_value(AffectedHistory(result_ptr.move_as_ok()));
  }

  void on_error(Status status) final {
    td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "DeleteMessagesByDateQuery");
    promise_.set_error(std::move(status));
  }
};

class DeleteMessagesQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  DialogId dialog_id_;
  vector<int32> server_message_ids_;

 public:
  explicit DeleteMessagesQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, vector<int32> &&server_message_ids, bool revoke) {
    dialog_id_ = dialog_id;
    server_message_ids_ = server_message_ids;

    send_query(G()->net_query_creator().create(
        telegram_api::messages_deleteMessages(0, revoke, std::move(server_message_ids))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_deleteMessages>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto affected_messages = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for DeleteMessagesQuery: " << to_string(affected_messages);
    td_->updates_manager_->add_pending_pts_update(make_tl_object<dummyUpdate>(), affected_messages->pts_,
                                                  affected_messages->pts_count_, Time::now(), std::move(promise_),
                                                  "delete messages query");
  }

  void on_error(Status status) final {
    if (!G()->is_expected_error(status)) {
      // MESSAGE_DELETE_FORBIDDEN can be returned in group chats when administrator rights were removed
      // MESSAGE_DELETE_FORBIDDEN can be returned in private chats for bots when revoke time limit exceeded
      if (status.message() != "MESSAGE_DELETE_FORBIDDEN" ||
          (dialog_id_.get_type() == DialogType::User && !td_->auth_manager_->is_bot())) {
        LOG(ERROR) << "Receive error for delete messages: " << status;
      }
    }
    td_->messages_manager_->on_failed_message_deletion(dialog_id_, server_message_ids_);
    promise_.set_error(std::move(status));
  }
};

class DeleteChannelMessagesQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  ChannelId channel_id_;
  vector<int32> server_message_ids_;

 public:
  explicit DeleteChannelMessagesQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(ChannelId channel_id, vector<int32> &&server_message_ids) {
    channel_id_ = channel_id;
    server_message_ids_ = server_message_ids;

    auto input_channel = td_->chat_manager_->get_input_channel(channel_id);
    if (input_channel == nullptr) {
      return on_error(Status::Error(400, "Can't access the chat"));
    }
    send_query(G()->net_query_creator().create(
        telegram_api::channels_deleteMessages(std::move(input_channel), std::move(server_message_ids))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::channels_deleteMessages>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto affected_messages = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for DeleteChannelMessagesQuery: " << to_string(affected_messages);
    td_->messages_manager_->add_pending_channel_update(DialogId(channel_id_), make_tl_object<dummyUpdate>(),
                                                       affected_messages->pts_, affected_messages->pts_count_,
                                                       std::move(promise_), "DeleteChannelMessagesQuery");
  }

  void on_error(Status status) final {
    if (!td_->chat_manager_->on_get_channel_error(channel_id_, status, "DeleteChannelMessagesQuery")) {
      if (status.message() != "MESSAGE_DELETE_FORBIDDEN") {
        LOG(ERROR) << "Receive error for delete channel messages: " << status;
      }
    }
    td_->messages_manager_->on_failed_message_deletion(DialogId(channel_id_), server_message_ids_);
    promise_.set_error(std::move(status));
  }
};

class DeleteScheduledMessagesQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  DialogId dialog_id_;
  vector<MessageId> message_ids_;

 public:
  explicit DeleteScheduledMessagesQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, vector<MessageId> &&message_ids) {
    dialog_id_ = dialog_id;
    message_ids_ = std::move(message_ids);

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    if (input_peer == nullptr) {
      return on_error(Status::Error(400, "Can't access the chat"));
    }
    send_query(G()->net_query_creator().create(telegram_api::messages_deleteScheduledMessages(
        std::move(input_peer), MessageId::get_scheduled_server_message_ids(message_ids_))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_deleteScheduledMessages>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for DeleteScheduledMessagesQuery: " << to_string(ptr);
    td_->updates_manager_->on_get_updates(std::move(ptr), std::move(promise_));
  }

  void on_error(Status status) final {
    if (!td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "DeleteScheduledMessagesQuery")) {
      LOG(ERROR) << "Receive error for delete scheduled messages: " << status;
    }
    td_->messages_manager_->on_failed_scheduled_message_deletion(dialog_id_, message_ids_);
    promise_.set_error(std::move(status));
  }
};

class DeleteEphemeralMessageQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  DialogId dialog_id_;
  EphemeralMessageId ephemeral_message_id_;

 public:
  explicit DeleteEphemeralMessageQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, DialogId receiver_dialog_id, EphemeralMessageId ephemeral_message_id) {
    dialog_id_ = dialog_id;
    ephemeral_message_id_ = ephemeral_message_id;

    auto input_peer = MessageQueryManager::get_ephemeral_message_input_peer(td_, dialog_id, AccessRights::Read);
    if (input_peer == nullptr || receiver_dialog_id.get_type() != DialogType::User) {
      return on_error(Status::Error(400, "Can't access the chat"));
    }
    auto r_input_user = td_->user_manager_->get_input_user(receiver_dialog_id.get_user_id());
    if (r_input_user.is_error()) {
      return on_error(Status::Error(400, "Can't access the user"));
    }
    send_query(G()->net_query_creator().create(telegram_api::ephemeral_deleteMessage(
        0, std::move(input_peer), r_input_user.move_as_ok(), ephemeral_message_id.get())));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::ephemeral_deleteMessage>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }
    promise_.set_value(Unit());
  }

  void on_error(Status status) final {
    if (!td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "DeleteEphemeralMessageQuery")) {
      LOG(INFO) << "Receive error for delete ephemeral messages: " << status;
    }
    td_->messages_manager_->on_failed_ephemeral_message_deletion(dialog_id_, ephemeral_message_id_);
    promise_.set_error(std::move(status));
  }
};

class DeleteTopicHistoryQuery final : public Td::ResultHandler {
  Promise<AffectedHistory> promise_;
  DialogId dialog_id_;
  ForumTopicId forum_topic_id_;

 public:
  explicit DeleteTopicHistoryQuery(Promise<AffectedHistory> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, ForumTopicId forum_topic_id) {
    dialog_id_ = dialog_id;
    forum_topic_id_ = forum_topic_id;

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Write);
    if (input_peer == nullptr) {
      return on_error(Status::Error(400, "Can't access the chat"));
    }

    send_query(G()->net_query_creator().create(
        telegram_api::messages_deleteTopicHistory(std::move(input_peer), forum_topic_id.get())));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_deleteTopicHistory>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    promise_.set_value(AffectedHistory(result_ptr.move_as_ok()));
  }

  void on_error(Status status) final {
    td_->forum_topic_manager_->on_get_forum_topic_error(dialog_id_, forum_topic_id_, status, "DeleteTopicHistoryQuery");
    promise_.set_error(std::move(status));
  }
};

class DeleteParticipantReactionsQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  DialogId dialog_id_;
  DialogId sender_dialog_id_;

 public:
  explicit DeleteParticipantReactionsQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, DialogId sender_dialog_id) {
    dialog_id_ = dialog_id;
    sender_dialog_id_ = sender_dialog_id;

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Write);
    CHECK(input_peer != nullptr);
    auto sender_input_peer = td_->dialog_manager_->get_input_peer(sender_dialog_id, AccessRights::Know);
    CHECK(sender_input_peer != nullptr);

    send_query(G()->net_query_creator().create(
        telegram_api::messages_deleteParticipantReactions(std::move(input_peer), std::move(sender_input_peer))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_deleteParticipantReactions>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    promise_.set_value(Unit());
  }

  void on_error(Status status) final {
    if (sender_dialog_id_.get_type() != DialogType::Channel) {
      td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "DeleteParticipantReactionsQuery");
    }
    promise_.set_error(std::move(status));
  }
};

class DeleteParticipantReactionQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  DialogId dialog_id_;
  DialogId sender_dialog_id_;

 public:
  explicit DeleteParticipantReactionQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, MessageId message_id, DialogId sender_dialog_id) {
    dialog_id_ = dialog_id;
    sender_dialog_id_ = sender_dialog_id;

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Write);
    CHECK(input_peer != nullptr);
    auto sender_input_peer = td_->dialog_manager_->get_input_peer(sender_dialog_id, AccessRights::Know);
    CHECK(sender_input_peer != nullptr);

    send_query(G()->net_query_creator().create(telegram_api::messages_deleteParticipantReaction(
        std::move(input_peer), message_id.get_server_message_id().get(), std::move(sender_input_peer))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_deleteParticipantReaction>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for DeleteParticipantReactionQuery: " << to_string(ptr);
    td_->updates_manager_->on_get_updates(std::move(ptr), std::move(promise_));
  }

  void on_error(Status status) final {
    if (sender_dialog_id_.get_type() != DialogType::Channel) {
      td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "DeleteParticipantReactionQuery");
    }
    if (status.message() == "MESSAGE_NOT_MODIFIED") {
      return promise_.set_value(Unit());
    }
    promise_.set_error(std::move(status));
  }
};

class GetPersonalChannelHistoryQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::messages>> promise_;

 public:
  explicit GetPersonalChannelHistoryQuery(Promise<td_api::object_ptr<td_api::messages>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(telegram_api::object_ptr<telegram_api::InputUser> &&input_user, int32 limit) {
    send_query(G()->net_query_creator().create(telegram_api::messages_getPersonalChannelHistory(
        std::move(input_user), limit, std::numeric_limits<int32>::max(), 0, 0)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_getPersonalChannelHistory>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto messages_info = get_messages_info(td_, DialogId(), result_ptr.move_as_ok(), "GetPersonalChannelHistoryQuery");
    auto message_objects = transform(std::move(messages_info.messages), [this](auto &&message) {
      return td_->messages_manager_->get_guest_message_object(std::move(message), false);
    });
    promise_.set_value(
        MessagesManager::get_messages_object(messages_info.total_count, std::move(message_objects), true));
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class ReadMentionsQuery final : public Td::ResultHandler {
  Promise<AffectedHistory> promise_;
  DialogId dialog_id_;
  ForumTopicId forum_topic_id_;

 public:
  explicit ReadMentionsQuery(Promise<AffectedHistory> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, ForumTopicId forum_topic_id) {
    dialog_id_ = dialog_id;
    forum_topic_id_ = forum_topic_id;

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id_, AccessRights::Read);
    if (input_peer == nullptr) {
      return promise_.set_error(400, "Chat is not accessible");
    }

    int32 flags = 0;
    if (forum_topic_id.is_valid()) {
      flags |= telegram_api::messages_readMentions::TOP_MSG_ID_MASK;
    }
    send_query(G()->net_query_creator().create(
        telegram_api::messages_readMentions(flags, std::move(input_peer), forum_topic_id.get()), {{dialog_id}}));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_readMentions>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    promise_.set_value(AffectedHistory(result_ptr.move_as_ok()));
  }

  void on_error(Status status) final {
    td_->forum_topic_manager_->on_get_forum_topic_error(dialog_id_, forum_topic_id_, status, "ReadMentionsQuery");
    promise_.set_error(std::move(status));
  }
};

class ReadReactionsQuery final : public Td::ResultHandler {
  Promise<AffectedHistory> promise_;
  DialogId dialog_id_;
  ForumTopicId forum_topic_id_;

 public:
  explicit ReadReactionsQuery(Promise<AffectedHistory> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, ForumTopicId forum_topic_id, SavedMessagesTopicId saved_messages_topic_id) {
    dialog_id_ = dialog_id;
    forum_topic_id_ = forum_topic_id;

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id_, AccessRights::Read);
    if (input_peer == nullptr) {
      return promise_.set_error(400, "Chat is not accessible");
    }

    int32 flags = 0;
    if (forum_topic_id.is_valid()) {
      flags |= telegram_api::messages_readReactions::TOP_MSG_ID_MASK;
    }
    telegram_api::object_ptr<telegram_api::InputPeer> saved_input_peer;
    if (saved_messages_topic_id.is_valid()) {
      if (!saved_messages_topic_id.have_input_peer(td_)) {
        return on_error(Status::Error(400, "Can't access the topic"));
      }
      saved_input_peer = saved_messages_topic_id.get_input_peer(td_);
      CHECK(saved_input_peer != nullptr);
    }
    send_query(G()->net_query_creator().create(
        telegram_api::messages_readReactions(flags, std::move(input_peer), forum_topic_id.get(),
                                             std::move(saved_input_peer)),
        {{dialog_id}}));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_readReactions>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    promise_.set_value(AffectedHistory(result_ptr.move_as_ok()));
  }

  void on_error(Status status) final {
    td_->forum_topic_manager_->on_get_forum_topic_error(dialog_id_, forum_topic_id_, status, "ReadReactionsQuery");
    promise_.set_error(std::move(status));
  }
};

class ReadPollVotesQuery final : public Td::ResultHandler {
  Promise<AffectedHistory> promise_;
  DialogId dialog_id_;
  ForumTopicId forum_topic_id_;

 public:
  explicit ReadPollVotesQuery(Promise<AffectedHistory> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, ForumTopicId forum_topic_id) {
    dialog_id_ = dialog_id;
    forum_topic_id_ = forum_topic_id;

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id_, AccessRights::Read);
    if (input_peer == nullptr) {
      return promise_.set_error(400, "Chat is not accessible");
    }

    int32 flags = 0;
    if (forum_topic_id.is_valid()) {
      flags |= telegram_api::messages_readPollVotes::TOP_MSG_ID_MASK;
    }
    send_query(G()->net_query_creator().create(
        telegram_api::messages_readPollVotes(flags, std::move(input_peer), forum_topic_id.get()), {{dialog_id}}));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_readPollVotes>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    promise_.set_value(AffectedHistory(result_ptr.move_as_ok()));
  }

  void on_error(Status status) final {
    td_->forum_topic_manager_->on_get_forum_topic_error(dialog_id_, forum_topic_id_, status, "ReadPollVotesQuery");
    promise_.set_error(std::move(status));
  }
};

class ReadMessagesContentsQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;

 public:
  explicit ReadMessagesContentsQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(vector<MessageId> &&message_ids) {
    send_query(G()->net_query_creator().create(
        telegram_api::messages_readMessageContents(MessageId::get_server_message_ids(message_ids))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_readMessageContents>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto affected_messages = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for ReadMessagesContentsQuery: " << to_string(affected_messages);

    if (affected_messages->pts_count_ > 0) {
      td_->updates_manager_->add_pending_pts_update(make_tl_object<dummyUpdate>(), affected_messages->pts_,
                                                    affected_messages->pts_count_, Time::now(), Promise<Unit>(),
                                                    "read messages content query");
    }

    promise_.set_value(Unit());
  }

  void on_error(Status status) final {
    if (!G()->is_expected_error(status)) {
      LOG(ERROR) << "Receive error for read message contents: " << status;
    }
    promise_.set_error(std::move(status));
  }
};

class ReadChannelMessagesContentsQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  ChannelId channel_id_;

 public:
  explicit ReadChannelMessagesContentsQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(ChannelId channel_id, vector<MessageId> &&message_ids) {
    channel_id_ = channel_id;

    auto input_channel = td_->chat_manager_->get_input_channel(channel_id);
    if (input_channel == nullptr) {
      LOG(ERROR) << "Have no input channel for " << channel_id;
      return on_error(Status::Error(400, "Can't access the chat"));
    }

    send_query(
        G()->net_query_creator().create(telegram_api::channels_readMessageContents(
                                            std::move(input_channel), MessageId::get_server_message_ids(message_ids)),
                                        {{channel_id_}}));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::channels_readMessageContents>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    bool result = result_ptr.ok();
    LOG_IF(ERROR, !result) << "Read channel messages contents failed";

    promise_.set_value(Unit());
  }

  void on_error(Status status) final {
    if (!td_->chat_manager_->on_get_channel_error(channel_id_, status, "ReadChannelMessagesContentsQuery")) {
      LOG(ERROR) << "Receive error for read messages contents in " << channel_id_ << ": " << status;
    }
    promise_.set_error(std::move(status));
  }
};

class UnpinAllMessagesQuery final : public Td::ResultHandler {
  Promise<AffectedHistory> promise_;
  DialogId dialog_id_;
  ForumTopicId forum_topic_id_;

 public:
  explicit UnpinAllMessagesQuery(Promise<AffectedHistory> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, ForumTopicId forum_topic_id, SavedMessagesTopicId saved_messages_topic_id) {
    dialog_id_ = dialog_id;
    forum_topic_id_ = forum_topic_id;

    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id_, AccessRights::Write);
    if (input_peer == nullptr) {
      LOG(INFO) << "Can't unpin all messages in " << dialog_id_;
      return on_error(Status::Error(400, "Can't unpin all messages"));
    }

    int32 flags = 0;
    if (forum_topic_id.is_valid()) {
      flags |= telegram_api::messages_unpinAllMessages::TOP_MSG_ID_MASK;
    }
    telegram_api::object_ptr<telegram_api::InputPeer> saved_input_peer;
    if (saved_messages_topic_id.is_valid()) {
      if (!saved_messages_topic_id.have_input_peer(td_)) {
        return on_error(Status::Error(400, "Can't access the topic"));
      }
      saved_input_peer = saved_messages_topic_id.get_input_peer(td_);
      CHECK(saved_input_peer != nullptr);
    }
    send_query(G()->net_query_creator().create(telegram_api::messages_unpinAllMessages(
        flags, std::move(input_peer), forum_topic_id.get(), std::move(saved_input_peer))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_unpinAllMessages>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    promise_.set_value(AffectedHistory(result_ptr.move_as_ok()));
  }

  void on_error(Status status) final {
    td_->forum_topic_manager_->on_get_forum_topic_error(dialog_id_, forum_topic_id_, status, "UnpinAllMessagesQuery");
    promise_.set_error(std::move(status));
  }
};

class SetChatStyleQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;
  DialogId dialog_id_;
  unique_ptr<AiComposeStyle> ai_compose_style_;

 public:
  explicit SetChatStyleQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id, unique_ptr<AiComposeStyle> &&ai_compose_style) {
    dialog_id_ = dialog_id;
    ai_compose_style_ = std::move(ai_compose_style);
    auto input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
    if (input_peer == nullptr) {
      return on_error(Status::Error(400, "Can't access the chat"));
    }
    telegram_api::object_ptr<telegram_api::inputAiComposeStyle> input_style;
    if (ai_compose_style_ != nullptr) {
      input_style = ai_compose_style_->get_input_ai_compose_style();
    }
    send_query(G()->net_query_creator().create(
        telegram_api::aicompose_setChatStyle(0, std::move(input_peer), std::move(input_style))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::aicompose_setChatStyle>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    bool result = result_ptr.ok();
    LOG(INFO) << "Receive result for SetChatStyleQuery: " << result;
    td_->messages_manager_->on_update_dialog_ai_compose_style(dialog_id_, std::move(ai_compose_style_));
    promise_.set_value(Unit());
  }

  void on_error(Status status) final {
    td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "SetChatStyleQuery");
    promise_.set_error(std::move(status));
  }
};

class MessageQueryManager::UploadCoverCallback final : public FileManager::UploadCallback {
 public:
  void on_upload_ok(FileUploadId file_upload_id, telegram_api::object_ptr<telegram_api::InputFile> input_file) final {
    send_closure_later(G()->message_query_manager(), &MessageQueryManager::on_upload_cover, file_upload_id,
                       std::move(input_file));
  }

  void on_upload_error(FileUploadId file_upload_id, Status error) final {
    send_closure_later(G()->message_query_manager(), &MessageQueryManager::on_upload_cover_error, file_upload_id,
                       std::move(error));
  }
};

class MessageQueryManager::UploadMediaCallback final : public FileManager::UploadCallback {
 public:
  void on_upload_ok(FileUploadId file_upload_id, telegram_api::object_ptr<telegram_api::InputFile> input_file) final {
    send_closure_later(G()->message_query_manager(), &MessageQueryManager::on_upload_media, file_upload_id,
                       std::move(input_file), nullptr);
  }

  void on_upload_encrypted_ok(FileUploadId file_upload_id,
                              telegram_api::object_ptr<telegram_api::InputEncryptedFile> input_file) final {
    send_closure_later(G()->message_query_manager(), &MessageQueryManager::on_upload_media, file_upload_id, nullptr,
                       std::move(input_file));
  }

  void on_upload_error(FileUploadId file_upload_id, Status error) final {
    send_closure_later(G()->message_query_manager(), &MessageQueryManager::on_upload_media_error, file_upload_id,
                       std::move(error));
  }
};

class MessageQueryManager::UploadThumbnailCallback final : public FileManager::UploadCallback {
 public:
  void on_upload_ok(FileUploadId file_upload_id, telegram_api::object_ptr<telegram_api::InputFile> input_file) final {
    send_closure_later(G()->message_query_manager(), &MessageQueryManager::on_upload_thumbnail, file_upload_id,
                       std::move(input_file));
  }

  void on_upload_error(FileUploadId file_upload_id, Status error) final {
    send_closure_later(G()->message_query_manager(), &MessageQueryManager::on_upload_thumbnail, file_upload_id,
                       nullptr);
  }
};

class MessageQueryManager::UploadEphemeralMessageContentCallback final
    : public MessageQueryManager::UploadMessageContentCallback {
  MessageQueryManager *manager_;

 public:
  explicit UploadEphemeralMessageContentCallback(MessageQueryManager *message_query_manager)
      : manager_(message_query_manager) {
  }

  void on_message_content_uploaded(MessageContentUploadId upload_id, InputMedia &&input_media) final {
    auto &query = manager_->edit_ephemeral_message_queries_[upload_id];
    CHECK(!input_media.is_empty() || (query.is_send_ && query.content_->get_type() == MessageContentType::Text));
    if (query.is_send_) {
      const FormattedText *text = get_message_content_text(query.content_.get());
      manager_->td_->create_handler<EditCallbackQueryMessageQuery>()->send(
          query.callback_query_id_, query.anchor_, query.noforwards_, text, query.disable_web_page_preview_, upload_id,
          std::move(input_media), query.invert_media_, query.reply_markup_);
    } else {
      const FormattedText *caption = get_message_content_caption(query.content_.get());
      manager_->td_->create_handler<EditEphemeralMessageQuery>(Promise<Unit>())
          ->send(query.dialog_id_, query.receiver_user_id_, query.ephemeral_message_id_, true, caption, false,
                 upload_id, std::move(input_media), query.invert_media_, query.reply_markup_);
    }
  }

  void on_message_content_force_uploaded(MessageContentUploadId upload_id, Status status) final {
    UNREACHABLE();
  }

  void on_uploaded_message_content_updated(MessageContentUploadId upload_id, unique_ptr<MessageContent> &&content,
                                           bool need_merge_files, bool is_content_changed, bool need_update) final {
    auto &query = manager_->edit_ephemeral_message_queries_[upload_id];
    merge_and_compare_message_contents(manager_->td_, query.content_.get(), content.get(), true, query.dialog_id_,
                                       need_merge_files, vector<FileUploadId>(), MessageSelfDestructType(), 0.0,
                                       nullptr, is_content_changed, need_update);
    query.content_ = std::move(content);
  }

  void on_failed_to_upload_message_content(MessageContentUploadId upload_id, Status error) final {
    manager_->cancel_edit_ephemeral_message(upload_id, std::move(error));
  }

  void on_failed_to_upload_message_content_thumbnail(MessageContentUploadId upload_id, int32 media_pos) final {
    auto &query = manager_->edit_ephemeral_message_queries_[upload_id];
    delete_message_content_thumbnail(manager_->td_, query.content_.get(), media_pos);
  }
};

MessageQueryManager::MessageQueryManager(Td *td, ActorShared<> parent) : td_(td), parent_(std::move(parent)) {
  upload_cover_callback_ = std::make_shared<UploadCoverCallback>();
  upload_media_callback_ = std::make_shared<UploadMediaCallback>();
  upload_thumbnail_callback_ = std::make_shared<UploadThumbnailCallback>();

  upload_ephemeral_message_content_callback_ = std::make_shared<UploadEphemeralMessageContentCallback>(this);

  send_message_view_metrics_timeout_.set_callback(on_send_message_view_metrics_timeout_callback);
  send_message_view_metrics_timeout_.set_callback_data(static_cast<void *>(this));
}

MessageQueryManager::~MessageQueryManager() {
  Scheduler::instance()->destroy_on_scheduler(G()->get_gc_scheduler_id(), rich_message_full_id_to_file_source_id_);
}

void MessageQueryManager::start_up() {
  init();
}

void MessageQueryManager::init() {
  if (!td_->auth_manager_->is_bot()) {
    load_calls_db_state();
  }
}

void MessageQueryManager::tear_down() {
  parent_.reset();
}

void MessageQueryManager::run_affected_history_query_until_complete(DialogId dialog_id, AffectedHistoryQuery query,
                                                                    bool get_affected_messages,
                                                                    Promise<Unit> &&promise) {
  CHECK(!G()->close_flag());
  auto query_promise = PromiseCreator::lambda([actor_id = actor_id(this), dialog_id, query, get_affected_messages,
                                               promise = std::move(promise)](Result<AffectedHistory> &&result) mutable {
    if (result.is_error()) {
      return promise.set_error(result.move_as_error());
    }

    send_closure(actor_id, &MessageQueryManager::on_get_affected_history, dialog_id, query, get_affected_messages,
                 result.move_as_ok(), std::move(promise));
  });
  query(dialog_id, std::move(query_promise));
}

void MessageQueryManager::on_get_affected_history(DialogId dialog_id, AffectedHistoryQuery query,
                                                  bool get_affected_messages, AffectedHistory affected_history,
                                                  Promise<Unit> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());
  LOG(INFO) << "Receive " << (affected_history.is_final_ ? "final " : "partial ")
            << "affected history with PTS = " << affected_history.pts_
            << " and pts_count = " << affected_history.pts_count_;

  if (affected_history.pts_count_ > 0) {
    if (get_affected_messages) {
      affected_history.pts_count_ = 0;
    }
    auto update_promise = affected_history.is_final_ ? std::move(promise) : Promise<Unit>();
    if (dialog_id.get_type() == DialogType::Channel) {
      td_->messages_manager_->add_pending_channel_update(dialog_id, telegram_api::make_object<dummyUpdate>(),
                                                         affected_history.pts_, affected_history.pts_count_,
                                                         std::move(update_promise), "on_get_affected_history");
    } else {
      td_->updates_manager_->add_pending_pts_update(
          telegram_api::make_object<dummyUpdate>(), affected_history.pts_, affected_history.pts_count_,
          Time::now() - (get_affected_messages ? 10.0 : 0.0), std::move(update_promise), "on_get_affected_history");
    }
  } else if (affected_history.is_final_) {
    promise.set_value(Unit());
  }

  if (!affected_history.is_final_) {
    run_affected_history_query_until_complete(dialog_id, std::move(query), get_affected_messages, std::move(promise));
  }
}

void MessageQueryManager::get_full_rich_message(MessageFullId message_full_id,
                                                Promise<td_api::object_ptr<td_api::richMessage>> &&promise) {
  if (!message_full_id.get_message_id().is_server()) {
    return promise.set_error(400, "Invalid message specified");
  }
  auto &queries = get_full_rich_message_queries_[message_full_id];
  queries.push_back(std::move(promise));
  if (queries.size() == 1u) {
    send_get_rich_message_query(message_full_id);
  }
}

void MessageQueryManager::send_get_rich_message_query(MessageFullId message_full_id) {
  auto edit_date = td_->messages_manager_->get_message_edit_date(message_full_id, "send_get_rich_message_query");
  auto query_promise = PromiseCreator::lambda(
      [actor_id = actor_id(this), message_full_id, edit_date](Result<FullRichMessage> r_rich_message) {
        send_closure(actor_id, &MessageQueryManager::on_get_full_rich_message, message_full_id, edit_date,
                     std::move(r_rich_message));
      });
  td_->create_handler<GetRichMessageQuery>(std::move(query_promise))->send(message_full_id);
}

void MessageQueryManager::on_get_full_rich_message(MessageFullId message_full_id, int32 old_edit_date,
                                                   Result<FullRichMessage> &&r_rich_message) {
  G()->ignore_result_if_closing(r_rich_message);
  bool is_edited = edited_full_rich_messages_.erase(message_full_id) > 0;
  if (r_rich_message.is_ok()) {
    auto edit_date = td_->messages_manager_->get_message_edit_date(message_full_id, "on_get_full_rich_message");
    if (is_edited || (edit_date > old_edit_date && edit_date > r_rich_message.ok().edit_date_)) {
      LOG(INFO) << "Repeat request for full " << message_full_id << ", because it was edited";
      return send_get_rich_message_query(message_full_id);
    }
  }
  auto it = get_full_rich_message_queries_.find(message_full_id);
  CHECK(it != get_full_rich_message_queries_.end());
  auto promises = std::move(it->second);
  get_full_rich_message_queries_.erase(it);

  if (r_rich_message.is_error()) {
    return fail_promises(promises, r_rich_message.move_as_error());
  }
  auto full_rich_message = td::make_unique<FullRichMessage>(r_rich_message.move_as_ok());
  const auto &rich_message = full_rich_message->message_;
  auto file_source_id = get_rich_message_file_source_id(message_full_id);
  if (file_source_id.is_valid()) {
    vector<FileId> file_ids;
    rich_message.append_file_ids(td_, file_ids);
    auto &old_file_ids = rich_message_file_ids_[message_full_id];
    td_->file_manager_->change_files_source(file_source_id, old_file_ids, file_ids, "on_get_full_rich_message");
    if (file_ids.empty()) {
      rich_message_file_ids_.erase(message_full_id);
    } else {
      old_file_ids = std::move(file_ids);
    }
  }
  for (auto &promise : promises) {
    promise.set_value(rich_message.get_rich_message_object(td_, true));
  }

  if (td_->messages_manager_->have_message_force(message_full_id, "on_get_full_rich_message")) {
    // the rich message will be deleted from the cache together with the message
    full_rich_messages_[message_full_id] = std::move(full_rich_message);
  }
}

void MessageQueryManager::reload_full_rich_message(MessageFullId message_full_id, Promise<Unit> &&promise) {
  return get_full_rich_message(
      message_full_id, PromiseCreator::lambda([promise = std::move(promise)](
                                                  Result<td_api::object_ptr<td_api::richMessage>> result) mutable {
        if (result.is_error()) {
          promise.set_error(result.move_as_error());
        } else {
          promise.set_value(Unit());
        }
      }));
}

const RichMessage *MessageQueryManager::get_cached_full_rich_message(MessageFullId message_full_id,
                                                                     int32 edit_date) const {
  auto it = full_rich_messages_.find(message_full_id);
  if (it == full_rich_messages_.end() || it->second->edit_date_ < edit_date) {
    return nullptr;
  }
  return &it->second->message_;
}

void MessageQueryManager::delete_cached_full_rich_message(MessageFullId message_full_id) {
  full_rich_messages_.erase(message_full_id);
}

void MessageQueryManager::on_full_rich_message_edited(MessageFullId message_full_id) {
  delete_cached_full_rich_message(message_full_id);
  if (get_full_rich_message_queries_.count(message_full_id) != 0) {
    edited_full_rich_messages_.insert(message_full_id);
  }
}

FileSourceId MessageQueryManager::get_rich_message_file_source_id(MessageFullId message_full_id) {
  if (td_->auth_manager_->is_bot()) {
    return FileSourceId();
  }

  auto dialog_id = message_full_id.get_dialog_id();
  auto message_id = message_full_id.get_message_id();
  if (!dialog_id.is_valid() || dialog_id.get_type() == DialogType::SecretChat || !message_id.is_server()) {
    return FileSourceId();
  }

  auto &file_source_id = rich_message_full_id_to_file_source_id_[message_full_id];
  if (!file_source_id.is_valid()) {
    file_source_id = td_->file_reference_manager_->create_rich_message_file_source(message_full_id);
  }
  return file_source_id;
}

void MessageQueryManager::upload_message_covers(BusinessConnectionId business_connection_id, DialogId dialog_id,
                                                vector<MessageCover> covers, Promise<Unit> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());
  CHECK(!covers.empty());
  MultiPromiseActorSafe mpas{"UploadMessageCoversMultiPromiseActor"};
  mpas.add_promise(std::move(promise));
  auto lock = mpas.get_promise();
  for (const MessageCover &cover : covers) {
    CHECK(!cover.is_empty());
    auto file_upload_id = FileUploadId(cover.get_any_file_id(), FileManager::get_internal_upload_id());
    upload_message_cover(business_connection_id, dialog_id, cover, file_upload_id, mpas.get_promise());
  }
  lock.set_value(Unit());
}

void MessageQueryManager::upload_message_cover(BusinessConnectionId business_connection_id, DialogId dialog_id,
                                               MessageCover message_cover, FileUploadId file_upload_id,
                                               Promise<Unit> &&promise, vector<int> bad_parts) {
  TRY_STATUS_PROMISE(promise, G()->close_status());
  BeingUploadedCover cover;
  cover.business_connection_id_ = business_connection_id;
  cover.dialog_id_ = dialog_id;
  cover.cover_ = std::move(message_cover);
  cover.promise_ = std::move(promise);

  auto input_media = cover.cover_.get_cover_input_media(td_, td_->auth_manager_->is_bot() && bad_parts.empty(), true);
  if (input_media != nullptr && bad_parts.empty()) {
    return do_upload_cover(file_upload_id, std::move(cover));
  }

  LOG(INFO) << "Ask to upload cover " << file_upload_id << " with bad parts " << bad_parts;
  CHECK(file_upload_id.is_valid());
  bool is_inserted = being_uploaded_covers_.emplace(file_upload_id, std::move(cover)).second;
  CHECK(is_inserted);
  // need to call resume_upload synchronously to make upload process consistent with being_uploaded_covers_
  td_->file_manager_->resume_upload(file_upload_id, std::move(bad_parts), upload_cover_callback_, 1, 0);
}

void MessageQueryManager::on_upload_cover(FileUploadId file_upload_id,
                                          telegram_api::object_ptr<telegram_api::InputFile> input_file) {
  if (G()->close_flag()) {
    return;
  }
  LOG(INFO) << "Cover " << file_upload_id << " has been uploaded";

  auto it = being_uploaded_covers_.find(file_upload_id);
  CHECK(it != being_uploaded_covers_.end());
  auto cover = std::move(it->second);
  being_uploaded_covers_.erase(it);

  cover.input_file_ = std::move(input_file);
  do_upload_cover(file_upload_id, std::move(cover));
}

void MessageQueryManager::on_upload_cover_error(FileUploadId file_upload_id, Status status) {
  if (G()->close_flag()) {
    return;
  }
  CHECK(status.is_error());

  auto it = being_uploaded_covers_.find(file_upload_id);
  CHECK(it != being_uploaded_covers_.end());
  auto cover = std::move(it->second);
  being_uploaded_covers_.erase(it);

  cover.promise_.set_error(std::move(status));
}

void MessageQueryManager::do_upload_cover(FileUploadId file_upload_id, BeingUploadedCover &&being_uploaded_cover) {
  auto input_file = std::move(being_uploaded_cover.input_file_);
  bool have_input_file = input_file != nullptr;
  LOG(INFO) << "Do upload cover " << file_upload_id << ", have_input_file = " << have_input_file;

  auto input_media = being_uploaded_cover.cover_.get_input_media(td_, std::move(input_file));
  CHECK(input_media != nullptr);
  if (is_uploaded_input_media(input_media, true)) {
    return being_uploaded_cover.promise_.set_value(Unit());
  } else {
    td_->create_handler<UploadCoverQuery>(std::move(being_uploaded_cover.promise_))
        ->send(being_uploaded_cover.business_connection_id_, being_uploaded_cover.dialog_id_,
               std::move(being_uploaded_cover.cover_), file_upload_id, std::move(input_media));
  }
}

void MessageQueryManager::complete_upload_message_cover(
    BusinessConnectionId business_connection_id, DialogId dialog_id, MessageCover cover, FileUploadId file_upload_id,
    telegram_api::object_ptr<telegram_api::MessageMedia> &&media_ptr, Promise<Unit> &&promise) {
  send_closure_later(G()->file_manager(), &FileManager::cancel_upload, file_upload_id);
  TRY_STATUS_PROMISE(promise, cover.merge_with_media(td_, dialog_id, std::move(media_ptr)));
  auto input_media = cover.get_cover_input_media(td_, true, true);
  if (input_media == nullptr) {
    return promise.set_error(500, "Failed to upload file");
  }
  promise.set_value(Unit());
}

MessageContentUploadId MessageQueryManager::create_upload_message_content_query(
    DialogId dialog_id, const MessageContent *content, MessageSelfDestructType ttl, const string &send_emoji,
    bool force_remote, bool disallow_animation, std::shared_ptr<UploadMessageContentCallback> &&callback) {
  CHECK(content != nullptr);
  CHECK(callback != nullptr);
  CHECK(dialog_id.get_type() != DialogType::SecretChat);
  auto upload_id = MessageContentUploadId(++current_upload_id_);
  auto &query = upload_message_content_queries_[upload_id];
  query.dialog_id_ = dialog_id;
  query.content_ =
      dup_message_content(td_, dialog_id, content, MessageContentDupType::Send, false, MessageCopyOptions());
  CHECK(query.content_ != nullptr);
  query.ttl_ = ttl;
  query.send_emoji_ = send_emoji;
  query.force_remote_ = force_remote && get_message_content_any_file_id(content).is_valid();
  query.disallow_animation_ = disallow_animation;
  query.callback_ = std::move(callback);
  return upload_id;
}

void MessageQueryManager::start_upload_message_content(MessageContentUploadId upload_id,
                                                       bool after_file_reference_error) {
  LOG(INFO) << "Start to upload message content as " << upload_id;
  auto it = upload_message_content_queries_.find(upload_id);
  if (it == upload_message_content_queries_.end()) {
    return;  // the upload was canceled
  }
  auto &query = it->second;
  if (after_file_reference_error) {
    CHECK(query.is_started_);
  } else {
    CHECK(!query.is_started_);
    query.is_started_ = true;
  }
  do_upload_message_content(upload_id, -1, after_file_reference_error ? vector<int>{-1} : vector<int>(), Unit());
}

void MessageQueryManager::on_start_sending_message_content(MessageContentUploadId upload_id,
                                                           const InputMedia &input_media) {
  auto it = upload_message_content_queries_.find(upload_id);
  if (it == upload_message_content_queries_.end()) {
    return;  // the upload has already been canceled
  }
  auto &query = it->second;
  CHECK(!query.is_sending_started_);
  query.is_sending_started_ = true;
  query.file_references_ = FileManager::extract_file_references(input_media);
  query.cover_file_references_ = FileManager::extract_cover_file_references(input_media);
  query.was_uploaded_ = FileManager::extract_was_uploaded(input_media);

  // always delete partial remote location for the thumbnail, because it can't be reused anyway
  td_->file_manager_->delete_partial_remote_location_if_needed(
      query.thumbnail_file_upload_ids_, FileManager::extract_was_thumbnail_uploaded(input_media));
}

void MessageQueryManager::process_send_message_content_error(MessageContentUploadId upload_id, Status error) {
  auto it = upload_message_content_queries_.find(upload_id);
  if (it == upload_message_content_queries_.end()) {
    return;  // the upload has already been canceled
  }
  auto &query = it->second;
  CHECK(query.is_sending_started_);
  auto cover_file_ids = get_message_content_cover_any_file_ids(td_, query.content_.get());
  if (td_->file_reference_manager_->process_file_reference_error(
          error, query.was_uploaded_, query.file_upload_ids_, query.file_references_, cover_file_ids,
          query.cover_file_references_, false,
          [&](size_t pos, FileId file_id) { on_upload_message_content_file_error(upload_id, query, pos, {-1}); })) {
    return;
  }
  if (query.was_uploaded_) {
    CHECK(query.file_upload_ids_.size() == 1u);
    CHECK(query.file_upload_ids_[0].is_valid());
    auto bad_parts = FileManager::get_missing_file_parts(error);
    if (!bad_parts.empty()) {
      return on_upload_message_content_file_error(upload_id, query, 0, std::move(bad_parts));
    }

    td_->file_manager_->delete_partial_remote_location_if_needed(query.file_upload_ids_[0], error);
  }
  on_failed_to_upload_message_content(upload_id, query, std::move(error));
}

void MessageQueryManager::on_upload_message_content_file_error(MessageContentUploadId upload_id,
                                                               UploadMessageContentQuery &query, size_t pos,
                                                               vector<int> &&bad_parts) {
  int32 media_pos = -1;
  const auto *content = query.content_.get();
  if (can_message_content_have_multiple_files(content->get_type())) {
    media_pos = static_cast<int32>(pos);

    auto file_count = query.file_upload_ids_.size();
    LOG(INFO) << "Add internal media send for " << upload_id << " with error at " << pos << '/' << file_count;
    auto &request = pending_internal_media_sends_[upload_id];
    CHECK(request.is_finished_.empty());
    CHECK(static_cast<size_t>(media_pos) < file_count);
    request.is_finished_.resize(file_count, true);
    request.is_finished_[media_pos] = false;
    request.finished_count_ = file_count - 1;
    request.results_.resize(file_count);
    CHECK(query.file_upload_ids_[media_pos].is_valid());
  } else {
    CHECK(pos == 0);
  }
  query.is_sending_started_ = false;
  do_upload_message_content(upload_id, media_pos, std::move(bad_parts), Unit());
}

void MessageQueryManager::cancel_upload_message_content(MessageContentUploadId upload_id) {
  auto it = upload_message_content_queries_.find(upload_id);
  if (it == upload_message_content_queries_.end()) {
    return;  // the upload has already been canceled
  }
  auto &query = it->second;
  LOG(INFO) << "Cancel upload content of a message in " << query.dialog_id_ << " as " << upload_id;
  for (const auto &file_upload_id : query.file_upload_ids_) {
    if (file_upload_id.is_valid()) {
      being_uploaded_files_.erase(file_upload_id);
      if (query.is_sending_started_) {
        send_closure_later(G()->file_manager(), &FileManager::delete_partial_remote_location, file_upload_id);
      } else {
        send_closure_later(G()->file_manager(), &FileManager::cancel_upload, file_upload_id);
      }
    }
  }
  for (const auto &file_upload_id : query.thumbnail_file_upload_ids_) {
    if (file_upload_id.is_valid()) {
      being_uploaded_thumbnails_.erase(file_upload_id);
      if (query.is_sending_started_) {
        send_closure_later(G()->file_manager(), &FileManager::delete_partial_remote_location, file_upload_id);
      } else {
        send_closure_later(G()->file_manager(), &FileManager::cancel_upload, file_upload_id);
      }
    }
  }
  upload_message_content_queries_.erase(it);
  pending_internal_media_sends_.erase(upload_id);
}

void MessageQueryManager::do_upload_message_content(MessageContentUploadId upload_id, int32 media_pos,
                                                    vector<int> bad_parts, Result<Unit> result) {
  if (G()->close_flag()) {
    return;
  }
  auto it = upload_message_content_queries_.find(upload_id);
  if (it == upload_message_content_queries_.end()) {
    return;  // the upload was canceled
  }
  auto &query = it->second;
  CHECK(query.is_started_);
  const auto *content = query.content_.get();
  CHECK(content != nullptr);
  auto content_type = content->get_type();
  if (content_type == MessageContentType::Unsupported && result.is_ok()) {
    result = Status::Error(400, "Failed to upload file");
  }
  if (result.is_error()) {
    return on_failed_to_upload_message_content(upload_id, query, result.move_as_error());
  }
  if (content_type == MessageContentType::Text) {
    return query.callback_->on_message_content_uploaded(upload_id,
                                                        get_message_content_input_media_web_page(td_, content));
  }

  auto covers = get_message_content_need_to_upload_covers(td_, content);
  if (!covers.empty()) {
    return upload_message_covers(
        BusinessConnectionId(), query.dialog_id_, std::move(covers),
        PromiseCreator::lambda([actor_id = actor_id(this), upload_id, media_pos,
                                bad_parts = std::move(bad_parts)](Result<Unit> result) mutable {
          send_closure(actor_id, &MessageQueryManager::do_upload_message_content, upload_id, media_pos,
                       std::move(bad_parts), std::move(result));
        }));
  }

  if (bad_parts.empty()) {
    auto file_ids = get_message_content_any_file_ids(td_, content);
    auto thumbnail_file_ids = get_message_content_thumbnail_file_ids(content, td_);
    if (file_ids.size() != thumbnail_file_ids.size()) {
      CHECK(file_ids.size() == 1u);
      CHECK(thumbnail_file_ids.empty());
    }
    for (size_t i = 0; i < thumbnail_file_ids.size(); i++) {
      FileView file_view = td_->file_manager_->get_file_view(file_ids[i]);
      if (file_view.empty()) {
        CHECK(thumbnail_file_ids[i] == FileId());
      } else if (get_file_type_class(file_view.get_type()) == FileTypeClass::Photo) {
        thumbnail_file_ids[i] = FileId();
      }
    }
    query.file_upload_ids_ = FileUploadId::get_file_upload_ids(file_ids);
    query.thumbnail_file_upload_ids_ = FileUploadId::get_file_upload_ids(thumbnail_file_ids);
  }
  const auto &file_upload_ids = query.file_upload_ids_;
  LOG(DEBUG) << "Need to send files " << file_upload_ids;
  if (!bad_parts.empty()) {
    CHECK(file_upload_ids.size() <= 1u || media_pos >= 0);
  }
  if (media_pos >= 0) {
    CHECK(!bad_parts.empty());
    CHECK(static_cast<size_t>(media_pos) < file_upload_ids.size());
  }
  auto input_media = get_message_content_input_media(content, td_, query.ttl_, query.send_emoji_,
                                                     td_->auth_manager_->is_bot() && bad_parts.empty(), media_pos);
  auto can_have_multiple_files = can_message_content_have_multiple_files(content_type);
  if (input_media.is_empty() || media_pos >= 0 || !bad_parts.empty() || can_have_multiple_files) {
    if (content_type == MessageContentType::Game || content_type == MessageContentType::Story) {
      return on_failed_to_upload_message_content(upload_id, query,
                                                 Status::Error(400, "Failed to upload message content"));
    }
    CHECK(can_have_multiple_files || !file_upload_ids.empty());
    if (can_have_multiple_files && bad_parts.empty()) {
      CHECK(media_pos == -1);
      LOG(INFO) << "Add internal media send for " << upload_id << " with " << file_upload_ids.size() << " files";
      auto &request = pending_internal_media_sends_[upload_id];
      CHECK(request.is_finished_.empty());
      request.is_finished_.resize(file_upload_ids.size());
      request.results_.resize(file_upload_ids.size());
    }
    for (size_t i = 0; i < file_upload_ids.size(); i++) {
      if (media_pos >= 0 && static_cast<size_t>(media_pos) != i) {
        continue;
      }
      auto file_upload_id = file_upload_ids[i];
      FileView file_view = td_->file_manager_->get_file_view(file_upload_id.get_file_id());
      if (can_have_multiple_files) {
        if (file_view.empty()) {
          on_upload_message_media_finished(upload_id, static_cast<int32>(i), Status::OK());

          // the query must not be changed by the callback
          auto new_it = upload_message_content_queries_.find(upload_id);
          CHECK(new_it != upload_message_content_queries_.end() && &new_it->second == &query);
          continue;
        }
        if (!file_view.has_full_remote_location() && file_view.has_url()) {
          do_send_media(upload_id, query, static_cast<int32>(i), nullptr, nullptr);
          continue;
        }
      }
      CHECK(file_upload_id.is_valid());

      LOG(INFO) << "Ask to upload " << file_upload_id << " with bad parts " << bad_parts;
      bool is_inserted = being_uploaded_files_
                             .emplace(file_upload_id,
                                      UploadedFileInfo{upload_id, can_have_multiple_files ? static_cast<int32>(i) : -1})
                             .second;
      CHECK(is_inserted);
      // need to call resume_upload synchronously to make upload process consistent with being_uploaded_files_
      // and to send is_uploading_active == true in the updates
      td_->file_manager_->resume_upload(file_upload_id, std::move(bad_parts), upload_media_callback_, 1,
                                        upload_id.get());
    }
    if (can_have_multiple_files && file_upload_ids.empty()) {
      do_send_internal_media_group(upload_id, query);
    }
  } else {
    on_message_media_uploaded(upload_id, query, media_pos, std::move(input_media));
  }
}

void MessageQueryManager::on_failed_to_upload_message_content(MessageContentUploadId upload_id,
                                                              UploadMessageContentQuery &query, Status &&error) {
  query.callback_->on_failed_to_upload_message_content(upload_id, std::move(error));
  cancel_upload_message_content(upload_id);
  CHECK(pending_internal_media_sends_.count(upload_id) == 0);
  CHECK(upload_message_content_queries_.count(upload_id) == 0);
}

void MessageQueryManager::on_upload_media(
    FileUploadId file_upload_id, telegram_api::object_ptr<telegram_api::InputFile> input_file,
    telegram_api::object_ptr<telegram_api::InputEncryptedFile> input_encrypted_file) {
  if (G()->close_flag()) {
    return;
  }
  LOG(INFO) << "Successfully uploaded " << file_upload_id;

  auto file_it = being_uploaded_files_.find(file_upload_id);
  if (file_it == being_uploaded_files_.end()) {
    // callback may be called just before the file upload was canceled
    return;
  }
  auto upload_id = file_it->second.upload_id_;
  auto media_pos = file_it->second.media_pos_;
  being_uploaded_files_.erase(file_it);

  auto it = upload_message_content_queries_.find(upload_id);
  CHECK(it != upload_message_content_queries_.end());
  auto &query = it->second;

  auto thumbnail_file_upload_id = FileUploadId::get_file_upload_id(&query.thumbnail_file_upload_ids_, media_pos);
  switch (query.dialog_id_.get_type()) {
    case DialogType::User:
    case DialogType::Chat:
    case DialogType::Channel:
      if (input_file != nullptr && thumbnail_file_upload_id.is_valid()) {
        // TODO: download thumbnail if needed (like in secret chats)
        LOG(INFO) << "Ask to upload thumbnail " << thumbnail_file_upload_id;
        bool is_inserted =
            being_uploaded_thumbnails_
                .emplace(thumbnail_file_upload_id, UploadedThumbnailInfo{upload_id, std::move(input_file), media_pos})
                .second;
        CHECK(is_inserted);
        td_->file_manager_->upload(thumbnail_file_upload_id, upload_thumbnail_callback_, 32, upload_id.get());
      } else {
        do_send_media(upload_id, query, media_pos, std::move(input_file), nullptr);
      }
      break;
    case DialogType::SecretChat:
      CHECK(media_pos == -1);
      UNREACHABLE();
      /*
      if (thumbnail_file_upload_id.is_valid()) {
        LOG(INFO) << "Ask to load thumbnail " << thumbnail_file_upload_id;
        bool is_inserted = being_loaded_secret_thumbnails_
                               .emplace(thumbnail_file_upload_id,
                                        UploadedSecretThumbnailInfo{message_full_id, std::move(input_encrypted_file)})
                               .second;
        CHECK(is_inserted);

        load_secret_thumbnail(thumbnail_file_upload_id);
      } else {
        do_send_secret_media(dialog_id, m, std::move(input_encrypted_file), BufferSlice());
      }
      */
      break;
    case DialogType::None:
    default:
      UNREACHABLE();
      break;
  }
}

void MessageQueryManager::on_upload_media_error(FileUploadId file_upload_id, Status error) {
  if (G()->close_flag()) {
    return;
  }

  LOG(WARNING) << "Failed to upload " << file_upload_id << ": " << error;
  CHECK(error.is_error());

  auto file_it = being_uploaded_files_.find(file_upload_id);
  if (file_it == being_uploaded_files_.end()) {
    // callback may be called just before the file upload was canceled
    return;
  }
  auto upload_id = file_it->second.upload_id_;
  being_uploaded_files_.erase(file_it);

  auto it = upload_message_content_queries_.find(upload_id);
  CHECK(it != upload_message_content_queries_.end());
  on_failed_to_upload_message_content(upload_id, it->second, std::move(error));
}

void MessageQueryManager::on_upload_thumbnail(FileUploadId thumbnail_file_upload_id,
                                              telegram_api::object_ptr<telegram_api::InputFile> thumbnail_input_file) {
  if (G()->close_flag()) {
    return;
  }

  LOG(INFO) << "Thumbnail " << thumbnail_file_upload_id << " has been uploaded as " << to_string(thumbnail_input_file);

  auto file_it = being_uploaded_thumbnails_.find(thumbnail_file_upload_id);
  if (file_it == being_uploaded_thumbnails_.end()) {
    // callback may be called just before the thumbnail upload was canceled
    return;
  }
  auto upload_id = file_it->second.upload_id_;
  auto input_file = std::move(file_it->second.input_file_);
  auto media_pos = file_it->second.media_pos_;
  being_uploaded_thumbnails_.erase(file_it);

  auto it = upload_message_content_queries_.find(upload_id);
  CHECK(it != upload_message_content_queries_.end());
  auto &query = it->second;

  if (thumbnail_input_file == nullptr) {
    query.callback_->on_failed_to_upload_message_content_thumbnail(upload_id, media_pos);

    // the query must not be changed by the callback
    auto new_it = upload_message_content_queries_.find(upload_id);
    CHECK(new_it != upload_message_content_queries_.end() && &new_it->second == &query);

    delete_message_content_thumbnail(td_, query.content_.get(), media_pos);
    FileUploadId::delete_file_upload_id(&query.thumbnail_file_upload_ids_, media_pos);
  }

  do_send_media(upload_id, query, media_pos, std::move(input_file), std::move(thumbnail_input_file));
}

void MessageQueryManager::do_send_media(MessageContentUploadId upload_id, UploadMessageContentQuery &query,
                                        int32 media_pos, telegram_api::object_ptr<telegram_api::InputFile> input_file,
                                        telegram_api::object_ptr<telegram_api::InputFile> input_thumbnail) {
  bool have_input_file = input_file != nullptr;
  bool have_input_thumbnail = input_thumbnail != nullptr;
  LOG(INFO) << "Do send media for " << upload_id << ", have_input_file = " << have_input_file
            << ", have_input_thumbnail = " << have_input_thumbnail << ", self-destruct time = " << query.ttl_
            << ", media_pos = " << media_pos;

  auto content = query.content_.get();
  auto file_upload_id = FileUploadId::get_file_upload_id(&query.file_upload_ids_, media_pos);
  auto thumbnail_file_upload_id = FileUploadId::get_file_upload_id(&query.thumbnail_file_upload_ids_, media_pos);
  auto input_media =
      get_message_content_input_media(content, media_pos, td_, std::move(input_file), std::move(input_thumbnail),
                                      file_upload_id, thumbnail_file_upload_id, query.ttl_, query.send_emoji_, true);
  CHECK(!input_media.is_empty());
  on_message_media_uploaded(upload_id, query, media_pos, std::move(input_media));
}

void MessageQueryManager::on_message_media_uploaded(MessageContentUploadId upload_id, UploadMessageContentQuery &query,
                                                    int32 media_pos, InputMedia &&input_media) {
  if (G()->close_flag()) {
    return;
  }

  if (query.force_remote_ || media_pos != -1) {
    CHECK(input_media.rich_message_ == nullptr);
    if (!is_uploaded_input_media(input_media.media_, query.disallow_animation_)) {
      auto file_upload_id = FileUploadId::get_file_upload_id(&query.file_upload_ids_, media_pos);
      auto thumbnail_file_upload_id = FileUploadId::get_file_upload_id(&query.thumbnail_file_upload_ids_, media_pos);
      auto cover_file_ids = get_message_content_cover_any_file_ids(td_, query.content_.get());
      FileId cover_file_id;
      if (!cover_file_ids.empty()) {
        if (media_pos == -1) {
          CHECK(cover_file_ids.size() == 1u);
          cover_file_id = cover_file_ids[0];
        } else {
          CHECK(static_cast<size_t>(media_pos) < cover_file_ids.size());
          cover_file_id = cover_file_ids[media_pos];
        }
      }
      td_->create_handler<UploadGenericMediaQuery>()->send(upload_id, query.dialog_id_, media_pos, file_upload_id,
                                                           thumbnail_file_upload_id, cover_file_id,
                                                           std::move(input_media.media_));
    } else {
      send_closure_later(actor_id(this), &MessageQueryManager::on_upload_message_media_finished, upload_id, media_pos,
                         Status::OK());
    }
    return;
  }

  query.callback_->on_message_content_uploaded(upload_id, std::move(input_media));
}

void MessageQueryManager::on_upload_message_media_success(
    MessageContentUploadId upload_id, int32 media_pos, telegram_api::object_ptr<telegram_api::MessageMedia> &&media) {
  auto it = upload_message_content_queries_.find(upload_id);
  if (it == upload_message_content_queries_.end()) {
    return;  // the upload was canceled
  }
  auto &query = it->second;
  auto &message_content = query.content_;
  CHECK(message_content != nullptr);

  bool is_content_changed = false;
  bool need_update = false;
  auto content = get_uploaded_message_content(td_, message_content.get(), media_pos, std::move(media), query.dialog_id_,
                                              0, is_content_changed, need_update, "on_upload_message_media_success");
  if (content == nullptr) {
    return on_upload_message_media_fail(upload_id, media_pos, Status::Error(400, "Failed to upload file"));
  }
  query.callback_->on_uploaded_message_content_updated(
      upload_id,
      dup_message_content(td_, query.dialog_id_, content.get(), MessageContentDupType::Send, false,
                          MessageCopyOptions()),
      media_pos == -1, is_content_changed, need_update);

  // the query must not be changed by the callback
  auto new_it = upload_message_content_queries_.find(upload_id);
  CHECK(new_it != upload_message_content_queries_.end() && &new_it->second == &query);

  merge_and_compare_message_contents(td_, message_content.get(), content.get(), false, query.dialog_id_,
                                     media_pos == -1, query.file_upload_ids_, query.ttl_, 0.0, nullptr,
                                     is_content_changed, need_update);
  message_content = std::move(content);
  send_closure_later(G()->file_manager(), &FileManager::cancel_upload,
                     FileUploadId::get_file_upload_id(&query.file_upload_ids_, media_pos));

  auto input_media =
      get_message_content_input_media(message_content.get(), td_, query.ttl_, query.send_emoji_, true, media_pos);
  Status result;
  if (input_media.is_empty()) {
    result = Status::Error(400, "Failed to upload file");
  }
  send_closure_later(actor_id(this), &MessageQueryManager::on_upload_message_media_finished, upload_id, media_pos,
                     std::move(result));
}

void MessageQueryManager::on_upload_message_media_file_error(MessageContentUploadId upload_id, int32 media_pos,
                                                             vector<int> &&bad_parts) {
  do_upload_message_content(upload_id, media_pos, std::move(bad_parts), Unit());
}

void MessageQueryManager::on_upload_message_media_fail(MessageContentUploadId upload_id, int32 media_pos,
                                                       Status error) {
  send_closure_later(actor_id(this), &MessageQueryManager::on_upload_message_media_finished, upload_id, media_pos,
                     std::move(error));
}

void MessageQueryManager::on_upload_message_media_finished(MessageContentUploadId upload_id, int32 media_pos,
                                                           Status status) {
  if (G()->close_flag()) {
    return;
  }
  auto it = upload_message_content_queries_.find(upload_id);
  if (it == upload_message_content_queries_.end()) {
    return;  // the upload was canceled
  }
  auto &query = it->second;
  if (media_pos >= 0) {
    LOG(INFO) << "Finished to upload media " << media_pos << " for " << upload_id;
    auto &request = pending_internal_media_sends_[upload_id];
    CHECK(static_cast<size_t>(media_pos) < request.is_finished_.size());
    if (request.is_finished_[media_pos]) {
      LOG(INFO) << "Upload media for " << upload_id << " at pos " << media_pos << " was already finished";
      return;
    }
    LOG(INFO) << "Finish to upload media for " << upload_id << " at pos " << media_pos << " out of "
              << request.is_finished_.size() << " with result " << status
              << " and previous finished_count = " << request.finished_count_;

    request.results_[media_pos] = std::move(status);
    request.is_finished_[media_pos] = true;
    request.finished_count_++;

    if (request.finished_count_ == request.results_.size() || request.results_[media_pos].is_error()) {
      do_send_internal_media_group(upload_id, query);
    }
    return;
  }
  CHECK(query.force_remote_);
  query.callback_->on_message_content_force_uploaded(upload_id, std::move(status));
}

void MessageQueryManager::do_send_internal_media_group(MessageContentUploadId upload_id,
                                                       UploadMessageContentQuery &query) {
  auto &request = pending_internal_media_sends_[upload_id];
  const auto *content = query.content_.get();
  CHECK(content != nullptr);
  CHECK(can_message_content_have_multiple_files(content->get_type()));

  for (auto &result : request.results_) {
    if (result.is_error()) {
      return on_failed_to_upload_message_content(upload_id, query, result.clone());
    }
  }
  for (bool is_finished : request.is_finished_) {
    if (!is_finished) {
      return on_failed_to_upload_message_content(upload_id, query, Status::Error(400, "Message send failed"));
    }
  }
  pending_internal_media_sends_.erase(upload_id);

  query.callback_->on_message_content_uploaded(
      upload_id, get_message_content_input_media(content, td_, query.ttl_, query.send_emoji_, true, -1));
}

void MessageQueryManager::report_message_delivery(MessageFullId message_full_id, int32 until_date, bool from_push) {
  if (G()->close_flag()) {
    return;
  }
  if (td_->auth_manager_->is_bot()) {
    return;
  }
  if (G()->unix_time() > until_date) {
    return;
  }
  td_->create_handler<ReportMessageDeliveryQuery>()->send(message_full_id, from_push);
}

void MessageQueryManager::share_dialogs_with_bot(const td_api::object_ptr<td_api::KeyboardButtonSource> &source_ptr,
                                                 int32 button_id, vector<DialogId> shared_dialog_ids, bool expect_user,
                                                 bool only_check, Promise<Unit> &&promise) {
  if (source_ptr == nullptr) {
    return promise.set_error(400, "Source must be non-empty");
  }
  const RequestedDialogType *requested_dialog_type = nullptr;
  MessageFullId message_full_id;
  UserId bot_user_id;
  string request_id;
  switch (source_ptr->get_id()) {
    case td_api::keyboardButtonSourceMessage::ID: {
      const auto *source = static_cast<const td_api::keyboardButtonSourceMessage *>(source_ptr.get());
      message_full_id = {DialogId(source->chat_id_), MessageId(source->message_id_)};
      TRY_RESULT_PROMISE_ASSIGN(promise, requested_dialog_type,
                                td_->messages_manager_->get_message_requested_dialog_type(message_full_id, button_id));
      break;
    }
    case td_api::keyboardButtonSourceWebApp::ID: {
      const auto *source = static_cast<const td_api::keyboardButtonSourceWebApp *>(source_ptr.get());
      bot_user_id = UserId(source->bot_user_id_);
      request_id = source->prepared_button_id_;
      requested_dialog_type = td_->inline_queries_manager_->get_requested_dialog_type(bot_user_id, request_id);
      break;
    }
    default:
      UNREACHABLE();
  }
  if (requested_dialog_type == nullptr) {
    return promise.set_error(400, "Button not found");
  }
  TRY_STATUS_PROMISE(promise, requested_dialog_type->check_shared_dialog_count(shared_dialog_ids.size()));

  for (auto shared_dialog_id : shared_dialog_ids) {
    if (shared_dialog_id.get_type() != DialogType::User) {
      if (!td_->dialog_manager_->have_dialog_force(shared_dialog_id, "share_dialogs_with_bot")) {
        return promise.set_error(400, "Shared chat not found");
      }
    } else {
      if (!expect_user) {
        return promise.set_error(400, "Wrong chat type");
      }
      if (!td_->user_manager_->have_accessible_user(shared_dialog_id.get_user_id())) {
        return promise.set_error(400, "Shared user not found");
      }
    }
    TRY_STATUS_PROMISE(promise, requested_dialog_type->check_shared_dialog(td_, shared_dialog_id));
  }
  if (only_check) {
    return promise.set_value(Unit());
  }

  td_->create_handler<SendBotRequestedPeerQuery>(std::move(promise))
      ->send(message_full_id, bot_user_id, request_id, button_id, std::move(shared_dialog_ids));
}

void MessageQueryManager::reload_message_extended_media(DialogId dialog_id, vector<MessageId> message_ids) {
  CHECK(dialog_id.get_type() != DialogType::SecretChat);
  td::remove_if(message_ids, [&](MessageId message_id) {
    return !being_reloaded_extended_media_message_full_ids_.insert({dialog_id, message_id}).second;
  });
  if (message_ids.empty()) {
    return;
  }
  td_->create_handler<GetExtendedMediaQuery>()->send(dialog_id, std::move(message_ids));
}

void MessageQueryManager::finish_get_message_extended_media(DialogId dialog_id, const vector<MessageId> &message_ids) {
  for (auto message_id : message_ids) {
    being_reloaded_extended_media_message_full_ids_.erase({dialog_id, message_id});
  }
}

void MessageQueryManager::reload_message_fact_checks(DialogId dialog_id, vector<MessageId> message_ids) {
  CHECK(dialog_id.get_type() != DialogType::SecretChat);
  td::remove_if(message_ids, [&](MessageId message_id) {
    return !being_reloaded_fact_checks_.insert({dialog_id, message_id}).second;
  });
  if (message_ids.empty()) {
    return;
  }

  auto promise =
      PromiseCreator::lambda([actor_id = actor_id(this), dialog_id, message_ids](
                                 Result<vector<telegram_api::object_ptr<telegram_api::factCheck>>> r_fact_checks) {
        send_closure(actor_id, &MessageQueryManager::on_reload_message_fact_checks, dialog_id, message_ids,
                     std::move(r_fact_checks));
      });
  td_->create_handler<GetFactCheckQuery>(std::move(promise))->send(dialog_id, message_ids);
}

void MessageQueryManager::on_reload_message_fact_checks(
    DialogId dialog_id, const vector<MessageId> &message_ids,
    Result<vector<telegram_api::object_ptr<telegram_api::factCheck>>> r_fact_checks) {
  G()->ignore_result_if_closing(r_fact_checks);
  for (auto message_id : message_ids) {
    auto erased_count = being_reloaded_fact_checks_.erase({dialog_id, message_id});
    CHECK(erased_count > 0);
  }
  if (r_fact_checks.is_error() || !td_->dialog_manager_->have_input_peer(dialog_id, false, AccessRights::Read)) {
    return;
  }
  auto fact_checks = r_fact_checks.move_as_ok();
  if (fact_checks.size() != message_ids.size()) {
    LOG(ERROR) << "Receive " << fact_checks.size() << " fact checks instead of " << message_ids.size();
    return;
  }
  for (size_t i = 0; i < message_ids.size(); i++) {
    td_->messages_manager_->on_update_message_fact_check(
        {dialog_id, message_ids[i]},
        FactCheck::get_fact_check(td_->user_manager_.get(), std::move(fact_checks[i]), false));
  }
}

void MessageQueryManager::set_message_fact_check(MessageFullId message_full_id, const FormattedText &fact_check_text,
                                                 Promise<Unit> &&promise) {
  td_->create_handler<EditMessageFactCheckQuery>(std::move(promise))
      ->send(message_full_id.get_dialog_id(), message_full_id.get_message_id(), fact_check_text);
}

void MessageQueryManager::toggle_suggested_post_approval(MessageFullId message_full_id, bool is_rejected,
                                                         int32 schedule_date, const string &comment,
                                                         Promise<Unit> &&promise) {
  td_->create_handler<ToggleSuggestedPostApprovalQuery>(std::move(promise))
      ->send(message_full_id.get_dialog_id(), message_full_id.get_message_id(), is_rejected, schedule_date, comment);
}

void MessageQueryManager::search_messages(DialogListId dialog_list_id, bool ignore_folder_id, const string &query,
                                          const string &offset_str, int32 limit, MessageSearchFilter filter,
                                          td_api::object_ptr<td_api::SearchMessagesChatTypeFilter> &&dialog_type_filter,
                                          int32 min_date, int32 max_date,
                                          Promise<td_api::object_ptr<td_api::foundMessages>> &&promise) {
  if (!dialog_list_id.is_folder()) {
    return promise.set_error(400, "Wrong chat list specified");
  }
  TRY_STATUS_PROMISE(promise, check_limit(limit, false, MAX_SEARCH_MESSAGES, true));

  TRY_RESULT_PROMISE(promise, offset, MessageSearchOffset::from_string(offset_str));

  CHECK(filter != MessageSearchFilter::Call && filter != MessageSearchFilter::MissedCall);
  if (filter == MessageSearchFilter::Mention || filter == MessageSearchFilter::UnreadMention ||
      filter == MessageSearchFilter::UnreadReaction || filter == MessageSearchFilter::UnreadPollVote ||
      filter == MessageSearchFilter::FailedToSend || filter == MessageSearchFilter::Pinned) {
    return promise.set_error(400, "The filter is not supported");
  }

  if (query.empty() && filter == MessageSearchFilter::Empty) {
    return promise.set_value(td_->messages_manager_->get_found_messages_object({}, "search_messages"));
  }

  td_->create_handler<SearchMessagesGlobalQuery>(std::move(promise))
      ->send(dialog_list_id.get_folder_id(), ignore_folder_id, query, offset.date_, offset.dialog_id_,
             offset.message_id_, limit, filter, dialog_type_filter, min_date, max_date);
}

void MessageQueryManager::on_get_messages_search_result(
    const string &query, int32 offset_date, DialogId offset_dialog_id, MessageId offset_message_id, int32 limit,
    MessageSearchFilter filter, int32 min_date, int32 max_date, int32 total_count,
    vector<telegram_api::object_ptr<telegram_api::Message>> &&messages, int32 next_rate,
    Promise<td_api::object_ptr<td_api::foundMessages>> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());

  LOG(INFO) << "Receive " << messages.size() << " found messages";

  MessagesManager::FoundMessages found_messages;
  auto &result = found_messages.message_full_ids;
  MessageSearchOffset next_offset;
  for (auto &message : messages) {
    next_offset.update_from_message(message);

    auto new_message_full_id =
        td_->messages_manager_->on_get_message(DialogId(), std::move(message), false, false, "search messages");
    if (new_message_full_id != MessageFullId()) {
      result.push_back(new_message_full_id);
    } else {
      total_count--;
    }
  }
  if (total_count < static_cast<int32>(result.size())) {
    LOG(ERROR) << "Receive " << result.size() << " valid messages out of " << total_count << " in " << messages.size()
               << " messages";
    total_count = static_cast<int32>(result.size());
  }
  found_messages.total_count = total_count;
  if (!result.empty()) {
    if (next_rate > 0) {
      next_offset.date_ = next_rate;
    }
    found_messages.next_offset = next_offset.to_string();
  }
  promise.set_value(td_->messages_manager_->get_found_messages_object(found_messages, "on_get_messages_search_result"));
}

void MessageQueryManager::search_outgoing_document_messages(
    const string &query, int32 limit, Promise<td_api::object_ptr<td_api::foundMessages>> &&promise) {
  TRY_STATUS_PROMISE(promise, check_limit(limit, false, MAX_SEARCH_MESSAGES, true));

  td_->create_handler<SearchSentMediaQuery>(std::move(promise))->send(query, limit);
}

void MessageQueryManager::on_get_outgoing_document_messages(
    vector<telegram_api::object_ptr<telegram_api::Message>> &&messages,
    Promise<td_api::object_ptr<td_api::foundMessages>> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());

  MessagesManager::FoundMessages found_messages;
  for (auto &message : messages) {
    auto dialog_id = DialogId::get_message_dialog_id(message);
    auto message_full_id = td_->messages_manager_->on_get_message(dialog_id, std::move(message), false, false,
                                                                  "on_get_outgoing_document_messages");
    if (message_full_id != MessageFullId()) {
      found_messages.message_full_ids.push_back(message_full_id);
    }
  }
  auto result = td_->messages_manager_->get_found_messages_object(found_messages, "on_get_outgoing_document_messages");
  td::remove_if(result->messages_,
                [](const auto &message) { return message->content_->get_id() != td_api::messageDocument::ID; });
  result->total_count_ = narrow_cast<int32>(result->messages_.size());
  promise.set_value(std::move(result));
}

template <class StorerT>
void MessageQueryManager::CallsDbState::store(StorerT &storer) const {
  using td::store;
  store(static_cast<int32>(first_calls_database_message_id_by_index.size()), storer);
  for (auto first_message_id : first_calls_database_message_id_by_index) {
    store(first_message_id, storer);
  }
  store(static_cast<int32>(message_count_by_index.size()), storer);
  for (auto message_count : message_count_by_index) {
    store(message_count, storer);
  }
}

template <class ParserT>
void MessageQueryManager::CallsDbState::parse(ParserT &parser) {
  using td::parse;
  int32 size;
  parse(size, parser);
  if (static_cast<size_t>(size) > first_calls_database_message_id_by_index.size()) {
    return parser.set_error("Wrong first_calls_database_message_id_by_index table size");
  }
  for (int32 i = 0; i < size; i++) {
    parse(first_calls_database_message_id_by_index[i], parser);
  }
  parse(size, parser);
  if (static_cast<size_t>(size) > message_count_by_index.size()) {
    return parser.set_error("Wrong message_count_by_index table size");
  }
  for (int32 i = 0; i < size; i++) {
    parse(message_count_by_index[i], parser);
  }
}

void MessageQueryManager::load_calls_db_state() {
  if (!G()->use_message_database()) {
    return;
  }
  auto value = G()->td_db()->get_sqlite_sync_pmc()->get("calls_db_state");
  if (value.empty()) {
    return;
  }
  auto status = log_event_parse(calls_db_state_, value);
  if (status.is_error()) {
    LOG(ERROR) << "Failed to parse calls database state: " << status;
    calls_db_state_ = CallsDbState();
    return;
  }
  LOG(INFO) << "Load calls database state " << calls_db_state_.first_calls_database_message_id_by_index[0] << " ("
            << calls_db_state_.message_count_by_index[0] << ") "
            << calls_db_state_.first_calls_database_message_id_by_index[1] << " ("
            << calls_db_state_.message_count_by_index[1] << ")";
}

void MessageQueryManager::save_calls_db_state() {
  if (!G()->use_message_database()) {
    return;
  }

  LOG(INFO) << "Save calls database state " << calls_db_state_.first_calls_database_message_id_by_index[0] << " ("
            << calls_db_state_.message_count_by_index[0] << ") "
            << calls_db_state_.first_calls_database_message_id_by_index[1] << " ("
            << calls_db_state_.message_count_by_index[1] << ")";
  G()->td_db()->get_sqlite_pmc()->set("calls_db_state", log_event_store(calls_db_state_, true).as_slice().str(),
                                      Auto());
}

void MessageQueryManager::update_call_message_count_by_index(DialogId dialog_id, int diff, int32 index_mask) {
  int i = static_cast<int>(MessageSearchFilter::Call) - 1;
  for (auto &message_count : calls_db_state_.message_count_by_index) {
    if (((index_mask >> i) & 1) != 0 && message_count != -1) {
      message_count += diff;
      if (message_count < 0) {
        if (dialog_id.get_type() == DialogType::SecretChat) {
          message_count = 0;
        } else {
          message_count = -1;
        }
      }
      save_calls_db_state();
    }
    i++;
  }
}

void MessageQueryManager::search_call_messages(const string &offset, int32 limit, bool only_missed,
                                               Promise<td_api::object_ptr<td_api::foundMessages>> &&promise) {
  TRY_STATUS_PROMISE(promise, check_limit(limit, false, MAX_SEARCH_MESSAGES, true));

  MessageId offset_message_id;
  if (!offset.empty()) {
    auto r_offset_server_message_id = to_integer_safe<int32>(offset);
    if (r_offset_server_message_id.is_error()) {
      return promise.set_error(400, "Invalid offset specified");
    }

    offset_message_id = MessageId(ServerMessageId(r_offset_server_message_id.ok()));
    if (offset_message_id != MessageId() && !offset_message_id.is_server()) {
      return promise.set_error(400, "Invalid offset specified");
    }
  }

  auto filter = only_missed ? MessageSearchFilter::MissedCall : MessageSearchFilter::Call;
  if (G()->use_message_database()) {
    // try to use database
    MessageId first_db_message_id =
        calls_db_state_.first_calls_database_message_id_by_index[call_message_search_filter_index(filter)];
    int32 message_count = calls_db_state_.message_count_by_index[call_message_search_filter_index(filter)];
    auto fixed_from_message_id = offset_message_id;
    if (fixed_from_message_id == MessageId()) {
      fixed_from_message_id = MessageId::max();
    }
    CHECK(fixed_from_message_id.is_server());
    LOG(INFO) << "Search call messages from " << fixed_from_message_id << ", have up to " << first_db_message_id
              << ", message_count = " << message_count;
    if (first_db_message_id < fixed_from_message_id && message_count != -1) {
      LOG(INFO) << "Search messages in database from " << fixed_from_message_id << " and with limit " << limit;

      MessageDbCallsQuery db_query;
      db_query.filter = filter;
      db_query.from_unique_message_id = fixed_from_message_id.get_server_message_id().get();
      db_query.limit = limit;
      G()->td_db()->get_message_db_async()->get_calls(
          db_query,
          PromiseCreator::lambda([actor_id = actor_id(this), first_db_message_id, offset_message_id, limit, filter,
                                  promise = std::move(promise)](Result<MessageDbCallsResult> calls_result) mutable {
            send_closure(actor_id, &MessageQueryManager::on_message_db_calls_result, std::move(calls_result),
                         first_db_message_id, offset_message_id, limit, filter, std::move(promise));
          }));
      return;
    }
  }

  td_->create_handler<SearchCallMessagesQuery>(std::move(promise))->send(offset_message_id, limit, filter);
}

void MessageQueryManager::on_message_db_calls_result(Result<MessageDbCallsResult> result, MessageId first_db_message_id,
                                                     MessageId offset_message_id, int32 limit,
                                                     MessageSearchFilter filter,
                                                     Promise<td_api::object_ptr<td_api::foundMessages>> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());
  TRY_RESULT_PROMISE(promise, calls_result, std::move(result));

  MessagesManager::FoundMessages found_messages;
  auto &res = found_messages.message_full_ids;

  CHECK(!first_db_message_id.is_scheduled());
  res.reserve(calls_result.messages.size());
  MessageId next_offset_message_id;
  for (auto &message : calls_result.messages) {
    auto message_full_id = td_->messages_manager_->on_get_message_from_database(message, "on_message_db_calls_result");
    auto message_id = message_full_id.get_message_id();
    if (message_full_id != MessageFullId() && first_db_message_id <= message_id) {
      if (!next_offset_message_id.is_valid() || message_id < next_offset_message_id) {
        next_offset_message_id = message_id;
      }
      res.push_back(message_full_id);
    }
  }
  found_messages.total_count = calls_db_state_.message_count_by_index[call_message_search_filter_index(filter)];
  if (next_offset_message_id.is_valid()) {
    found_messages.next_offset = PSTRING() << next_offset_message_id.get_server_message_id().get();
  }

  if (res.empty() && first_db_message_id != MessageId::min()) {
    LOG(INFO) << "No messages found in database";
    return td_->create_handler<SearchCallMessagesQuery>(std::move(promise))->send(offset_message_id, limit, filter);
  }

  promise.set_value(td_->messages_manager_->get_found_messages_object(found_messages, "on_message_db_calls_result"));
}

void MessageQueryManager::on_get_call_messages(MessageId from_message_id, int32 limit, MessageSearchFilter filter,
                                               int32 total_count,
                                               vector<telegram_api::object_ptr<telegram_api::Message>> &&messages,
                                               Promise<td_api::object_ptr<td_api::foundMessages>> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());

  LOG(INFO) << "Receive " << messages.size() << " found call messages";
  if (!MessageId::is_message_id_order_descending(messages, "on_get_call_messages")) {
    messages.clear();
  }
  MessageId first_added_message_id;
  if (messages.empty()) {
    // messages may be empty because there are no more messages or they can't be found due to global limit
    // anyway, pretend that there are no more messages
    first_added_message_id = MessageId::min();
  }
  MessagesManager::FoundMessages found_messages;
  auto &result = found_messages.message_full_ids;
  int32 added_message_count = 0;
  MessageId next_offset_message_id;
  for (auto &message : messages) {
    auto message_id = MessageId::get_message_id(message, false);
    next_offset_message_id = message_id;
    auto new_message_full_id =
        td_->messages_manager_->on_get_message(DialogId(), std::move(message), false, false, "on_get_call_messages");
    if (new_message_full_id == MessageFullId()) {
      continue;
    }

    result.push_back(new_message_full_id);
    added_message_count++;

    CHECK(message_id == new_message_full_id.get_message_id());
    CHECK(message_id.is_valid());
    first_added_message_id = message_id;
  }
  if (total_count < added_message_count) {
    LOG(ERROR) << "Receive total_count = " << total_count << ", but added " << added_message_count
               << " messages out of " << messages.size();
    total_count = added_message_count;
  }
  if (G()->use_message_database()) {
    bool update_state = false;

    auto &old_message_count = calls_db_state_.message_count_by_index[call_message_search_filter_index(filter)];
    if (old_message_count != total_count) {
      LOG(INFO) << "Update calls database message count to " << total_count;
      old_message_count = total_count;
      update_state = true;
    }

    auto &old_first_db_message_id =
        calls_db_state_.first_calls_database_message_id_by_index[call_message_search_filter_index(filter)];
    bool from_the_end = !from_message_id.is_valid() || from_message_id >= MessageId::max();
    LOG(INFO) << "Have from_the_end = " << from_the_end << ", old_first_db_message_id = " << old_first_db_message_id
              << ", first_added_message_id = " << first_added_message_id << ", from_message_id = " << from_message_id;
    if ((from_the_end || (old_first_db_message_id.is_valid() && old_first_db_message_id <= from_message_id)) &&
        (!old_first_db_message_id.is_valid() || first_added_message_id < old_first_db_message_id)) {
      LOG(INFO) << "Update calls database first message to " << first_added_message_id;
      old_first_db_message_id = first_added_message_id;
      update_state = true;
    }
    if (update_state) {
      save_calls_db_state();
    }
  }
  found_messages.total_count = total_count;
  if (next_offset_message_id.is_valid()) {
    found_messages.next_offset = PSTRING() << next_offset_message_id.get_server_message_id().get();
  }
  promise.set_value(td_->messages_manager_->get_found_messages_object(found_messages, "on_get_call_messages"));
}

void MessageQueryManager::check_search_posts_flood(
    const string &query, Promise<td_api::object_ptr<td_api::publicPostSearchLimits>> promise) {
  td_->create_handler<CheckSearchPostsFloodQuery>(std::move(promise))->send(query);
}

void MessageQueryManager::search_public_posts(const string &query, const string &offset_str, int32 limit,
                                              int64 star_count,
                                              Promise<td_api::object_ptr<td_api::foundPublicPosts>> &&promise) {
  TRY_STATUS_PROMISE(promise, check_limit(limit, false, MAX_SEARCH_MESSAGES, true));
  if (star_count < 0) {
    return promise.set_error(400, "Invalid number of Telegram Stars specified");
  }
  if (!td_->star_manager_->has_owned_star_count(star_count)) {
    return promise.set_error(400, "BALANCE_TOO_LOW");
  }
  TRY_RESULT_PROMISE(promise, offset, MessageSearchOffset::from_string(offset_str));

  td_->create_handler<SearchPublicPostsQuery>(std::move(promise))->send(query, offset, limit, star_count);
}

void MessageQueryManager::on_get_public_post_search_result(
    const string &hashtag, const MessageSearchOffset &old_offset, int32 limit, int64 star_count,
    telegram_api::object_ptr<telegram_api::searchPostsFlood> flood,
    vector<telegram_api::object_ptr<telegram_api::Message>> &&messages, int32 next_rate,
    Promise<td_api::object_ptr<td_api::foundPublicPosts>> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());

  SearchPostsFlood posts_flood(std::move(flood));
  vector<td_api::object_ptr<td_api::message>> result;
  MessageSearchOffset next_offset;
  for (auto &message : messages) {
    next_offset.update_from_message(message);

    auto message_full_id = td_->messages_manager_->on_get_message(DialogId(), std::move(message), false, false,
                                                                  "on_get_public_post_search_result");
    auto message_object =
        td_->messages_manager_->get_message_object(message_full_id, "on_get_public_post_search_result");
    if (message_object != nullptr) {
      result.push_back(std::move(message_object));
    }
  }
  string next_offset_str;
  if (!result.empty()) {
    if (next_rate > 0) {
      next_offset.date_ = next_rate;
    }
    next_offset_str = next_offset.to_string();
  }
  td_->star_manager_->add_pending_owned_star_count(star_count, !posts_flood.is_free());

  promise.set_value(td_api::make_object<td_api::foundPublicPosts>(
      std::move(result), next_offset_str, posts_flood.get_public_post_search_limits_object(), false));
}

void MessageQueryManager::search_hashtag_posts(string hashtag, string offset_str, int32 limit,
                                               Promise<td_api::object_ptr<td_api::foundMessages>> &&promise) {
  TRY_STATUS_PROMISE(promise, check_limit(limit, false, MAX_SEARCH_MESSAGES, true));

  TRY_RESULT_PROMISE(promise, offset, MessageSearchOffset::from_string(offset_str));

  bool is_cashtag = false;
  if (hashtag[0] == '#' || hashtag[0] == '$') {
    is_cashtag = (hashtag[0] == '$');
    hashtag = hashtag.substr(1);
  }
  if (hashtag.empty()) {
    return promise.set_value(td_->messages_manager_->get_found_messages_object({}, "search_hashtag_posts"));
  }
  send_closure(is_cashtag ? td_->cashtag_search_hints_ : td_->hashtag_search_hints_, &HashtagHints::hashtag_used,
               hashtag);

  td_->create_handler<SearchPostsQuery>(std::move(promise))
      ->send(PSTRING() << (is_cashtag ? '$' : '#') << hashtag, offset, limit);
}

void MessageQueryManager::on_get_hashtag_search_result(
    const string &hashtag, const MessageSearchOffset &old_offset, int32 limit, int32 total_count,
    vector<telegram_api::object_ptr<telegram_api::Message>> &&messages, int32 next_rate,
    Promise<td_api::object_ptr<td_api::foundMessages>> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());

  MessagesManager::FoundMessages found_messages;
  auto &result = found_messages.message_full_ids;
  MessageSearchOffset next_offset;
  for (auto &message : messages) {
    next_offset.update_from_message(message);

    auto new_message_full_id =
        td_->messages_manager_->on_get_message(DialogId(), std::move(message), false, false, "search hashtag");
    if (new_message_full_id != MessageFullId()) {
      result.push_back(new_message_full_id);
    } else {
      total_count--;
    }
  }
  if (total_count < static_cast<int32>(result.size())) {
    LOG(ERROR) << "Receive " << result.size() << " valid messages out of " << total_count << " in " << messages.size()
               << " messages";
    total_count = static_cast<int32>(result.size());
  }
  found_messages.total_count = total_count;
  if (!result.empty()) {
    if (next_rate > 0) {
      next_offset.date_ = next_rate;
    }
    found_messages.next_offset = next_offset.to_string();
  }
  promise.set_value(td_->messages_manager_->get_found_messages_object(found_messages, "on_get_hashtag_search_result"));
}

void MessageQueryManager::search_dialog_recent_location_messages(
    DialogId dialog_id, int32 limit, Promise<td_api::object_ptr<td_api::messages>> &&promise) {
  LOG(INFO) << "Search recent location messages in " << dialog_id << " with limit " << limit;

  TRY_STATUS_PROMISE(promise, check_limit(limit, false, MAX_SEARCH_MESSAGES, true));

  TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, true, AccessRights::Read,
                                                                        "search_dialog_recent_location_messages"));

  switch (dialog_id.get_type()) {
    case DialogType::User:
    case DialogType::Chat:
    case DialogType::Channel:
      return td_->create_handler<GetRecentLocationsQuery>(std::move(promise))->send(dialog_id, limit);
    case DialogType::SecretChat:
      return promise.set_value(td_->messages_manager_->get_messages_object(0, dialog_id, {}, false,
                                                                           "search_dialog_recent_location_messages"));
    default:
      UNREACHABLE();
      promise.set_error(500, "Message search is not supported");
  }
}

void MessageQueryManager::on_get_recent_locations(DialogId dialog_id, int32 limit, int32 total_count,
                                                  vector<telegram_api::object_ptr<telegram_api::Message>> &&messages,
                                                  Promise<td_api::object_ptr<td_api::messages>> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());

  LOG(INFO) << "Receive " << messages.size() << " recent locations in " << dialog_id;
  vector<MessageId> message_ids;
  for (auto &message : messages) {
    auto new_message_full_id =
        td_->messages_manager_->on_get_message(dialog_id, std::move(message), false, false, "on_get_recent_locations");
    if (new_message_full_id != MessageFullId()) {
      message_ids.push_back(new_message_full_id.get_message_id());
    } else {
      total_count--;
    }
  }
  if (total_count < static_cast<int32>(message_ids.size())) {
    LOG(ERROR) << "Receive " << message_ids.size() << " valid messages out of " << total_count << " in "
               << messages.size() << " messages";
    total_count = static_cast<int32>(message_ids.size());
  }
  auto result =
      td_->messages_manager_->get_messages_object(total_count, dialog_id, message_ids, true, "on_get_recent_locations");
  td::remove_if(result->messages_, [&](const auto &message) {
    if (message->content_->get_id() != td_api::messageLiveLocation::ID) {
      result->total_count_--;
      return true;
    }
    return false;
  });

  promise.set_value(std::move(result));
}

void MessageQueryManager::get_dialog_message_count(DialogId dialog_id,
                                                   const td_api::object_ptr<td_api::MessageTopic> &topic_id,
                                                   MessageSearchFilter filter, bool return_local,
                                                   Promise<int32> &&promise) {
  auto query_promise = PromiseCreator::lambda([promise = std::move(promise)](Result<vector<int32>> r_counts) mutable {
    TRY_RESULT_PROMISE(promise, counts, std::move(r_counts));
    CHECK(counts.size() == 1);
    promise.set_value(std::move(counts[0]));
  });
  get_dialog_message_counts(dialog_id, topic_id, {filter}, return_local, std::move(query_promise));
}

int32 MessageQueryManager::get_dialog_message_count_local(DialogId dialog_id, const MessageTopic &message_topic,
                                                          MessageSearchFilter filter) const {
  if (message_topic.is_saved_messages()) {
    if (filter == MessageSearchFilter::UnreadMention || filter == MessageSearchFilter::UnreadReaction ||
        filter == MessageSearchFilter::UnreadPollVote || filter == MessageSearchFilter::FailedToSend) {
      return 0;
    }
    return -1;
  }
  if (!message_topic.is_empty()) {
    if ((filter == MessageSearchFilter::UnreadMention || filter == MessageSearchFilter::UnreadPollVote) &&
        message_topic.is_monoforum()) {
      return 0;
    }
    if (filter == MessageSearchFilter::FailedToSend) {
      // TODO
      return 0;
    }
    return -1;
  }

  return td_->messages_manager_->get_dialog_message_count_local(dialog_id, filter);
}

static Promise<vector<int32>> get_merged_message_counts_promise(vector<MessageSearchFilter> filters,
                                                                vector<int32> counts,
                                                                vector<MessageSearchFilter> queried_filters,
                                                                Promise<vector<int32>> &&promise) {
  return PromiseCreator::lambda([filters = std::move(filters), counts = std::move(counts),
                                 queried_filters = std::move(queried_filters),
                                 promise = std::move(promise)](Result<vector<int32>> r_queried_counts) mutable {
    TRY_RESULT_PROMISE(promise, queried_counts, std::move(r_queried_counts));
    CHECK(queried_counts.size() == queried_filters.size());
    for (size_t i = 0; i < queried_filters.size(); i++) {
      for (size_t j = 0; j < filters.size(); j++) {
        if (filters[j] == queried_filters[i]) {
          counts[j] = queried_counts[i];
        }
      }
    }
    promise.set_value(std::move(counts));
  });
}

void MessageQueryManager::get_dialog_message_counts(DialogId dialog_id,
                                                    const td_api::object_ptr<td_api::MessageTopic> &topic_id,
                                                    vector<MessageSearchFilter> filters, bool return_local,
                                                    Promise<vector<int32>> &&promise) {
  TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, true, AccessRights::Read,
                                                                        "get_dialog_message_counts"));

  if (td::contains(filters, MessageSearchFilter::Empty)) {
    return promise.set_error(400, "Can't use searchMessagesFilterEmpty");
  }
  TRY_RESULT_PROMISE(promise, message_topic, MessageTopic::get_message_topic(td_, dialog_id, topic_id));

  auto counts = transform(filters, [this, dialog_id, &message_topic](MessageSearchFilter filter) {
    return get_dialog_message_count_local(dialog_id, message_topic, filter);
  });

  vector<MessageSearchFilter> server_filters;
  vector<MessageSearchFilter> topic_unread_filters;
  if (!return_local && dialog_id.get_type() != DialogType::SecretChat) {
    for (size_t i = 0; i < filters.size(); i++) {
      auto filter = filters[i];
      if (counts[i] != -1 || filter == MessageSearchFilter::FailedToSend) {
        continue;
      }
      bool is_topic_unread_filter = !message_topic.is_empty() && (filter == MessageSearchFilter::UnreadMention ||
                                                                  filter == MessageSearchFilter::UnreadReaction ||
                                                                  filter == MessageSearchFilter::UnreadPollVote);
      auto &query_filters = is_topic_unread_filter ? topic_unread_filters : server_filters;
      if (!td::contains(query_filters, filter)) {
        query_filters.push_back(filter);
      }
    }
  }
  if (server_filters.empty() && topic_unread_filters.empty()) {
    return promise.set_value(std::move(counts));
  }
  if (message_topic.is_thread()) {
    return promise.set_error(400, "The specified topic type is unsupported");
  }

  if (topic_unread_filters.empty()) {
    return get_dialog_message_counts_from_server(
        dialog_id, message_topic, server_filters,
        get_merged_message_counts_promise(std::move(filters), std::move(counts), server_filters, std::move(promise)));
  }
  if (!server_filters.empty()) {
    promise = PromiseCreator::lambda([actor_id = actor_id(this), dialog_id, message_topic, filters,
                                      server_filters = std::move(server_filters),
                                      promise = std::move(promise)](Result<vector<int32>> r_counts) mutable {
      TRY_RESULT_PROMISE(promise, counts, std::move(r_counts));
      auto query_promise =
          get_merged_message_counts_promise(std::move(filters), std::move(counts), server_filters, std::move(promise));
      send_closure(actor_id, &MessageQueryManager::get_dialog_message_counts_from_server, dialog_id,
                   std::move(message_topic), std::move(server_filters), std::move(query_promise));
    });
  }
  get_topic_unread_message_counts(dialog_id, message_topic, topic_unread_filters,
                                  get_merged_message_counts_promise(std::move(filters), std::move(counts),
                                                                    topic_unread_filters, std::move(promise)));
}

void MessageQueryManager::get_topic_unread_message_counts(DialogId dialog_id, const MessageTopic &message_topic,
                                                          vector<MessageSearchFilter> filters,
                                                          Promise<vector<int32>> &&promise) {
  if (message_topic.is_forum()) {
    auto query_promise =
        PromiseCreator::lambda([filters = std::move(filters), promise = std::move(promise)](
                                   Result<td_api::object_ptr<td_api::forumTopic>> r_forum_topic) mutable {
          TRY_RESULT_PROMISE(promise, forum_topic, std::move(r_forum_topic));
          if (forum_topic == nullptr) {
            return promise.set_error(400, "Topic not found");
          }
          promise.set_value(transform(filters, [&forum_topic](MessageSearchFilter filter) {
            switch (filter) {
              case MessageSearchFilter::UnreadMention:
                return forum_topic->unread_mention_count_;
              case MessageSearchFilter::UnreadReaction:
                return forum_topic->unread_reaction_count_;
              case MessageSearchFilter::UnreadPollVote:
                return forum_topic->unread_poll_vote_count_;
              default:
                UNREACHABLE();
                return 0;
            }
          }));
        });
    return td_->forum_topic_manager_->get_forum_topic(dialog_id, message_topic.get_forum_topic_id(),
                                                      std::move(query_promise));
  }

  CHECK(message_topic.is_monoforum());
  CHECK(filters.size() == 1 && filters[0] == MessageSearchFilter::UnreadReaction);
  auto query_promise = PromiseCreator::lambda(
      [promise = std::move(promise)](Result<td_api::object_ptr<td_api::directMessagesChatTopic>> r_topic) mutable {
        TRY_RESULT_PROMISE(promise, topic, std::move(r_topic));
        if (topic == nullptr) {
          return promise.set_error(400, "Topic not found");
        }
        promise.set_value(vector<int32>{narrow_cast<int32>(topic->unread_reaction_count_)});
      });
  td_->saved_messages_manager_->get_monoforum_topic(dialog_id, message_topic.get_monoforum_saved_messages_topic_id(),
                                                    std::move(query_promise));
}

void MessageQueryManager::get_dialog_message_counts_from_server(DialogId dialog_id, MessageTopic message_topic,
                                                                vector<MessageSearchFilter> filters,
                                                                Promise<vector<int32>> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());
  LOG(INFO) << "Get number of messages in " << dialog_id << " with " << message_topic << " filtered by " << filters
            << " from the server";

  switch (dialog_id.get_type()) {
    case DialogType::User:
    case DialogType::Chat:
    case DialogType::Channel:
      td_->create_handler<GetSearchCountersQuery>(std::move(promise))
          ->send(dialog_id, message_topic, std::move(filters));
      break;
    case DialogType::None:
    case DialogType::SecretChat:
    default:
      UNREACHABLE();
  }
}

void MessageQueryManager::get_dialog_message_position_from_server(DialogId dialog_id, MessageTopic message_topic,
                                                                  MessageSearchFilter filter, MessageId message_id,
                                                                  Promise<int32> &&promise) {
  if (filter == MessageSearchFilter::UnreadMention || filter == MessageSearchFilter::UnreadReaction ||
      filter == MessageSearchFilter::UnreadPollVote || filter == MessageSearchFilter::FailedToSend) {
    return promise.set_error(400, "The filter is not supported");
  }

  td_->create_handler<GetMessagePositionQuery>(std::move(promise))->send(dialog_id, message_id, filter, message_topic);
}

void MessageQueryManager::report_music_listen(FileId file_id, int32 duration, Promise<Unit> &&promise) {
  if (duration < 0) {
    return promise.set_error(400, "Invalid duration specified");
  }
  auto file_view = td_->file_manager_->get_file_view(file_id);
  if (file_view.empty()) {
    return promise.set_error(400, "Invalid file identifier specified");
  }
  if (file_view.is_encrypted()) {
    return promise.set_value(Unit());
  }
  const auto *main_remote_location = file_view.get_main_remote_location();
  if (main_remote_location == nullptr || main_remote_location->is_web() || !main_remote_location->is_document()) {
    return promise.set_value(Unit());
  }
  if (duration < 3) {
    return promise.set_value(Unit());
  }
  td_->create_handler<ReportMusicListenQuery>(std::move(promise))
      ->send(main_remote_location->as_input_document(), duration);
}

void MessageQueryManager::send_message_view_metrics(DialogId dialog_id, MessageId message_id, int32 time_in_view_ms,
                                                    int32 active_time_in_view_ms,
                                                    int32 height_to_viewport_ratio_per_mille,
                                                    int32 seen_range_ratio_per_mille, MessageSource source,
                                                    td_api::object_ptr<td_api::newsfeedRecommendation> &&recommendation,
                                                    Promise<Unit> &&promise) {
  TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, true, AccessRights::Read,
                                                                        "send_message_view_metrics"));
  if (time_in_view_ms < 0 || time_in_view_ms > MAX_TIME_IN_VIEW_MS || active_time_in_view_ms < 0 ||
      active_time_in_view_ms > time_in_view_ms || height_to_viewport_ratio_per_mille < 0 ||
      seen_range_ratio_per_mille < 0 || seen_range_ratio_per_mille > 1000) {
    return promise.set_error(400, "Invalid metrics specified");
  }
  TRY_STATUS_PROMISE(promise, NewsFeedManager::check_news_feed_recommendation(recommendation));
  if (dialog_id.get_type() == DialogType::SecretChat || !message_id.is_server() || time_in_view_ms < 300 ||
      !td_->messages_manager_->have_message_force({dialog_id, message_id}, "send_message_view_metrics")) {
    return promise.set_value(Unit());
  }
  MessageViewMetrics metrics;
  metrics.message_id_ = message_id;
  metrics.time_in_view_ms_ = time_in_view_ms;
  metrics.active_time_in_view_ms_ = active_time_in_view_ms;
  metrics.height_to_viewport_ratio_per_mille_ = height_to_viewport_ratio_per_mille;
  metrics.seen_range_ratio_per_mille_ = seen_range_ratio_per_mille;
  if (recommendation != nullptr) {
    metrics.recommendation_id_ = recommendation->recommendation_id_;
    metrics.recommendation_rank_ = recommendation->rank_;
    metrics.recommendation_role_ = td_->news_feed_manager_->get_recommendation_role(
        {dialog_id, message_id}, source, metrics.recommendation_id_, metrics.recommendation_rank_);
  }
  metrics.surface_ = td_->news_feed_manager_->get_surface(dialog_id, source);
  metrics.event_time_ = G()->unix_time();

  pending_message_view_metrics_[dialog_id].push_back(std::move(metrics));
  send_message_view_metrics_timeout_.add_timeout_in(dialog_id.get(), 5.0);

  promise.set_value(Unit());
}

void MessageQueryManager::on_send_message_view_metrics_timeout_callback(void *message_query_manager_ptr,
                                                                        int64 dialog_id_int) {
  if (G()->close_flag()) {
    return;
  }

  auto message_query_manager = static_cast<MessageQueryManager *>(message_query_manager_ptr);
  send_closure_later(message_query_manager->actor_id(message_query_manager),
                     &MessageQueryManager::send_message_view_metrics_timeout, DialogId(dialog_id_int));
}

void MessageQueryManager::send_message_view_metrics_timeout(DialogId dialog_id) {
  if (G()->close_flag()) {
    return;
  }

  auto it = pending_message_view_metrics_.find(dialog_id);
  if (it == pending_message_view_metrics_.end()) {
    return;
  }
  vector<MessageViewMetrics> metrics;
  for (auto &input_metric : it->second) {
    CHECK(input_metric.message_id_.is_server());
    auto metric_it = std::find_if(metrics.begin(), metrics.end(), [&input_metric](const MessageViewMetrics &metric) {
      return metric.message_id_ == input_metric.message_id_ &&
             metric.recommendation_id_ == input_metric.recommendation_id_ &&
             metric.recommendation_rank_ == input_metric.recommendation_rank_ &&
             metric.recommendation_role_ == input_metric.recommendation_role_ &&
             metric.surface_ == input_metric.surface_;
    });
    if (metric_it == metrics.end()) {
      metrics.push_back(std::move(input_metric));
      continue;
    }
    auto &metric = *metric_it;
    auto add_time = [](int32 &time, int32 added_time) {
      // both times are at most MAX_TIME_IN_VIEW_MS, so the sum fits in int32
      time = min(time + added_time, MAX_TIME_IN_VIEW_MS);
    };
    add_time(metric.time_in_view_ms_, input_metric.time_in_view_ms_);
    add_time(metric.active_time_in_view_ms_, input_metric.active_time_in_view_ms_);
    metric.height_to_viewport_ratio_per_mille_ =
        max(metric.height_to_viewport_ratio_per_mille_, input_metric.height_to_viewport_ratio_per_mille_);
    metric.seen_range_ratio_per_mille_ =
        max(metric.seen_range_ratio_per_mille_, input_metric.seen_range_ratio_per_mille_);
    metric.event_time_ = max(metric.event_time_, input_metric.event_time_);
  }
  pending_message_view_metrics_.erase(it);

  vector<telegram_api::object_ptr<telegram_api::inputMessageReadMetric>> input_metrics;
  for (const auto &metric : metrics) {
    int32 flags = telegram_api::inputMessageReadMetric::EVENT_TIME_MASK;
    if (metric.recommendation_id_ != 0) {
      flags |= telegram_api::inputMessageReadMetric::RECOMMENDATION_ID_MASK |
               telegram_api::inputMessageReadMetric::RECOMMENDATION_RANK_MASK;
    }
    input_metrics.push_back(telegram_api::make_object<telegram_api::inputMessageReadMetric>(
        metric.message_id_.get_server_message_id().get(), Random::secure_int64(), metric.time_in_view_ms_,
        metric.active_time_in_view_ms_, metric.height_to_viewport_ratio_per_mille_, metric.seen_range_ratio_per_mille_,
        flags, metric.recommendation_id_, metric.recommendation_rank_, metric.recommendation_role_, metric.surface_,
        metric.event_time_));
  }
  td_->create_handler<ReportReadMetricsQuery>()->send(dialog_id, std::move(input_metrics));
}

void MessageQueryManager::get_message_read_date_from_server(
    MessageFullId message_full_id, Promise<td_api::object_ptr<td_api::MessageReadDate>> &&promise) {
  td_->create_handler<GetOutboxReadDateQuery>(std::move(promise))
      ->send(message_full_id.get_dialog_id(), message_full_id.get_message_id());
}

void MessageQueryManager::get_message_viewers(MessageFullId message_full_id,
                                              Promise<td_api::object_ptr<td_api::messageViewers>> &&promise) {
  TRY_STATUS_PROMISE(promise, td_->messages_manager_->can_get_message_viewers(message_full_id));

  auto query_promise = PromiseCreator::lambda([actor_id = actor_id(this), dialog_id = message_full_id.get_dialog_id(),
                                               promise = std::move(promise)](Result<MessageViewers> result) mutable {
    if (result.is_error()) {
      return promise.set_error(result.move_as_error());
    }
    send_closure(actor_id, &MessageQueryManager::on_get_message_viewers, dialog_id, result.move_as_ok(), false,
                 std::move(promise));
  });

  td_->create_handler<GetMessageReadParticipantsQuery>(std::move(query_promise))
      ->send(message_full_id.get_dialog_id(), message_full_id.get_message_id());
}

void MessageQueryManager::on_get_message_viewers(DialogId dialog_id, MessageViewers message_viewers, bool is_recursive,
                                                 Promise<td_api::object_ptr<td_api::messageViewers>> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());
  if (!is_recursive) {
    bool need_participant_list = false;
    for (auto user_id : message_viewers.get_user_ids()) {
      if (!td_->user_manager_->have_user_force(user_id, "on_get_message_viewers")) {
        need_participant_list = true;
      }
    }
    if (need_participant_list) {
      auto query_promise =
          PromiseCreator::lambda([actor_id = actor_id(this), dialog_id, message_viewers = std::move(message_viewers),
                                  promise = std::move(promise)](Unit result) mutable {
            send_closure(actor_id, &MessageQueryManager::on_get_message_viewers, dialog_id, std::move(message_viewers),
                         true, std::move(promise));
          });

      switch (dialog_id.get_type()) {
        case DialogType::Chat:
          return td_->chat_manager_->reload_chat_full(dialog_id.get_chat_id(), std::move(query_promise),
                                                      "on_get_message_viewers");
        case DialogType::Channel:
          return td_->dialog_participant_manager_->get_channel_participants(
              dialog_id.get_channel_id(), ChannelParticipantFilter::recent(), string(), 0, 200, 200,
              PromiseCreator::lambda([query_promise = std::move(query_promise)](DialogParticipants) mutable {
                query_promise.set_value(Unit());
              }));
        default:
          UNREACHABLE();
          return;
      }
    }
  }
  promise.set_value(message_viewers.get_message_viewers_object(td_->user_manager_.get()));
}

void MessageQueryManager::view_messages(DialogId dialog_id, const vector<MessageId> &message_ids,
                                        bool increment_view_counter) {
  const size_t MAX_MESSAGE_VIEWS = 100;  // server-side limit
  vector<MessageId> viewed_message_ids;
  viewed_message_ids.reserve(min(message_ids.size(), MAX_MESSAGE_VIEWS));
  for (auto message_id : message_ids) {
    MessageFullId message_full_id{dialog_id, message_id};
    if (!being_reloaded_views_message_full_ids_.insert(message_full_id).second) {
      if (!increment_view_counter || !need_view_counter_increment_message_full_ids_.insert(message_full_id).second) {
        continue;
      }
    } else if (increment_view_counter) {
      need_view_counter_increment_message_full_ids_.insert(message_full_id);
    }
    viewed_message_ids.push_back(message_id);
    if (viewed_message_ids.size() >= MAX_MESSAGE_VIEWS) {
      td_->create_handler<GetMessagesViewsQuery>()->send(dialog_id, std::move(viewed_message_ids),
                                                         increment_view_counter);
      viewed_message_ids.clear();
    }
  }
  if (!viewed_message_ids.empty()) {
    td_->create_handler<GetMessagesViewsQuery>()->send(dialog_id, std::move(viewed_message_ids),
                                                       increment_view_counter);
  }
}

void MessageQueryManager::finish_get_message_views(DialogId dialog_id, const vector<MessageId> &message_ids) {
  for (auto message_id : message_ids) {
    MessageFullId message_full_id{dialog_id, message_id};
    being_reloaded_views_message_full_ids_.erase(message_full_id);
    need_view_counter_increment_message_full_ids_.erase(message_full_id);
  }
}

void MessageQueryManager::queue_message_reactions_reload(MessageFullId message_full_id) {
  auto dialog_id = message_full_id.get_dialog_id();
  CHECK(dialog_id.is_valid());
  auto message_id = message_full_id.get_message_id();
  CHECK(message_id.is_valid());
  being_reloaded_reactions_[dialog_id].message_ids.insert(message_id);
  try_reload_message_reactions(dialog_id, false);
}

void MessageQueryManager::queue_message_reactions_reload(DialogId dialog_id, const vector<MessageId> &message_ids) {
  LOG(INFO) << "Queue reload of reactions in " << message_ids << " in " << dialog_id;
  auto &message_ids_to_reload = being_reloaded_reactions_[dialog_id].message_ids;
  for (auto &message_id : message_ids) {
    CHECK(message_id.is_valid());
    message_ids_to_reload.insert(message_id);
  }
  try_reload_message_reactions(dialog_id, false);
}

void MessageQueryManager::try_reload_message_reactions(DialogId dialog_id, bool is_finished) {
  if (G()->close_flag()) {
    return;
  }

  auto it = being_reloaded_reactions_.find(dialog_id);
  if (it == being_reloaded_reactions_.end()) {
    return;
  }
  if (is_finished) {
    CHECK(it->second.is_request_sent);
    it->second.is_request_sent = false;

    if (it->second.message_ids.empty()) {
      being_reloaded_reactions_.erase(it);
      return;
    }
  } else if (it->second.is_request_sent) {
    return;
  }

  CHECK(!it->second.message_ids.empty());
  CHECK(!it->second.is_request_sent);

  it->second.is_request_sent = true;

  static constexpr size_t MAX_MESSAGE_IDS = 100;  // server-side limit
  vector<MessageId> message_ids;
  for (auto message_id_it = it->second.message_ids.begin();
       message_id_it != it->second.message_ids.end() && message_ids.size() < MAX_MESSAGE_IDS; ++message_id_it) {
    auto message_id = *message_id_it;
    if (!has_message_pending_read_reactions({dialog_id, message_id})) {
      message_ids.push_back(message_id);
    }
  }
  for (auto message_id : message_ids) {
    it->second.message_ids.erase(message_id);
  }

  if (!td_->dialog_manager_->have_input_peer(dialog_id, false, AccessRights::Read) || message_ids.empty()) {
    create_actor<SleepActor>("RetryReloadMessageReactionsActor", 0.2, [actor_id = actor_id(this), dialog_id]() mutable {
      send_closure(actor_id, &MessageQueryManager::try_reload_message_reactions, dialog_id, true);
    }).release();
    return;
  }

  for (const auto &message_id : message_ids) {
    CHECK(message_id.is_server());
  }

  td_->create_handler<GetMessagesReactionsQuery>()->send(dialog_id, std::move(message_ids));
}

void MessageQueryManager::get_paid_message_reaction_senders(
    DialogId dialog_id, Promise<td_api::object_ptr<td_api::messageSenders>> &&promise) {
  MultiPromiseActorSafe mpas{"GetPaidMessageReactionSendersMultiPromiseActor"};
  mpas.add_promise(PromiseCreator::lambda(
      [actor_id = actor_id(this), dialog_id, promise = std::move(promise)](Result<Unit> &&result) mutable {
        if (result.is_error()) {
          promise.set_error(result.move_as_error());
        } else {
          send_closure_later(actor_id, &MessageQueryManager::do_get_paid_message_reaction_senders, dialog_id,
                             std::move(promise));
        }
      }));
  auto lock = mpas.get_promise();
  td_->chat_manager_->load_created_public_broadcasts(mpas.get_promise());
  td_->user_manager_->get_me(mpas.get_promise());
  lock.set_value(Unit());
}

void MessageQueryManager::do_get_paid_message_reaction_senders(
    DialogId dialog_id, Promise<td_api::object_ptr<td_api::messageSenders>> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());
  TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, false, AccessRights::Read,
                                                                        "do_get_paid_message_reaction_senders"));
  if (!td_->dialog_manager_->is_broadcast_channel(dialog_id)) {
    return promise.set_value(td_api::make_object<td_api::messageSenders>());
  }
  CHECK(td_->chat_manager_->are_created_public_broadcasts_inited());
  auto senders = td_api::make_object<td_api::messageSenders>();
  const auto &created_public_broadcasts = td_->chat_manager_->get_created_public_broadcasts();
  auto add_sender = [&senders, td = td_](DialogId dialog_id) {
    senders->senders_.push_back(get_message_sender_object(td, dialog_id, "add_sender"));
    senders->total_count_++;
  };
  add_sender(td_->dialog_manager_->get_my_dialog_id());

  std::multimap<int64, ChannelId> sorted_channel_ids;
  for (auto channel_id : created_public_broadcasts) {
    int64 score = td_->chat_manager_->get_channel_participant_count(channel_id);
    sorted_channel_ids.emplace(-score, channel_id);
  };
  for (auto &channel_id : sorted_channel_ids) {
    add_sender(DialogId(channel_id.second));
  }
  return promise.set_value(std::move(senders));
}

void MessageQueryManager::summarize_message_text(MessageFullId message_full_id, const string &to_language_code,
                                                 string tone,
                                                 Promise<td_api::object_ptr<td_api::formattedText>> &&promise) {
  auto dialog_id = message_full_id.get_dialog_id();
  TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, false, AccessRights::Read,
                                                                        "summarize_message_text"));
  if (!td_->messages_manager_->have_message_force(message_full_id, "summarize_message_text")) {
    return promise.set_error(400, "Message not found");
  }
  TRY_STATUS_PROMISE(promise, TranslationManager::check_tone(tone));
  auto message_id = message_full_id.get_message_id();
  if (!message_id.is_server()) {
    return promise.set_error(400, "Message can't be summarized");
  }
  td_->create_handler<SummarizeTextQuery>(std::move(promise))->send(dialog_id, message_id, to_language_code, tone);
}

void MessageQueryManager::add_to_do_list_tasks(MessageFullId message_full_id,
                                               vector<td_api::object_ptr<td_api::inputChecklistTask>> &&tasks,
                                               Promise<Unit> &&promise) {
  auto dialog_id = message_full_id.get_dialog_id();
  if (!td_->messages_manager_->can_add_message_tasks(message_full_id, static_cast<int32>(tasks.size()))) {
    return promise.set_error(400, "Can't add the checklist tasks to the message");
  }
  vector<ToDoItem> items;
  for (auto &task : tasks) {
    TRY_RESULT_PROMISE(promise, item, ToDoItem::get_to_do_item(td_, dialog_id, std::move(task)));
    items.push_back(std::move(item));
  }
  if (items.empty()) {
    return promise.set_error(400, "The list of new tasks must be non-empty");
  }
  td_->create_handler<AppendToDoListQuery>(std::move(promise))
      ->send(dialog_id, message_full_id.get_message_id(), items);
}

void MessageQueryManager::mark_to_do_list_tasks_as_done(MessageFullId message_full_id, vector<int32> done_task_ids,
                                                        vector<int32> not_done_task_ids, Promise<Unit> &&promise) {
  auto dialog_id = message_full_id.get_dialog_id();
  if (!td_->messages_manager_->can_mark_message_tasks_as_done(message_full_id)) {
    return promise.set_error(400, "Can't mark tasks as done in the message");
  }
  td_->create_handler<ToggleToDoCompletedQuery>(std::move(promise))
      ->send(dialog_id, message_full_id.get_message_id(), std::move(done_task_ids), std::move(not_done_task_ids));
}

void MessageQueryManager::get_discussion_message(DialogId dialog_id, MessageId message_id, DialogId expected_dialog_id,
                                                 MessageId expected_message_id, Promise<MessageThreadInfo> &&promise) {
  td_->create_handler<GetDiscussionMessageQuery>(std::move(promise))
      ->send(dialog_id, message_id, expected_dialog_id, expected_message_id);
}

void MessageQueryManager::process_discussion_message(
    telegram_api::object_ptr<telegram_api::messages_discussionMessage> &&result, DialogId dialog_id,
    MessageId message_id, DialogId expected_dialog_id, MessageId expected_message_id,
    Promise<MessageThreadInfo> promise) {
  LOG(INFO) << "Receive discussion message for " << message_id << " in " << dialog_id << " with expected "
            << expected_message_id << " in " << expected_dialog_id << ": " << to_string(result);
  td_->user_manager_->on_get_users(std::move(result->users_), "process_discussion_message");
  td_->chat_manager_->on_get_chats(std::move(result->chats_), "process_discussion_message");

  for (auto &message : result->messages_) {
    if (td_->messages_manager_->need_channel_difference_to_add_message(expected_dialog_id, message)) {
      auto max_message_id = MessageId::get_max_message_id(result->messages_);
      return td_->messages_manager_->run_after_channel_difference(
          expected_dialog_id, max_message_id,
          PromiseCreator::lambda([actor_id = actor_id(this), result = std::move(result), dialog_id, message_id,
                                  expected_dialog_id, expected_message_id,
                                  promise = std::move(promise)](Result<Unit> &&r_result) mutable {
            if (r_result.is_error()) {
              promise.set_error(r_result.move_as_error());
            } else {
              send_closure(actor_id, &MessageQueryManager::process_discussion_message_impl, std::move(result),
                           dialog_id, message_id, expected_dialog_id, expected_message_id, std::move(promise));
            }
          }),
          "process_discussion_message");
    }
  }

  process_discussion_message_impl(std::move(result), dialog_id, message_id, expected_dialog_id, expected_message_id,
                                  std::move(promise));
}

void MessageQueryManager::process_discussion_message_impl(
    telegram_api::object_ptr<telegram_api::messages_discussionMessage> &&result, DialogId dialog_id,
    MessageId message_id, DialogId expected_dialog_id, MessageId expected_message_id,
    Promise<MessageThreadInfo> promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());

  MessageThreadInfo message_thread_info;
  message_thread_info.dialog_id = expected_dialog_id;
  message_thread_info.unread_message_count = max(0, result->unread_count_);
  MessageId top_message_id;
  for (auto &message : result->messages_) {
    auto message_full_id = td_->messages_manager_->on_get_message(expected_dialog_id, std::move(message), false, false,
                                                                  "process_discussion_message_impl");
    if (message_full_id.get_message_id().is_valid()) {
      message_thread_info.message_ids.push_back(message_full_id.get_message_id());
      if (message_full_id.get_message_id() == expected_message_id) {
        top_message_id = expected_message_id;
      }
    }
  }
  if (!message_thread_info.message_ids.empty() && !top_message_id.is_valid()) {
    top_message_id = message_thread_info.message_ids.back();
  }
  auto max_message_id = MessageId(ServerMessageId(result->max_id_));
  auto last_read_inbox_message_id = MessageId(ServerMessageId(result->read_inbox_max_id_));
  auto last_read_outbox_message_id = MessageId(ServerMessageId(result->read_outbox_max_id_));
  if (top_message_id.is_valid()) {
    td_->messages_manager_->on_update_read_message_comments(expected_dialog_id, top_message_id, max_message_id,
                                                            last_read_inbox_message_id, last_read_outbox_message_id,
                                                            message_thread_info.unread_message_count);
  }
  if (expected_dialog_id != dialog_id) {
    td_->messages_manager_->on_update_read_message_comments(dialog_id, message_id, max_message_id,
                                                            last_read_inbox_message_id, last_read_outbox_message_id,
                                                            message_thread_info.unread_message_count);
  }
  promise.set_value(std::move(message_thread_info));
}

void MessageQueryManager::get_emoji_game_info(Promise<td_api::object_ptr<td_api::stakeDiceState>> &&promise) {
  auto query_promise = PromiseCreator::lambda(
      [actor_id = actor_id(this), promise = std::move(promise)](
          Result<telegram_api::object_ptr<telegram_api::messages_EmojiGameInfo>> result) mutable {
        if (result.is_error()) {
          return promise.set_error(result.move_as_error());
        }
        send_closure(actor_id, &MessageQueryManager::on_get_emoji_game_info, result.move_as_ok(), std::move(promise));
      });
  td_->create_handler<GetEmojiGameInfoQuery>(std::move(query_promise))->send();
}

void MessageQueryManager::on_get_emoji_game_info(
    telegram_api::object_ptr<telegram_api::messages_EmojiGameInfo> &&result,
    Promise<td_api::object_ptr<td_api::stakeDiceState>> &&promise) {
  TRY_STATUS_PROMISE(promise, G()->close_status());
  on_update_emoji_game_info(std::move(result));
  CHECK(is_emoji_game_info_inited_);
  promise.set_value(emoji_game_info_.get_stake_dice_state_object(td_));
}

class MessageQueryManager::BlockMessageSenderFromRepliesOnServerLogEvent {
 public:
  MessageId message_id_;
  bool delete_message_;
  bool delete_all_messages_;
  bool report_spam_;

  template <class StorerT>
  void store(StorerT &storer) const {
    BEGIN_STORE_FLAGS();
    STORE_FLAG(delete_message_);
    STORE_FLAG(delete_all_messages_);
    STORE_FLAG(report_spam_);
    END_STORE_FLAGS();

    td::store(message_id_, storer);
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    BEGIN_PARSE_FLAGS();
    PARSE_FLAG(delete_message_);
    PARSE_FLAG(delete_all_messages_);
    PARSE_FLAG(report_spam_);
    END_PARSE_FLAGS();

    td::parse(message_id_, parser);
  }
};

uint64 MessageQueryManager::save_block_message_sender_from_replies_on_server_log_event(MessageId message_id,
                                                                                       bool need_delete_message,
                                                                                       bool need_delete_all_messages,
                                                                                       bool report_spam) {
  BlockMessageSenderFromRepliesOnServerLogEvent log_event{message_id, need_delete_message, need_delete_all_messages,
                                                          report_spam};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::BlockMessageSenderFromRepliesOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::block_message_sender_from_replies_on_server(MessageId message_id, bool need_delete_message,
                                                                      bool need_delete_all_messages, bool report_spam,
                                                                      uint64 log_event_id, Promise<Unit> &&promise) {
  if (log_event_id == 0) {
    log_event_id = save_block_message_sender_from_replies_on_server_log_event(message_id, need_delete_message,
                                                                              need_delete_all_messages, report_spam);
  }

  td_->create_handler<BlockFromRepliesQuery>(get_erase_log_event_promise(log_event_id, std::move(promise)))
      ->send(message_id, need_delete_message, need_delete_all_messages, report_spam);
}

void MessageQueryManager::edit_ephemeral_message(
    DialogId dialog_id, UserId receiver_user_id, EphemeralMessageId ephemeral_message_id,
    td_api::object_ptr<td_api::ReplyMarkup> &&reply_markup,
    td_api::object_ptr<td_api::InputMessageContent> &&input_message_content, Promise<Unit> &&promise) {
  auto is_bot = td_->auth_manager_->is_bot();
  CHECK(is_bot);

  if (!td_->messages_manager_->is_bot_ephemeral_message_channel(dialog_id)) {
    TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, false, AccessRights::Write,
                                                                          "edit_ephemeral_message"));
  }
  TRY_RESULT_PROMISE(promise, new_reply_markup, get_inline_reply_markup(std::move(reply_markup), is_bot, true));
  if (input_message_content == nullptr) {
    td_->create_handler<EditEphemeralMessageQuery>(std::move(promise))
        ->send(dialog_id, receiver_user_id, ephemeral_message_id, false, nullptr, false, MessageContentUploadId(),
               InputMedia(), false, new_reply_markup);
    return;
  }
  int32 new_message_content_type = input_message_content->get_id();
  if (new_message_content_type == td_api::inputMessageText::ID) {
    TRY_RESULT_PROMISE(promise, input_message_text,
                       process_input_message_text(td_, dialog_id, std::move(input_message_content), is_bot));
    td_->create_handler<EditEphemeralMessageQuery>(std::move(promise))
        ->send(dialog_id, receiver_user_id, ephemeral_message_id, true, &input_message_text.text,
               input_message_text.disable_web_page_preview, MessageContentUploadId(),
               input_message_text.get_input_media_web_page(), input_message_text.show_above_text, new_reply_markup);
    return;
  }

  TRY_RESULT_PROMISE(promise, content,
                     get_input_message_content(dialog_id, std::move(input_message_content), td_, true));
  auto content_type = content.content->get_type();
  if (!is_editable_media_message_content(content_type) && content_type != MessageContentType::RichText) {
    return promise.set_error(400, "Unallowed message content specified");
  }
  if (!content.ttl.is_empty()) {
    return promise.set_error(400, "Can't enable self-destruction for media");
  }

  // files can't be uploaded to inaccessible chats, so upload them for the bot itself
  auto upload_dialog_id = td_->messages_manager_->is_bot_ephemeral_message_channel(dialog_id)
                              ? td_->dialog_manager_->get_my_dialog_id()
                              : dialog_id;
  auto upload_id =
      create_upload_message_content_query(upload_dialog_id, content.content.get(), MessageSelfDestructType(),
                                          content.emoji, false, false, upload_ephemeral_message_content_callback_);
  auto &query = edit_ephemeral_message_queries_[upload_id];
  query.dialog_id_ = dialog_id;
  query.receiver_user_id_ = receiver_user_id;
  query.ephemeral_message_id_ = ephemeral_message_id;
  query.reply_markup_ = std::move(new_reply_markup);
  query.content_ = std::move(content.content);
  query.invert_media_ = content.invert_media;
  query.promise_ = std::move(promise);
  start_upload_message_content(upload_id);
}

void MessageQueryManager::edit_ephemeral_message_caption(DialogId dialog_id, UserId receiver_user_id,
                                                         EphemeralMessageId ephemeral_message_id,
                                                         td_api::object_ptr<td_api::ReplyMarkup> &&reply_markup,
                                                         td_api::object_ptr<td_api::formattedText> &&input_caption,
                                                         bool invert_media, Promise<Unit> &&promise) {
  auto is_bot = td_->auth_manager_->is_bot();
  CHECK(is_bot);

  if (!td_->messages_manager_->is_bot_ephemeral_message_channel(dialog_id)) {
    TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, false, AccessRights::Write,
                                                                          "edit_ephemeral_message_caption"));
  }
  TRY_RESULT_PROMISE(promise, new_reply_markup, get_inline_reply_markup(std::move(reply_markup), is_bot, true));
  TRY_RESULT_PROMISE(promise, caption,
                     get_formatted_text(td_, dialog_id, std::move(input_caption), is_bot, true, false, false));

  td_->create_handler<EditEphemeralMessageQuery>(std::move(promise))
      ->send(dialog_id, receiver_user_id, ephemeral_message_id, true, &caption, false, MessageContentUploadId(),
             InputMedia(), invert_media, new_reply_markup);
}

void MessageQueryManager::edit_callback_query_message(
    int64 callback_query_id, bool anchor, bool noforwards, td_api::object_ptr<td_api::ReplyMarkup> &&reply_markup,
    td_api::object_ptr<td_api::InputMessageContent> &&input_message_content,
    Promise<td_api::object_ptr<td_api::message>> &&promise) {
  auto is_bot = td_->auth_manager_->is_bot();
  CHECK(is_bot);

  TRY_RESULT_PROMISE(promise, new_reply_markup, get_inline_reply_markup(std::move(reply_markup), is_bot, true));
  TRY_RESULT_PROMISE(promise, content,
                     get_input_message_content(DialogId(), std::move(input_message_content), td_, true));
  if (!is_allowed_ephemeral_message_content(content.content->get_type())) {
    return promise.set_error(400, "Unallowed message content specified");
  }
  if (!content.ttl.is_empty()) {
    return promise.set_error(400, "Can't enable self-destruction for media");
  }

  auto upload_id = create_upload_message_content_query(td_->dialog_manager_->get_my_dialog_id(), content.content.get(),
                                                       MessageSelfDestructType(), content.emoji, false, false,
                                                       upload_ephemeral_message_content_callback_);
  auto &query = edit_ephemeral_message_queries_[upload_id];
  query.is_send_ = true;
  query.anchor_ = anchor;
  query.noforwards_ = noforwards;
  query.disable_web_page_preview_ = content.disable_web_page_preview;
  query.callback_query_id_ = callback_query_id;
  query.reply_markup_ = std::move(new_reply_markup);
  query.content_ = std::move(content.content);
  query.invert_media_ = content.invert_media;
  query.message_promise_ = std::move(promise);
  start_upload_message_content(upload_id);
}

void MessageQueryManager::delete_ephemeral_message(DialogId dialog_id, UserId receiver_user_id,
                                                   EphemeralMessageId ephemeral_message_id, Promise<Unit> &&promise) {
  CHECK(td_->auth_manager_->is_bot());
  if (!receiver_user_id.is_valid()) {
    return promise.set_error(400, "Invalid receiver user identifier specified");
  }
  if (!ephemeral_message_id.is_valid()) {
    return promise.set_error(400, "Invalid ephemeral message identifier specified");
  }
  delete_ephemeral_message_on_server(dialog_id, DialogId(receiver_user_id), ephemeral_message_id, 0,
                                     std::move(promise));
}

void MessageQueryManager::cancel_edit_ephemeral_message(MessageContentUploadId upload_id, Status status) {
  auto it = edit_ephemeral_message_queries_.find(upload_id);
  if (it == edit_ephemeral_message_queries_.end()) {
    return;
  }
  auto promise = std::move(it->second.promise_);
  auto message_promise = std::move(it->second.message_promise_);
  if (status.is_error()) {
    status = process_send_message_fail_error(std::move(status), it->second.dialog_id_, td_->auth_manager_->is_bot(),
                                             true, it->second.content_->get_type());
  }
  edit_ephemeral_message_queries_.erase(upload_id);

  cancel_upload_message_content(upload_id);
  if (status.is_error()) {
    message_promise.set_error(status.clone());
    promise.set_error(std::move(status));
  } else {
    CHECK(!message_promise);
    promise.set_value(Unit());
  }
}

void MessageQueryManager::on_edit_callback_query_message(MessageContentUploadId upload_id, DialogId dialog_id,
                                                         EphemeralMessageId ephemeral_message_id) {
  auto it = edit_ephemeral_message_queries_.find(upload_id);
  if (it == edit_ephemeral_message_queries_.end()) {
    return;
  }
  CHECK(it->second.is_send_);
  auto promise = std::move(it->second.message_promise_);
  edit_ephemeral_message_queries_.erase(it);

  cancel_upload_message_content(upload_id);
  if (!dialog_id.is_valid()) {
    return promise.set_error(500, "Receive invalid response");
  }
  auto message_id = td_->messages_manager_->get_message_id_of_ephemeral_message_id(dialog_id, ephemeral_message_id);
  if (!message_id.is_valid()) {
    return promise.set_error(500, "Message not found");
  }
  promise.set_value(
      td_->messages_manager_->get_message_object({dialog_id, message_id}, "on_edit_callback_query_message"));
}

telegram_api::object_ptr<telegram_api::InputPeer> MessageQueryManager::get_ephemeral_message_input_peer(
    Td *td, DialogId dialog_id, AccessRights access_rights) {
  if (td->messages_manager_->is_bot_ephemeral_message_channel(dialog_id)) {
    // the chat is inaccessible, but ephemeral messages can be edited and deleted there
    return telegram_api::make_object<telegram_api::inputPeerChannel>(dialog_id.get_channel_id().get(), 0);
  }
  return td->dialog_manager_->get_input_peer(dialog_id, access_rights);
}

Status MessageQueryManager::process_send_message_fail_error(Status &&error, DialogId dialog_id, bool is_bot,
                                                            bool is_ephemeral, MessageContentType content_type) {
  int32 error_code = error.code();
  string error_message = error.message().str();
  switch (error_code) {
    case 420:
      error_code = 429;
      LOG(ERROR) << "Receive error 420: " << error_message;
      break;
    case 429:
      if (!begins_with(error_message, "Too Many Requests: retry after ")) {
        LOG(ERROR) << "Wrong error message: " << error_message;
      }
      break;
    case 400:
      if (error_message == "MESSAGE_TOO_LONG") {
        error_message = "Message is too long";
      } else if (error_message == "MEDIA_CAPTION_TOO_LONG") {
        error_message = "Message caption is too long";
      } else if (error_message == "INPUT_USER_DEACTIVATED") {
        error_code = 403;
        error_message = "User is deactivated";
      } else if (error_message == "USER_IS_BOT") {
        if (is_bot && (dialog_id.get_type() == DialogType::User || dialog_id.get_type() == DialogType::SecretChat)) {
          error_code = 403;
          error_message = "The bot can't send messages to the bot";
        }
      } else if (error_message == "PEER_ID_INVALID") {
        error_code = 403;
        if (is_bot && !is_ephemeral &&
            (dialog_id.get_type() == DialogType::User || dialog_id.get_type() == DialogType::SecretChat)) {
          error_message = "Bot can't initiate conversation with a user";
        }
      } else if (error_message == "REPLY_TO_MONOFORUM_PEER_INVALID") {
        error_message = "Wrong direct messages topic identifier specified";
      } else if (error_message == "CHAT_FORWARDS_RESTRICTED") {
        error_message = "Message has protected content and can't be forwarded";
      } else if (error_message == "MEDIA_EMPTY") {
        if (content_type == MessageContentType::Game) {
          error_message = "Wrong game short name specified";
        } else if (content_type == MessageContentType::Invoice) {
          error_message = "Wrong invoice information specified";
        } else if (content_type == MessageContentType::Poll) {
          error_message = "Wrong poll data specified";
        } else if (content_type == MessageContentType::Contact) {
          error_message = "Wrong phone number specified";
        } else if (content_type == MessageContentType::Story) {
          error_message = "Wrong story file specified";
        } else {
          error_message = "Wrong file identifier/HTTP URL specified";
        }
      } else if (error_message == "EXTENDED_MEDIA_INVALID") {
        error_message = "Invalid paid media file specified";
      } else if (error_message == "PHOTO_EXT_INVALID") {
        error_message = "Photo has unsupported extension. Use one of .jpg, .jpeg, .gif, .png, .tif or .bmp";
      } else {
        return std::move(error);
      }
      break;
    case 403:
      if (error_message != "CHANNEL_PUBLIC_GROUP_NA" && error_message != "USER_IS_BLOCKED" &&
          error_message != "USER_BOT_INVALID" && error_message != "USER_DELETED") {
        error_code = 400;
      } else {
        return std::move(error);
      }
      break;
    default:
      return std::move(error);
  }
  return Status::Error(error_code, error_message);
}

void MessageQueryManager::delete_dialog_messages_by_sender(DialogId dialog_id, DialogId sender_dialog_id,
                                                           Promise<Unit> &&promise) {
  CHECK(!td_->auth_manager_->is_bot());
  TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, true, AccessRights::Write,
                                                                        "delete_dialog_messages_by_sender"));
  TRY_STATUS_PROMISE(promise, td_->dialog_manager_->can_delete_all_dialog_messages_by_sender(dialog_id));
  if (!td_->dialog_manager_->have_input_peer(sender_dialog_id, false, AccessRights::Know)) {
    return promise.set_error(400, "Message sender not found");
  }

  td_->messages_manager_->delete_local_dialog_messages_by_sender(dialog_id, sender_dialog_id);

  CHECK(dialog_id.get_type() == DialogType::Channel);
  delete_all_channel_messages_by_sender_on_server(dialog_id.get_channel_id(), sender_dialog_id, 0, std::move(promise));
}

void MessageQueryManager::delete_dialog_messages_by_date(DialogId dialog_id, int32 min_date, int32 max_date,
                                                         bool revoke, Promise<Unit> &&promise) {
  CHECK(!td_->auth_manager_->is_bot());
  TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, false, AccessRights::Read,
                                                                        "delete_dialog_messages_by_date"));
  TRY_STATUS_PROMISE(promise, fix_delete_message_min_max_dates(min_date, max_date));
  if (max_date == 0) {
    return promise.set_value(Unit());
  }

  switch (dialog_id.get_type()) {
    case DialogType::User:
      break;
    case DialogType::Chat:
      if (revoke) {
        return promise.set_error(400, "Bulk message revocation is unsupported in basic group chats");
      }
      break;
    case DialogType::Channel:
      return promise.set_error(400, "Bulk message deletion is unsupported in supergroup chats");
    case DialogType::SecretChat:
    case DialogType::None:
    default:
      UNREACHABLE();
      break;
  }

  td_->messages_manager_->delete_local_dialog_messages_by_date(dialog_id, min_date, max_date);

  delete_dialog_messages_by_date_on_server(dialog_id, min_date, max_date, revoke, 0, std::move(promise));
}

void MessageQueryManager::delete_all_call_messages(bool revoke, Promise<Unit> &&promise) {
  delete_all_call_messages_on_server(revoke, 0, std::move(promise));
}

class MessageQueryManager::DeleteAllCallMessagesOnServerLogEvent {
 public:
  bool revoke_;

  template <class StorerT>
  void store(StorerT &storer) const {
    BEGIN_STORE_FLAGS();
    STORE_FLAG(revoke_);
    END_STORE_FLAGS();
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    BEGIN_PARSE_FLAGS();
    PARSE_FLAG(revoke_);
    END_PARSE_FLAGS();
  }
};

uint64 MessageQueryManager::save_delete_all_call_messages_on_server_log_event(bool revoke) {
  DeleteAllCallMessagesOnServerLogEvent log_event{revoke};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::DeleteAllCallMessagesOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::delete_all_call_messages_on_server(bool revoke, uint64 log_event_id,
                                                             Promise<Unit> &&promise) {
  if (log_event_id == 0) {
    log_event_id = save_delete_all_call_messages_on_server_log_event(revoke);
  }

  AffectedHistoryQuery query = [td = td_, revoke](DialogId /*dialog_id*/, Promise<AffectedHistory> &&query_promise) {
    td->create_handler<DeletePhoneCallHistoryQuery>(std::move(query_promise))->send(revoke);
  };
  run_affected_history_query_until_complete(DialogId(), std::move(query), false,
                                            get_erase_log_event_promise(log_event_id, std::move(promise)));
}

class MessageQueryManager::DeleteAllChannelMessagesFromSenderOnServerLogEvent {
 public:
  ChannelId channel_id_;
  DialogId sender_dialog_id_;

  template <class StorerT>
  void store(StorerT &storer) const {
    td::store(channel_id_, storer);
    td::store(sender_dialog_id_, storer);
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    td::parse(channel_id_, parser);
    if (parser.version() >= static_cast<int32>(Version::AddKeyboardButtonFlags)) {
      td::parse(sender_dialog_id_, parser);
    } else {
      UserId user_id;
      td::parse(user_id, parser);
      sender_dialog_id_ = DialogId(user_id);
    }
  }
};

uint64 MessageQueryManager::save_delete_all_channel_messages_by_sender_on_server_log_event(ChannelId channel_id,
                                                                                           DialogId sender_dialog_id) {
  DeleteAllChannelMessagesFromSenderOnServerLogEvent log_event{channel_id, sender_dialog_id};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::DeleteAllChannelMessagesFromSenderOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::delete_all_channel_messages_by_sender_on_server(ChannelId channel_id,
                                                                          DialogId sender_dialog_id,
                                                                          uint64 log_event_id,
                                                                          Promise<Unit> &&promise) {
  if (log_event_id == 0 && G()->use_chat_info_database()) {
    log_event_id = save_delete_all_channel_messages_by_sender_on_server_log_event(channel_id, sender_dialog_id);
  }

  AffectedHistoryQuery query = [td = td_, sender_dialog_id](DialogId dialog_id,
                                                            Promise<AffectedHistory> &&query_promise) {
    td->create_handler<DeleteParticipantHistoryQuery>(std::move(query_promise))
        ->send(dialog_id.get_channel_id(), sender_dialog_id);
  };
  run_affected_history_query_until_complete(DialogId(channel_id), std::move(query),
                                            sender_dialog_id.get_type() != DialogType::User,
                                            get_erase_log_event_promise(log_event_id, std::move(promise)));
}

class MessageQueryManager::DeleteDialogHistoryOnServerLogEvent {
 public:
  DialogId dialog_id_;
  MessageId max_message_id_;
  bool remove_from_dialog_list_;
  bool revoke_;

  template <class StorerT>
  void store(StorerT &storer) const {
    BEGIN_STORE_FLAGS();
    STORE_FLAG(remove_from_dialog_list_);
    STORE_FLAG(revoke_);
    END_STORE_FLAGS();

    td::store(dialog_id_, storer);
    td::store(max_message_id_, storer);
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    BEGIN_PARSE_FLAGS();
    PARSE_FLAG(remove_from_dialog_list_);
    PARSE_FLAG(revoke_);
    END_PARSE_FLAGS();

    td::parse(dialog_id_, parser);
    td::parse(max_message_id_, parser);
  }
};

uint64 MessageQueryManager::save_delete_dialog_history_on_server_log_event(DialogId dialog_id, MessageId max_message_id,
                                                                           bool remove_from_dialog_list, bool revoke) {
  DeleteDialogHistoryOnServerLogEvent log_event{dialog_id, max_message_id, remove_from_dialog_list, revoke};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::DeleteDialogHistoryOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::delete_dialog_history_on_server(DialogId dialog_id, MessageId max_message_id,
                                                          bool remove_from_dialog_list, bool revoke,
                                                          uint64 log_event_id, Promise<Unit> &&promise) {
  LOG(INFO) << "Delete history in " << dialog_id << " up to " << max_message_id << " from server";

  if (log_event_id == 0 && G()->use_message_database()) {
    log_event_id =
        save_delete_dialog_history_on_server_log_event(dialog_id, max_message_id, remove_from_dialog_list, revoke);
  }

  auto new_promise = get_erase_log_event_promise(log_event_id, std::move(promise));
  promise = std::move(new_promise);  // to prevent self-move

  switch (dialog_id.get_type()) {
    case DialogType::User:
    case DialogType::Chat: {
      AffectedHistoryQuery query = [td = td_, max_message_id, remove_from_dialog_list, revoke](
                                       DialogId dialog_id, Promise<AffectedHistory> &&query_promise) {
        td->create_handler<DeleteHistoryQuery>(std::move(query_promise))
            ->send(dialog_id, max_message_id, remove_from_dialog_list, revoke);
      };
      run_affected_history_query_until_complete(dialog_id, std::move(query), false, std::move(promise));
      break;
    }
    case DialogType::Channel:
      td_->create_handler<DeleteChannelHistoryQuery>(std::move(promise))
          ->send(dialog_id.get_channel_id(), max_message_id, revoke);
      break;
    case DialogType::SecretChat:
      send_closure(G()->secret_chats_manager(), &SecretChatsManager::delete_all_messages,
                   dialog_id.get_secret_chat_id(), std::move(promise));
      break;
    case DialogType::None:
    default:
      UNREACHABLE();
      break;
  }
}

class MessageQueryManager::DeleteDialogMessagesByDateOnServerLogEvent {
 public:
  DialogId dialog_id_;
  int32 min_date_;
  int32 max_date_;
  bool revoke_;

  template <class StorerT>
  void store(StorerT &storer) const {
    BEGIN_STORE_FLAGS();
    STORE_FLAG(revoke_);
    END_STORE_FLAGS();
    td::store(dialog_id_, storer);
    td::store(min_date_, storer);
    td::store(max_date_, storer);
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    BEGIN_PARSE_FLAGS();
    PARSE_FLAG(revoke_);
    END_PARSE_FLAGS();
    td::parse(dialog_id_, parser);
    td::parse(min_date_, parser);
    td::parse(max_date_, parser);
  }
};

uint64 MessageQueryManager::save_delete_dialog_messages_by_date_on_server_log_event(DialogId dialog_id, int32 min_date,
                                                                                    int32 max_date, bool revoke) {
  DeleteDialogMessagesByDateOnServerLogEvent log_event{dialog_id, min_date, max_date, revoke};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::DeleteDialogMessagesByDateOnServer,
                    get_log_event_storer(log_event));
}

Status MessageQueryManager::fix_delete_message_min_max_dates(int32 &min_date, int32 &max_date) {
  if (min_date > max_date) {
    return Status::Error(400, "Wrong date interval specified");
  }

  const int32 telegram_launch_date = 1376438400;
  if (max_date < telegram_launch_date) {
    max_date = 0;
    min_date = 0;
    return Status::OK();
  }
  if (min_date < telegram_launch_date) {
    min_date = telegram_launch_date;
  }

  auto current_date = max(G()->unix_time(), 1635000000);
  if (min_date >= current_date - 30) {
    max_date = 0;
    min_date = 0;
    return Status::OK();
  }
  if (max_date >= current_date - 30) {
    max_date = current_date - 31;
  }
  CHECK(min_date <= max_date);
  return Status::OK();
}

void MessageQueryManager::delete_dialog_messages_by_date_on_server(DialogId dialog_id, int32 min_date, int32 max_date,
                                                                   bool revoke, uint64 log_event_id,
                                                                   Promise<Unit> &&promise) {
  if (log_event_id == 0 && G()->use_chat_info_database()) {
    log_event_id = save_delete_dialog_messages_by_date_on_server_log_event(dialog_id, min_date, max_date, revoke);
  }

  AffectedHistoryQuery query = [td = td_, min_date, max_date, revoke](DialogId dialog_id,
                                                                      Promise<AffectedHistory> &&query_promise) {
    td->create_handler<DeleteMessagesByDateQuery>(std::move(query_promise))
        ->send(dialog_id, min_date, max_date, revoke);
  };
  run_affected_history_query_until_complete(dialog_id, std::move(query), true,
                                            get_erase_log_event_promise(log_event_id, std::move(promise)));
}

class MessageQueryManager::DeleteMessagesOnServerLogEvent {
 public:
  DialogId dialog_id_;
  vector<MessageId> message_ids_;
  bool revoke_;

  template <class StorerT>
  void store(StorerT &storer) const {
    BEGIN_STORE_FLAGS();
    STORE_FLAG(revoke_);
    END_STORE_FLAGS();

    td::store(dialog_id_, storer);
    td::store(message_ids_, storer);
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    BEGIN_PARSE_FLAGS();
    PARSE_FLAG(revoke_);
    END_PARSE_FLAGS();

    td::parse(dialog_id_, parser);
    td::parse(message_ids_, parser);
  }
};

uint64 MessageQueryManager::save_delete_messages_on_server_log_event(DialogId dialog_id,
                                                                     const vector<MessageId> &message_ids,
                                                                     bool revoke) {
  DeleteMessagesOnServerLogEvent log_event{dialog_id, message_ids, revoke};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::DeleteMessagesOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::erase_delete_messages_log_event(uint64 log_event_id) {
  if (!G()->close_flag()) {
    binlog_erase(G()->td_db()->get_binlog(), log_event_id);
  }
}

void MessageQueryManager::delete_messages_on_server(DialogId dialog_id, vector<MessageId> message_ids, bool revoke,
                                                    uint64 log_event_id, Promise<Unit> &&promise) {
  if (message_ids.empty()) {
    return promise.set_value(Unit());
  }
  LOG(INFO) << (revoke ? "Revoke " : "Delete ") << message_ids << " in " << dialog_id << " from server";

  if (log_event_id == 0 && G()->use_message_database()) {
    log_event_id = save_delete_messages_on_server_log_event(dialog_id, message_ids, revoke);
  }

  TRY_STATUS_PROMISE(promise, G()->close_status());

  MultiPromiseActorSafe mpas{"DeleteMessagesOnServerMultiPromiseActor"};
  mpas.add_promise(std::move(promise));
  if (log_event_id != 0) {
    mpas.add_promise(PromiseCreator::lambda([actor_id = actor_id(this), log_event_id](Unit) {
      send_closure(actor_id, &MessageQueryManager::erase_delete_messages_log_event, log_event_id);
    }));
  }
  auto lock = mpas.get_promise();
  auto dialog_type = dialog_id.get_type();
  switch (dialog_type) {
    case DialogType::User:
    case DialogType::Chat:
    case DialogType::Channel: {
      auto server_message_ids = MessageId::get_server_message_ids(message_ids);
      const size_t MAX_SLICE_SIZE = 100;  // server-side limit
      for (auto &slice_server_message_ids : vector_split(std::move(server_message_ids), MAX_SLICE_SIZE)) {
        if (dialog_type != DialogType::Channel) {
          td_->create_handler<DeleteMessagesQuery>(mpas.get_promise())
              ->send(dialog_id, std::move(slice_server_message_ids), revoke);
        } else {
          td_->create_handler<DeleteChannelMessagesQuery>(mpas.get_promise())
              ->send(dialog_id.get_channel_id(), std::move(slice_server_message_ids));
        }
      }
      break;
    }
    case DialogType::SecretChat: {
      vector<int64> random_ids;
      for (auto &message_id : message_ids) {
        auto random_id = td_->messages_manager_->get_message_random_id({dialog_id, message_id});
        if (random_id != 0) {
          random_ids.push_back(random_id);
        }
      }
      if (!random_ids.empty()) {
        send_closure(G()->secret_chats_manager(), &SecretChatsManager::delete_messages, dialog_id.get_secret_chat_id(),
                     std::move(random_ids), mpas.get_promise());
      }
      break;
    }
    case DialogType::None:
    default:
      UNREACHABLE();
  }
  lock.set_value(Unit());
}

class MessageQueryManager::DeleteScheduledMessagesOnServerLogEvent {
 public:
  DialogId dialog_id_;
  vector<MessageId> message_ids_;

  template <class StorerT>
  void store(StorerT &storer) const {
    td::store(dialog_id_, storer);
    td::store(message_ids_, storer);
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    td::parse(dialog_id_, parser);
    td::parse(message_ids_, parser);
  }
};

uint64 MessageQueryManager::save_delete_scheduled_messages_on_server_log_event(DialogId dialog_id,
                                                                               const vector<MessageId> &message_ids) {
  DeleteScheduledMessagesOnServerLogEvent log_event{dialog_id, message_ids};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::DeleteScheduledMessagesOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::delete_scheduled_messages_on_server(DialogId dialog_id, vector<MessageId> message_ids,
                                                              uint64 log_event_id, Promise<Unit> &&promise) {
  if (message_ids.empty()) {
    return promise.set_value(Unit());
  }
  LOG(INFO) << "Delete " << message_ids << " in " << dialog_id << " from server";

  if (log_event_id == 0 && G()->use_message_database()) {
    log_event_id = save_delete_scheduled_messages_on_server_log_event(dialog_id, message_ids);
  }

  TRY_STATUS_PROMISE(promise, G()->close_status());

  auto new_promise = get_erase_log_event_promise(log_event_id, std::move(promise));
  promise = std::move(new_promise);  // to prevent self-move

  td_->create_handler<DeleteScheduledMessagesQuery>(std::move(promise))->send(dialog_id, std::move(message_ids));
}

class MessageQueryManager::DeleteEphemeralMessageOnServerLogEvent {
 public:
  DialogId dialog_id_;
  DialogId receiver_dialog_id_;
  EphemeralMessageId ephemeral_message_id_;

  template <class StorerT>
  void store(StorerT &storer) const {
    td::store(dialog_id_, storer);
    td::store(receiver_dialog_id_, storer);
    td::store(ephemeral_message_id_, storer);
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    td::parse(dialog_id_, parser);
    td::parse(receiver_dialog_id_, parser);
    td::parse(ephemeral_message_id_, parser);
  }
};

uint64 MessageQueryManager::save_delete_ephemeral_message_on_server_log_event(DialogId dialog_id,
                                                                              DialogId receiver_dialog_id,
                                                                              EphemeralMessageId ephemeral_message_id) {
  DeleteEphemeralMessageOnServerLogEvent log_event{dialog_id, receiver_dialog_id, ephemeral_message_id};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::DeleteEphemeralMessageOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::delete_ephemeral_message_on_server(DialogId dialog_id, DialogId receiver_dialog_id,
                                                             EphemeralMessageId ephemeral_message_id,
                                                             uint64 log_event_id, Promise<Unit> &&promise) {
  LOG(INFO) << "Delete " << ephemeral_message_id << " from " << receiver_dialog_id << " in " << dialog_id
            << " from server";

  td_->messages_manager_->on_delete_ephemeral_messages(dialog_id, {ephemeral_message_id});

  if (log_event_id == 0 && G()->use_message_database()) {
    log_event_id =
        save_delete_ephemeral_message_on_server_log_event(dialog_id, receiver_dialog_id, ephemeral_message_id);
  }

  TRY_STATUS_PROMISE(promise, G()->close_status());

  auto new_promise = get_erase_log_event_promise(log_event_id, std::move(promise));
  promise = std::move(new_promise);  // to prevent self-move

  td_->create_handler<DeleteEphemeralMessageQuery>(std::move(promise))
      ->send(dialog_id, receiver_dialog_id, ephemeral_message_id);
}

void MessageQueryManager::delete_topic_history(DialogId dialog_id, ForumTopicId forum_topic_id,
                                               Promise<Unit> &&promise) {
  TRY_STATUS_PROMISE(
      promise, td_->dialog_manager_->check_dialog_access(dialog_id, false, AccessRights::Read, "delete_topic_history"));

  // TODO check rights and delete topic history locally

  delete_topic_history_on_server(dialog_id, forum_topic_id, 0, std::move(promise));
}

class MessageQueryManager::DeleteTopicHistoryOnServerLogEvent {
 public:
  DialogId dialog_id_;
  ForumTopicId forum_topic_id_;

  template <class StorerT>
  void store(StorerT &storer) const {
    BEGIN_STORE_FLAGS();
    END_STORE_FLAGS();
    td::store(dialog_id_, storer);
    td::store(forum_topic_id_, storer);
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    BEGIN_PARSE_FLAGS();
    END_PARSE_FLAGS();
    td::parse(dialog_id_, parser);
    td::parse(forum_topic_id_, parser);
  }
};

uint64 MessageQueryManager::save_delete_topic_history_on_server_log_event(DialogId dialog_id,
                                                                          ForumTopicId forum_topic_id) {
  DeleteTopicHistoryOnServerLogEvent log_event{dialog_id, forum_topic_id};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::DeleteTopicHistoryOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::delete_topic_history_on_server(DialogId dialog_id, ForumTopicId forum_topic_id,
                                                         uint64 log_event_id, Promise<Unit> &&promise) {
  if (log_event_id == 0 && G()->use_message_database()) {
    log_event_id = save_delete_topic_history_on_server_log_event(dialog_id, forum_topic_id);
  }

  auto new_promise = get_erase_log_event_promise(log_event_id, std::move(promise));
  promise = std::move(new_promise);  // to prevent self-move

  AffectedHistoryQuery query = [td = td_, forum_topic_id](DialogId dialog_id,
                                                          Promise<AffectedHistory> &&query_promise) {
    td->create_handler<DeleteTopicHistoryQuery>(std::move(query_promise))->send(dialog_id, forum_topic_id);
  };
  run_affected_history_query_until_complete(dialog_id, std::move(query), true, std::move(promise));
}

void MessageQueryManager::delete_reactions_by_sender(DialogId dialog_id, DialogId sender_dialog_id,
                                                     Promise<Unit> &&promise) {
  TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, false, AccessRights::Write,
                                                                        "delete_reactions_by_sender"));
  if (!td_->dialog_manager_->have_input_peer(sender_dialog_id, false, AccessRights::Know)) {
    return promise.set_error(400, "Reaction sender not found");
  }

  td_->messages_manager_->delete_local_reactions_by_sender(dialog_id, sender_dialog_id);

  td_->create_handler<DeleteParticipantReactionsQuery>(std::move(promise))->send(dialog_id, sender_dialog_id);
}

void MessageQueryManager::delete_reaction_by_sender(DialogId dialog_id, MessageId message_id, DialogId sender_dialog_id,
                                                    Promise<Unit> &&promise) {
  TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, false, AccessRights::Write,
                                                                        "delete_reaction_by_sender"));
  if (!td_->dialog_manager_->have_input_peer(sender_dialog_id, false, AccessRights::Know)) {
    return promise.set_error(400, "Reaction sender not found");
  }
  if (!message_id.is_server()) {
    return promise.set_error(400, "Invalid message identifier specified");
  }

  td_->messages_manager_->delete_reaction_by_sender(dialog_id, message_id, sender_dialog_id);

  td_->create_handler<DeleteParticipantReactionQuery>(std::move(promise))
      ->send(dialog_id, message_id, sender_dialog_id);
}

void MessageQueryManager::get_personal_chat_history(UserId user_id, int32 limit,
                                                    Promise<td_api::object_ptr<td_api::messages>> &&promise) {
  TRY_RESULT_PROMISE(promise, input_user, td_->user_manager_->get_input_user(user_id));
  TRY_STATUS_PROMISE(promise, check_limit(limit, false, 20));

  td_->create_handler<GetPersonalChannelHistoryQuery>(std::move(promise))->send(std::move(input_user), limit);
}

class MessageQueryManager::ReadAllTopicMentionsOnServerLogEvent {
 public:
  DialogId dialog_id_;
  ForumTopicId forum_topic_id_;

  template <class StorerT>
  void store(StorerT &storer) const {
    BEGIN_STORE_FLAGS();
    END_STORE_FLAGS();
    td::store(dialog_id_, storer);
    td::store(forum_topic_id_, storer);
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    BEGIN_PARSE_FLAGS();
    END_PARSE_FLAGS();
    td::parse(dialog_id_, parser);
    td::parse(forum_topic_id_, parser);
  }
};

uint64 MessageQueryManager::save_read_all_topic_mentions_on_server_log_event(DialogId dialog_id,
                                                                             ForumTopicId forum_topic_id) {
  ReadAllTopicMentionsOnServerLogEvent log_event{dialog_id, forum_topic_id};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::ReadAllTopicMentionsOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::read_all_topic_mentions_on_server(DialogId dialog_id, ForumTopicId forum_topic_id,
                                                            uint64 log_event_id, Promise<Unit> &&promise) {
  if (log_event_id == 0 && G()->use_message_database()) {
    log_event_id = save_read_all_topic_mentions_on_server_log_event(dialog_id, forum_topic_id);
  }

  AffectedHistoryQuery query = [td = td_, forum_topic_id](DialogId dialog_id,
                                                          Promise<AffectedHistory> &&query_promise) {
    td->create_handler<ReadMentionsQuery>(std::move(query_promise))->send(dialog_id, forum_topic_id);
  };
  run_affected_history_query_until_complete(dialog_id, std::move(query), true,
                                            get_erase_log_event_promise(log_event_id, std::move(promise)));
}

class MessageQueryManager::ReadAllDialogMentionsOnServerLogEvent {
 public:
  DialogId dialog_id_;

  template <class StorerT>
  void store(StorerT &storer) const {
    td::store(dialog_id_, storer);
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    td::parse(dialog_id_, parser);
  }
};

uint64 MessageQueryManager::save_read_all_dialog_mentions_on_server_log_event(DialogId dialog_id) {
  ReadAllDialogMentionsOnServerLogEvent log_event{dialog_id};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::ReadAllDialogMentionsOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::read_all_dialog_mentions_on_server(DialogId dialog_id, uint64 log_event_id,
                                                             Promise<Unit> &&promise) {
  if (log_event_id == 0 && G()->use_message_database()) {
    log_event_id = save_read_all_dialog_mentions_on_server_log_event(dialog_id);
  }

  AffectedHistoryQuery query = [td = td_](DialogId dialog_id, Promise<AffectedHistory> &&query_promise) {
    td->create_handler<ReadMentionsQuery>(std::move(query_promise))->send(dialog_id, ForumTopicId());
  };
  run_affected_history_query_until_complete(dialog_id, std::move(query), false,
                                            get_erase_log_event_promise(log_event_id, std::move(promise)));
}

class MessageQueryManager::ReadAllTopicReactionsOnServerLogEvent {
 public:
  DialogId dialog_id_;
  ForumTopicId forum_topic_id_;
  SavedMessagesTopicId saved_messages_topic_id_;

  template <class StorerT>
  void store(StorerT &storer) const {
    bool has_forum_topic_id = forum_topic_id_.is_valid();
    bool has_saved_messages_topic_id = saved_messages_topic_id_.is_valid();
    BEGIN_STORE_FLAGS();
    STORE_FLAG(has_forum_topic_id);
    STORE_FLAG(has_saved_messages_topic_id);
    END_STORE_FLAGS();
    td::store(dialog_id_, storer);
    if (has_forum_topic_id) {
      td::store(forum_topic_id_, storer);
    }
    if (has_saved_messages_topic_id) {
      td::store(saved_messages_topic_id_, storer);
    }
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    bool has_forum_topic_id;
    bool has_saved_messages_topic_id;
    BEGIN_PARSE_FLAGS();
    PARSE_FLAG(has_forum_topic_id);
    PARSE_FLAG(has_saved_messages_topic_id);
    END_PARSE_FLAGS();
    td::parse(dialog_id_, parser);
    if (has_forum_topic_id) {
      td::parse(forum_topic_id_, parser);
    }
    if (has_saved_messages_topic_id) {
      td::parse(saved_messages_topic_id_, parser);
    }
  }
};

uint64 MessageQueryManager::save_read_all_topic_reactions_on_server_log_event(
    DialogId dialog_id, ForumTopicId forum_topic_id, SavedMessagesTopicId saved_messages_topic_id) {
  ReadAllTopicReactionsOnServerLogEvent log_event{dialog_id, forum_topic_id, saved_messages_topic_id};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::ReadAllTopicReactionsOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::read_all_topic_reactions_on_server(DialogId dialog_id, ForumTopicId forum_topic_id,
                                                             SavedMessagesTopicId saved_messages_topic_id,
                                                             uint64 log_event_id, Promise<Unit> &&promise) {
  if (log_event_id == 0 && G()->use_message_database()) {
    log_event_id =
        save_read_all_topic_reactions_on_server_log_event(dialog_id, forum_topic_id, saved_messages_topic_id);
  }

  AffectedHistoryQuery query = [td = td_, forum_topic_id, saved_messages_topic_id](
                                   DialogId dialog_id, Promise<AffectedHistory> &&query_promise) {
    td->create_handler<ReadReactionsQuery>(std::move(query_promise))
        ->send(dialog_id, forum_topic_id, saved_messages_topic_id);
  };
  run_affected_history_query_until_complete(dialog_id, std::move(query), true,
                                            get_erase_log_event_promise(log_event_id, std::move(promise)));
}

class MessageQueryManager::ReadAllDialogReactionsOnServerLogEvent {
 public:
  DialogId dialog_id_;

  template <class StorerT>
  void store(StorerT &storer) const {
    td::store(dialog_id_, storer);
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    td::parse(dialog_id_, parser);
  }
};

uint64 MessageQueryManager::save_read_all_dialog_reactions_on_server_log_event(DialogId dialog_id) {
  ReadAllDialogReactionsOnServerLogEvent log_event{dialog_id};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::ReadAllDialogReactionsOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::read_all_dialog_reactions_on_server(DialogId dialog_id, uint64 log_event_id,
                                                              Promise<Unit> &&promise) {
  if (log_event_id == 0 && G()->use_message_database()) {
    log_event_id = save_read_all_dialog_reactions_on_server_log_event(dialog_id);
  }

  AffectedHistoryQuery query = [td = td_](DialogId dialog_id, Promise<AffectedHistory> &&query_promise) {
    td->create_handler<ReadReactionsQuery>(std::move(query_promise))
        ->send(dialog_id, ForumTopicId(), SavedMessagesTopicId());
  };
  run_affected_history_query_until_complete(dialog_id, std::move(query), false,
                                            get_erase_log_event_promise(log_event_id, std::move(promise)));
}

class MessageQueryManager::ReadAllPollVotesOnServerLogEvent {
 public:
  DialogId dialog_id_;
  ForumTopicId forum_topic_id_;

  template <class StorerT>
  void store(StorerT &storer) const {
    bool has_forum_topic_id = forum_topic_id_.is_valid();
    BEGIN_STORE_FLAGS();
    STORE_FLAG(has_forum_topic_id);
    END_STORE_FLAGS();
    td::store(dialog_id_, storer);
    if (has_forum_topic_id) {
      td::store(forum_topic_id_, storer);
    }
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    bool has_forum_topic_id;
    BEGIN_PARSE_FLAGS();
    PARSE_FLAG(has_forum_topic_id);
    END_PARSE_FLAGS();
    td::parse(dialog_id_, parser);
    if (has_forum_topic_id) {
      td::parse(forum_topic_id_, parser);
    }
  }
};

uint64 MessageQueryManager::save_read_all_dialog_poll_votes_on_server_log_event(DialogId dialog_id,
                                                                                ForumTopicId forum_topic_id) {
  ReadAllPollVotesOnServerLogEvent log_event{dialog_id, forum_topic_id};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::ReadAllPollVotesOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::read_all_dialog_poll_votes_on_server(DialogId dialog_id, ForumTopicId forum_topic_id,
                                                               uint64 log_event_id, Promise<Unit> &&promise) {
  if (log_event_id == 0 && G()->use_message_database()) {
    log_event_id = save_read_all_dialog_poll_votes_on_server_log_event(dialog_id, forum_topic_id);
  }

  AffectedHistoryQuery query = [td = td_, forum_topic_id](DialogId dialog_id,
                                                          Promise<AffectedHistory> &&query_promise) {
    td->create_handler<ReadPollVotesQuery>(std::move(query_promise))->send(dialog_id, forum_topic_id);
  };
  // only the topic and messages in memory were updated locally, so the updates about affected messages are needed
  run_affected_history_query_until_complete(dialog_id, std::move(query), forum_topic_id.is_valid(),
                                            get_erase_log_event_promise(log_event_id, std::move(promise)));
}

class MessageQueryManager::UnpinAllTopicMessagesOnServerLogEvent {
 public:
  DialogId dialog_id_;
  ForumTopicId forum_topic_id_;
  SavedMessagesTopicId saved_messages_topic_id_;

  template <class StorerT>
  void store(StorerT &storer) const {
    bool has_forum_topic_id = forum_topic_id_.is_valid();
    bool has_saved_messages_topic_id = saved_messages_topic_id_.is_valid();
    BEGIN_STORE_FLAGS();
    STORE_FLAG(has_forum_topic_id);
    STORE_FLAG(has_saved_messages_topic_id);
    END_STORE_FLAGS();
    td::store(dialog_id_, storer);
    if (has_forum_topic_id) {
      td::store(forum_topic_id_, storer);
    }
    if (has_saved_messages_topic_id) {
      td::store(saved_messages_topic_id_, storer);
    }
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    bool has_forum_topic_id;
    bool has_saved_messages_topic_id;
    BEGIN_PARSE_FLAGS();
    PARSE_FLAG(has_forum_topic_id);
    PARSE_FLAG(has_saved_messages_topic_id);
    END_PARSE_FLAGS();
    td::parse(dialog_id_, parser);
    if (has_forum_topic_id) {
      td::parse(forum_topic_id_, parser);
    }
    if (has_saved_messages_topic_id) {
      td::parse(saved_messages_topic_id_, parser);
    }
  }
};

uint64 MessageQueryManager::save_unpin_all_topic_messages_on_server_log_event(
    DialogId dialog_id, ForumTopicId forum_topic_id, SavedMessagesTopicId saved_messages_topic_id) {
  UnpinAllTopicMessagesOnServerLogEvent log_event{dialog_id, forum_topic_id, saved_messages_topic_id};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::UnpinAllTopicMessagesOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::unpin_all_topic_messages_on_server(DialogId dialog_id, ForumTopicId forum_topic_id,
                                                             SavedMessagesTopicId saved_messages_topic_id,
                                                             uint64 log_event_id, Promise<Unit> &&promise) {
  if (log_event_id == 0 && G()->use_message_database()) {
    log_event_id =
        save_unpin_all_topic_messages_on_server_log_event(dialog_id, forum_topic_id, saved_messages_topic_id);
  }

  AffectedHistoryQuery query = [td = td_, forum_topic_id, saved_messages_topic_id](
                                   DialogId dialog_id, Promise<AffectedHistory> &&query_promise) {
    td->create_handler<UnpinAllMessagesQuery>(std::move(query_promise))
        ->send(dialog_id, forum_topic_id, saved_messages_topic_id);
  };
  run_affected_history_query_until_complete(dialog_id, std::move(query), true,
                                            get_erase_log_event_promise(log_event_id, std::move(promise)));
}

class MessageQueryManager::ReadMessageContentsOnServerLogEvent {
 public:
  DialogId dialog_id_;
  vector<MessageId> message_ids_;

  template <class StorerT>
  void store(StorerT &storer) const {
    td::store(dialog_id_, storer);
    td::store(message_ids_, storer);
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    td::parse(dialog_id_, parser);
    td::parse(message_ids_, parser);
  }
};

uint64 MessageQueryManager::save_read_message_contents_on_server_log_event(DialogId dialog_id,
                                                                           const vector<MessageId> &message_ids) {
  ReadMessageContentsOnServerLogEvent log_event{dialog_id, message_ids};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::ReadMessageContentsOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::read_message_contents_on_server(DialogId dialog_id, vector<MessageId> message_ids,
                                                          uint64 log_event_id, Promise<Unit> &&promise,
                                                          bool skip_log_event) {
  CHECK(!message_ids.empty());

  LOG(INFO) << "Read contents of " << message_ids << " in " << dialog_id << " on server";

  if (log_event_id == 0 && G()->use_message_database() && !skip_log_event) {
    log_event_id = save_read_message_contents_on_server_log_event(dialog_id, message_ids);
  }

  auto new_promise = get_erase_log_event_promise(log_event_id, std::move(promise));
  promise = std::move(new_promise);  // to prevent self-move

  switch (dialog_id.get_type()) {
    case DialogType::User:
    case DialogType::Chat:
      td_->create_handler<ReadMessagesContentsQuery>(std::move(promise))->send(std::move(message_ids));
      break;
    case DialogType::Channel:
      td_->create_handler<ReadChannelMessagesContentsQuery>(std::move(promise))
          ->send(dialog_id.get_channel_id(), std::move(message_ids));
      break;
    case DialogType::SecretChat: {
      CHECK(message_ids.size() == 1);
      auto random_id = td_->messages_manager_->get_message_random_id({dialog_id, message_ids[0]});
      if (random_id != 0) {
        send_closure(G()->secret_chats_manager(), &SecretChatsManager::send_open_message,
                     dialog_id.get_secret_chat_id(), random_id, std::move(promise));
      } else {
        promise.set_error(400, "Message not found");
      }
      break;
    }
    case DialogType::None:
    default:
      UNREACHABLE();
  }
}

bool MessageQueryManager::has_message_pending_read_reactions(MessageFullId message_full_id) const {
  return pending_read_reactions_.count(message_full_id) > 0;
}

void MessageQueryManager::read_message_reactions_on_server(DialogId dialog_id, vector<MessageId> message_ids) {
  for (auto message_id : message_ids) {
    pending_read_reactions_[{dialog_id, message_id}]++;
  }
  auto promise =
      PromiseCreator::lambda([actor_id = actor_id(this), dialog_id, message_ids](Result<Unit> &&result) mutable {
        send_closure(actor_id, &MessageQueryManager::on_read_message_reactions, dialog_id, std::move(message_ids),
                     std::move(result));
      });
  read_message_contents_on_server(dialog_id, std::move(message_ids), 0, std::move(promise));
}

void MessageQueryManager::on_read_message_reactions(DialogId dialog_id, vector<MessageId> &&message_ids,
                                                    Result<Unit> &&result) {
  if (G()->close_flag()) {
    return;
  }
  for (auto message_id : message_ids) {
    MessageFullId message_full_id{dialog_id, message_id};
    auto it = pending_read_reactions_.find(message_full_id);
    CHECK(it != pending_read_reactions_.end());
    if (--it->second == 0) {
      pending_read_reactions_.erase(it);
    }

    if (!td_->messages_manager_->have_message_force(message_full_id, "on_read_message_reactions")) {
      continue;
    }

    if (result.is_error()) {
      queue_message_reactions_reload(message_full_id);
    }
  }
}

bool MessageQueryManager::has_message_pending_read_poll_votes(MessageFullId message_full_id) const {
  return pending_read_poll_votes_.count(message_full_id) > 0;
}

void MessageQueryManager::read_message_poll_votes_on_server(DialogId dialog_id, vector<MessageId> message_ids) {
  CHECK(dialog_id.is_valid());
  for (auto message_id : message_ids) {
    pending_read_poll_votes_[{dialog_id, message_id}]++;
  }
  auto promise =
      PromiseCreator::lambda([actor_id = actor_id(this), dialog_id, message_ids](Result<Unit> &&result) mutable {
        send_closure(actor_id, &MessageQueryManager::on_read_message_poll_votes, dialog_id, std::move(message_ids),
                     std::move(result));
      });
  read_message_contents_on_server(dialog_id, std::move(message_ids), 0, std::move(promise));
}

void MessageQueryManager::on_read_message_poll_votes(DialogId dialog_id, vector<MessageId> &&message_ids,
                                                     Result<Unit> &&result) {
  if (G()->close_flag()) {
    return;
  }
  vector<MessageFullId> message_full_ids;
  for (auto message_id : message_ids) {
    MessageFullId message_full_id{dialog_id, message_id};
    auto it = pending_read_poll_votes_.find(message_full_id);
    CHECK(it != pending_read_poll_votes_.end());
    if (--it->second == 0) {
      pending_read_poll_votes_.erase(it);
    }

    if (!td_->messages_manager_->have_message_force(message_full_id, "on_read_message_poll_votes")) {
      continue;
    }
    if (result.is_error()) {
      message_full_ids.push_back(message_full_id);
    }
  }
  if (!message_full_ids.empty()) {
    td_->messages_manager_->get_messages_from_server(std::move(message_full_ids), Promise<Unit>(),
                                                     "on_read_message_poll_votes");
  }
}

class MessageQueryManager::UnpinAllDialogMessagesOnServerLogEvent {
 public:
  DialogId dialog_id_;

  template <class StorerT>
  void store(StorerT &storer) const {
    td::store(dialog_id_, storer);
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    td::parse(dialog_id_, parser);
  }
};

uint64 MessageQueryManager::save_unpin_all_dialog_messages_on_server_log_event(DialogId dialog_id) {
  UnpinAllDialogMessagesOnServerLogEvent log_event{dialog_id};
  return binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::UnpinAllDialogMessagesOnServer,
                    get_log_event_storer(log_event));
}

void MessageQueryManager::unpin_all_dialog_messages_on_server(DialogId dialog_id, uint64 log_event_id,
                                                              Promise<Unit> &&promise) {
  if (log_event_id == 0 && G()->use_message_database()) {
    log_event_id = save_unpin_all_dialog_messages_on_server_log_event(dialog_id);
  }

  AffectedHistoryQuery query = [td = td_](DialogId dialog_id, Promise<AffectedHistory> &&query_promise) {
    td->create_handler<UnpinAllMessagesQuery>(std::move(query_promise))
        ->send(dialog_id, ForumTopicId(), SavedMessagesTopicId());
  };
  run_affected_history_query_until_complete(dialog_id, std::move(query), true,
                                            get_erase_log_event_promise(log_event_id, std::move(promise)));
}

void MessageQueryManager::set_dialog_text_composition_parameters(
    DialogId dialog_id, td_api::object_ptr<td_api::textCompositionParameters> &&text_composition_parameters,
    Promise<Unit> &&promise) {
  TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, false, AccessRights::Read,
                                                                        "set_dialog_text_composition_parameters"));
  TRY_RESULT_PROMISE(promise, ai_compose_style,
                     td_->translation_manager_->get_ai_compose_style(std::move(text_composition_parameters)));
  td_->create_handler<SetChatStyleQuery>(std::move(promise))->send(dialog_id, std::move(ai_compose_style));
}

void MessageQueryManager::on_update_emoji_game_info(
    telegram_api::object_ptr<telegram_api::messages_EmojiGameInfo> &&game_info) {
  EmojiGameInfo emoji_game_info(std::move(game_info));
  if (td_->auth_manager_->is_bot()) {
    return;
  }
  emoji_game_info_receive_time_ = Time::now();
  if (is_emoji_game_info_inited_ && emoji_game_info == emoji_game_info_) {
    return;
  }
  emoji_game_info_ = std::move(emoji_game_info);
  is_emoji_game_info_inited_ = true;
  send_closure(G()->td(), &Td::send_update, emoji_game_info_.get_update_stake_dice_state_object(td_));
}

void MessageQueryManager::get_current_state(vector<td_api::object_ptr<td_api::Update>> &updates) const {
  if (td_->auth_manager_->is_bot()) {
    return;
  }

  if (is_emoji_game_info_inited_ && emoji_game_info_receive_time_ > Time::now() - 60) {
    updates.push_back(emoji_game_info_.get_update_stake_dice_state_object(td_));
  }
}

class MessageQueryManager::DeleteDialogMessagesFromDatabaseLogEvent {
 public:
  DialogId dialog_id_;
  MessageId max_message_id_;
  vector<MessageId> kept_message_ids_;
  DialogId sender_dialog_id_;

  template <class StorerT>
  void store(StorerT &storer) const {
    bool has_kept_message_ids = !kept_message_ids_.empty();
    bool has_sender_dialog_id = sender_dialog_id_.is_valid();
    BEGIN_STORE_FLAGS();
    STORE_FLAG(has_kept_message_ids);
    STORE_FLAG(has_sender_dialog_id);
    END_STORE_FLAGS();

    td::store(dialog_id_, storer);
    td::store(max_message_id_, storer);
    if (has_kept_message_ids) {
      td::store(kept_message_ids_, storer);
    }
    if (has_sender_dialog_id) {
      td::store(sender_dialog_id_, storer);
    }
  }

  template <class ParserT>
  void parse(ParserT &parser) {
    bool has_kept_message_ids;
    bool has_sender_dialog_id;
    BEGIN_PARSE_FLAGS();
    PARSE_FLAG(has_kept_message_ids);
    PARSE_FLAG(has_sender_dialog_id);
    END_PARSE_FLAGS();

    td::parse(dialog_id_, parser);
    td::parse(max_message_id_, parser);
    if (has_kept_message_ids) {
      td::parse(kept_message_ids_, parser);
    }
    if (has_sender_dialog_id) {
      td::parse(sender_dialog_id_, parser);
    }
  }
};

void MessageQueryManager::delete_dialog_messages_from_database(DialogId dialog_id, MessageId max_message_id,
                                                               const char *source) {
  if (!G()->use_message_database()) {
    return;
  }
  LOG(INFO) << "Delete all messages in " << dialog_id << " from database up to " << max_message_id << " from "
            << source;
  add_database_message_deletion({dialog_id, DialogId()}, max_message_id);
}

void MessageQueryManager::delete_dialog_messages_by_sender_from_database(DialogId dialog_id, DialogId sender_dialog_id,
                                                                         MessageId max_message_id) {
  if (!G()->use_message_database()) {
    return;
  }
  CHECK(sender_dialog_id.is_valid());
  LOG(INFO) << "Delete messages sent by " << sender_dialog_id << " in " << dialog_id << " from database up to "
            << max_message_id;
  add_database_message_deletion({dialog_id, sender_dialog_id}, max_message_id);
}

void MessageQueryManager::add_database_message_deletion(DatabaseMessageDeletionKey key, MessageId max_message_id) {
  CHECK(max_message_id.is_valid());
  auto &deletion = database_message_deletions_[key];
  if (deletion == nullptr) {
    deletion = make_unique<DatabaseMessageDeletion>();
  }
  if (max_message_id > deletion->max_message_id_) {
    deletion->max_message_id_ = max_message_id;
  }
  // messages saved before must be deleted too
  td::remove_if(deletion->kept_message_ids_,
                [max_message_id](MessageId message_id) { return message_id <= max_message_id; });
  save_database_message_deletion(key);

  run_database_message_deletion();
}

void MessageQueryManager::on_message_saved_to_database(DialogId dialog_id, MessageId message_id,
                                                       DialogId sender_dialog_id) {
  on_message_saved_to_database({dialog_id, DialogId()}, message_id);
  if (sender_dialog_id.is_valid()) {
    on_message_saved_to_database({dialog_id, sender_dialog_id}, message_id);
  }
}

void MessageQueryManager::on_message_saved_to_database(DatabaseMessageDeletionKey key, MessageId message_id) {
  auto it = database_message_deletions_.find(key);
  if (it == database_message_deletions_.end()) {
    return;
  }
  auto &deletion = *it->second;
  if (message_id > deletion.max_message_id_ || td::contains(deletion.kept_message_ids_, message_id)) {
    return;
  }
  deletion.kept_message_ids_.push_back(message_id);
  schedule_save_database_message_deletion(key);
}

bool MessageQueryManager::is_message_pending_database_deletion(DialogId dialog_id, MessageId message_id,
                                                               DialogId sender_dialog_id) const {
  if (message_id.is_scheduled()) {
    return false;
  }
  return is_message_pending_database_deletion({dialog_id, DialogId()}, message_id) ||
         (sender_dialog_id.is_valid() &&
          is_message_pending_database_deletion({dialog_id, sender_dialog_id}, message_id));
}

bool MessageQueryManager::is_message_pending_database_deletion(DatabaseMessageDeletionKey key,
                                                               MessageId message_id) const {
  auto it = database_message_deletions_.find(key);
  if (it == database_message_deletions_.end()) {
    return false;
  }
  const auto &deletion = *it->second;
  return message_id <= deletion.max_message_id_ && !td::contains(deletion.kept_message_ids_, message_id);
}

void MessageQueryManager::schedule_save_database_message_deletion(DatabaseMessageDeletionKey key) {
  if (G()->close_flag()) {
    return save_database_message_deletion(key);
  }

  auto &deletion = *database_message_deletions_[key];
  if (deletion.is_save_scheduled_) {
    return;
  }
  deletion.is_save_scheduled_ = true;
  // save all messages added at once in a single log event
  send_closure_later(actor_id(this), &MessageQueryManager::save_database_message_deletion, key);
}

void MessageQueryManager::save_database_message_deletion(DatabaseMessageDeletionKey key) {
  auto it = database_message_deletions_.find(key);
  if (it == database_message_deletions_.end()) {
    return;
  }
  auto &deletion = *it->second;
  deletion.is_save_scheduled_ = false;

  DeleteDialogMessagesFromDatabaseLogEvent log_event{key.dialog_id_, deletion.max_message_id_,
                                                     deletion.kept_message_ids_, key.sender_dialog_id_};
  if (deletion.log_event_id_ == 0) {
    deletion.log_event_id_ =
        binlog_add(G()->td_db()->get_binlog(), LogEvent::HandlerType::DeleteDialogMessagesFromDatabase,
                   get_log_event_storer(log_event));
  } else {
    binlog_rewrite(G()->td_db()->get_binlog(), deletion.log_event_id_,
                   LogEvent::HandlerType::DeleteDialogMessagesFromDatabase, get_log_event_storer(log_event));
  }
}

void MessageQueryManager::run_database_message_deletion() {
  if (G()->close_flag() || is_database_message_deletion_running_ || database_message_deletions_.empty()) {
    return;
  }
  auto now = Time::now();

  auto it = database_message_deletions_.begin();
  auto key = it->first;
  auto dialog_id = key.dialog_id_;
  auto max_message_id = it->second->max_message_id_;
  LOG(INFO) << "Load messages sent by " << key.sender_dialog_id_ << " to delete in " << dialog_id << " up to "
            << max_message_id;
  is_database_message_deletion_running_ = true;

  auto promise = PromiseCreator::lambda([actor_id = actor_id(this), key, max_message_id,
                                         start_time = now](Result<vector<MessageDbDialogMessage>> r_messages) {
    send_closure(actor_id, &MessageQueryManager::on_get_database_messages_to_delete, key, max_message_id, start_time,
                 std::move(r_messages));
  });
  if (key.sender_dialog_id_.is_valid()) {
    G()->td_db()->get_message_db_async()->get_messages_by_sender(
        dialog_id, key.sender_dialog_id_, max_message_id, MAX_DATABASE_MESSAGE_DELETION_BATCH_SIZE, std::move(promise));
  } else {
    MessageDbMessagesQuery query;
    query.dialog_id = dialog_id;
    query.from_message_id = max_message_id;
    query.offset = -1;
    query.limit = MAX_DATABASE_MESSAGE_DELETION_BATCH_SIZE;
    G()->td_db()->get_message_db_async()->get_messages(std::move(query), std::move(promise));
  }
}

void MessageQueryManager::on_get_database_messages_to_delete(DatabaseMessageDeletionKey key, MessageId max_message_id,
                                                             double start_time,
                                                             Result<vector<MessageDbDialogMessage>> r_messages) {
  if (G()->close_flag()) {
    return;
  }
  CHECK(is_database_message_deletion_running_);
  auto manager_actor_id = actor_id(this);
  SCOPE_EXIT {
    // spend no more than half of the time for the deletion, but do not sleep for more than 0.1 second
    create_actor<SleepActor>("DatabaseMessageDeletionSleepActor", min(Time::now() - start_time, 0.1),
                             [manager_actor_id] {
                               send_closure(manager_actor_id,
                                            &MessageQueryManager::on_database_message_deletion_pause_finished);
                             })
        .release();
  };
  auto dialog_id = key.dialog_id_;
  if (r_messages.is_error()) {
    LOG(ERROR) << "Failed to load messages to delete in " << dialog_id << ": " << r_messages.error();
    return;
  }

  auto messages = r_messages.move_as_ok();
  // the first message can be newer than max_message_id
  td::remove_if(messages, [max_message_id](const MessageDbDialogMessage &message) {
    return message.message_id > max_message_id;
  });
  size_t older_message_count = 0;
  MessageId min_message_id = max_message_id;
  for (const auto &message : messages) {
    if (message.message_id < max_message_id) {
      older_message_count++;
    }
    if (message.message_id < min_message_id) {
      min_message_id = message.message_id;
    }
  }
  LOG(INFO) << "Receive " << messages.size() << " messages to delete in " << dialog_id << " up to " << max_message_id;
  td_->messages_manager_->delete_database_messages(dialog_id, key.sender_dialog_id_, std::move(messages));

  auto it = database_message_deletions_.find(key);
  if (it == database_message_deletions_.end() || it->second->max_message_id_ != max_message_id) {
    // the deletion was changed; restart it
    return;
  }
  auto &deletion = *it->second;
  if (older_message_count + 1 < static_cast<size_t>(MAX_DATABASE_MESSAGE_DELETION_BATCH_SIZE)) {
    LOG(INFO) << "Finish deletion of messages in " << dialog_id << " from database";
    if (deletion.log_event_id_ != 0) {
      binlog_erase(G()->td_db()->get_binlog(), deletion.log_event_id_);
    }
    database_message_deletions_.erase(it);
    return;
  }

  // all messages newer than min_message_id have been processed
  deletion.max_message_id_ = min_message_id;
  td::remove_if(deletion.kept_message_ids_,
                [min_message_id](MessageId message_id) { return message_id > min_message_id; });
  save_database_message_deletion(key);
}

void MessageQueryManager::on_database_message_deletion_pause_finished() {
  CHECK(is_database_message_deletion_running_);
  is_database_message_deletion_running_ = false;
  run_database_message_deletion();
}

void MessageQueryManager::on_binlog_events(vector<BinlogEvent> &&events) {
  if (G()->close_flag()) {
    return;
  }
  bool have_old_message_database = G()->use_message_database() && !G()->td_db()->was_dialog_db_created();
  for (auto &event : events) {
    CHECK(event.id_ != 0);
    switch (event.type_) {
      case LogEvent::HandlerType::BlockMessageSenderFromRepliesOnServer: {
        BlockMessageSenderFromRepliesOnServerLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        block_message_sender_from_replies_on_server(log_event.message_id_, log_event.delete_message_,
                                                    log_event.delete_all_messages_, log_event.report_spam_, event.id_,
                                                    Auto());
        break;
      }
      case LogEvent::HandlerType::DeleteAllCallMessagesOnServer: {
        DeleteAllCallMessagesOnServerLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        delete_all_call_messages_on_server(log_event.revoke_, event.id_, Auto());
        break;
      }
      case LogEvent::HandlerType::DeleteAllChannelMessagesFromSenderOnServer: {
        if (!G()->use_chat_info_database()) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        DeleteAllChannelMessagesFromSenderOnServerLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        auto channel_id = log_event.channel_id_;
        auto sender_dialog_id = log_event.sender_dialog_id_;
        Dependencies dependencies;
        dependencies.add(channel_id);
        dependencies.add_dialog_dependencies(sender_dialog_id);
        if (!dependencies.resolve_force(td_, "DeleteAllChannelMessagesFromSenderOnServer") ||
            !td_->dialog_manager_->have_input_peer(sender_dialog_id, false, AccessRights::Know)) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          continue;
        }

        delete_all_channel_messages_by_sender_on_server(channel_id, sender_dialog_id, event.id_, Auto());
        break;
      }
      case LogEvent::HandlerType::DeleteDialogHistoryOnServer: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        DeleteDialogHistoryOnServerLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        auto dialog_id = log_event.dialog_id_;
        if (!td_->dialog_manager_->have_dialog_force(dialog_id, "DeleteDialogHistoryOnServerLogEvent") ||
            !td_->dialog_manager_->have_input_peer(dialog_id, true, AccessRights::Read)) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        delete_dialog_history_on_server(dialog_id, log_event.max_message_id_, log_event.remove_from_dialog_list_,
                                        log_event.revoke_, event.id_, Auto());
        break;
      }
      case LogEvent::HandlerType::DeleteDialogMessagesByDateOnServer: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        DeleteDialogMessagesByDateOnServerLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        auto dialog_id = log_event.dialog_id_;
        if (!td_->dialog_manager_->have_dialog_force(dialog_id, "DeleteDialogMessagesByDateOnServerLogEvent") ||
            !td_->dialog_manager_->have_input_peer(dialog_id, false, AccessRights::Read)) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        delete_dialog_messages_by_date_on_server(dialog_id, log_event.min_date_, log_event.max_date_, log_event.revoke_,
                                                 event.id_, Auto());
        break;
      }
      case LogEvent::HandlerType::DeleteMessagesOnServer: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        DeleteMessagesOnServerLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        auto dialog_id = log_event.dialog_id_;
        if (!td_->dialog_manager_->have_dialog_force(dialog_id, "DeleteMessagesOnServerLogEvent") ||
            !td_->dialog_manager_->have_input_peer(dialog_id, true, AccessRights::Read)) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        td_->messages_manager_->on_messages_deleted(dialog_id, log_event.message_ids_);

        delete_messages_on_server(dialog_id, std::move(log_event.message_ids_), log_event.revoke_, event.id_, Auto());
        break;
      }
      case LogEvent::HandlerType::DeleteScheduledMessagesOnServer: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        DeleteScheduledMessagesOnServerLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        auto dialog_id = log_event.dialog_id_;
        if (!td_->dialog_manager_->have_dialog_force(dialog_id, "DeleteScheduledMessagesOnServerLogEvent") ||
            !td_->dialog_manager_->have_input_peer(dialog_id, true, AccessRights::Read)) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        td_->messages_manager_->on_messages_deleted(dialog_id, log_event.message_ids_);

        delete_scheduled_messages_on_server(dialog_id, std::move(log_event.message_ids_), event.id_, Auto());
        break;
      }
      case LogEvent::HandlerType::DeleteEphemeralMessageOnServer: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        DeleteEphemeralMessageOnServerLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        auto dialog_id = log_event.dialog_id_;
        if (!td_->dialog_manager_->have_dialog_force(dialog_id, "DeleteEphemeralMessageOnServerLogEvent") ||
            !td_->dialog_manager_->have_input_peer(dialog_id, true, AccessRights::Read)) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        delete_ephemeral_message_on_server(dialog_id, log_event.receiver_dialog_id_, log_event.ephemeral_message_id_,
                                           event.id_, Auto());
        break;
      }
      case LogEvent::HandlerType::DeleteTopicHistoryOnServer: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        DeleteTopicHistoryOnServerLogEvent log_event;
        if (log_event_parse(log_event, event.get_data()).is_error()) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        auto dialog_id = log_event.dialog_id_;
        if (!td_->dialog_manager_->have_dialog_force(dialog_id, "DeleteTopicHistoryOnServerLogEvent") ||
            !td_->dialog_manager_->have_input_peer(dialog_id, false, AccessRights::Read)) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        delete_topic_history_on_server(dialog_id, log_event.forum_topic_id_, event.id_, Auto());
        break;
      }
      case LogEvent::HandlerType::ReadAllDialogMentionsOnServer: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        ReadAllDialogMentionsOnServerLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        auto dialog_id = log_event.dialog_id_;
        if (!td_->dialog_manager_->have_dialog_force(dialog_id, "ReadAllDialogMentionsOnServerLogEvent") ||
            !td_->dialog_manager_->have_input_peer(dialog_id, false, AccessRights::Read)) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        read_all_dialog_mentions_on_server(dialog_id, event.id_, Promise<Unit>());
        break;
      }
      case LogEvent::HandlerType::ReadAllTopicMentionsOnServer: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        ReadAllTopicMentionsOnServerLogEvent log_event;
        if (log_event_parse(log_event, event.get_data()).is_error()) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        auto dialog_id = log_event.dialog_id_;
        if (!td_->dialog_manager_->have_dialog_force(dialog_id, "ReadAllTopicMentionsOnServerLogEvent") ||
            !td_->dialog_manager_->have_input_peer(dialog_id, false, AccessRights::Read)) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        read_all_topic_mentions_on_server(dialog_id, log_event.forum_topic_id_, event.id_, Auto());
        break;
      }
      case LogEvent::HandlerType::ReadAllDialogReactionsOnServer: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        ReadAllDialogReactionsOnServerLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        auto dialog_id = log_event.dialog_id_;
        if (!td_->dialog_manager_->have_dialog_force(dialog_id, "ReadAllDialogReactionsOnServerLogEvent") ||
            !td_->dialog_manager_->have_input_peer(dialog_id, false, AccessRights::Read)) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        read_all_dialog_reactions_on_server(dialog_id, event.id_, Promise<Unit>());
        break;
      }
      case LogEvent::HandlerType::ReadAllTopicReactionsOnServer: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        ReadAllTopicReactionsOnServerLogEvent log_event;
        if (log_event_parse(log_event, event.get_data()).is_error()) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        auto dialog_id = log_event.dialog_id_;
        auto saved_messages_topic_id = log_event.saved_messages_topic_id_;
        if (!td_->dialog_manager_->have_dialog_force(dialog_id, "ReadAllTopicReactionsOnServerLogEvent") ||
            !td_->dialog_manager_->have_input_peer(dialog_id, false, AccessRights::Read) ||
            (saved_messages_topic_id.is_valid() && saved_messages_topic_id.is_valid_in(td_, dialog_id).is_error())) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        read_all_topic_reactions_on_server(dialog_id, log_event.forum_topic_id_, saved_messages_topic_id, event.id_,
                                           Auto());
        break;
      }
      case LogEvent::HandlerType::ReadAllPollVotesOnServer: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        ReadAllPollVotesOnServerLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        auto dialog_id = log_event.dialog_id_;
        if (!td_->dialog_manager_->have_dialog_force(dialog_id, "ReadAllPollVotesOnServerLogEvent") ||
            !td_->dialog_manager_->have_input_peer(dialog_id, false, AccessRights::Read)) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        read_all_dialog_poll_votes_on_server(dialog_id, log_event.forum_topic_id_, event.id_, Promise<Unit>());
        break;
      }
      case LogEvent::HandlerType::ReadMessageContentsOnServer: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        ReadMessageContentsOnServerLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        auto dialog_id = log_event.dialog_id_;
        if (!td_->dialog_manager_->have_dialog_force(dialog_id, "ReadMessageContentsOnServerLogEvent") ||
            !td_->dialog_manager_->have_input_peer(dialog_id, true, AccessRights::Read)) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        read_message_contents_on_server(dialog_id, std::move(log_event.message_ids_), event.id_, Auto());
        break;
      }
      case LogEvent::HandlerType::UnpinAllDialogMessagesOnServer: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        UnpinAllDialogMessagesOnServerLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        unpin_all_dialog_messages_on_server(log_event.dialog_id_, event.id_, Auto());
        break;
      }
      case LogEvent::HandlerType::UnpinAllTopicMessagesOnServer: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        UnpinAllTopicMessagesOnServerLogEvent log_event;
        if (log_event_parse(log_event, event.get_data()).is_error()) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        auto dialog_id = log_event.dialog_id_;
        auto saved_messages_topic_id = log_event.saved_messages_topic_id_;
        if (!td_->dialog_manager_->have_dialog_force(dialog_id, "UnpinAllTopicMessagesOnServerLogEvent") ||
            !td_->dialog_manager_->have_input_peer(dialog_id, false, AccessRights::Read) ||
            (saved_messages_topic_id.is_valid() && saved_messages_topic_id.is_valid_in(td_, dialog_id).is_error())) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        unpin_all_topic_messages_on_server(dialog_id, log_event.forum_topic_id_, saved_messages_topic_id, event.id_,
                                           Auto());
        break;
      }
      case LogEvent::HandlerType::DeleteDialogMessagesFromDatabase: {
        if (!have_old_message_database) {
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }

        DeleteDialogMessagesFromDatabaseLogEvent log_event;
        log_event_parse(log_event, event.get_data()).ensure();

        auto &deletion = database_message_deletions_[{log_event.dialog_id_, log_event.sender_dialog_id_}];
        if (deletion != nullptr) {
          LOG(ERROR) << "Receive duplicate deletion of messages sent by " << log_event.sender_dialog_id_ << " in "
                     << log_event.dialog_id_ << " from database";
          binlog_erase(G()->td_db()->get_binlog(), event.id_);
          break;
        }
        deletion = make_unique<DatabaseMessageDeletion>();
        deletion->max_message_id_ = log_event.max_message_id_;
        deletion->kept_message_ids_ = std::move(log_event.kept_message_ids_);
        deletion->log_event_id_ = event.id_;
        send_closure_later(actor_id(this), &MessageQueryManager::run_database_message_deletion);
        break;
      }
      default:
        LOG(FATAL) << "Unsupported log event type " << event.type_;
    }
  }
}

}  // namespace td

//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/MessageContent.h"

#include "td/telegram/AccessRights.h"
#include "td/telegram/AnimationsManager.h"
#include "td/telegram/AnimationsManager.hpp"
#include "td/telegram/AudiosManager.h"
#include "td/telegram/AudiosManager.hpp"
#include "td/telegram/AuthManager.h"
#include "td/telegram/BackgroundInfo.hpp"
#include "td/telegram/Birthdate.h"
#include "td/telegram/Birthdate.hpp"
#include "td/telegram/CallActor.h"
#include "td/telegram/CallDiscardReason.h"
#include "td/telegram/ChannelId.h"
#include "td/telegram/ChannelType.h"
#include "td/telegram/ChatId.h"
#include "td/telegram/ChatManager.h"
#include "td/telegram/ChatTheme.hpp"
#include "td/telegram/CommunityId.h"
#include "td/telegram/CommunityManager.h"
#include "td/telegram/Contact.h"
#include "td/telegram/CurrencyAmount.h"
#include "td/telegram/CurrencyAmount.hpp"
#include "td/telegram/CustomEmojiId.h"
#include "td/telegram/Dependencies.h"
#include "td/telegram/DialogManager.h"
#include "td/telegram/DialogParticipant.h"
#include "td/telegram/DialogPhoto.h"
#include "td/telegram/Dimensions.h"
#include "td/telegram/Document.h"
#include "td/telegram/DocumentsManager.h"
#include "td/telegram/DocumentsManager.hpp"
#include "td/telegram/files/FileId.h"
#include "td/telegram/files/FileId.hpp"
#include "td/telegram/files/FileLocation.h"
#include "td/telegram/files/FileManager.h"
#include "td/telegram/files/FileType.h"
#include "td/telegram/ForumTopicEditedData.h"
#include "td/telegram/ForumTopicEditedData.hpp"
#include "td/telegram/ForumTopicIcon.h"
#include "td/telegram/ForumTopicIcon.hpp"
#include "td/telegram/ForumTopicManager.h"
#include "td/telegram/Game.h"
#include "td/telegram/Game.hpp"
#include "td/telegram/GiveawayParameters.h"
#include "td/telegram/GiveawayParameters.hpp"
#include "td/telegram/Global.h"
#include "td/telegram/GroupCallManager.h"
#include "td/telegram/HashtagHints.h"
#include "td/telegram/InputGroupCallId.h"
#include "td/telegram/InputInvoice.h"
#include "td/telegram/InputInvoice.hpp"
#include "td/telegram/InputMedia.h"
#include "td/telegram/InputMessageText.h"
#include "td/telegram/Location.h"
#include "td/telegram/MessageEntity.h"
#include "td/telegram/MessageEntity.hpp"
#include "td/telegram/MessageExtendedMedia.h"
#include "td/telegram/MessageId.h"
#include "td/telegram/MessageSearchFilter.h"
#include "td/telegram/MessageSender.h"
#include "td/telegram/MessagesManager.h"
#include "td/telegram/MinChannel.h"
#include "td/telegram/misc.h"
#include "td/telegram/OptionManager.h"
#include "td/telegram/OrderInfo.h"
#include "td/telegram/OrderInfo.hpp"
#include "td/telegram/Photo.h"
#include "td/telegram/Photo.hpp"
#include "td/telegram/PhotoFormat.h"
#include "td/telegram/PhotoSize.h"
#include "td/telegram/PollId.h"
#include "td/telegram/PollId.hpp"
#include "td/telegram/PollManager.h"
#include "td/telegram/PollOption.h"
#include "td/telegram/RepliedMessageInfo.h"
#include "td/telegram/ReplyMarkup.h"
#include "td/telegram/RichMessage.h"
#include "td/telegram/RichMessage.hpp"
#include "td/telegram/secret_api.hpp"
#include "td/telegram/SecureValue.h"
#include "td/telegram/SecureValue.hpp"
#include "td/telegram/ServerMessageId.h"
#include "td/telegram/SharedDialog.h"
#include "td/telegram/SharedDialog.hpp"
#include "td/telegram/StarGift.h"
#include "td/telegram/StarGift.hpp"
#include "td/telegram/StarGiftId.h"
#include "td/telegram/StarGiftManager.h"
#include "td/telegram/StarGiftResalePrice.h"
#include "td/telegram/StarGiftResalePrice.hpp"
#include "td/telegram/StarManager.h"
#include "td/telegram/StickerFormat.h"
#include "td/telegram/StickersManager.h"
#include "td/telegram/StickersManager.hpp"
#include "td/telegram/StickerType.h"
#include "td/telegram/StoryFullId.h"
#include "td/telegram/StoryId.h"
#include "td/telegram/StoryManager.h"
#include "td/telegram/SuggestedPostPrice.h"
#include "td/telegram/SuggestedPostPrice.hpp"
#include "td/telegram/Td.h"
#include "td/telegram/telegram_api.h"
#include "td/telegram/ToDoCompletion.h"
#include "td/telegram/ToDoCompletion.hpp"
#include "td/telegram/ToDoItem.h"
#include "td/telegram/ToDoItem.hpp"
#include "td/telegram/ToDoList.h"
#include "td/telegram/ToDoList.hpp"
#include "td/telegram/TonAmount.h"
#include "td/telegram/TopDialogManager.h"
#include "td/telegram/TranscriptionManager.h"
#include "td/telegram/UserId.h"
#include "td/telegram/UserManager.h"
#include "td/telegram/Venue.h"
#include "td/telegram/Version.h"
#include "td/telegram/VideoNotesManager.h"
#include "td/telegram/VideoNotesManager.hpp"
#include "td/telegram/VideosManager.h"
#include "td/telegram/VideosManager.hpp"
#include "td/telegram/VoiceNotesManager.h"
#include "td/telegram/VoiceNotesManager.hpp"
#include "td/telegram/WebApp.h"
#include "td/telegram/WebApp.hpp"
#include "td/telegram/WebPageId.h"
#include "td/telegram/WebPagesManager.h"
#include "td/telegram/WidgetManager.h"

#include "td/actor/actor.h"
#include "td/actor/MultiPromise.h"

#include "td/utils/algorithm.h"
#include "td/utils/base64.h"
#include "td/utils/emoji.h"
#include "td/utils/HttpUrl.h"
#include "td/utils/logging.h"
#include "td/utils/MimeType.h"
#include "td/utils/misc.h"
#include "td/utils/PathView.h"
#include "td/utils/Random.h"
#include "td/utils/Slice.h"
#include "td/utils/SliceBuilder.h"
#include "td/utils/tl_helpers.h"
#include "td/utils/utf8.h"

#include <limits>
#include <unordered_set>
#include <utility>

namespace td {

class MessageText final : public MessageContent {
 public:
  FormattedText text;
  WebPageId web_page_id;
  bool force_small_media = false;
  bool force_large_media = false;
  bool skip_web_page_confirmation = false;
  string web_page_url;

  MessageText() = default;
  MessageText(FormattedText text, WebPageId web_page_id, bool force_small_media, bool force_large_media,
              bool skip_web_page_confirmation, string web_page_url)
      : text(std::move(text))
      , web_page_id(web_page_id)
      , force_small_media(force_small_media)
      , force_large_media(force_large_media)
      , skip_web_page_confirmation(skip_web_page_confirmation)
      , web_page_url(std::move(web_page_url)) {
    if (this->web_page_url.empty()) {
      this->force_small_media = false;
      this->force_large_media = false;
    } else if (this->force_large_media) {
      this->force_small_media = false;
    }
  }

  MessageContentType get_type() const final {
    return MessageContentType::Text;
  }
};

class MessageAnimation final : public MessageContent {
 public:
  FileId file_id;

  FormattedText caption;
  bool has_spoiler = false;

  MessageAnimation() = default;
  MessageAnimation(FileId file_id, FormattedText &&caption, bool has_spoiler)
      : file_id(file_id), caption(std::move(caption)), has_spoiler(has_spoiler) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Animation;
  }
};

class MessageAudio final : public MessageContent {
 public:
  FileId file_id;

  FormattedText caption;

  MessageAudio() = default;
  MessageAudio(FileId file_id, FormattedText &&caption) : file_id(file_id), caption(std::move(caption)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Audio;
  }
};

class MessageDocument final : public MessageContent {
 public:
  FileId file_id;

  FormattedText caption;

  MessageDocument() = default;
  MessageDocument(FileId file_id, FormattedText &&caption) : file_id(file_id), caption(std::move(caption)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Document;
  }
};

class MessagePhoto final : public MessageContent {
 public:
  Photo photo;
  FileId video_file_id;

  FormattedText caption;
  bool has_spoiler = false;

  MessagePhoto() = default;
  MessagePhoto(Photo &&photo, FileId video_file_id, FormattedText &&caption, bool has_spoiler)
      : photo(std::move(photo)), video_file_id(video_file_id), caption(std::move(caption)), has_spoiler(has_spoiler) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Photo;
  }
};

class MessageSticker final : public MessageContent {
 public:
  FileId file_id;
  bool is_premium = false;

  MessageSticker() = default;
  MessageSticker(FileId file_id, bool is_premium) : file_id(file_id), is_premium(is_premium) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Sticker;
  }
};

class MessageVideo final : public MessageContent {
 public:
  FileId file_id;
  vector<FileId> alternative_file_ids;
  vector<FileId> hls_file_ids;
  vector<FileId> storyboard_file_ids;
  vector<FileId> storyboard_map_file_ids;
  Photo cover;
  int32 start_timestamp = 0;

  FormattedText caption;
  bool has_spoiler = false;

  MessageVideo() = default;
  MessageVideo(FileId file_id, vector<FileId> &&alternative_file_ids, vector<FileId> &&hls_file_ids,
               vector<FileId> &&storyboard_file_ids, vector<FileId> &&storyboard_map_file_ids, Photo &&cover,
               int32 start_timestamp, FormattedText &&caption, bool has_spoiler)
      : file_id(file_id)
      , alternative_file_ids(std::move(alternative_file_ids))
      , hls_file_ids(std::move(hls_file_ids))
      , storyboard_file_ids(std::move(storyboard_file_ids))
      , storyboard_map_file_ids(std::move(storyboard_map_file_ids))
      , cover(std::move(cover))
      , start_timestamp(start_timestamp)
      , caption(std::move(caption))
      , has_spoiler(has_spoiler) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Video;
  }
};

class MessageVoiceNote final : public MessageContent {
 public:
  FileId file_id;

  FormattedText caption;
  bool is_listened = false;

  MessageVoiceNote() = default;
  MessageVoiceNote(FileId file_id, FormattedText &&caption, bool is_listened)
      : file_id(file_id), caption(std::move(caption)), is_listened(is_listened) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::VoiceNote;
  }
};

class MessageContact final : public MessageContent {
 public:
  Contact contact;

  MessageContact() = default;
  explicit MessageContact(Contact &&contact) : contact(std::move(contact)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Contact;
  }
};

class MessageLocation final : public MessageContent {
 public:
  Location location;

  MessageLocation() = default;
  explicit MessageLocation(Location &&location) : location(std::move(location)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Location;
  }
};

class MessageVenue final : public MessageContent {
 public:
  Venue venue;

  MessageVenue() = default;
  explicit MessageVenue(Venue &&venue) : venue(std::move(venue)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Venue;
  }
};

class MessageChatCreate final : public MessageContent {
 public:
  string title;
  vector<UserId> participant_user_ids;

  MessageChatCreate() = default;
  MessageChatCreate(string &&title, vector<UserId> &&participant_user_ids)
      : title(std::move(title)), participant_user_ids(std::move(participant_user_ids)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ChatCreate;
  }
};

class MessageChatChangeTitle final : public MessageContent {
 public:
  string title;

  MessageChatChangeTitle() = default;
  explicit MessageChatChangeTitle(string &&title) : title(std::move(title)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ChatChangeTitle;
  }
};

class MessageChatChangePhoto final : public MessageContent {
 public:
  Photo photo;

  MessageChatChangePhoto() = default;
  explicit MessageChatChangePhoto(Photo &&photo) : photo(std::move(photo)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ChatChangePhoto;
  }
};

class MessageChatDeletePhoto final : public MessageContent {
 public:
  MessageContentType get_type() const final {
    return MessageContentType::ChatDeletePhoto;
  }
};

class MessageChatDeleteHistory final : public MessageContent {
 public:
  MessageContentType get_type() const final {
    return MessageContentType::ChatDeleteHistory;
  }
};

class MessageChatAddUsers final : public MessageContent {
 public:
  vector<UserId> user_ids;

  MessageChatAddUsers() = default;
  explicit MessageChatAddUsers(vector<UserId> &&user_ids) : user_ids(std::move(user_ids)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ChatAddUsers;
  }
};

class MessageChatJoinedByLink final : public MessageContent {
 public:
  bool is_approved = false;

  MessageChatJoinedByLink() = default;
  explicit MessageChatJoinedByLink(bool is_approved) : is_approved(is_approved) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ChatJoinedByLink;
  }
};

class MessageChatDeleteUser final : public MessageContent {
 public:
  UserId user_id;

  MessageChatDeleteUser() = default;
  explicit MessageChatDeleteUser(UserId user_id) : user_id(user_id) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ChatDeleteUser;
  }
};

class MessageChatMigrateTo final : public MessageContent {
 public:
  ChannelId migrated_to_channel_id;

  MessageChatMigrateTo() = default;
  explicit MessageChatMigrateTo(ChannelId migrated_to_channel_id) : migrated_to_channel_id(migrated_to_channel_id) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ChatMigrateTo;
  }
};

class MessageChannelCreate final : public MessageContent {
 public:
  string title;

  MessageChannelCreate() = default;
  explicit MessageChannelCreate(string &&title) : title(std::move(title)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ChannelCreate;
  }
};

class MessageChannelMigrateFrom final : public MessageContent {
 public:
  string title;
  ChatId migrated_from_chat_id;

  MessageChannelMigrateFrom() = default;
  MessageChannelMigrateFrom(string &&title, ChatId migrated_from_chat_id)
      : title(std::move(title)), migrated_from_chat_id(migrated_from_chat_id) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ChannelMigrateFrom;
  }
};

class MessagePinMessage final : public MessageContent {
 public:
  MessageId message_id;

  MessagePinMessage() = default;
  explicit MessagePinMessage(MessageId message_id) : message_id(message_id) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::PinMessage;
  }
};

class MessageGame final : public MessageContent {
 public:
  Game game;

  MessageGame() = default;
  explicit MessageGame(Game &&game) : game(std::move(game)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Game;
  }
};

class MessageGameScore final : public MessageContent {
 public:
  MessageId game_message_id;
  int64 game_id = 0;
  int32 score = 0;

  MessageGameScore() = default;
  MessageGameScore(MessageId game_message_id, int64 game_id, int32 score)
      : game_message_id(game_message_id), game_id(game_id), score(score) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::GameScore;
  }
};

class MessageScreenshotTaken final : public MessageContent {
 public:
  MessageContentType get_type() const final {
    return MessageContentType::ScreenshotTaken;
  }
};

class MessageChatSetTtl final : public MessageContent {
 public:
  int32 ttl = 0;
  UserId from_user_id;

  MessageChatSetTtl() = default;
  MessageChatSetTtl(int32 ttl, UserId from_user_id) : ttl(ttl), from_user_id(from_user_id) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ChatSetTtl;
  }
};

class MessageUnsupported final : public MessageContent {
 public:
  static constexpr int32 CURRENT_VERSION = 67;
  int32 version = CURRENT_VERSION;

  MessageUnsupported() = default;
  explicit MessageUnsupported(int32 version) : version(version) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Unsupported;
  }
};

class MessageCall final : public MessageContent {
 public:
  int64 call_id = 0;
  int64 call_access_hash = 0;
  int32 duration = 0;
  CallDiscardReason discard_reason;
  bool is_video = false;

  MessageCall() = default;
  MessageCall(int64 call_id, int64 call_access_hash, int32 duration, CallDiscardReason discard_reason, bool is_video)
      : call_id(call_id)
      , call_access_hash(call_access_hash)
      , duration(duration)
      , discard_reason(discard_reason)
      , is_video(is_video) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Call;
  }
};

class MessageInvoice final : public MessageContent {
 public:
  InputInvoice input_invoice;

  MessageInvoice() = default;
  explicit MessageInvoice(InputInvoice &&input_invoice) : input_invoice(std::move(input_invoice)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Invoice;
  }
};

class MessagePaymentSuccessful final : public MessageContent {
 public:
  DialogId invoice_dialog_id;
  MessageId invoice_message_id;
  string currency;
  int64 total_amount = 0;
  string invoice_payload;  // or invoice_slug for users
  int32 subscription_until_date = 0;
  bool is_recurring = false;
  bool is_first_recurring = false;

  // bots only part
  string shipping_option_id;
  unique_ptr<OrderInfo> order_info;
  string telegram_payment_charge_id;
  string provider_payment_charge_id;

  MessagePaymentSuccessful() = default;
  MessagePaymentSuccessful(DialogId invoice_dialog_id, MessageId invoice_message_id, string &&currency,
                           int64 total_amount, string &&invoice_payload, int32 subscription_until_date,
                           bool is_recurring, bool is_first_recurring)
      : invoice_dialog_id(invoice_dialog_id)
      , invoice_message_id(invoice_message_id)
      , currency(std::move(currency))
      , total_amount(total_amount)
      , invoice_payload(std::move(invoice_payload))
      , subscription_until_date(subscription_until_date)
      , is_recurring(is_recurring || is_first_recurring)
      , is_first_recurring(is_first_recurring) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::PaymentSuccessful;
  }
};

class MessageVideoNote final : public MessageContent {
 public:
  FileId file_id;

  bool is_viewed = false;

  MessageVideoNote() = default;
  MessageVideoNote(FileId file_id, bool is_viewed) : file_id(file_id), is_viewed(is_viewed) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::VideoNote;
  }
};

class MessageContactRegistered final : public MessageContent {
 public:
  MessageContentType get_type() const final {
    return MessageContentType::ContactRegistered;
  }
};

class MessageExpiredPhoto final : public MessageContent {
 public:
  MessageExpiredPhoto() = default;

  MessageContentType get_type() const final {
    return MessageContentType::ExpiredPhoto;
  }
};

class MessageExpiredVideo final : public MessageContent {
 public:
  MessageExpiredVideo() = default;

  MessageContentType get_type() const final {
    return MessageContentType::ExpiredVideo;
  }
};

class MessageLiveLocation final : public MessageContent {
 public:
  Location location;
  int32 period = 0;
  int32 heading = 0;
  int32 proximity_alert_radius = 0;

  MessageLiveLocation() = default;
  MessageLiveLocation(Location &&location, int32 period, int32 heading, int32 proximity_alert_radius)
      : location(std::move(location))
      , period(period)
      , heading(heading)
      , proximity_alert_radius(proximity_alert_radius) {
    if (period < 0) {
      this->period = 0;
    }
    if (heading < 0 || heading > 360) {
      LOG(ERROR) << "Receive wrong heading " << heading;
      this->heading = 0;
    }
    if (proximity_alert_radius < 0) {
      this->proximity_alert_radius = 0;
    }
  }

  MessageContentType get_type() const final {
    return MessageContentType::LiveLocation;
  }
};

class MessageCustomServiceAction final : public MessageContent {
 public:
  string message;

  MessageCustomServiceAction() = default;
  explicit MessageCustomServiceAction(string &&message) : message(std::move(message)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::CustomServiceAction;
  }
};

class MessageWebsiteConnected final : public MessageContent {
 public:
  string domain_name;

  MessageWebsiteConnected() = default;
  explicit MessageWebsiteConnected(string &&domain_name) : domain_name(std::move(domain_name)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::WebsiteConnected;
  }
};

class MessagePassportDataSent final : public MessageContent {
 public:
  vector<SecureValueType> types;

  MessagePassportDataSent() = default;
  explicit MessagePassportDataSent(vector<SecureValueType> &&types) : types(std::move(types)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::PassportDataSent;
  }
};

class MessagePassportDataReceived final : public MessageContent {
 public:
  vector<EncryptedSecureValue> values;
  EncryptedSecureCredentials credentials;

  MessagePassportDataReceived() = default;
  MessagePassportDataReceived(vector<EncryptedSecureValue> &&values, EncryptedSecureCredentials &&credentials)
      : values(std::move(values)), credentials(std::move(credentials)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::PassportDataReceived;
  }
};

class MessagePoll final : public MessageContent {
 public:
  PollId poll_id;

  FormattedText caption;
  unique_ptr<MessageContent> attached_media;

  MessagePoll() = default;
  MessagePoll(PollId poll_id, FormattedText &&caption, unique_ptr<MessageContent> &&attached_media)
      : poll_id(poll_id), caption(std::move(caption)), attached_media(std::move(attached_media)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Poll;
  }
};

class MessageDice final : public MessageContent {
 public:
  string emoji;
  int32 dice_value = 0;
  bool is_stake = false;
  string seed;
  string state_hash;
  int64 stake_ton_count = 0;
  int64 prize_ton_count = 0;

  static constexpr const char *DEFAULT_EMOJI = "🎲";

  MessageDice() = default;
  MessageDice(const string &emoji, int32 dice_value, bool is_stake, string seed, string state_hash,
              int64 stake_ton_count, int64 prize_ton_count)
      : emoji(emoji.empty() ? string(DEFAULT_EMOJI) : remove_emoji_modifiers(emoji))
      , dice_value(dice_value)
      , is_stake(is_stake)
      , seed(std::move(seed))
      , state_hash(std::move(state_hash))
      , stake_ton_count(stake_ton_count)
      , prize_ton_count(prize_ton_count) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Dice;
  }

  bool is_valid() const {
    if (dice_value < 0) {
      return false;
    }
    if (emoji == DEFAULT_EMOJI || emoji == "🎯") {
      if (dice_value > 6) {
        return false;
      }
    } else if (dice_value > 1000) {
      return false;
    }
    if (is_stake) {
      if (dice_value != 0) {
        if (emoji != DEFAULT_EMOJI) {
          return false;
        }
        if (seed.empty()) {
          return false;
        }
        if (stake_ton_count <= 0 || prize_ton_count < 0) {
          return false;
        }
      } else {
        if (state_hash.empty() || seed.size() != 32u) {
          return false;
        }
      }
    }
    return true;
  }
};

class MessageProximityAlertTriggered final : public MessageContent {
 public:
  DialogId traveler_dialog_id;
  DialogId watcher_dialog_id;
  int32 distance = 0;

  MessageProximityAlertTriggered() = default;
  MessageProximityAlertTriggered(DialogId traveler_dialog_id, DialogId watcher_dialog_id, int32 distance)
      : traveler_dialog_id(traveler_dialog_id), watcher_dialog_id(watcher_dialog_id), distance(distance) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ProximityAlertTriggered;
  }
};

class MessageGroupCall final : public MessageContent {
 public:
  InputGroupCallId input_group_call_id;
  int32 duration = -1;
  int32 schedule_date = -1;

  MessageGroupCall() = default;
  MessageGroupCall(InputGroupCallId input_group_call_id, int32 duration, int32 schedule_date)
      : input_group_call_id(input_group_call_id), duration(duration), schedule_date(schedule_date) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::GroupCall;
  }
};

class MessageInviteToGroupCall final : public MessageContent {
 public:
  InputGroupCallId input_group_call_id;
  vector<UserId> user_ids;

  MessageInviteToGroupCall() = default;
  MessageInviteToGroupCall(InputGroupCallId input_group_call_id, vector<UserId> &&user_ids)
      : input_group_call_id(input_group_call_id), user_ids(std::move(user_ids)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::InviteToGroupCall;
  }
};

class MessageChatSetTheme final : public MessageContent {
 public:
  ChatTheme chat_theme;

  MessageChatSetTheme() = default;
  explicit MessageChatSetTheme(ChatTheme &&chat_theme) : chat_theme(std::move(chat_theme)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ChatSetTheme;
  }
};

class MessageWebViewDataSent final : public MessageContent {
 public:
  string button_text;

  MessageWebViewDataSent() = default;
  explicit MessageWebViewDataSent(string &&button_text) : button_text(std::move(button_text)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::WebViewDataSent;
  }
};

class MessageWebViewDataReceived final : public MessageContent {
 public:
  string button_text;
  string data;

  MessageWebViewDataReceived() = default;
  MessageWebViewDataReceived(string &&button_text, string &&data)
      : button_text(std::move(button_text)), data(std::move(data)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::WebViewDataReceived;
  }
};

class MessageGiftPremium final : public MessageContent {
 public:
  FormattedText text;
  string currency;
  int64 amount = 0;
  string crypto_currency;
  int64 crypto_amount = 0;
  int32 days = 0;

  MessageGiftPremium() = default;
  MessageGiftPremium(FormattedText &&text, string &&currency, int64 amount, string &&crypto_currency,
                     int64 crypto_amount, int32 days)
      : text(std::move(text))
      , currency(std::move(currency))
      , amount(amount)
      , crypto_currency(std::move(crypto_currency))
      , crypto_amount(crypto_amount)
      , days(days) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::GiftPremium;
  }
};

class MessageTopicCreate final : public MessageContent {
 public:
  string title;
  ForumTopicIcon icon;
  bool title_missing = false;

  MessageTopicCreate() = default;
  MessageTopicCreate(string &&title, ForumTopicIcon &&icon, bool title_missing)
      : title(std::move(title)), icon(std::move(icon)), title_missing(title_missing) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::TopicCreate;
  }
};

class MessageTopicEdit final : public MessageContent {
 public:
  ForumTopicEditedData edited_data;

  MessageTopicEdit() = default;
  explicit MessageTopicEdit(ForumTopicEditedData &&edited_data) : edited_data(std::move(edited_data)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::TopicEdit;
  }
};

class MessageSuggestProfilePhoto final : public MessageContent {
 public:
  Photo photo;

  MessageSuggestProfilePhoto() = default;
  explicit MessageSuggestProfilePhoto(Photo &&photo) : photo(std::move(photo)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::SuggestProfilePhoto;
  }
};

class MessageWriteAccessAllowed final : public MessageContent {
 public:
  MessageContentType get_type() const final {
    return MessageContentType::WriteAccessAllowed;
  }
};

class MessageRequestedDialog final : public MessageContent {
 public:
  vector<DialogId> shared_dialog_ids;
  int32 button_id = 0;

  MessageRequestedDialog() = default;
  MessageRequestedDialog(vector<DialogId> &&shared_dialog_ids, int32 button_id)
      : shared_dialog_ids(std::move(shared_dialog_ids)), button_id(button_id) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::RequestedDialog;
  }
};

class MessageWebViewWriteAccessAllowed final : public MessageContent {
 public:
  WebApp web_app;

  MessageWebViewWriteAccessAllowed() = default;
  explicit MessageWebViewWriteAccessAllowed(WebApp &&web_app) : web_app(std::move(web_app)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::WebViewWriteAccessAllowed;
  }
};

class MessageSetBackground final : public MessageContent {
 public:
  MessageId old_message_id;
  BackgroundInfo background_info;
  bool for_both = false;

  MessageSetBackground() = default;
  MessageSetBackground(MessageId old_message_id, BackgroundInfo background_info, bool for_both)
      : old_message_id(old_message_id), background_info(std::move(background_info)), for_both(for_both) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::SetBackground;
  }
};

class MessageStory final : public MessageContent {
 public:
  StoryFullId story_full_id;
  bool via_mention = false;

  MessageStory() = default;
  MessageStory(StoryFullId story_full_id, bool via_mention) : story_full_id(story_full_id), via_mention(via_mention) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Story;
  }
};

class MessageWriteAccessAllowedByRequest final : public MessageContent {
 public:
  MessageContentType get_type() const final {
    return MessageContentType::WriteAccessAllowedByRequest;
  }
};

class MessageGiftCode final : public MessageContent {
 public:
  DialogId creator_dialog_id;
  FormattedText text;
  int32 days = 0;
  string currency;
  int64 amount = 0;
  string crypto_currency;
  int64 crypto_amount = 0;
  bool via_giveaway = false;
  bool is_unclaimed = false;
  string code;

  MessageGiftCode() = default;
  MessageGiftCode(DialogId creator_dialog_id, FormattedText &&text, int32 days, string &&currency, int64 amount,
                  string &&crypto_currency, int64 crypto_amount, bool via_giveaway, bool is_unclaimed, string &&code)
      : creator_dialog_id(creator_dialog_id)
      , text(std::move(text))
      , days(days)
      , currency(std::move(currency))
      , amount(amount)
      , crypto_currency(std::move(crypto_currency))
      , crypto_amount(crypto_amount)
      , via_giveaway(via_giveaway || is_unclaimed)
      , is_unclaimed(is_unclaimed)
      , code(std::move(code)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::GiftCode;
  }
};

class MessageGiveaway final : public MessageContent {
 public:
  GiveawayParameters giveaway_parameters;
  int32 quantity = 0;
  int32 months = 0;
  int64 star_count = 0;

  MessageGiveaway() = default;
  MessageGiveaway(GiveawayParameters giveaway_parameters, int32 quantity, int32 months, int64 star_count)
      : giveaway_parameters(std::move(giveaway_parameters))
      , quantity(quantity)
      , months(months)
      , star_count(star_count) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Giveaway;
  }
};

class MessageGiveawayLaunch final : public MessageContent {
 public:
  int64 star_count = 0;

  MessageGiveawayLaunch() = default;
  explicit MessageGiveawayLaunch(int64 star_count) : star_count(star_count) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::GiveawayLaunch;
  }
};

class MessageGiveawayResults final : public MessageContent {
 public:
  MessageId giveaway_message_id;
  int32 winner_count = 0;
  int32 unclaimed_count = 0;
  bool is_star_giveaway = false;

  MessageGiveawayResults() = default;
  MessageGiveawayResults(MessageId giveaway_message_id, int32 winner_count, int32 unclaimed_count,
                         bool is_star_giveaway)
      : giveaway_message_id(giveaway_message_id)
      , winner_count(winner_count)
      , unclaimed_count(unclaimed_count)
      , is_star_giveaway(is_star_giveaway) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::GiveawayResults;
  }
};

class MessageGiveawayWinners final : public MessageContent {
 public:
  MessageId giveaway_message_id;
  ChannelId boosted_channel_id;
  int32 additional_dialog_count = 0;
  int32 month_count = 0;
  int64 star_count = 0;
  string prize_description;
  int32 winners_selection_date = 0;
  bool only_new_subscribers = false;
  bool was_refunded = false;
  int32 winner_count = 0;
  int32 unclaimed_count = 0;
  vector<UserId> winner_user_ids;

  MessageGiveawayWinners() = default;
  MessageGiveawayWinners(MessageId giveaway_message_id, ChannelId boosted_channel_id, int32 additional_dialog_count,
                         int32 month_count, int64 star_count, string &&prize_description, int32 winners_selection_date,
                         bool only_new_subscribers, bool was_refunded, int32 winner_count, int32 unclaimed_count,
                         vector<UserId> &&winner_user_ids)
      : giveaway_message_id(giveaway_message_id)
      , boosted_channel_id(boosted_channel_id)
      , additional_dialog_count(additional_dialog_count)
      , month_count(month_count)
      , star_count(star_count)
      , prize_description(std::move(prize_description))
      , winners_selection_date(winners_selection_date)
      , only_new_subscribers(only_new_subscribers)
      , was_refunded(was_refunded)
      , winner_count(winner_count)
      , unclaimed_count(unclaimed_count)
      , winner_user_ids(std::move(winner_user_ids)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::GiveawayWinners;
  }
};

class MessageExpiredVideoNote final : public MessageContent {
 public:
  MessageExpiredVideoNote() = default;

  MessageContentType get_type() const final {
    return MessageContentType::ExpiredVideoNote;
  }
};

class MessageExpiredVoiceNote final : public MessageContent {
 public:
  MessageExpiredVoiceNote() = default;

  MessageContentType get_type() const final {
    return MessageContentType::ExpiredVoiceNote;
  }
};

class MessageBoostApply final : public MessageContent {
 public:
  int32 boost_count = 0;

  MessageBoostApply() = default;
  explicit MessageBoostApply(int32 boost_count) : boost_count(boost_count) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::BoostApply;
  }
};

class MessageDialogShared final : public MessageContent {
 public:
  vector<SharedDialog> shared_dialogs;
  int32 button_id = 0;

  MessageDialogShared() = default;
  MessageDialogShared(vector<SharedDialog> &&shared_dialogs, int32 button_id)
      : shared_dialogs(std::move(shared_dialogs)), button_id(button_id) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::DialogShared;
  }
};

class MessagePaidMedia final : public MessageContent {
 public:
  vector<MessageExtendedMedia> media;
  FormattedText caption;
  int64 star_count = 0;
  string payload;

  MessagePaidMedia() = default;
  MessagePaidMedia(vector<MessageExtendedMedia> &&media, FormattedText &&caption, int64 star_count, string payload)
      : media(std::move(media)), caption(std::move(caption)), star_count(star_count), payload(std::move(payload)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::PaidMedia;
  }
};

class MessagePaymentRefunded final : public MessageContent {
 public:
  DialogId dialog_id;
  string currency;
  int64 total_amount = 0;
  string invoice_payload;
  string telegram_payment_charge_id;
  string provider_payment_charge_id;

  MessagePaymentRefunded() = default;
  MessagePaymentRefunded(DialogId dialog_id, string currency, int64 total_amount, string invoice_payload,
                         string telegram_payment_charge_id, string provider_payment_charge_id)
      : dialog_id(dialog_id)
      , currency(std::move(currency))
      , total_amount(total_amount)
      , invoice_payload(std::move(invoice_payload))
      , telegram_payment_charge_id(std::move(telegram_payment_charge_id))
      , provider_payment_charge_id(std::move(provider_payment_charge_id)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::PaymentRefunded;
  }
};

class MessageGiftStars final : public MessageContent {
 public:
  string currency;
  int64 amount = 0;
  string crypto_currency;
  int64 crypto_amount = 0;
  int64 star_count = 0;
  string transaction_id;

  MessageGiftStars() = default;
  MessageGiftStars(string &&currency, int64 amount, string &&crypto_currency, int64 crypto_amount, int64 star_count,
                   string &&transaction_id)
      : currency(std::move(currency))
      , amount(amount)
      , crypto_currency(std::move(crypto_currency))
      , crypto_amount(crypto_amount)
      , star_count(star_count)
      , transaction_id(std::move(transaction_id)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::GiftStars;
  }
};

class MessagePrizeStars final : public MessageContent {
 public:
  int64 star_count = 0;
  string transaction_id;
  DialogId boosted_dialog_id;
  MessageId giveaway_message_id;
  bool is_unclaimed = false;

  MessagePrizeStars() = default;
  MessagePrizeStars(int64 star_count, string &&transaction_id, DialogId boosted_dialog_id,
                    MessageId giveaway_message_id, bool is_unclaimed)
      : star_count(star_count)
      , transaction_id(std::move(transaction_id))
      , boosted_dialog_id(boosted_dialog_id)
      , giveaway_message_id(giveaway_message_id)
      , is_unclaimed(is_unclaimed) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::PrizeStars;
  }
};

class MessageStarGift final : public MessageContent {
 public:
  StarGift star_gift;
  DialogId sender_dialog_id;
  DialogId receiver_dialog_id;
  DialogId owner_dialog_id;
  int64 saved_id = 0;
  FormattedText text;
  int64 convert_star_count = 0;
  int64 upgrade_star_count = 0;
  MessageId gift_message_id;
  MessageId upgrade_message_id;
  string prepaid_upgrade_hash;
  int32 gift_num = 0;
  bool name_hidden = false;
  bool is_saved = false;
  bool can_upgrade = false;
  bool was_converted = false;
  bool was_upgraded = false;
  bool was_refunded = false;
  bool is_prepaid_upgrade = false;
  bool is_upgrade_separate = false;
  bool is_auction_acquired = false;

  MessageStarGift() = default;
  MessageStarGift(StarGift &&star_gift, DialogId sender_dialog_id, DialogId receiver_dialog_id,
                  DialogId owner_dialog_id, int64 saved_id, FormattedText &&text, int64 convert_star_count,
                  int64 upgrade_star_count, MessageId gift_message_id, MessageId upgrade_message_id,
                  string prepaid_upgrade_hash, int32 gift_num, bool name_hidden, bool is_saved, bool can_upgrade,
                  bool was_converted, bool was_upgraded, bool was_refunded, bool is_prepaid_upgrade,
                  bool is_upgrade_separate, bool is_auction_acquired)
      : star_gift(std::move(star_gift))
      , sender_dialog_id(sender_dialog_id)
      , receiver_dialog_id(receiver_dialog_id)
      , owner_dialog_id(owner_dialog_id)
      , saved_id(saved_id)
      , text(std::move(text))
      , convert_star_count(convert_star_count)
      , upgrade_star_count(upgrade_star_count)
      , gift_message_id(gift_message_id)
      , upgrade_message_id(upgrade_message_id)
      , prepaid_upgrade_hash(std::move(prepaid_upgrade_hash))
      , gift_num(gift_num)
      , name_hidden(name_hidden)
      , is_saved(is_saved)
      , can_upgrade(can_upgrade)
      , was_converted(was_converted)
      , was_upgraded(was_upgraded)
      , was_refunded(was_refunded)
      , is_prepaid_upgrade(is_prepaid_upgrade)
      , is_upgrade_separate(is_upgrade_separate)
      , is_auction_acquired(is_auction_acquired) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::StarGift;
  }
};

class MessageStarGiftUnique final : public MessageContent {
 public:
  MessageId gift_message_id;
  StarGift star_gift;
  DialogId sender_dialog_id;
  DialogId owner_dialog_id;
  int64 saved_id = 0;
  StarGiftResalePrice resale_price;
  int64 onchain_gram_amount = 0;
  int64 transfer_star_count = 0;
  int64 drop_original_details_star_count = 0;
  int32 can_transfer_at = 0;
  int32 can_resell_at = 0;
  int32 can_export_at = 0;
  int32 can_craft_at = 0;
  bool name_hidden = false;
  bool is_saved = false;
  bool is_upgrade = false;
  bool is_prepaid_upgrade = false;
  bool is_assigned = false;
  bool from_offer = false;
  bool from_craft = false;
  bool can_transfer = false;
  bool was_transferred = false;
  bool was_refunded = false;
  FormattedText text;

  MessageStarGiftUnique() = default;
  MessageStarGiftUnique(MessageId gift_message_id, StarGift &&star_gift, DialogId sender_dialog_id,
                        DialogId owner_dialog_id, int64 saved_id, StarGiftResalePrice resale_price,
                        int64 onchain_gram_amount, int64 transfer_star_count, int64 drop_original_details_star_count,
                        int32 can_transfer_at, int32 can_resell_at, int32 can_export_at, int32 can_craft_at,
                        bool name_hidden, bool is_saved, bool is_upgrade, bool is_prepaid_upgrade, bool is_assigned,
                        bool from_offer, bool from_craft, bool can_transfer, bool was_transferred, bool was_refunded,
                        FormattedText &&text)
      : gift_message_id(gift_message_id)
      , star_gift(std::move(star_gift))
      , sender_dialog_id(sender_dialog_id)
      , owner_dialog_id(owner_dialog_id)
      , saved_id(saved_id)
      , resale_price(resale_price)
      , onchain_gram_amount(onchain_gram_amount)
      , transfer_star_count(transfer_star_count)
      , drop_original_details_star_count(drop_original_details_star_count)
      , can_transfer_at(can_transfer_at)
      , can_resell_at(can_resell_at)
      , can_export_at(can_export_at)
      , can_craft_at(can_craft_at)
      , name_hidden(name_hidden)
      , is_saved(is_saved)
      , is_upgrade(is_upgrade)
      , is_prepaid_upgrade(is_prepaid_upgrade)
      , is_assigned(is_assigned)
      , from_offer(from_offer)
      , from_craft(from_craft)
      , can_transfer(can_transfer)
      , was_transferred(was_transferred)
      , was_refunded(was_refunded)
      , text(std::move(text)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::StarGiftUnique;
  }
};

class MessagePaidMessagesRefunded final : public MessageContent {
 public:
  int32 message_count = 0;
  int64 star_count = 0;

  MessagePaidMessagesRefunded() = default;
  MessagePaidMessagesRefunded(int32 message_count, int64 star_count)
      : message_count(message_count), star_count(star_count) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::PaidMessagesRefunded;
  }
};

class MessagePaidMessagesPrice final : public MessageContent {
 public:
  int64 star_count = 0;
  bool broadcast_messages_allowed = false;

  MessagePaidMessagesPrice() = default;
  MessagePaidMessagesPrice(int64 star_count, bool broadcast_messages_allowed)
      : star_count(star_count), broadcast_messages_allowed(broadcast_messages_allowed) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::PaidMessagesPrice;
  }
};

class MessageConferenceCall final : public MessageContent {
 public:
  int64 call_id = 0;
  int32 duration = 0;
  vector<DialogId> other_participant_dialog_ids;
  bool is_active = false;
  bool is_video = false;
  bool was_missed = false;

  MessageConferenceCall() = default;
  MessageConferenceCall(int64 call_id, int32 duration, vector<DialogId> other_participant_dialog_ids, bool is_active,
                        bool is_video, bool was_missed)
      : call_id(call_id)
      , duration(duration)
      , other_participant_dialog_ids(std::move(other_participant_dialog_ids))
      , is_active(is_active)
      , is_video(is_video)
      , was_missed(was_missed) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ConferenceCall;
  }
};

class MessageToDoList final : public MessageContent {
 public:
  ToDoList list;
  vector<ToDoCompletion> completions;

  MessageToDoList() = default;
  MessageToDoList(ToDoList &&list, vector<ToDoCompletion> &&completions)
      : list(std::move(list)), completions(std::move(completions)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ToDoList;
  }
};

class MessageTodoCompletions final : public MessageContent {
 public:
  MessageId to_do_message_id;
  vector<int32> completed_task_ids;
  vector<int32> incompleted_task_ids;

  MessageTodoCompletions() = default;
  MessageTodoCompletions(MessageId to_do_message_id, vector<int32> &&completed_task_ids,
                         vector<int32> &&incompleted_task_ids)
      : to_do_message_id(to_do_message_id)
      , completed_task_ids(std::move(completed_task_ids))
      , incompleted_task_ids(std::move(incompleted_task_ids)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::TodoCompletions;
  }
};

class MessageTodoAppendTasks final : public MessageContent {
 public:
  MessageId to_do_message_id;
  vector<ToDoItem> items;

  MessageTodoAppendTasks() = default;
  MessageTodoAppendTasks(MessageId to_do_message_id, vector<ToDoItem> &&items)
      : to_do_message_id(to_do_message_id), items(std::move(items)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::TodoAppendTasks;
  }
};

class MessageGiftTon final : public MessageContent {
 public:
  string currency;
  int64 amount = 0;
  string crypto_currency;
  int64 crypto_amount = 0;
  string transaction_id;

  MessageGiftTon() = default;
  MessageGiftTon(string &&currency, int64 amount, string &&crypto_currency, int64 crypto_amount,
                 string &&transaction_id)
      : currency(std::move(currency))
      , amount(amount)
      , crypto_currency(std::move(crypto_currency))
      , crypto_amount(crypto_amount)
      , transaction_id(std::move(transaction_id)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::GiftTon;
  }
};

class MessageSuggestedPostSuccess final : public MessageContent {
 public:
  MessageId suggested_post_message_id;
  CurrencyAmount amount;

  MessageSuggestedPostSuccess() = default;
  MessageSuggestedPostSuccess(MessageId suggested_post_message_id, CurrencyAmount amount)
      : suggested_post_message_id(suggested_post_message_id), amount(amount) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::SuggestedPostSuccess;
  }
};

class MessageSuggestedPostRefund final : public MessageContent {
 public:
  MessageId suggested_post_message_id;
  bool is_payer_initiated = false;

  MessageSuggestedPostRefund() = default;
  MessageSuggestedPostRefund(MessageId suggested_post_message_id, bool is_payer_initiated)
      : suggested_post_message_id(suggested_post_message_id), is_payer_initiated(is_payer_initiated) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::SuggestedPostRefund;
  }
};

class MessageSuggestedPostApproval final : public MessageContent {
 public:
  MessageId suggested_post_message_id;
  SuggestedPostPrice price;
  string comment;
  int32 send_date = 0;
  bool is_rejected = false;
  bool is_balance_too_low = false;

  MessageSuggestedPostApproval() = default;
  MessageSuggestedPostApproval(MessageId suggested_post_message_id, SuggestedPostPrice &&price, string &&comment,
                               int32 send_date, bool is_rejected, bool is_balance_too_low)
      : suggested_post_message_id(suggested_post_message_id)
      , price(std::move(price))
      , comment(std::move(comment))
      , send_date(send_date)
      , is_rejected(is_rejected)
      , is_balance_too_low(is_balance_too_low) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::SuggestedPostApproval;
  }
};

class MessageSuggestBirthday final : public MessageContent {
 public:
  Birthdate birthdate;

  MessageSuggestBirthday() = default;
  explicit MessageSuggestBirthday(Birthdate birthdate) : birthdate(std::move(birthdate)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::SuggestBirthday;
  }
};

class MessageStarGiftPurchaseOffer final : public MessageContent {
 public:
  StarGift star_gift;
  StarGiftResalePrice price;
  int32 expires_at = 0;
  bool is_accepted = false;
  bool is_declined = false;

  MessageStarGiftPurchaseOffer() = default;
  MessageStarGiftPurchaseOffer(StarGift &&star_gift, StarGiftResalePrice &&price, int32 expires_at, bool is_accepted,
                               bool is_declined)
      : star_gift(std::move(star_gift))
      , price(std::move(price))
      , expires_at(expires_at)
      , is_accepted(is_accepted)
      , is_declined(is_declined) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::StarGiftPurchaseOffer;
  }
};

class MessageStarGiftPurchaseOfferDeclined final : public MessageContent {
 public:
  StarGift star_gift;
  StarGiftResalePrice price;
  MessageId offer_message_id;
  bool was_expired = false;

  MessageStarGiftPurchaseOfferDeclined() = default;
  MessageStarGiftPurchaseOfferDeclined(StarGift &&star_gift, StarGiftResalePrice &&price, MessageId offer_message_id,
                                       bool was_expired)
      : star_gift(std::move(star_gift))
      , price(std::move(price))
      , offer_message_id(offer_message_id)
      , was_expired(was_expired) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::StarGiftPurchaseOfferDeclined;
  }
};

class MessageStarGiftOnchainOffer final : public MessageContent {
 public:
  StarGift star_gift;
  string offer_address;
  int64 amount = 0;
  int64 buyer_refund = -1;
  int64 fine = -1;
  int32 fee_bps = 0;
  int32 expires_at = 0;
  MessageId offer_message_id;
  bool is_buyer = false;
  bool is_settled = false;
  bool is_accepted = false;
  bool is_declined = false;
  bool is_canceling = false;
  bool is_canceled = false;
  bool is_expired = false;

  MessageStarGiftOnchainOffer() = default;
  MessageStarGiftOnchainOffer(StarGift &&star_gift, string &&offer_address, int64 amount, int64 buyer_refund,
                              int64 fine, int32 fee_bps, int32 expires_at, MessageId offer_message_id, bool is_buyer,
                              bool is_settled, bool is_accepted, bool is_declined, bool is_canceling, bool is_canceled,
                              bool is_expired)
      : star_gift(std::move(star_gift))
      , offer_address(std::move(offer_address))
      , amount(amount)
      , buyer_refund(buyer_refund)
      , fine(fine)
      , fee_bps(fee_bps)
      , expires_at(expires_at)
      , offer_message_id(offer_message_id)
      , is_buyer(is_buyer)
      , is_settled(is_settled)
      , is_accepted(is_accepted)
      , is_declined(is_declined)
      , is_canceling(is_canceling)
      , is_canceled(is_canceled)
      , is_expired(is_expired) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::StarGiftOnchainOffer;
  }
};

class MessageNewCreatorPending final : public MessageContent {
 public:
  UserId new_creator_user_id;

  MessageNewCreatorPending() = default;
  explicit MessageNewCreatorPending(UserId new_creator_user_id) : new_creator_user_id(new_creator_user_id) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::NewCreatorPending;
  }
};

class MessageChangeCreator final : public MessageContent {
 public:
  UserId new_creator_user_id;

  MessageChangeCreator() = default;
  explicit MessageChangeCreator(UserId new_creator_user_id) : new_creator_user_id(new_creator_user_id) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ChangeCreator;
  }
};

class MessageNoForwardsToggle final : public MessageContent {
 public:
  MessageId request_message_id;
  bool prev_value = false;
  bool new_value = false;

  MessageNoForwardsToggle() = default;
  MessageNoForwardsToggle(MessageId request_message_id, bool prev_value, bool new_value)
      : request_message_id(request_message_id), prev_value(prev_value), new_value(new_value) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::NoForwardsToggle;
  }
};

class MessageNoForwardsRequest final : public MessageContent {
 public:
  bool is_expired = false;
  bool prev_value = false;
  bool new_value = false;

  MessageNoForwardsRequest() = default;
  MessageNoForwardsRequest(bool is_expired, bool prev_value, bool new_value)
      : is_expired(is_expired), prev_value(prev_value), new_value(new_value) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::NoForwardsRequest;
  }
};

class MessageManagedBotCreated final : public MessageContent {
 public:
  UserId bot_user_id;

  MessageManagedBotCreated() = default;
  explicit MessageManagedBotCreated(UserId bot_user_id) : bot_user_id(bot_user_id) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ManagedBotCreated;
  }
};

class MessagePollAppendAnswer final : public MessageContent {
 public:
  MessageId poll_message_id;
  FormattedText text;
  string data;

  MessagePollAppendAnswer() = default;
  MessagePollAppendAnswer(MessageId poll_message_id, const FormattedText &text, const string &data)
      : poll_message_id(poll_message_id), text(text), data(data) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::PollAppendAnswer;
  }
};

class MessagePollDeleteAnswer final : public MessageContent {
 public:
  MessageId poll_message_id;
  FormattedText text;
  string data;

  MessagePollDeleteAnswer() = default;
  MessagePollDeleteAnswer(MessageId poll_message_id, const FormattedText &text, const string &data)
      : poll_message_id(poll_message_id), text(text), data(data) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::PollDeleteAnswer;
  }
};

class MessageRichText final : public MessageContent {
 public:
  RichMessage rich_message;

  MessageRichText() = default;
  explicit MessageRichText(RichMessage &&rich_message) : rich_message(std::move(rich_message)) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::RichText;
  }
};

class MessageChangeCommunity final : public MessageContent {
 public:
  CommunityId community_id;

  MessageChangeCommunity() = default;
  explicit MessageChangeCommunity(CommunityId community_id) : community_id(community_id) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ChangeCommunity;
  }
};

class MessageChatJoinedViaCommunity final : public MessageContent {
 public:
  CommunityId community_id;

  MessageChatJoinedViaCommunity() = default;
  explicit MessageChatJoinedViaCommunity(CommunityId community_id) : community_id(community_id) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::ChatJoinedViaCommunity;
  }
};

class MessageGramTransfer final : public MessageContent {
 public:
  int64 amount = 0;
  string peer_address;
  string transaction_id;
  string comment;
  string on_ramp_provider_name;
  bool is_comment_encrypted = false;

  MessageGramTransfer() = default;
  MessageGramTransfer(int64 amount, string peer_address, string transaction_id, string comment,
                      bool is_comment_encrypted, string on_ramp_provider_name)
      : amount(amount)
      , peer_address(std::move(peer_address))
      , transaction_id(std::move(transaction_id))
      , comment(std::move(comment))
      , on_ramp_provider_name(std::move(on_ramp_provider_name))
      , is_comment_encrypted(is_comment_encrypted) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::GramTransfer;
  }
};

class MessageWalletTonConnectRequest final : public MessageContent {
 public:
  int64 session_id = 0;
  int32 expire_date = 0;
  string topic;
  string trace_id;
  string dapp_name;
  bool is_accepted = false;
  bool is_declined = false;

  MessageWalletTonConnectRequest() = default;
  MessageWalletTonConnectRequest(int64 session_id, int32 expire_date, string topic, string trace_id, string dapp_name,
                                 bool is_accepted, bool is_declined)
      : session_id(session_id)
      , expire_date(expire_date)
      , topic(std::move(topic))
      , trace_id(std::move(trace_id))
      , dapp_name(std::move(dapp_name))
      , is_accepted(is_accepted)
      , is_declined(is_declined) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::WalletTonConnectRequest;
  }
};

class MessageUnpaidMessagesAllowedByLink final : public MessageContent {
 public:
  MessageContentType get_type() const final {
    return MessageContentType::UnpaidMessagesAllowedByLink;
  }
};

class MessageWidget final : public MessageContent {
 public:
  int32 width = 0;
  int32 height = 0;
  string html;
  string public_data;
  int64 public_data_hash = 0;
  string chat_data;
  int64 widget_id = 0;
  FormattedText caption;
  bool is_copy = false;
  bool can_query = false;
  bool background_query = false;
  bool is_shared = false;  // for sending only

  MessageWidget() = default;
  MessageWidget(int32 width, int32 height, string &&html, string &&public_data, int64 public_data_hash,
                string &&chat_data, int64 widget_id, FormattedText &&caption, bool is_copy, bool can_query,
                bool background_query)
      : width(width)
      , height(height)
      , html(std::move(html))
      , public_data(std::move(public_data))
      , public_data_hash(public_data_hash)
      , chat_data(std::move(chat_data))
      , widget_id(widget_id)
      , caption(std::move(caption))
      , is_copy(is_copy)
      , can_query(can_query)
      , background_query(background_query) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::Widget;
  }
};

class MessageBotInvite final : public MessageContent {
 public:
  UserId inviter_user_id;

  MessageBotInvite() = default;
  explicit MessageBotInvite(UserId inviter_user_id) : inviter_user_id(inviter_user_id) {
  }

  MessageContentType get_type() const final {
    return MessageContentType::BotInvite;
  }
};

template <class StorerT>
static void store(const MessageContent *content, StorerT &storer) {
  CHECK(content != nullptr);

  Td *td = storer.context()->td().get_actor_unsafe();
  CHECK(td != nullptr);

  auto content_type = content->get_type();
  store(content_type, storer);

  switch (content_type) {
    case MessageContentType::Animation: {
      const auto *m = static_cast<const MessageAnimation *>(content);
      td->animations_manager_->store_animation(m->file_id, storer);
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->has_spoiler);
      END_STORE_FLAGS();
      store(m->caption, storer);
      break;
    }
    case MessageContentType::Audio: {
      const auto *m = static_cast<const MessageAudio *>(content);
      td->audios_manager_->store_audio(m->file_id, storer);
      store(m->caption, storer);
      store(true, storer);
      break;
    }
    case MessageContentType::Contact: {
      const auto *m = static_cast<const MessageContact *>(content);
      store(m->contact, storer);
      break;
    }
    case MessageContentType::Document: {
      const auto *m = static_cast<const MessageDocument *>(content);
      td->documents_manager_->store_document(m->file_id, storer);
      store(m->caption, storer);
      break;
    }
    case MessageContentType::Game: {
      const auto *m = static_cast<const MessageGame *>(content);
      store(m->game, storer);
      break;
    }
    case MessageContentType::Invoice: {
      const auto *m = static_cast<const MessageInvoice *>(content);
      store(m->input_invoice, storer);
      break;
    }
    case MessageContentType::LiveLocation: {
      const auto *m = static_cast<const MessageLiveLocation *>(content);
      store(m->location, storer);
      store(m->period, storer);
      store(m->heading, storer);
      store(m->proximity_alert_radius, storer);
      break;
    }
    case MessageContentType::Location: {
      const auto *m = static_cast<const MessageLocation *>(content);
      store(m->location, storer);
      break;
    }
    case MessageContentType::Photo: {
      const auto *m = static_cast<const MessagePhoto *>(content);
      bool has_video_file_id = m->video_file_id != FileId();
      store(m->photo, storer);
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->has_spoiler);
      STORE_FLAG(has_video_file_id);
      END_STORE_FLAGS();
      store(m->caption, storer);
      if (has_video_file_id) {
        td->videos_manager_->store_video(m->video_file_id, storer);
      }
      break;
    }
    case MessageContentType::Sticker: {
      const auto *m = static_cast<const MessageSticker *>(content);
      td->stickers_manager_->store_sticker(m->file_id, false, storer, "MessageSticker");
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->is_premium);
      END_STORE_FLAGS();
      break;
    }
    case MessageContentType::Text: {
      const auto *m = static_cast<const MessageText *>(content);
      bool has_web_page_id = m->web_page_id.is_valid();
      bool has_web_page_url = !m->web_page_url.empty();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_web_page_id);
      STORE_FLAG(m->force_small_media);
      STORE_FLAG(m->force_large_media);
      STORE_FLAG(has_web_page_url);
      STORE_FLAG(m->skip_web_page_confirmation);
      END_STORE_FLAGS();
      store(m->text, storer);
      if (has_web_page_id) {
        store(m->web_page_id, storer);
      }
      if (has_web_page_url) {
        store(m->web_page_url, storer);
      }
      break;
    }
    case MessageContentType::Unsupported: {
      const auto *m = static_cast<const MessageUnsupported *>(content);
      store(m->version, storer);
      break;
    }
    case MessageContentType::Venue: {
      const auto *m = static_cast<const MessageVenue *>(content);
      store(m->venue, storer);
      break;
    }
    case MessageContentType::Video: {
      const auto *m = static_cast<const MessageVideo *>(content);
      td->videos_manager_->store_video(m->file_id, storer);
      bool has_alternative_videos = !m->alternative_file_ids.empty();
      bool has_hls_files = !m->hls_file_ids.empty();
      bool has_cover = !m->cover.is_empty();
      bool has_start_timestamp = m->start_timestamp != 0;
      bool has_storyboard_files = !m->storyboard_file_ids.empty();
      bool has_storyboard_map_files = !m->storyboard_map_file_ids.empty();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->has_spoiler);
      STORE_FLAG(has_alternative_videos);
      STORE_FLAG(has_hls_files);
      STORE_FLAG(has_cover);
      STORE_FLAG(has_start_timestamp);
      STORE_FLAG(has_storyboard_files);
      STORE_FLAG(has_storyboard_map_files);
      END_STORE_FLAGS();
      store(m->caption, storer);
      if (has_alternative_videos) {
        store(m->alternative_file_ids, storer,
              [&](FileId file_id) { td->videos_manager_->store_video(file_id, storer); });
      }
      if (has_hls_files) {
        store(m->hls_file_ids, storer,
              [&](FileId file_id) { td->documents_manager_->store_document(file_id, storer); });
      }
      if (has_cover) {
        store(m->cover, storer);
      }
      if (has_start_timestamp) {
        store(m->start_timestamp, storer);
      }
      if (has_storyboard_files) {
        store(m->storyboard_file_ids, storer,
              [&](FileId file_id) { td->documents_manager_->store_document(file_id, storer); });
      }
      if (has_storyboard_map_files) {
        store(m->storyboard_map_file_ids, storer,
              [&](FileId file_id) { td->documents_manager_->store_document(file_id, storer); });
      }
      break;
    }
    case MessageContentType::VideoNote: {
      const auto *m = static_cast<const MessageVideoNote *>(content);
      td->video_notes_manager_->store_video_note(m->file_id, storer);
      store(m->is_viewed, storer);
      break;
    }
    case MessageContentType::VoiceNote: {
      const auto *m = static_cast<const MessageVoiceNote *>(content);
      td->voice_notes_manager_->store_voice_note(m->file_id, storer);
      store(m->caption, storer);
      store(m->is_listened, storer);
      break;
    }
    case MessageContentType::ChatCreate: {
      const auto *m = static_cast<const MessageChatCreate *>(content);
      store(m->title, storer);
      store(m->participant_user_ids, storer);
      break;
    }
    case MessageContentType::ChatChangeTitle: {
      const auto *m = static_cast<const MessageChatChangeTitle *>(content);
      store(m->title, storer);
      break;
    }
    case MessageContentType::ChatChangePhoto: {
      const auto *m = static_cast<const MessageChatChangePhoto *>(content);
      store(m->photo, storer);
      break;
    }
    case MessageContentType::ChatDeletePhoto:
      break;
    case MessageContentType::ChatDeleteHistory:
      break;
    case MessageContentType::ChatAddUsers: {
      const auto *m = static_cast<const MessageChatAddUsers *>(content);
      store(m->user_ids, storer);
      break;
    }
    case MessageContentType::ChatJoinedByLink: {
      auto m = static_cast<const MessageChatJoinedByLink *>(content);
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->is_approved);
      END_STORE_FLAGS();
      break;
    }
    case MessageContentType::ChatDeleteUser: {
      const auto *m = static_cast<const MessageChatDeleteUser *>(content);
      store(m->user_id, storer);
      break;
    }
    case MessageContentType::ChatMigrateTo: {
      const auto *m = static_cast<const MessageChatMigrateTo *>(content);
      store(m->migrated_to_channel_id, storer);
      break;
    }
    case MessageContentType::ChannelCreate: {
      const auto *m = static_cast<const MessageChannelCreate *>(content);
      store(m->title, storer);
      break;
    }
    case MessageContentType::ChannelMigrateFrom: {
      const auto *m = static_cast<const MessageChannelMigrateFrom *>(content);
      store(m->title, storer);
      store(m->migrated_from_chat_id, storer);
      break;
    }
    case MessageContentType::PinMessage: {
      const auto *m = static_cast<const MessagePinMessage *>(content);
      store(m->message_id, storer);
      break;
    }
    case MessageContentType::GameScore: {
      const auto *m = static_cast<const MessageGameScore *>(content);
      store(m->game_message_id, storer);
      store(m->game_id, storer);
      store(m->score, storer);
      break;
    }
    case MessageContentType::ScreenshotTaken:
      break;
    case MessageContentType::ChatSetTtl: {
      const auto *m = static_cast<const MessageChatSetTtl *>(content);
      bool has_from_user_id = m->from_user_id.is_valid();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_from_user_id);
      END_STORE_FLAGS();
      store(m->ttl, storer);
      if (has_from_user_id) {
        store(m->from_user_id, storer);
      }
      break;
    }
    case MessageContentType::Call: {
      const auto *m = static_cast<const MessageCall *>(content);
      bool has_call_access_hash = m->call_access_hash != 0;
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->is_video);
      STORE_FLAG(has_call_access_hash);
      END_STORE_FLAGS();
      store(m->call_id, storer);
      store(m->duration, storer);
      store(m->discard_reason.type_, storer);
      if (has_call_access_hash) {
        store(m->call_access_hash, storer);
      }
      break;
    }
    case MessageContentType::PaymentSuccessful: {
      const auto *m = static_cast<const MessagePaymentSuccessful *>(content);
      bool has_payload = !m->invoice_payload.empty();
      bool has_shipping_option_id = !m->shipping_option_id.empty();
      bool has_order_info = m->order_info != nullptr;
      bool has_telegram_payment_charge_id = !m->telegram_payment_charge_id.empty();
      bool has_provider_payment_charge_id = !m->provider_payment_charge_id.empty();
      bool has_invoice_message_id = m->invoice_message_id.is_valid();
      bool is_correctly_stored = true;
      bool has_invoice_dialog_id = m->invoice_dialog_id.is_valid();
      bool has_subscription_until_date = m->subscription_until_date != 0;
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_payload);
      STORE_FLAG(has_shipping_option_id);
      STORE_FLAG(has_order_info);
      STORE_FLAG(has_telegram_payment_charge_id);
      STORE_FLAG(has_provider_payment_charge_id);
      STORE_FLAG(has_invoice_message_id);
      STORE_FLAG(is_correctly_stored);
      STORE_FLAG(has_invoice_dialog_id);
      STORE_FLAG(m->is_recurring);
      STORE_FLAG(m->is_first_recurring);
      STORE_FLAG(has_subscription_until_date);
      END_STORE_FLAGS();
      store(m->currency, storer);
      store(m->total_amount, storer);
      if (has_payload) {
        store(m->invoice_payload, storer);
      }
      if (has_shipping_option_id) {
        store(m->shipping_option_id, storer);
      }
      if (has_order_info) {
        store(m->order_info, storer);
      }
      if (has_telegram_payment_charge_id) {
        store(m->telegram_payment_charge_id, storer);
      }
      if (has_provider_payment_charge_id) {
        store(m->provider_payment_charge_id, storer);
      }
      if (has_invoice_message_id) {
        store(m->invoice_message_id, storer);
      }
      if (has_invoice_dialog_id) {
        store(m->invoice_dialog_id, storer);
      }
      if (has_subscription_until_date) {
        store(m->subscription_until_date, storer);
      }
      break;
    }
    case MessageContentType::ContactRegistered:
      break;
    case MessageContentType::ExpiredPhoto:
      break;
    case MessageContentType::ExpiredVideo:
      break;
    case MessageContentType::CustomServiceAction: {
      const auto *m = static_cast<const MessageCustomServiceAction *>(content);
      store(m->message, storer);
      break;
    }
    case MessageContentType::WebsiteConnected: {
      const auto *m = static_cast<const MessageWebsiteConnected *>(content);
      store(m->domain_name, storer);
      break;
    }
    case MessageContentType::PassportDataSent: {
      const auto *m = static_cast<const MessagePassportDataSent *>(content);
      store(m->types, storer);
      break;
    }
    case MessageContentType::PassportDataReceived: {
      const auto *m = static_cast<const MessagePassportDataReceived *>(content);
      store(m->values, storer);
      store(m->credentials, storer);
      break;
    }
    case MessageContentType::Poll: {
      const auto *m = static_cast<const MessagePoll *>(content);
      auto has_caption = !m->caption.is_empty();
      bool has_attached_media = m->attached_media != nullptr;
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_caption);
      STORE_FLAG(has_attached_media);
      END_STORE_FLAGS();
      store(m->poll_id, storer);
      if (has_caption) {
        store(m->caption, storer);
      }
      if (has_attached_media) {
        store(m->attached_media.get(), storer);
      }
      break;
    }
    case MessageContentType::Dice: {
      const auto *m = static_cast<const MessageDice *>(content);
      bool has_seed = !m->seed.empty();
      bool has_stake_ton_count = m->stake_ton_count != 0;
      bool has_prize_ton_count = m->prize_ton_count != 0;
      bool has_state_hash = !m->state_hash.empty();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->is_stake);
      STORE_FLAG(has_seed);
      STORE_FLAG(has_stake_ton_count);
      STORE_FLAG(has_prize_ton_count);
      STORE_FLAG(has_state_hash);
      END_STORE_FLAGS();
      store(m->emoji, storer);
      store(m->dice_value, storer);
      if (has_seed) {
        store(m->seed, storer);
      }
      if (has_stake_ton_count) {
        store(m->stake_ton_count, storer);
      }
      if (has_prize_ton_count) {
        store(m->prize_ton_count, storer);
      }
      if (has_state_hash) {
        store(m->state_hash, storer);
      }
      break;
    }
    case MessageContentType::ProximityAlertTriggered: {
      const auto *m = static_cast<const MessageProximityAlertTriggered *>(content);
      store(m->traveler_dialog_id, storer);
      store(m->watcher_dialog_id, storer);
      store(m->distance, storer);
      break;
    }
    case MessageContentType::GroupCall: {
      const auto *m = static_cast<const MessageGroupCall *>(content);
      bool has_duration = m->duration >= 0;
      bool has_schedule_date = m->schedule_date > 0;
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_duration);
      STORE_FLAG(has_schedule_date);
      END_STORE_FLAGS();
      store(m->input_group_call_id, storer);
      if (has_duration) {
        store(m->duration, storer);
      }
      if (has_schedule_date) {
        store(m->schedule_date, storer);
      }
      break;
    }
    case MessageContentType::InviteToGroupCall: {
      const auto *m = static_cast<const MessageInviteToGroupCall *>(content);
      store(m->input_group_call_id, storer);
      store(m->user_ids, storer);
      break;
    }
    case MessageContentType::ChatSetTheme: {
      const auto *m = static_cast<const MessageChatSetTheme *>(content);
      store(m->chat_theme, storer);
      break;
    }
    case MessageContentType::WebViewDataSent: {
      const auto *m = static_cast<const MessageWebViewDataSent *>(content);
      store(m->button_text, storer);
      break;
    }
    case MessageContentType::WebViewDataReceived: {
      const auto *m = static_cast<const MessageWebViewDataReceived *>(content);
      store(m->button_text, storer);
      store(m->data, storer);
      break;
    }
    case MessageContentType::GiftPremium: {
      const auto *m = static_cast<const MessageGiftPremium *>(content);
      bool has_crypto_amount = !m->crypto_currency.empty();
      bool has_text = !m->text.is_empty();
      bool has_days = true;
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_crypto_amount);
      STORE_FLAG(has_text);
      STORE_FLAG(has_days);
      END_STORE_FLAGS();
      store(m->currency, storer);
      store(m->amount, storer);
      store(m->days, storer);
      if (has_crypto_amount) {
        store(m->crypto_currency, storer);
        store(m->crypto_amount, storer);
      }
      if (has_text) {
        store(m->text, storer);
      }
      break;
    }
    case MessageContentType::TopicCreate: {
      const auto *m = static_cast<const MessageTopicCreate *>(content);
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->title_missing);
      END_STORE_FLAGS();
      store(m->title, storer);
      store(m->icon, storer);
      break;
    }
    case MessageContentType::TopicEdit: {
      const auto *m = static_cast<const MessageTopicEdit *>(content);
      store(m->edited_data, storer);
      break;
    }
    case MessageContentType::SuggestProfilePhoto: {
      const auto *m = static_cast<const MessageSuggestProfilePhoto *>(content);
      store(m->photo, storer);
      break;
    }
    case MessageContentType::WriteAccessAllowed:
      break;
    case MessageContentType::RequestedDialog: {
      const auto *m = static_cast<const MessageRequestedDialog *>(content);
      bool has_one_shared_dialog = m->shared_dialog_ids.size() == 1;
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_one_shared_dialog);
      END_STORE_FLAGS();
      if (has_one_shared_dialog) {
        store(m->shared_dialog_ids[0], storer);
      } else {
        store(m->shared_dialog_ids, storer);
      }
      store(m->button_id, storer);
      break;
    }
    case MessageContentType::WebViewWriteAccessAllowed: {
      const auto *m = static_cast<const MessageWebViewWriteAccessAllowed *>(content);
      store(m->web_app, storer);
      break;
    }
    case MessageContentType::SetBackground: {
      const auto *m = static_cast<const MessageSetBackground *>(content);
      bool has_message_id = m->old_message_id.is_valid();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_message_id);
      STORE_FLAG(m->for_both);
      END_STORE_FLAGS();
      if (has_message_id) {
        store(m->old_message_id, storer);
      }
      store(m->background_info, storer);
      break;
    }
    case MessageContentType::Story: {
      const auto *m = static_cast<const MessageStory *>(content);
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->via_mention);
      END_STORE_FLAGS();
      store(m->story_full_id, storer);
      break;
    }
    case MessageContentType::WriteAccessAllowedByRequest:
      break;
    case MessageContentType::GiftCode: {
      const auto *m = static_cast<const MessageGiftCode *>(content);
      bool has_creator_dialog_id = m->creator_dialog_id.is_valid();
      bool has_currency = !m->currency.empty();
      bool has_amount = m->amount > 0;
      bool has_crypto_currency = !m->crypto_currency.empty();
      bool has_crypto_amount = m->crypto_amount > 0;
      bool has_text = !m->text.is_empty();
      bool has_days = true;
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->via_giveaway);
      STORE_FLAG(has_creator_dialog_id);
      STORE_FLAG(m->is_unclaimed);
      STORE_FLAG(has_currency);
      STORE_FLAG(has_amount);
      STORE_FLAG(has_crypto_currency);
      STORE_FLAG(has_crypto_amount);
      STORE_FLAG(has_text);
      STORE_FLAG(has_days);
      END_STORE_FLAGS();
      if (has_creator_dialog_id) {
        store(m->creator_dialog_id, storer);
      }
      store(m->days, storer);
      store(m->code, storer);
      if (has_currency) {
        store(m->currency, storer);
      }
      if (has_amount) {
        store(m->amount, storer);
      }
      if (has_crypto_currency) {
        store(m->crypto_currency, storer);
      }
      if (has_crypto_amount) {
        store(m->crypto_amount, storer);
      }
      if (has_text) {
        store(m->text, storer);
      }
      break;
    }
    case MessageContentType::Giveaway: {
      const auto *m = static_cast<const MessageGiveaway *>(content);
      bool has_star_count = m->star_count != 0;
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_star_count);
      END_STORE_FLAGS();
      store(m->giveaway_parameters, storer);
      store(m->quantity, storer);
      store(m->months, storer);
      if (has_star_count) {
        store(m->star_count, storer);
      }
      break;
    }
    case MessageContentType::GiveawayLaunch: {
      const auto *m = static_cast<const MessageGiveawayLaunch *>(content);
      bool has_star_count = m->star_count != 0;
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_star_count);
      END_STORE_FLAGS();
      if (has_star_count) {
        store(m->star_count, storer);
      }
      break;
    }
    case MessageContentType::GiveawayResults: {
      const auto *m = static_cast<const MessageGiveawayResults *>(content);
      bool has_winner_count = m->winner_count != 0;
      bool has_unclaimed_count = m->unclaimed_count != 0;
      bool has_giveaway_message_id = m->giveaway_message_id.is_valid();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_winner_count);
      STORE_FLAG(has_unclaimed_count);
      STORE_FLAG(has_giveaway_message_id);
      STORE_FLAG(m->is_star_giveaway);
      END_STORE_FLAGS();
      if (has_winner_count) {
        store(m->winner_count, storer);
      }
      if (has_unclaimed_count) {
        store(m->unclaimed_count, storer);
      }
      if (has_giveaway_message_id) {
        store(m->giveaway_message_id, storer);
      }
      break;
    }
    case MessageContentType::GiveawayWinners: {
      const auto *m = static_cast<const MessageGiveawayWinners *>(content);
      bool has_giveaway_message_id = m->giveaway_message_id.is_valid();
      bool has_boosted_channel_id = m->boosted_channel_id.is_valid();
      bool has_additional_dialog_count = m->additional_dialog_count != 0;
      bool has_month_count = m->month_count != 0;
      bool has_prize_description = !m->prize_description.empty();
      bool has_winners_selection_date = m->winners_selection_date != 0;
      bool has_winner_count = m->winner_count != 0;
      bool has_unclaimed_count = m->unclaimed_count != 0;
      bool has_winner_user_ids = !m->winner_user_ids.empty();
      bool has_star_count = m->star_count != 0;
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->only_new_subscribers);
      STORE_FLAG(m->was_refunded);
      STORE_FLAG(has_giveaway_message_id);
      STORE_FLAG(has_boosted_channel_id);
      STORE_FLAG(has_additional_dialog_count);
      STORE_FLAG(has_month_count);
      STORE_FLAG(has_prize_description);
      STORE_FLAG(has_winners_selection_date);
      STORE_FLAG(has_winner_count);
      STORE_FLAG(has_unclaimed_count);
      STORE_FLAG(has_winner_user_ids);
      STORE_FLAG(has_star_count);
      END_STORE_FLAGS();
      if (has_giveaway_message_id) {
        store(m->giveaway_message_id, storer);
      }
      if (has_boosted_channel_id) {
        store(m->boosted_channel_id, storer);
      }
      if (has_additional_dialog_count) {
        store(m->additional_dialog_count, storer);
      }
      if (has_month_count) {
        store(m->month_count, storer);
      }
      if (has_prize_description) {
        store(m->prize_description, storer);
      }
      if (has_winners_selection_date) {
        store(m->winners_selection_date, storer);
      }
      if (has_winner_count) {
        store(m->winner_count, storer);
      }
      if (has_unclaimed_count) {
        store(m->unclaimed_count, storer);
      }
      if (has_winner_user_ids) {
        store(m->winner_user_ids, storer);
      }
      if (has_star_count) {
        store(m->star_count, storer);
      }
      break;
    }
    case MessageContentType::ExpiredVideoNote:
      break;
    case MessageContentType::ExpiredVoiceNote:
      break;
    case MessageContentType::BoostApply: {
      const auto *m = static_cast<const MessageBoostApply *>(content);
      BEGIN_STORE_FLAGS();
      END_STORE_FLAGS();
      store(m->boost_count, storer);
      break;
    }
    case MessageContentType::DialogShared: {
      const auto *m = static_cast<const MessageDialogShared *>(content);
      BEGIN_STORE_FLAGS();
      END_STORE_FLAGS();
      store(m->shared_dialogs, storer);
      store(m->button_id, storer);
      break;
    }
    case MessageContentType::PaidMedia: {
      const auto *m = static_cast<const MessagePaidMedia *>(content);
      bool has_caption = !m->caption.is_empty();
      bool has_payload = !m->payload.empty();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_caption);
      STORE_FLAG(has_payload);
      END_STORE_FLAGS();
      store(m->media, storer);
      if (has_caption) {
        store(m->caption, storer);
      }
      store(m->star_count, storer);
      if (has_payload) {
        store(m->payload, storer);
      }
      break;
    }
    case MessageContentType::PaymentRefunded: {
      const auto *m = static_cast<const MessagePaymentRefunded *>(content);
      bool has_invoice_payload = !m->invoice_payload.empty();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_invoice_payload);
      END_STORE_FLAGS();
      store(m->dialog_id, storer);
      store(m->currency, storer);
      store(m->total_amount, storer);
      if (has_invoice_payload) {
        store(m->invoice_payload, storer);
      }
      store(m->telegram_payment_charge_id, storer);
      store(m->provider_payment_charge_id, storer);
      break;
    }
    case MessageContentType::GiftStars: {
      const auto *m = static_cast<const MessageGiftStars *>(content);
      bool has_crypto_amount = !m->crypto_currency.empty();
      bool has_transaction_id = !m->transaction_id.empty();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_crypto_amount);
      STORE_FLAG(has_transaction_id);
      END_STORE_FLAGS();
      store(m->currency, storer);
      store(m->amount, storer);
      store(m->star_count, storer);
      if (has_crypto_amount) {
        store(m->crypto_currency, storer);
        store(m->crypto_amount, storer);
      }
      if (has_transaction_id) {
        store(m->transaction_id, storer);
      }
      break;
    }
    case MessageContentType::PrizeStars: {
      const auto *m = static_cast<const MessagePrizeStars *>(content);
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->is_unclaimed);
      END_STORE_FLAGS();
      store(m->star_count, storer);
      store(m->transaction_id, storer);
      store(m->boosted_dialog_id, storer);
      store(m->giveaway_message_id, storer);
      break;
    }
    case MessageContentType::StarGift: {
      const auto *m = static_cast<const MessageStarGift *>(content);
      bool has_text = !m->text.is_empty();
      bool has_upgrade_star_count = m->upgrade_star_count != 0;
      bool has_upgrade_message_id = m->upgrade_message_id.is_valid();
      bool has_owner_dialog_id = m->owner_dialog_id.is_valid();
      bool has_saved_id = m->saved_id != 0;
      bool has_sender_dialog_id = m->sender_dialog_id.is_valid();
      bool has_gift_message_id = m->gift_message_id.is_valid();
      bool has_prepaid_upgrade_hash = !m->prepaid_upgrade_hash.empty();
      bool has_receiver_dialog_id = m->receiver_dialog_id.is_valid();
      bool has_gift_num = m->gift_num != 0;
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->name_hidden);
      STORE_FLAG(m->is_saved);
      STORE_FLAG(m->was_converted);
      STORE_FLAG(has_text);
      STORE_FLAG(m->was_upgraded);
      STORE_FLAG(m->can_upgrade);
      STORE_FLAG(has_upgrade_star_count);
      STORE_FLAG(m->was_refunded);
      STORE_FLAG(has_upgrade_message_id);
      STORE_FLAG(has_owner_dialog_id);
      STORE_FLAG(has_saved_id);
      STORE_FLAG(has_sender_dialog_id);
      STORE_FLAG(m->is_prepaid_upgrade);
      STORE_FLAG(has_gift_message_id);
      STORE_FLAG(has_prepaid_upgrade_hash);
      STORE_FLAG(m->is_upgrade_separate);
      STORE_FLAG(m->is_auction_acquired);
      STORE_FLAG(has_receiver_dialog_id);
      STORE_FLAG(has_gift_num);
      END_STORE_FLAGS();
      store(m->star_gift, storer);
      if (has_text) {
        store(m->text, storer);
      }
      store(m->convert_star_count, storer);
      if (has_upgrade_star_count) {
        store(m->upgrade_star_count, storer);
      }
      if (has_upgrade_message_id) {
        store(m->upgrade_message_id, storer);
      }
      if (has_owner_dialog_id) {
        store(m->owner_dialog_id, storer);
      }
      if (has_saved_id) {
        store(m->saved_id, storer);
      }
      if (has_sender_dialog_id) {
        store(m->sender_dialog_id, storer);
      }
      if (has_gift_message_id) {
        store(m->gift_message_id, storer);
      }
      if (has_prepaid_upgrade_hash) {
        store(m->prepaid_upgrade_hash, storer);
      }
      if (has_receiver_dialog_id) {
        store(m->receiver_dialog_id, storer);
      }
      if (has_gift_num) {
        store(m->gift_num, storer);
      }
      break;
    }
    case MessageContentType::StarGiftUnique: {
      const auto *m = static_cast<const MessageStarGiftUnique *>(content);
      bool has_transfer_star_count = m->transfer_star_count != 0;
      bool has_can_export_at = m->can_export_at != 0;
      bool has_owner_dialog_id = m->owner_dialog_id.is_valid();
      bool has_saved_id = m->saved_id != 0;
      bool has_sender_dialog_id = m->sender_dialog_id.is_valid();
      bool has_can_transfer_at = m->can_transfer_at != 0;
      bool has_can_resell_at = m->can_resell_at != 0;
      bool has_gift_message_id = m->gift_message_id.is_valid();
      bool has_resale_price = !m->resale_price.is_empty();
      bool has_drop_original_details_star_count = m->drop_original_details_star_count != 0;
      bool has_can_craft_at = m->can_craft_at != 0;
      bool has_text = !m->text.is_empty();
      bool has_onchain_gram_amount = m->onchain_gram_amount != 0;
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_transfer_star_count);
      STORE_FLAG(has_can_export_at);
      STORE_FLAG(m->is_saved);
      STORE_FLAG(m->is_upgrade);
      STORE_FLAG(m->was_transferred);
      STORE_FLAG(m->can_transfer);  // 5
      STORE_FLAG(m->was_refunded);
      STORE_FLAG(has_owner_dialog_id);
      STORE_FLAG(has_saved_id);
      STORE_FLAG(has_sender_dialog_id);
      STORE_FLAG(has_can_transfer_at);  // 10
      STORE_FLAG(has_can_resell_at);
      STORE_FLAG(false);  // has_resale_star_count
      STORE_FLAG(has_gift_message_id);
      STORE_FLAG(has_resale_price);
      STORE_FLAG(m->is_prepaid_upgrade);  // 15
      STORE_FLAG(has_drop_original_details_star_count);
      STORE_FLAG(m->is_assigned);
      STORE_FLAG(m->from_offer);
      STORE_FLAG(m->from_craft);
      STORE_FLAG(has_can_craft_at);  // 20
      STORE_FLAG(m->name_hidden);
      STORE_FLAG(has_text);
      STORE_FLAG(has_onchain_gram_amount);
      END_STORE_FLAGS();
      store(m->star_gift, storer);
      if (has_transfer_star_count) {
        store(m->transfer_star_count, storer);
      }
      if (has_can_export_at) {
        store(m->can_export_at, storer);
      }
      if (has_owner_dialog_id) {
        store(m->owner_dialog_id, storer);
      }
      if (has_saved_id) {
        store(m->saved_id, storer);
      }
      if (has_sender_dialog_id) {
        store(m->sender_dialog_id, storer);
      }
      if (has_can_transfer_at) {
        store(m->can_transfer_at, storer);
      }
      if (has_can_resell_at) {
        store(m->can_resell_at, storer);
      }
      if (has_gift_message_id) {
        store(m->gift_message_id, storer);
      }
      if (has_resale_price) {
        store(m->resale_price, storer);
      }
      if (has_drop_original_details_star_count) {
        store(m->drop_original_details_star_count, storer);
      }
      if (has_can_craft_at) {
        store(m->can_craft_at, storer);
      }
      if (has_text) {
        store(m->text, storer);
      }
      if (has_onchain_gram_amount) {
        store(m->onchain_gram_amount, storer);
      }
      break;
    }
    case MessageContentType::PaidMessagesRefunded: {
      const auto *m = static_cast<const MessagePaidMessagesRefunded *>(content);
      BEGIN_STORE_FLAGS();
      END_STORE_FLAGS();
      store(m->message_count, storer);
      store(m->star_count, storer);
      break;
    }
    case MessageContentType::PaidMessagesPrice: {
      const auto *m = static_cast<const MessagePaidMessagesPrice *>(content);
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->broadcast_messages_allowed);
      END_STORE_FLAGS();
      store(m->star_count, storer);
      break;
    }
    case MessageContentType::ConferenceCall: {
      const auto *m = static_cast<const MessageConferenceCall *>(content);
      bool has_duration = m->duration != 0;
      bool has_other_participant_dialog_ids = !m->other_participant_dialog_ids.empty();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->is_active);
      STORE_FLAG(m->is_video);
      STORE_FLAG(m->was_missed);
      STORE_FLAG(has_duration);
      STORE_FLAG(has_other_participant_dialog_ids);
      END_STORE_FLAGS();
      store(m->call_id, storer);
      if (has_duration) {
        store(m->duration, storer);
      }
      if (has_other_participant_dialog_ids) {
        store(m->other_participant_dialog_ids, storer);
      }
      break;
    }
    case MessageContentType::ToDoList: {
      const auto *m = static_cast<const MessageToDoList *>(content);
      BEGIN_STORE_FLAGS();
      END_STORE_FLAGS();
      store(m->list, storer);
      store(m->completions, storer);
      break;
    }
    case MessageContentType::TodoCompletions: {
      const auto *m = static_cast<const MessageTodoCompletions *>(content);
      bool has_to_do_message_id = m->to_do_message_id.is_valid();
      bool has_completed_task_ids = !m->completed_task_ids.empty();
      bool has_incompleted_task_ids = !m->incompleted_task_ids.empty();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_to_do_message_id);
      STORE_FLAG(has_completed_task_ids);
      STORE_FLAG(has_incompleted_task_ids);
      END_STORE_FLAGS();
      if (has_to_do_message_id) {
        store(m->to_do_message_id, storer);
      }
      if (has_completed_task_ids) {
        store(m->completed_task_ids, storer);
      }
      if (has_incompleted_task_ids) {
        store(m->incompleted_task_ids, storer);
      }
      break;
    }
    case MessageContentType::TodoAppendTasks: {
      const auto *m = static_cast<const MessageTodoAppendTasks *>(content);
      bool has_to_do_message_id = m->to_do_message_id.is_valid();
      bool has_items = !m->items.empty();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_to_do_message_id);
      STORE_FLAG(has_items);
      END_STORE_FLAGS();
      if (has_to_do_message_id) {
        store(m->to_do_message_id, storer);
      }
      if (has_items) {
        store(m->items, storer);
      }
      break;
    }
    case MessageContentType::GiftTon: {
      const auto *m = static_cast<const MessageGiftTon *>(content);
      bool has_transaction_id = !m->transaction_id.empty();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_transaction_id);
      END_STORE_FLAGS();
      store(m->currency, storer);
      store(m->amount, storer);
      store(m->crypto_currency, storer);
      store(m->crypto_amount, storer);
      if (has_transaction_id) {
        store(m->transaction_id, storer);
      }
      break;
    }
    case MessageContentType::SuggestedPostSuccess: {
      const auto *m = static_cast<const MessageSuggestedPostSuccess *>(content);
      bool has_suggested_post_message_id = m->suggested_post_message_id.is_valid();
      bool has_amount = m->amount != CurrencyAmount();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_suggested_post_message_id);
      STORE_FLAG(has_amount);
      END_STORE_FLAGS();
      if (has_suggested_post_message_id) {
        store(m->suggested_post_message_id, storer);
      }
      if (has_amount) {
        store(m->amount, storer);
      }
      break;
    }
    case MessageContentType::SuggestedPostRefund: {
      const auto *m = static_cast<const MessageSuggestedPostRefund *>(content);
      bool has_suggested_post_message_id = m->suggested_post_message_id.is_valid();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_suggested_post_message_id);
      STORE_FLAG(m->is_payer_initiated);
      END_STORE_FLAGS();
      if (has_suggested_post_message_id) {
        store(m->suggested_post_message_id, storer);
      }
      break;
    }
    case MessageContentType::SuggestedPostApproval: {
      const auto *m = static_cast<const MessageSuggestedPostApproval *>(content);
      bool has_suggested_post_message_id = m->suggested_post_message_id.is_valid();
      bool has_comment = !m->comment.empty();
      bool has_price = !m->price.is_empty();
      bool has_send_date = m->send_date != 0;
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_suggested_post_message_id);
      STORE_FLAG(has_price);
      STORE_FLAG(has_comment);
      STORE_FLAG(has_send_date);
      STORE_FLAG(m->is_rejected);
      STORE_FLAG(m->is_balance_too_low);
      END_STORE_FLAGS();
      if (has_suggested_post_message_id) {
        store(m->suggested_post_message_id, storer);
      }
      if (has_price) {
        store(m->price, storer);
      }
      if (has_comment) {
        store(m->comment, storer);
      }
      if (has_send_date) {
        store(m->send_date, storer);
      }
      break;
    }
    case MessageContentType::SuggestBirthday: {
      const auto *m = static_cast<const MessageSuggestBirthday *>(content);
      BEGIN_STORE_FLAGS();
      END_STORE_FLAGS();
      store(m->birthdate, storer);
      break;
    }
    case MessageContentType::StarGiftPurchaseOffer: {
      const auto *m = static_cast<const MessageStarGiftPurchaseOffer *>(content);
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->is_accepted);
      STORE_FLAG(m->is_declined);
      END_STORE_FLAGS();
      store(m->star_gift, storer);
      store(m->price, storer);
      store(m->expires_at, storer);
      break;
    }
    case MessageContentType::StarGiftPurchaseOfferDeclined: {
      const auto *m = static_cast<const MessageStarGiftPurchaseOfferDeclined *>(content);
      bool has_offer_message_id = m->offer_message_id.is_valid();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->was_expired);
      STORE_FLAG(has_offer_message_id);
      END_STORE_FLAGS();
      store(m->star_gift, storer);
      store(m->price, storer);
      if (has_offer_message_id) {
        store(m->offer_message_id, storer);
      }
      break;
    }
    case MessageContentType::NewCreatorPending: {
      const auto *m = static_cast<const MessageNewCreatorPending *>(content);
      bool has_new_creator_user_id = m->new_creator_user_id.is_valid();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_new_creator_user_id);
      END_STORE_FLAGS();
      if (has_new_creator_user_id) {
        store(m->new_creator_user_id, storer);
      }
      break;
    }
    case MessageContentType::ChangeCreator: {
      const auto *m = static_cast<const MessageChangeCreator *>(content);
      BEGIN_STORE_FLAGS();
      END_STORE_FLAGS();
      store(m->new_creator_user_id, storer);
      break;
    }
    case MessageContentType::NoForwardsToggle: {
      const auto *m = static_cast<const MessageNoForwardsToggle *>(content);
      bool has_request_message_id = m->request_message_id.is_valid();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->prev_value);
      STORE_FLAG(m->new_value);
      STORE_FLAG(has_request_message_id);
      END_STORE_FLAGS();
      if (has_request_message_id) {
        store(m->request_message_id, storer);
      }
      break;
    }
    case MessageContentType::NoForwardsRequest: {
      const auto *m = static_cast<const MessageNoForwardsRequest *>(content);
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->is_expired);
      STORE_FLAG(m->prev_value);
      STORE_FLAG(m->new_value);
      END_STORE_FLAGS();
      break;
    }
    case MessageContentType::ManagedBotCreated: {
      const auto *m = static_cast<const MessageManagedBotCreated *>(content);
      BEGIN_STORE_FLAGS();
      END_STORE_FLAGS();
      store(m->bot_user_id, storer);
      break;
    }
    case MessageContentType::PollAppendAnswer: {
      const auto *m = static_cast<const MessagePollAppendAnswer *>(content);
      bool has_poll_message_id = m->poll_message_id.is_valid();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_poll_message_id);
      END_STORE_FLAGS();
      if (has_poll_message_id) {
        store(m->poll_message_id, storer);
      }
      store(m->text, storer);
      store(m->data, storer);
      break;
    }
    case MessageContentType::PollDeleteAnswer: {
      const auto *m = static_cast<const MessagePollDeleteAnswer *>(content);
      bool has_poll_message_id = m->poll_message_id.is_valid();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_poll_message_id);
      END_STORE_FLAGS();
      if (has_poll_message_id) {
        store(m->poll_message_id, storer);
      }
      store(m->text, storer);
      store(m->data, storer);
      break;
    }
    case MessageContentType::RichText: {
      const auto *m = static_cast<const MessageRichText *>(content);
      BEGIN_STORE_FLAGS();
      END_STORE_FLAGS();
      store(m->rich_message, storer);
      break;
    }
    case MessageContentType::ChangeCommunity: {
      const auto *m = static_cast<const MessageChangeCommunity *>(content);
      bool has_community_id = m->community_id.is_valid();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_community_id);
      END_STORE_FLAGS();
      if (has_community_id) {
        store(m->community_id, storer);
      }
      break;
    }
    case MessageContentType::ChatJoinedViaCommunity: {
      const auto *m = static_cast<const MessageChatJoinedViaCommunity *>(content);
      BEGIN_STORE_FLAGS();
      END_STORE_FLAGS();
      store(m->community_id, storer);
      break;
    }
    case MessageContentType::GramTransfer: {
      const auto *m = static_cast<const MessageGramTransfer *>(content);
      bool has_comment = !m->comment.empty();
      bool has_on_ramp_provider_name = !m->on_ramp_provider_name.empty();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_comment);
      STORE_FLAG(m->is_comment_encrypted);
      STORE_FLAG(has_on_ramp_provider_name);
      END_STORE_FLAGS();
      store(m->amount, storer);
      store(m->peer_address, storer);
      store(m->transaction_id, storer);
      if (has_comment) {
        store(m->comment, storer);
      }
      if (has_on_ramp_provider_name) {
        store(m->on_ramp_provider_name, storer);
      }
      break;
    }
    case MessageContentType::WalletTonConnectRequest: {
      const auto *m = static_cast<const MessageWalletTonConnectRequest *>(content);
      bool has_topic = !m->topic.empty();
      bool has_trace_id = !m->trace_id.empty();
      bool has_dapp_name = !m->dapp_name.empty();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_topic);
      STORE_FLAG(has_trace_id);
      STORE_FLAG(m->is_accepted);
      STORE_FLAG(m->is_declined);
      STORE_FLAG(has_dapp_name);
      END_STORE_FLAGS();
      store(m->session_id, storer);
      store(m->expire_date, storer);
      if (has_topic) {
        store(m->topic, storer);
      }
      if (has_trace_id) {
        store(m->trace_id, storer);
      }
      if (has_dapp_name) {
        store(m->dapp_name, storer);
      }
      break;
    }
    case MessageContentType::UnpaidMessagesAllowedByLink:
      BEGIN_STORE_FLAGS();
      END_STORE_FLAGS();
      break;
    case MessageContentType::Widget: {
      const auto *m = static_cast<const MessageWidget *>(content);
      bool has_width = m->width != 0;
      bool has_height = m->height != 0;
      bool has_caption = !m->caption.is_empty();
      bool has_public_data = !m->public_data.empty();
      bool has_chat_data = !m->chat_data.empty();
      bool has_widget_id = m->widget_id != 0;
      bool has_public_data_hash = m->public_data_hash != 0;
      BEGIN_STORE_FLAGS();
      STORE_FLAG(has_width);
      STORE_FLAG(has_height);
      STORE_FLAG(has_caption);
      STORE_FLAG(has_public_data);
      STORE_FLAG(has_chat_data);
      STORE_FLAG(has_widget_id);
      STORE_FLAG(m->is_copy);
      STORE_FLAG(m->can_query);
      STORE_FLAG(m->background_query);
      STORE_FLAG(has_public_data_hash);
      STORE_FLAG(m->is_shared);
      END_STORE_FLAGS();
      if (has_width) {
        store(m->width, storer);
      }
      if (has_height) {
        store(m->height, storer);
      }
      store(m->html, storer);
      if (has_caption) {
        store(m->caption, storer);
      }
      if (has_public_data) {
        store(m->public_data, storer);
      }
      if (has_chat_data) {
        store(m->chat_data, storer);
      }
      if (has_widget_id) {
        store(m->widget_id, storer);
      }
      if (has_public_data_hash) {
        store(m->public_data_hash, storer);
      }
      break;
    }
    case MessageContentType::StarGiftOnchainOffer: {
      const auto *m = static_cast<const MessageStarGiftOnchainOffer *>(content);
      bool has_offer_address = !m->offer_address.empty();
      bool has_amount = m->amount != 0;
      bool has_buyer_refund = m->buyer_refund != -1;
      bool has_fine = m->fine != -1;
      bool has_fee_bps = m->fee_bps != 0;
      bool has_expires_at = m->expires_at != 0;
      bool has_offer_message_id = m->offer_message_id.is_valid();
      BEGIN_STORE_FLAGS();
      STORE_FLAG(m->is_buyer);
      STORE_FLAG(m->is_settled);
      STORE_FLAG(m->is_accepted);
      STORE_FLAG(m->is_declined);
      STORE_FLAG(m->is_canceling);
      STORE_FLAG(m->is_canceled);
      STORE_FLAG(m->is_expired);
      STORE_FLAG(has_offer_address);
      STORE_FLAG(has_amount);
      STORE_FLAG(has_buyer_refund);
      STORE_FLAG(has_fine);
      STORE_FLAG(has_fee_bps);
      STORE_FLAG(has_expires_at);
      STORE_FLAG(has_offer_message_id);
      END_STORE_FLAGS();
      store(m->star_gift, storer);
      if (has_offer_address) {
        store(m->offer_address, storer);
      }
      if (has_amount) {
        store(m->amount, storer);
      }
      if (has_buyer_refund) {
        store(m->buyer_refund, storer);
      }
      if (has_fine) {
        store(m->fine, storer);
      }
      if (has_fee_bps) {
        store(m->fee_bps, storer);
      }
      if (has_expires_at) {
        store(m->expires_at, storer);
      }
      if (has_offer_message_id) {
        store(m->offer_message_id, storer);
      }
      break;
    }
    case MessageContentType::BotInvite: {
      const auto *m = static_cast<const MessageBotInvite *>(content);
      BEGIN_STORE_FLAGS();
      END_STORE_FLAGS();
      store(m->inviter_user_id, storer);
      break;
    }
    default:
      UNREACHABLE();
  }
}

template <class ParserT>
static void parse_caption(FormattedText &caption, ParserT &parser) {
  parse(caption.text, parser);
  if (parser.version() >= static_cast<int32>(Version::AddCaptionEntities)) {
    parse(caption.entities, parser);
    remove_empty_entities(caption.entities);
  } else {
    if (!check_utf8(caption.text)) {
      caption.text.clear();
    }
    caption.entities = find_entities(caption.text, false, true);
  }
}

template <class ParserT>
static void parse(unique_ptr<MessageContent> &content, ParserT &parser) {
  Td *td = parser.context()->td().get_actor_unsafe();
  CHECK(td != nullptr);

  MessageContentType content_type;
  parse(content_type, parser);

  bool is_bad = false;
  switch (content_type) {
    case MessageContentType::Animation: {
      auto m = make_unique<MessageAnimation>();
      m->file_id = td->animations_manager_->parse_animation(parser);
      if (parser.version() >= static_cast<int32>(Version::AddMessageMediaSpoiler)) {
        BEGIN_PARSE_FLAGS();
        PARSE_FLAG(m->has_spoiler);
        END_PARSE_FLAGS();
      }
      parse_caption(m->caption, parser);
      is_bad = !m->file_id.is_valid();
      content = std::move(m);
      break;
    }
    case MessageContentType::Audio: {
      auto m = make_unique<MessageAudio>();
      m->file_id = td->audios_manager_->parse_audio(parser);
      parse_caption(m->caption, parser);
      bool legacy_is_listened;
      parse(legacy_is_listened, parser);
      is_bad = !m->file_id.is_valid();
      content = std::move(m);
      break;
    }
    case MessageContentType::Contact: {
      auto m = make_unique<MessageContact>();
      parse(m->contact, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::Document: {
      auto m = make_unique<MessageDocument>();
      m->file_id = td->documents_manager_->parse_document(parser);
      parse_caption(m->caption, parser);
      is_bad = !m->file_id.is_valid();
      content = std::move(m);
      break;
    }
    case MessageContentType::Game: {
      auto m = make_unique<MessageGame>();
      parse(m->game, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::Invoice: {
      auto m = make_unique<MessageInvoice>();
      parse(m->input_invoice, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::LiveLocation: {
      auto m = make_unique<MessageLiveLocation>();
      parse(m->location, parser);
      parse(m->period, parser);
      if (parser.version() >= static_cast<int32>(Version::AddLiveLocationHeading)) {
        parse(m->heading, parser);
      }
      if (parser.version() >= static_cast<int32>(Version::AddLiveLocationProximityAlertDistance)) {
        parse(m->proximity_alert_radius, parser);
      }
      if (m->period <= 0) {
        is_bad = true;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::Location: {
      auto m = make_unique<MessageLocation>();
      parse(m->location, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::Photo: {
      auto m = make_unique<MessagePhoto>();
      bool has_video_file_id = false;
      parse(m->photo, parser);
      is_bad |= m->photo.is_bad();
      if (parser.version() >= static_cast<int32>(Version::AddMessageMediaSpoiler)) {
        BEGIN_PARSE_FLAGS();
        PARSE_FLAG(m->has_spoiler);
        PARSE_FLAG(has_video_file_id);
        END_PARSE_FLAGS();
      }
      parse_caption(m->caption, parser);
      if (has_video_file_id) {
        m->video_file_id = td->videos_manager_->parse_video(parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::Sticker: {
      auto m = make_unique<MessageSticker>();
      m->file_id = td->stickers_manager_->parse_sticker(false, parser);
      if (parser.version() >= static_cast<int32>(Version::AddMessageStickerFlags)) {
        BEGIN_PARSE_FLAGS();
        PARSE_FLAG(m->is_premium);
        END_PARSE_FLAGS();
      }
      is_bad = !m->file_id.is_valid();
      content = std::move(m);
      break;
    }
    case MessageContentType::Text: {
      auto m = make_unique<MessageText>();
      bool has_web_page_id = true;
      bool has_web_page_url = false;
      if (parser.version() >= static_cast<int32>(Version::AddMessageTextFlags)) {
        BEGIN_PARSE_FLAGS();
        PARSE_FLAG(has_web_page_id);
        PARSE_FLAG(m->force_small_media);
        PARSE_FLAG(m->force_large_media);
        PARSE_FLAG(has_web_page_url);
        PARSE_FLAG(m->skip_web_page_confirmation);
        END_PARSE_FLAGS();
      }
      parse(m->text, parser);
      if (has_web_page_id) {
        parse(m->web_page_id, parser);
      }
      if (has_web_page_url) {
        parse(m->web_page_url, parser);
      }
      if (has_web_page_url && has_web_page_id) {
        td->web_pages_manager_->on_load_web_page_url_from_database(m->web_page_id, m->web_page_url);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::Unsupported: {
      auto m = make_unique<MessageUnsupported>();
      if (parser.version() >= static_cast<int32>(Version::AddMessageUnsupportedVersion)) {
        parse(m->version, parser);
      } else {
        m->version = 0;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::Venue: {
      auto m = make_unique<MessageVenue>();
      parse(m->venue, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::Video: {
      auto m = make_unique<MessageVideo>();
      m->file_id = td->videos_manager_->parse_video(parser);
      bool has_alternative_videos = false;
      bool has_hls_files = false;
      bool has_cover = false;
      bool has_start_timestamp = false;
      bool has_storyboard_files = false;
      bool has_storyboard_map_files = false;
      if (parser.version() >= static_cast<int32>(Version::AddMessageMediaSpoiler)) {
        BEGIN_PARSE_FLAGS();
        PARSE_FLAG(m->has_spoiler);
        PARSE_FLAG(has_alternative_videos);
        PARSE_FLAG(has_hls_files);
        PARSE_FLAG(has_cover);
        PARSE_FLAG(has_start_timestamp);
        PARSE_FLAG(has_storyboard_files);
        PARSE_FLAG(has_storyboard_map_files);
        END_PARSE_FLAGS();
      }
      parse_caption(m->caption, parser);
      if (has_alternative_videos) {
        parse(m->alternative_file_ids, parser, [&] { return td->videos_manager_->parse_video(parser); });
      }
      if (has_hls_files) {
        parse(m->hls_file_ids, parser, [&] { return td->documents_manager_->parse_document(parser); });
      }
      if (has_cover) {
        parse(m->cover, parser);
        if (m->cover.is_bad()) {
          is_bad = true;
        }
      }
      if (has_start_timestamp) {
        parse(m->start_timestamp, parser);
      }
      if (has_storyboard_files) {
        parse(m->storyboard_file_ids, parser, [&] { return td->documents_manager_->parse_document(parser); });
      }
      if (has_storyboard_map_files) {
        parse(m->storyboard_map_file_ids, parser, [&] { return td->documents_manager_->parse_document(parser); });
      }

      auto is_invalid_file_id = [](FileId file_id) {
        return !file_id.is_valid();
      };
      if (!m->file_id.is_valid() || any_of(m->alternative_file_ids, is_invalid_file_id) ||
          any_of(m->hls_file_ids, is_invalid_file_id) || any_of(m->storyboard_file_ids, is_invalid_file_id) ||
          any_of(m->storyboard_map_file_ids, is_invalid_file_id)) {
        is_bad = true;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::VideoNote: {
      auto m = make_unique<MessageVideoNote>();
      m->file_id = td->video_notes_manager_->parse_video_note(parser);
      parse(m->is_viewed, parser);
      is_bad = !m->file_id.is_valid();
      content = std::move(m);
      break;
    }
    case MessageContentType::VoiceNote: {
      auto m = make_unique<MessageVoiceNote>();
      m->file_id = td->voice_notes_manager_->parse_voice_note(parser);
      parse_caption(m->caption, parser);
      parse(m->is_listened, parser);
      is_bad = !m->file_id.is_valid();
      content = std::move(m);
      break;
    }
    case MessageContentType::ChatCreate: {
      auto m = make_unique<MessageChatCreate>();
      parse(m->title, parser);
      parse(m->participant_user_ids, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::ChatChangeTitle: {
      auto m = make_unique<MessageChatChangeTitle>();
      parse(m->title, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::ChatChangePhoto: {
      auto m = make_unique<MessageChatChangePhoto>();
      parse(m->photo, parser);
      if (m->photo.is_empty()) {
        is_bad = true;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::ChatDeletePhoto:
      content = make_unique<MessageChatDeletePhoto>();
      break;
    case MessageContentType::ChatDeleteHistory:
      content = make_unique<MessageChatDeleteHistory>();
      break;
    case MessageContentType::ChatAddUsers: {
      auto m = make_unique<MessageChatAddUsers>();
      parse(m->user_ids, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::ChatJoinedByLink: {
      auto m = make_unique<MessageChatJoinedByLink>();
      if (parser.version() >= static_cast<int32>(Version::AddInviteLinksRequiringApproval)) {
        BEGIN_PARSE_FLAGS();
        PARSE_FLAG(m->is_approved);
        END_PARSE_FLAGS();
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::ChatDeleteUser: {
      auto m = make_unique<MessageChatDeleteUser>();
      parse(m->user_id, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::ChatMigrateTo: {
      auto m = make_unique<MessageChatMigrateTo>();
      parse(m->migrated_to_channel_id, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::ChannelCreate: {
      auto m = make_unique<MessageChannelCreate>();
      parse(m->title, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::ChannelMigrateFrom: {
      auto m = make_unique<MessageChannelMigrateFrom>();
      parse(m->title, parser);
      parse(m->migrated_from_chat_id, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::PinMessage: {
      auto m = make_unique<MessagePinMessage>();
      parse(m->message_id, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::GameScore: {
      auto m = make_unique<MessageGameScore>();
      parse(m->game_message_id, parser);
      parse(m->game_id, parser);
      parse(m->score, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::ScreenshotTaken:
      content = make_unique<MessageScreenshotTaken>();
      break;
    case MessageContentType::ChatSetTtl: {
      auto m = make_unique<MessageChatSetTtl>();
      bool has_from_user_id = false;
      if (parser.version() >= static_cast<int32>(Version::AddMessageChatSetTtlFlags)) {
        BEGIN_PARSE_FLAGS();
        PARSE_FLAG(has_from_user_id);
        END_PARSE_FLAGS();
      }
      parse(m->ttl, parser);
      if (has_from_user_id) {
        parse(m->from_user_id, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::Call: {
      auto m = make_unique<MessageCall>();
      bool has_call_access_hash = false;
      if (parser.version() >= static_cast<int32>(Version::AddVideoCallsSupport)) {
        BEGIN_PARSE_FLAGS();
        PARSE_FLAG(m->is_video);
        PARSE_FLAG(has_call_access_hash);
        END_PARSE_FLAGS();
      }
      parse(m->call_id, parser);
      parse(m->duration, parser);
      parse(m->discard_reason.type_, parser);
      if (has_call_access_hash) {
        parse(m->call_access_hash, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::PaymentSuccessful: {
      auto m = make_unique<MessagePaymentSuccessful>();
      bool has_payload;
      bool has_shipping_option_id;
      bool has_order_info;
      bool has_telegram_payment_charge_id;
      bool has_provider_payment_charge_id;
      bool has_invoice_message_id;
      bool is_correctly_stored;
      bool has_invoice_dialog_id;
      bool has_subscription_until_date;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_payload);
      PARSE_FLAG(has_shipping_option_id);
      PARSE_FLAG(has_order_info);
      PARSE_FLAG(has_telegram_payment_charge_id);
      PARSE_FLAG(has_provider_payment_charge_id);
      PARSE_FLAG(has_invoice_message_id);
      PARSE_FLAG(is_correctly_stored);
      PARSE_FLAG(has_invoice_dialog_id);
      PARSE_FLAG(m->is_recurring);
      PARSE_FLAG(m->is_first_recurring);
      PARSE_FLAG(has_subscription_until_date);
      END_PARSE_FLAGS();
      parse(m->currency, parser);
      parse(m->total_amount, parser);
      if (is_correctly_stored) {
        if (has_payload) {
          parse(m->invoice_payload, parser);
        }
        if (has_shipping_option_id) {
          parse(m->shipping_option_id, parser);
        }
      } else {
        if (has_payload) {
          parse(m->total_amount, parser);
        }
        if (has_shipping_option_id) {
          parse(m->invoice_payload, parser);
        }
      }
      if (has_order_info) {
        parse(m->order_info, parser);
      }
      if (has_telegram_payment_charge_id) {
        parse(m->telegram_payment_charge_id, parser);
      }
      if (has_provider_payment_charge_id) {
        parse(m->provider_payment_charge_id, parser);
      }
      if (has_invoice_message_id) {
        parse(m->invoice_message_id, parser);
      }
      if (has_invoice_dialog_id) {
        parse(m->invoice_dialog_id, parser);
      }
      if (has_subscription_until_date) {
        parse(m->subscription_until_date, parser);
      }
      if (is_correctly_stored) {
        content = std::move(m);
      } else {
        content = make_unique<MessageUnsupported>(0);
      }
      break;
    }
    case MessageContentType::ContactRegistered:
      content = make_unique<MessageContactRegistered>();
      break;
    case MessageContentType::ExpiredPhoto:
      content = make_unique<MessageExpiredPhoto>();
      break;
    case MessageContentType::ExpiredVideo:
      content = make_unique<MessageExpiredVideo>();
      break;
    case MessageContentType::CustomServiceAction: {
      auto m = make_unique<MessageCustomServiceAction>();
      parse(m->message, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::WebsiteConnected: {
      auto m = make_unique<MessageWebsiteConnected>();
      parse(m->domain_name, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::PassportDataSent: {
      auto m = make_unique<MessagePassportDataSent>();
      parse(m->types, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::PassportDataReceived: {
      auto m = make_unique<MessagePassportDataReceived>();
      parse(m->values, parser);
      parse(m->credentials, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::Poll: {
      auto m = make_unique<MessagePoll>();
      bool has_caption = false;
      bool has_attached_media = false;
      if (parser.version() >= static_cast<int32>(Version::AddPollCaption)) {
        BEGIN_PARSE_FLAGS();
        PARSE_FLAG(has_caption);
        PARSE_FLAG(has_attached_media);
        END_PARSE_FLAGS();
      }
      parse(m->poll_id, parser);
      if (has_caption) {
        parse_caption(m->caption, parser);
      }
      if (has_attached_media) {
        parse(m->attached_media, parser);
      }
      is_bad = !m->poll_id.is_valid();
      content = std::move(m);
      break;
    }
    case MessageContentType::Dice: {
      auto m = make_unique<MessageDice>();
      bool has_seed = false;
      bool has_stake_ton_count = false;
      bool has_prize_ton_count = false;
      bool has_state_hash = false;
      if (parser.version() >= static_cast<int32>(Version::AddDiceFlags)) {
        BEGIN_PARSE_FLAGS();
        PARSE_FLAG(m->is_stake);
        PARSE_FLAG(has_seed);
        PARSE_FLAG(has_stake_ton_count);
        PARSE_FLAG(has_prize_ton_count);
        PARSE_FLAG(has_state_hash);
        END_PARSE_FLAGS();
      }
      if (parser.version() >= static_cast<int32>(Version::AddDiceEmoji)) {
        parse(m->emoji, parser);
        remove_emoji_modifiers_in_place(m->emoji);
      } else {
        m->emoji = MessageDice::DEFAULT_EMOJI;
      }
      parse(m->dice_value, parser);
      if (has_seed) {
        parse(m->seed, parser);
      }
      if (has_stake_ton_count) {
        parse(m->stake_ton_count, parser);
      }
      if (has_prize_ton_count) {
        parse(m->prize_ton_count, parser);
      }
      if (has_state_hash) {
        parse(m->state_hash, parser);
      }
      is_bad = !m->is_valid();
      content = std::move(m);
      break;
    }
    case MessageContentType::ProximityAlertTriggered: {
      auto m = make_unique<MessageProximityAlertTriggered>();
      parse(m->traveler_dialog_id, parser);
      parse(m->watcher_dialog_id, parser);
      parse(m->distance, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::GroupCall: {
      auto m = make_unique<MessageGroupCall>();
      bool has_duration;
      bool has_schedule_date;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_duration);
      PARSE_FLAG(has_schedule_date);
      END_PARSE_FLAGS();
      parse(m->input_group_call_id, parser);
      if (has_duration) {
        parse(m->duration, parser);
      }
      if (has_schedule_date) {
        parse(m->schedule_date, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::InviteToGroupCall: {
      auto m = make_unique<MessageInviteToGroupCall>();
      parse(m->input_group_call_id, parser);
      parse(m->user_ids, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::ChatSetTheme: {
      auto m = make_unique<MessageChatSetTheme>();
      parse(m->chat_theme, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::WebViewDataSent: {
      auto m = make_unique<MessageWebViewDataSent>();
      parse(m->button_text, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::WebViewDataReceived: {
      auto m = make_unique<MessageWebViewDataReceived>();
      parse(m->button_text, parser);
      parse(m->data, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::GiftPremium: {
      auto m = make_unique<MessageGiftPremium>();
      bool has_crypto_amount;
      bool has_text;
      bool has_days;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_crypto_amount);
      PARSE_FLAG(has_text);
      PARSE_FLAG(has_days);
      END_PARSE_FLAGS();
      parse(m->currency, parser);
      parse(m->amount, parser);
      parse(m->days, parser);
      if (!has_days) {
        m->days = get_premium_duration_day_count(m->days);
      }
      if (has_crypto_amount) {
        parse(m->crypto_currency, parser);
        parse(m->crypto_amount, parser);
      }
      if (has_text) {
        parse(m->text, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::TopicCreate: {
      auto m = make_unique<MessageTopicCreate>();
      if (parser.version() >= static_cast<int32>(Version::SupportBotTopics)) {
        BEGIN_PARSE_FLAGS();
        PARSE_FLAG(m->title_missing);
        END_PARSE_FLAGS();
      }
      parse(m->title, parser);
      parse(m->icon, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::TopicEdit: {
      auto m = make_unique<MessageTopicEdit>();
      parse(m->edited_data, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::SuggestProfilePhoto: {
      auto m = make_unique<MessageSuggestProfilePhoto>();
      parse(m->photo, parser);
      if (m->photo.is_empty()) {
        is_bad = true;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::WriteAccessAllowed:
      content = make_unique<MessageWriteAccessAllowed>();
      break;
    case MessageContentType::RequestedDialog: {
      auto m = make_unique<MessageRequestedDialog>();
      bool has_one_shared_dialog = true;
      if (parser.version() >= static_cast<int32>(Version::SupportMultipleSharedUsers)) {
        BEGIN_PARSE_FLAGS();
        PARSE_FLAG(has_one_shared_dialog);
        END_PARSE_FLAGS();
      }
      if (has_one_shared_dialog) {
        DialogId dialog_id;
        parse(dialog_id, parser);
        m->shared_dialog_ids = {dialog_id};
      } else {
        parse(m->shared_dialog_ids, parser);
        if (m->shared_dialog_ids.size() > 1) {
          for (auto dialog_id : m->shared_dialog_ids) {
            if (dialog_id.get_type() != DialogType::User) {
              is_bad = true;
            }
          }
        }
      }
      if (m->shared_dialog_ids.empty() || !m->shared_dialog_ids[0].is_valid()) {
        is_bad = true;
      }
      parse(m->button_id, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::WebViewWriteAccessAllowed: {
      auto m = make_unique<MessageWebViewWriteAccessAllowed>();
      parse(m->web_app, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::SetBackground: {
      auto m = make_unique<MessageSetBackground>();
      bool has_message_id;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_message_id);
      PARSE_FLAG(m->for_both);
      END_PARSE_FLAGS();
      if (has_message_id) {
        parse(m->old_message_id, parser);
      }
      parse(m->background_info, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::Story: {
      auto m = make_unique<MessageStory>();
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(m->via_mention);
      END_PARSE_FLAGS();
      parse(m->story_full_id, parser);
      if (!m->story_full_id.is_server()) {
        is_bad = true;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::WriteAccessAllowedByRequest:
      content = make_unique<MessageWriteAccessAllowedByRequest>();
      break;
    case MessageContentType::GiftCode: {
      auto m = make_unique<MessageGiftCode>();
      bool has_creator_dialog_id;
      bool has_currency;
      bool has_amount;
      bool has_crypto_currency;
      bool has_crypto_amount;
      bool has_text;
      bool has_days;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(m->via_giveaway);
      PARSE_FLAG(has_creator_dialog_id);
      PARSE_FLAG(m->is_unclaimed);
      PARSE_FLAG(has_currency);
      PARSE_FLAG(has_amount);
      PARSE_FLAG(has_crypto_currency);
      PARSE_FLAG(has_crypto_amount);
      PARSE_FLAG(has_text);
      PARSE_FLAG(has_days);
      END_PARSE_FLAGS();
      if (has_creator_dialog_id) {
        parse(m->creator_dialog_id, parser);
      }
      parse(m->days, parser);
      if (!has_days) {
        m->days = get_premium_duration_day_count(m->days);
      }
      parse(m->code, parser);
      if (has_currency) {
        parse(m->currency, parser);
      }
      if (has_amount) {
        parse(m->amount, parser);
      }
      if (has_crypto_currency) {
        parse(m->crypto_currency, parser);
      }
      if (has_crypto_amount) {
        parse(m->crypto_amount, parser);
      }
      if (has_text) {
        parse(m->text, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::Giveaway: {
      auto m = make_unique<MessageGiveaway>();
      bool has_star_count;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_star_count);
      END_PARSE_FLAGS();
      parse(m->giveaway_parameters, parser);
      parse(m->quantity, parser);
      parse(m->months, parser);
      if (has_star_count) {
        parse(m->star_count, parser);
      }
      if (!m->giveaway_parameters.is_valid()) {
        is_bad = true;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::GiveawayLaunch: {
      auto m = make_unique<MessageGiveawayLaunch>();
      bool has_star_count = false;
      if (parser.version() >= static_cast<int32>(Version::SupportStarGiveaways)) {
        BEGIN_PARSE_FLAGS();
        PARSE_FLAG(has_star_count);
        END_PARSE_FLAGS();
      }
      if (has_star_count) {
        parse(m->star_count, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::GiveawayResults: {
      auto m = make_unique<MessageGiveawayResults>();
      bool has_winner_count;
      bool has_unclaimed_count;
      bool has_giveaway_message_id;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_winner_count);
      PARSE_FLAG(has_unclaimed_count);
      PARSE_FLAG(has_giveaway_message_id);
      PARSE_FLAG(m->is_star_giveaway);
      END_PARSE_FLAGS();
      if (has_winner_count) {
        parse(m->winner_count, parser);
      }
      if (has_unclaimed_count) {
        parse(m->unclaimed_count, parser);
      }
      if (has_giveaway_message_id) {
        parse(m->giveaway_message_id, parser);
      }
      if (m->winner_count < 0 || m->unclaimed_count < 0) {
        is_bad = true;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::GiveawayWinners: {
      auto m = make_unique<MessageGiveawayWinners>();
      bool has_giveaway_message_id;
      bool has_boosted_channel_id;
      bool has_additional_dialog_count;
      bool has_month_count;
      bool has_prize_description;
      bool has_winners_selection_date;
      bool has_winner_count;
      bool has_unclaimed_count;
      bool has_winner_user_ids;
      bool has_star_count;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(m->only_new_subscribers);
      PARSE_FLAG(m->was_refunded);
      PARSE_FLAG(has_giveaway_message_id);
      PARSE_FLAG(has_boosted_channel_id);
      PARSE_FLAG(has_additional_dialog_count);
      PARSE_FLAG(has_month_count);
      PARSE_FLAG(has_prize_description);
      PARSE_FLAG(has_winners_selection_date);
      PARSE_FLAG(has_winner_count);
      PARSE_FLAG(has_unclaimed_count);
      PARSE_FLAG(has_winner_user_ids);
      PARSE_FLAG(has_star_count);
      END_PARSE_FLAGS();
      if (has_giveaway_message_id) {
        parse(m->giveaway_message_id, parser);
      }
      if (has_boosted_channel_id) {
        parse(m->boosted_channel_id, parser);
      }
      if (has_additional_dialog_count) {
        parse(m->additional_dialog_count, parser);
      }
      if (has_month_count) {
        parse(m->month_count, parser);
      }
      if (has_prize_description) {
        parse(m->prize_description, parser);
      }
      if (has_winners_selection_date) {
        parse(m->winners_selection_date, parser);
      }
      if (has_winner_count) {
        parse(m->winner_count, parser);
      }
      if (has_unclaimed_count) {
        parse(m->unclaimed_count, parser);
      }
      if (has_winner_user_ids) {
        parse(m->winner_user_ids, parser);
      }
      if (has_star_count) {
        parse(m->star_count, parser);
      }
      if (m->winner_count < 0 || m->unclaimed_count < 0) {
        is_bad = true;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::ExpiredVideoNote:
      content = make_unique<MessageExpiredVideoNote>();
      break;
    case MessageContentType::ExpiredVoiceNote:
      content = make_unique<MessageExpiredVoiceNote>();
      break;
    case MessageContentType::BoostApply: {
      auto m = make_unique<MessageBoostApply>();
      BEGIN_PARSE_FLAGS();
      END_PARSE_FLAGS();
      parse(m->boost_count, parser);
      if (m->boost_count < 0) {
        is_bad = true;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::DialogShared: {
      auto m = make_unique<MessageDialogShared>();
      BEGIN_PARSE_FLAGS();
      END_PARSE_FLAGS();
      parse(m->shared_dialogs, parser);
      if (m->shared_dialogs.empty() ||
          any_of(m->shared_dialogs, [](const auto &shared_dialog) { return !shared_dialog.is_valid(); })) {
        is_bad = true;
      }
      parse(m->button_id, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::PaidMedia: {
      auto m = make_unique<MessagePaidMedia>();
      bool has_caption;
      bool has_payload;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_caption);
      PARSE_FLAG(has_payload);
      END_PARSE_FLAGS();
      parse(m->media, parser);
      if (has_caption) {
        parse_caption(m->caption, parser);
      }
      parse(m->star_count, parser);
      if (has_payload) {
        parse(m->payload, parser);
      }

      for (auto &media : m->media) {
        if (media.is_empty()) {
          is_bad = true;
        }
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::PaymentRefunded: {
      auto m = make_unique<MessagePaymentRefunded>();
      bool has_invoice_payload;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_invoice_payload);
      END_PARSE_FLAGS();
      parse(m->dialog_id, parser);
      parse(m->currency, parser);
      parse(m->total_amount, parser);
      if (has_invoice_payload) {
        parse(m->invoice_payload, parser);
      }
      parse(m->telegram_payment_charge_id, parser);
      parse(m->provider_payment_charge_id, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::GiftStars: {
      auto m = make_unique<MessageGiftStars>();
      bool has_crypto_amount;
      bool has_transaction_id;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_crypto_amount);
      PARSE_FLAG(has_transaction_id);
      END_PARSE_FLAGS();
      parse(m->currency, parser);
      parse(m->amount, parser);
      parse(m->star_count, parser);
      if (has_crypto_amount) {
        parse(m->crypto_currency, parser);
        parse(m->crypto_amount, parser);
      }
      if (has_transaction_id) {
        parse(m->transaction_id, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::PrizeStars: {
      auto m = make_unique<MessagePrizeStars>();
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(m->is_unclaimed);
      END_PARSE_FLAGS();
      parse(m->star_count, parser);
      parse(m->transaction_id, parser);
      parse(m->boosted_dialog_id, parser);
      parse(m->giveaway_message_id, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::StarGift: {
      auto m = make_unique<MessageStarGift>();
      bool has_text;
      bool has_upgrade_star_count;
      bool has_upgrade_message_id;
      bool has_owner_dialog_id;
      bool has_saved_id;
      bool has_sender_dialog_id;
      bool has_gift_message_id;
      bool has_prepaid_upgrade_hash;
      bool has_receiver_dialog_id;
      bool has_gift_num;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(m->name_hidden);
      PARSE_FLAG(m->is_saved);
      PARSE_FLAG(m->was_converted);
      PARSE_FLAG(has_text);
      PARSE_FLAG(m->was_upgraded);
      PARSE_FLAG(m->can_upgrade);
      PARSE_FLAG(has_upgrade_star_count);
      PARSE_FLAG(m->was_refunded);
      PARSE_FLAG(has_upgrade_message_id);
      PARSE_FLAG(has_owner_dialog_id);
      PARSE_FLAG(has_saved_id);
      PARSE_FLAG(has_sender_dialog_id);
      PARSE_FLAG(m->is_prepaid_upgrade);
      PARSE_FLAG(has_gift_message_id);
      PARSE_FLAG(has_prepaid_upgrade_hash);
      PARSE_FLAG(m->is_upgrade_separate);
      PARSE_FLAG(m->is_auction_acquired);
      PARSE_FLAG(has_receiver_dialog_id);
      PARSE_FLAG(has_gift_num);
      END_PARSE_FLAGS();
      parse(m->star_gift, parser);
      if (has_text) {
        parse(m->text, parser);
      }
      parse(m->convert_star_count, parser);
      if (has_upgrade_star_count) {
        parse(m->upgrade_star_count, parser);
      }
      if (has_upgrade_message_id) {
        parse(m->upgrade_message_id, parser);
      }
      if (has_owner_dialog_id) {
        parse(m->owner_dialog_id, parser);
      }
      if (has_saved_id) {
        parse(m->saved_id, parser);
      }
      if (has_sender_dialog_id) {
        parse(m->sender_dialog_id, parser);
      }
      if (has_gift_message_id) {
        parse(m->gift_message_id, parser);
      }
      if (has_prepaid_upgrade_hash) {
        parse(m->prepaid_upgrade_hash, parser);
      }
      if (has_receiver_dialog_id) {
        parse(m->receiver_dialog_id, parser);
      }
      if (has_gift_num) {
        parse(m->gift_num, parser);
      }
      if (!m->star_gift.is_valid() || m->star_gift.is_unique()) {
        is_bad = true;
        break;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::StarGiftUnique: {
      auto m = make_unique<MessageStarGiftUnique>();
      bool has_transfer_star_count;
      bool has_can_export_at;
      bool has_owner_dialog_id;
      bool has_saved_id;
      bool has_sender_dialog_id;
      bool has_can_transfer_at;
      bool has_can_resell_at;
      bool has_resale_star_count;
      bool has_gift_message_id;
      bool has_resale_price;
      bool has_drop_original_details_star_count;
      bool has_can_craft_at;
      bool has_text;
      bool has_onchain_gram_amount;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_transfer_star_count);
      PARSE_FLAG(has_can_export_at);
      PARSE_FLAG(m->is_saved);
      PARSE_FLAG(m->is_upgrade);
      PARSE_FLAG(m->was_transferred);
      PARSE_FLAG(m->can_transfer);
      PARSE_FLAG(m->was_refunded);
      PARSE_FLAG(has_owner_dialog_id);
      PARSE_FLAG(has_saved_id);
      PARSE_FLAG(has_sender_dialog_id);
      PARSE_FLAG(has_can_transfer_at);
      PARSE_FLAG(has_can_resell_at);
      PARSE_FLAG(has_resale_star_count);
      PARSE_FLAG(has_gift_message_id);
      PARSE_FLAG(has_resale_price);
      PARSE_FLAG(m->is_prepaid_upgrade);
      PARSE_FLAG(has_drop_original_details_star_count);
      PARSE_FLAG(m->is_assigned);
      PARSE_FLAG(m->from_offer);
      PARSE_FLAG(m->from_craft);
      PARSE_FLAG(has_can_craft_at);
      PARSE_FLAG(m->name_hidden);
      PARSE_FLAG(has_text);
      PARSE_FLAG(has_onchain_gram_amount);
      END_PARSE_FLAGS();
      parse(m->star_gift, parser);
      if (has_transfer_star_count) {
        parse(m->transfer_star_count, parser);
      }
      if (has_can_export_at) {
        parse(m->can_export_at, parser);
      }
      if (has_owner_dialog_id) {
        parse(m->owner_dialog_id, parser);
      }
      if (has_saved_id) {
        parse(m->saved_id, parser);
      }
      if (has_sender_dialog_id) {
        parse(m->sender_dialog_id, parser);
      }
      if (has_can_transfer_at) {
        parse(m->can_transfer_at, parser);
      }
      if (has_can_resell_at) {
        parse(m->can_resell_at, parser);
      }
      if (has_resale_star_count) {
        int64 resale_star_count;
        parse(resale_star_count, parser);
        m->resale_price = StarGiftResalePrice::legacy(resale_star_count);
      }
      if (has_gift_message_id) {
        parse(m->gift_message_id, parser);
      }
      if (has_resale_price) {
        parse(m->resale_price, parser);
      }
      if (has_drop_original_details_star_count) {
        parse(m->drop_original_details_star_count, parser);
      }
      if (has_can_craft_at) {
        parse(m->can_craft_at, parser);
      }
      if (has_text) {
        parse(m->text, parser);
      }
      if (has_onchain_gram_amount) {
        parse(m->onchain_gram_amount, parser);
      }
      if (!m->star_gift.is_valid() || m->star_gift.is_unique() == m->was_refunded) {
        is_bad = true;
        break;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::PaidMessagesRefunded: {
      auto m = make_unique<MessagePaidMessagesRefunded>();
      BEGIN_PARSE_FLAGS();
      END_PARSE_FLAGS();
      parse(m->message_count, parser);
      parse(m->star_count, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::PaidMessagesPrice: {
      auto m = make_unique<MessagePaidMessagesPrice>();
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(m->broadcast_messages_allowed);
      END_PARSE_FLAGS();
      parse(m->star_count, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::ConferenceCall: {
      auto m = make_unique<MessageConferenceCall>();
      bool has_duration;
      bool has_other_participant_dialog_ids;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(m->is_active);
      PARSE_FLAG(m->is_video);
      PARSE_FLAG(m->was_missed);
      PARSE_FLAG(has_duration);
      PARSE_FLAG(has_other_participant_dialog_ids);
      END_PARSE_FLAGS();
      parse(m->call_id, parser);
      if (has_duration) {
        parse(m->duration, parser);
      }
      if (has_other_participant_dialog_ids) {
        parse(m->other_participant_dialog_ids, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::ToDoList: {
      auto m = make_unique<MessageToDoList>();
      BEGIN_PARSE_FLAGS();
      END_PARSE_FLAGS();
      parse(m->list, parser);
      parse(m->completions, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::TodoCompletions: {
      auto m = make_unique<MessageTodoCompletions>();
      bool has_to_do_message_id;
      bool has_completed_task_ids;
      bool has_incompleted_task_ids;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_to_do_message_id);
      PARSE_FLAG(has_completed_task_ids);
      PARSE_FLAG(has_incompleted_task_ids);
      END_PARSE_FLAGS();
      if (has_to_do_message_id) {
        parse(m->to_do_message_id, parser);
      }
      if (has_completed_task_ids) {
        parse(m->completed_task_ids, parser);
      }
      if (has_incompleted_task_ids) {
        parse(m->incompleted_task_ids, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::TodoAppendTasks: {
      auto m = make_unique<MessageTodoAppendTasks>();
      bool has_to_do_message_id;
      bool has_items;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_to_do_message_id);
      PARSE_FLAG(has_items);
      END_PARSE_FLAGS();
      if (has_to_do_message_id) {
        parse(m->to_do_message_id, parser);
      }
      if (has_items) {
        parse(m->items, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::GiftTon: {
      auto m = make_unique<MessageGiftTon>();
      bool has_transaction_id;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_transaction_id);
      END_PARSE_FLAGS();
      parse(m->currency, parser);
      parse(m->amount, parser);
      parse(m->crypto_currency, parser);
      parse(m->crypto_amount, parser);
      if (has_transaction_id) {
        parse(m->transaction_id, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::SuggestedPostSuccess: {
      auto m = make_unique<MessageSuggestedPostSuccess>();
      bool has_suggested_post_message_id;
      bool has_amount;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_suggested_post_message_id);
      PARSE_FLAG(has_amount);
      END_PARSE_FLAGS();
      if (has_suggested_post_message_id) {
        parse(m->suggested_post_message_id, parser);
      }
      if (has_amount) {
        parse(m->amount, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::SuggestedPostRefund: {
      auto m = make_unique<MessageSuggestedPostRefund>();
      bool has_suggested_post_message_id;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_suggested_post_message_id);
      PARSE_FLAG(m->is_payer_initiated);
      END_PARSE_FLAGS();
      if (has_suggested_post_message_id) {
        parse(m->suggested_post_message_id, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::SuggestedPostApproval: {
      auto m = make_unique<MessageSuggestedPostApproval>();
      bool has_suggested_post_message_id;
      bool has_comment;
      bool has_price;
      bool has_send_date;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_suggested_post_message_id);
      PARSE_FLAG(has_price);
      PARSE_FLAG(has_comment);
      PARSE_FLAG(has_send_date);
      PARSE_FLAG(m->is_rejected);
      PARSE_FLAG(m->is_balance_too_low);
      END_PARSE_FLAGS();
      if (has_suggested_post_message_id) {
        parse(m->suggested_post_message_id, parser);
      }
      if (has_price) {
        parse(m->price, parser);
      }
      if (has_comment) {
        parse(m->comment, parser);
      }
      if (has_send_date) {
        parse(m->send_date, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::SuggestBirthday: {
      auto m = make_unique<MessageSuggestBirthday>();
      BEGIN_PARSE_FLAGS();
      END_PARSE_FLAGS();
      parse(m->birthdate, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::StarGiftPurchaseOffer: {
      auto m = make_unique<MessageStarGiftPurchaseOffer>();
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(m->is_accepted);
      PARSE_FLAG(m->is_declined);
      END_PARSE_FLAGS();
      parse(m->star_gift, parser);
      parse(m->price, parser);
      parse(m->expires_at, parser);
      if (!m->star_gift.is_valid() || !m->star_gift.is_unique()) {
        is_bad = true;
        break;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::StarGiftPurchaseOfferDeclined: {
      auto m = make_unique<MessageStarGiftPurchaseOfferDeclined>();
      bool has_offer_message_id;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(m->was_expired);
      PARSE_FLAG(has_offer_message_id);
      END_PARSE_FLAGS();
      parse(m->star_gift, parser);
      parse(m->price, parser);
      if (has_offer_message_id) {
        parse(m->offer_message_id, parser);
      }
      if (!m->star_gift.is_valid() || !m->star_gift.is_unique()) {
        is_bad = true;
        break;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::NewCreatorPending: {
      auto m = make_unique<MessageNewCreatorPending>();
      bool has_new_creator_user_id;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_new_creator_user_id);
      END_PARSE_FLAGS();
      if (has_new_creator_user_id) {
        parse(m->new_creator_user_id, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::ChangeCreator: {
      auto m = make_unique<MessageChangeCreator>();
      BEGIN_PARSE_FLAGS();
      END_PARSE_FLAGS();
      parse(m->new_creator_user_id, parser);
      if (!m->new_creator_user_id.is_valid()) {
        is_bad = true;
        break;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::NoForwardsToggle: {
      auto m = make_unique<MessageNoForwardsToggle>();
      bool has_request_message_id;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(m->prev_value);
      PARSE_FLAG(m->new_value);
      PARSE_FLAG(has_request_message_id);
      END_PARSE_FLAGS();
      if (has_request_message_id) {
        parse(m->request_message_id, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::NoForwardsRequest: {
      auto m = make_unique<MessageNoForwardsRequest>();
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(m->is_expired);
      PARSE_FLAG(m->prev_value);
      PARSE_FLAG(m->new_value);
      END_PARSE_FLAGS();
      content = std::move(m);
      break;
    }
    case MessageContentType::ManagedBotCreated: {
      auto m = make_unique<MessageManagedBotCreated>();
      BEGIN_PARSE_FLAGS();
      END_PARSE_FLAGS();
      parse(m->bot_user_id, parser);
      if (!m->bot_user_id.is_valid()) {
        is_bad = true;
        break;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::PollAppendAnswer: {
      auto m = make_unique<MessagePollAppendAnswer>();
      bool has_poll_message_id;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_poll_message_id);
      END_PARSE_FLAGS();
      if (has_poll_message_id) {
        parse(m->poll_message_id, parser);
      }
      parse(m->text, parser);
      parse(m->data, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::PollDeleteAnswer: {
      auto m = make_unique<MessagePollDeleteAnswer>();
      bool has_poll_message_id;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_poll_message_id);
      END_PARSE_FLAGS();
      if (has_poll_message_id) {
        parse(m->poll_message_id, parser);
      }
      parse(m->text, parser);
      parse(m->data, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::RichText: {
      auto m = make_unique<MessageRichText>();
      BEGIN_PARSE_FLAGS();
      END_PARSE_FLAGS();
      parse(m->rich_message, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::ChangeCommunity: {
      auto m = make_unique<MessageChangeCommunity>();
      bool has_community_id;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_community_id);
      END_PARSE_FLAGS();
      if (has_community_id) {
        parse(m->community_id, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::ChatJoinedViaCommunity: {
      auto m = make_unique<MessageChatJoinedViaCommunity>();
      BEGIN_PARSE_FLAGS();
      END_PARSE_FLAGS();
      parse(m->community_id, parser);
      content = std::move(m);
      break;
    }
    case MessageContentType::GramTransfer: {
      auto m = make_unique<MessageGramTransfer>();
      bool has_comment;
      bool has_on_ramp_provider_name;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_comment);
      PARSE_FLAG(m->is_comment_encrypted);
      PARSE_FLAG(has_on_ramp_provider_name);
      END_PARSE_FLAGS();
      parse(m->amount, parser);
      parse(m->peer_address, parser);
      parse(m->transaction_id, parser);
      if (has_comment) {
        parse(m->comment, parser);
      }
      if (has_on_ramp_provider_name) {
        parse(m->on_ramp_provider_name, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::WalletTonConnectRequest: {
      auto m = make_unique<MessageWalletTonConnectRequest>();
      bool has_topic;
      bool has_trace_id;
      bool has_dapp_name;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_topic);
      PARSE_FLAG(has_trace_id);
      PARSE_FLAG(m->is_accepted);
      PARSE_FLAG(m->is_declined);
      PARSE_FLAG(has_dapp_name);
      END_PARSE_FLAGS();
      parse(m->session_id, parser);
      parse(m->expire_date, parser);
      if (has_topic) {
        parse(m->topic, parser);
      }
      if (has_trace_id) {
        parse(m->trace_id, parser);
      }
      if (has_dapp_name) {
        parse(m->dapp_name, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::UnpaidMessagesAllowedByLink: {
      auto m = make_unique<MessageUnpaidMessagesAllowedByLink>();
      BEGIN_PARSE_FLAGS();
      END_PARSE_FLAGS();
      content = std::move(m);
      break;
    }
    case MessageContentType::Widget: {
      auto m = make_unique<MessageWidget>();
      bool has_width;
      bool has_height;
      bool has_caption;
      bool has_public_data;
      bool has_chat_data;
      bool has_widget_id;
      bool has_public_data_hash;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(has_width);
      PARSE_FLAG(has_height);
      PARSE_FLAG(has_caption);
      PARSE_FLAG(has_public_data);
      PARSE_FLAG(has_chat_data);
      PARSE_FLAG(has_widget_id);
      PARSE_FLAG(m->is_copy);
      PARSE_FLAG(m->can_query);
      PARSE_FLAG(m->background_query);
      PARSE_FLAG(has_public_data_hash);
      PARSE_FLAG(m->is_shared);
      END_PARSE_FLAGS();
      if (has_width) {
        parse(m->width, parser);
      }
      if (has_height) {
        parse(m->height, parser);
      }
      parse(m->html, parser);
      if (has_caption) {
        parse_caption(m->caption, parser);
      }
      if (has_public_data) {
        parse(m->public_data, parser);
      }
      if (has_chat_data) {
        parse(m->chat_data, parser);
      }
      if (has_widget_id) {
        parse(m->widget_id, parser);
      }
      if (has_public_data_hash) {
        parse(m->public_data_hash, parser);
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::StarGiftOnchainOffer: {
      auto m = make_unique<MessageStarGiftOnchainOffer>();
      bool has_offer_address;
      bool has_amount;
      bool has_buyer_refund;
      bool has_fine;
      bool has_fee_bps;
      bool has_expires_at;
      bool has_offer_message_id;
      BEGIN_PARSE_FLAGS();
      PARSE_FLAG(m->is_buyer);
      PARSE_FLAG(m->is_settled);
      PARSE_FLAG(m->is_accepted);
      PARSE_FLAG(m->is_declined);
      PARSE_FLAG(m->is_canceling);
      PARSE_FLAG(m->is_canceled);
      PARSE_FLAG(m->is_expired);
      PARSE_FLAG(has_offer_address);
      PARSE_FLAG(has_amount);
      PARSE_FLAG(has_buyer_refund);
      PARSE_FLAG(has_fine);
      PARSE_FLAG(has_fee_bps);
      PARSE_FLAG(has_expires_at);
      PARSE_FLAG(has_offer_message_id);
      END_PARSE_FLAGS();
      parse(m->star_gift, parser);
      if (has_offer_address) {
        parse(m->offer_address, parser);
      }
      if (has_amount) {
        parse(m->amount, parser);
      }
      if (has_buyer_refund) {
        parse(m->buyer_refund, parser);
      }
      if (has_fine) {
        parse(m->fine, parser);
      }
      if (has_fee_bps) {
        parse(m->fee_bps, parser);
      }
      if (has_expires_at) {
        parse(m->expires_at, parser);
      }
      if (has_offer_message_id) {
        parse(m->offer_message_id, parser);
      }
      if (!m->star_gift.is_valid() || !m->star_gift.is_unique()) {
        is_bad = true;
        break;
      }
      content = std::move(m);
      break;
    }
    case MessageContentType::BotInvite: {
      auto m = make_unique<MessageBotInvite>();
      BEGIN_PARSE_FLAGS();
      END_PARSE_FLAGS();
      parse(m->inviter_user_id, parser);
      if (!m->inviter_user_id.is_valid()) {
        is_bad = true;
        break;
      }
      content = std::move(m);
      break;
    }

    default:
      is_bad = true;
  }
  if (is_bad) {
    LOG(ERROR) << "Load a message with an invalid content of type " << content_type;
    content = make_unique<MessageUnsupported>(0);
  }
}

void store_message_content(const MessageContent *content, LogEventStorerCalcLength &storer) {
  store(content, storer);
}

void store_message_content(const MessageContent *content, LogEventStorerUnsafe &storer) {
  store(content, storer);
}

void parse_message_content(unique_ptr<MessageContent> &content, LogEventParser &parser) {
  parse(content, parser);
}

InlineMessageContent create_inline_message_content(Td *td, FileId file_id,
                                                   tl_object_ptr<telegram_api::BotInlineMessage> &&bot_inline_message,
                                                   int32 allowed_media_content_id, Photo *photo, Game *game) {
  CHECK(bot_inline_message != nullptr);
  CHECK((allowed_media_content_id == td_api::inputMessagePhoto::ID) == (photo != nullptr));
  CHECK((allowed_media_content_id == td_api::inputMessageGame::ID) == (game != nullptr));
  CHECK((allowed_media_content_id != td_api::inputMessagePhoto::ID &&
         allowed_media_content_id != td_api::inputMessageGame::ID && allowed_media_content_id != -1) ==
        file_id.is_valid());

  InlineMessageContent result;
  telegram_api::object_ptr<telegram_api::ReplyMarkup> reply_markup;
  switch (bot_inline_message->get_id()) {
    case telegram_api::botInlineMessageText::ID: {
      auto inline_message = telegram_api::move_object_as<telegram_api::botInlineMessageText>(bot_inline_message);
      auto text = get_formatted_text(td->user_manager_.get(), std::move(inline_message->message_),
                                     std::move(inline_message->entities_), false, false, "botInlineMessageText");
      result.disable_web_page_preview = inline_message->no_webpage_;
      result.invert_media = inline_message->invert_media_;
      WebPageId web_page_id;
      if (!result.disable_web_page_preview) {
        web_page_id = td->web_pages_manager_->get_web_page_by_url(get_first_url(text).str());
      }
      result.message_content =
          td::make_unique<MessageText>(std::move(text), web_page_id, false, false, false, string());
      reply_markup = std::move(inline_message->reply_markup_);
      break;
    }
    case telegram_api::botInlineMessageMediaWebPage::ID: {
      auto inline_message =
          telegram_api::move_object_as<telegram_api::botInlineMessageMediaWebPage>(bot_inline_message);
      string web_page_url;
      if (inline_message->manual_) {
        web_page_url = std::move(inline_message->url_);
      }
      auto text =
          get_formatted_text(td->user_manager_.get(), std::move(inline_message->message_),
                             std::move(inline_message->entities_), false, false, "botInlineMessageMediaWebPage");
      auto web_page_id =
          td->web_pages_manager_->get_web_page_by_url(web_page_url.empty() ? get_first_url(text).str() : web_page_url);
      result.message_content = td::make_unique<MessageText>(
          std::move(text), web_page_id, inline_message->force_small_media_, inline_message->force_large_media_,
          inline_message->safe_, std::move(web_page_url));
      reply_markup = std::move(inline_message->reply_markup_);
      result.invert_media = inline_message->invert_media_;
      break;
    }
    case telegram_api::botInlineMessageRichMessage::ID: {
      auto inline_message = telegram_api::move_object_as<telegram_api::botInlineMessageRichMessage>(bot_inline_message);
      result.message_content =
          td::make_unique<MessageRichText>(RichMessage(td, std::move(inline_message->rich_message_), DialogId()));
      reply_markup = std::move(inline_message->reply_markup_);
      break;
    }
    case telegram_api::botInlineMessageMediaInvoice::ID: {
      auto inline_message =
          telegram_api::move_object_as<telegram_api::botInlineMessageMediaInvoice>(bot_inline_message);
      reply_markup = std::move(inline_message->reply_markup_);
      result.message_content = make_unique<MessageInvoice>(InputInvoice(std::move(inline_message), td, DialogId()));
      break;
    }
    case telegram_api::botInlineMessageMediaGeo::ID: {
      auto inline_message = telegram_api::move_object_as<telegram_api::botInlineMessageMediaGeo>(bot_inline_message);
      if (inline_message->period_ > 0) {
        result.message_content =
            make_unique<MessageLiveLocation>(Location(td, inline_message->geo_), inline_message->period_,
                                             inline_message->heading_, inline_message->proximity_notification_radius_);
      } else {
        result.message_content = make_unique<MessageLocation>(Location(td, inline_message->geo_));
      }
      reply_markup = std::move(inline_message->reply_markup_);
      break;
    }
    case telegram_api::botInlineMessageMediaVenue::ID: {
      auto inline_message = telegram_api::move_object_as<telegram_api::botInlineMessageMediaVenue>(bot_inline_message);
      result.message_content = make_unique<MessageVenue>(
          Venue(td, inline_message->geo_, std::move(inline_message->title_), std::move(inline_message->address_),
                std::move(inline_message->provider_), std::move(inline_message->venue_id_),
                std::move(inline_message->venue_type_)));
      reply_markup = std::move(inline_message->reply_markup_);
      break;
    }
    case telegram_api::botInlineMessageMediaContact::ID: {
      auto inline_message =
          telegram_api::move_object_as<telegram_api::botInlineMessageMediaContact>(bot_inline_message);
      result.message_content = make_unique<MessageContact>(
          Contact(std::move(inline_message->phone_number_), std::move(inline_message->first_name_),
                  std::move(inline_message->last_name_), std::move(inline_message->vcard_), UserId()));
      reply_markup = std::move(inline_message->reply_markup_);
      break;
    }
    case telegram_api::botInlineMessageMediaAuto::ID: {
      auto inline_message = telegram_api::move_object_as<telegram_api::botInlineMessageMediaAuto>(bot_inline_message);
      auto caption =
          get_message_text(td->user_manager_.get(), inline_message->message_, std::move(inline_message->entities_),
                           true, false, 0, false, "create_inline_message_content");
      if (allowed_media_content_id == td_api::inputMessageAnimation::ID) {
        result.message_content = make_unique<MessageAnimation>(file_id, std::move(caption), false);
      } else if (allowed_media_content_id == td_api::inputMessageAudio::ID) {
        result.message_content = make_unique<MessageAudio>(file_id, std::move(caption));
      } else if (allowed_media_content_id == td_api::inputMessageDocument::ID) {
        result.message_content = make_unique<MessageDocument>(file_id, std::move(caption));
      } else if (allowed_media_content_id == td_api::inputMessageGame::ID) {
        CHECK(game != nullptr);
        // TODO game->set_short_name(std::move(caption));
        result.message_content = make_unique<MessageGame>(std::move(*game));
      } else if (allowed_media_content_id == td_api::inputMessagePhoto::ID) {
        result.message_content = make_unique<MessagePhoto>(std::move(*photo), FileId(), std::move(caption), false);
      } else if (allowed_media_content_id == td_api::inputMessageSticker::ID) {
        result.message_content = make_unique<MessageSticker>(file_id, false);
      } else if (allowed_media_content_id == td_api::inputMessageVideo::ID) {
        result.message_content =
            td::make_unique<MessageVideo>(file_id, vector<FileId>(), vector<FileId>(), vector<FileId>(),
                                          vector<FileId>(), Photo(), 0, std::move(caption), false);
      } else if (allowed_media_content_id == td_api::inputMessageVoiceNote::ID) {
        result.message_content = make_unique<MessageVoiceNote>(file_id, std::move(caption), true);
      } else {
        LOG(WARNING) << "Unallowed bot inline message " << to_string(inline_message);
      }

      result.invert_media = inline_message->invert_media_;
      reply_markup = std::move(inline_message->reply_markup_);
      break;
    }
    case telegram_api::botInlineMessageWidget::ID: {
      auto inline_message = telegram_api::move_object_as<telegram_api::botInlineMessageWidget>(bot_inline_message);
      auto html = WidgetManager::get_widget_html(inline_message->payload_.as_slice());
      if (html.empty()) {
        LOG(ERROR) << "Receive invalid inline widget payload";
      } else {
        auto caption =
            get_message_text(td->user_manager_.get(), inline_message->message_, std::move(inline_message->entities_),
                             true, false, 0, false, "create_inline_message_content");
        result.message_content = td::make_unique<MessageWidget>(
            max(0, inline_message->width_), max(0, inline_message->height_), std::move(html),
            std::move(inline_message->public_data_), inline_message->public_data_hash_,
            std::move(inline_message->chat_data_), inline_message->widget_id_, std::move(caption), false, false, false);
      }
      result.invert_media = inline_message->invert_media_;
      reply_markup = std::move(inline_message->reply_markup_);
      break;
    }
    default:
      UNREACHABLE();
  }
  result.message_reply_markup = get_reply_markup(std::move(reply_markup), td->auth_manager_->is_bot(), true, false);
  return result;
}

unique_ptr<MessageContent> create_empty_text_message_content() {
  return td::make_unique<MessageText>();
}

unique_ptr<MessageContent> create_text_message_content(string text, vector<MessageEntity> entities,
                                                       WebPageId web_page_id, bool force_small_media,
                                                       bool force_large_media, bool skip_confirmation,
                                                       string &&web_page_url) {
  return td::make_unique<MessageText>(FormattedText{std::move(text), std::move(entities)}, web_page_id,
                                      force_small_media, force_large_media, skip_confirmation, std::move(web_page_url));
}

unique_ptr<MessageContent> create_rich_message_content(RichMessage &&rich_message) {
  return make_unique<MessageRichText>(std::move(rich_message));
}

unique_ptr<MessageContent> create_animation_message_content(FileId animation_file_id) {
  return make_unique<MessageAnimation>(animation_file_id, FormattedText(), false);
}

unique_ptr<MessageContent> create_audio_message_content(FileId audio_file_id) {
  return make_unique<MessageAudio>(audio_file_id, FormattedText());
}

unique_ptr<MessageContent> create_document_message_content(FileId document_file_id) {
  return make_unique<MessageDocument>(document_file_id, FormattedText());
}

unique_ptr<MessageContent> create_photo_message_content(Photo photo, FileId video_file_id) {
  return make_unique<MessagePhoto>(std::move(photo), video_file_id, FormattedText(), false);
}

unique_ptr<MessageContent> create_video_message_content(FileId file_id, Photo cover, int32 start_timestamp) {
  return td::make_unique<MessageVideo>(file_id, vector<FileId>(), vector<FileId>(), vector<FileId>(), vector<FileId>(),
                                       std::move(cover), start_timestamp, FormattedText(), false);
}

unique_ptr<MessageContent> create_voice_note_message_content(FileId voice_note_file_id) {
  return make_unique<MessageVoiceNote>(voice_note_file_id, FormattedText(), false);
}

unique_ptr<MessageContent> create_gram_transfer_message_content(int64 amount, const string &peer_address,
                                                                const string &transaction_id, const string &comment,
                                                                bool is_comment_encrypted) {
  return td::make_unique<MessageGramTransfer>(amount, peer_address, transaction_id, comment, is_comment_encrypted,
                                              string());
}

unique_ptr<MessageContent> create_screenshot_taken_message_content() {
  return make_unique<MessageScreenshotTaken>();
}

unique_ptr<MessageContent> create_chat_set_ttl_message_content(int32 ttl, UserId from_user_id) {
  return make_unique<MessageChatSetTtl>(ttl, from_user_id);
}

td_api::object_ptr<td_api::formattedText> extract_input_caption(
    td_api::object_ptr<td_api::InputMessageContent> &input_message_content) {
  switch (input_message_content->get_id()) {
    case td_api::inputMessageAnimation::ID: {
      auto input_animation = static_cast<td_api::inputMessageAnimation *>(input_message_content.get());
      return std::move(input_animation->caption_);
    }
    case td_api::inputMessageAudio::ID: {
      auto input_audio = static_cast<td_api::inputMessageAudio *>(input_message_content.get());
      return std::move(input_audio->caption_);
    }
    case td_api::inputMessageDocument::ID: {
      auto input_document = static_cast<td_api::inputMessageDocument *>(input_message_content.get());
      return std::move(input_document->caption_);
    }
    case td_api::inputMessagePaidMedia::ID: {
      auto input_paid_media = static_cast<td_api::inputMessagePaidMedia *>(input_message_content.get());
      return std::move(input_paid_media->caption_);
    }
    case td_api::inputMessagePhoto::ID: {
      auto input_photo = static_cast<td_api::inputMessagePhoto *>(input_message_content.get());
      return std::move(input_photo->caption_);
    }
    case td_api::inputMessagePoll::ID: {
      auto input_photo = static_cast<td_api::inputMessagePoll *>(input_message_content.get());
      return std::move(input_photo->description_);
    }
    case td_api::inputMessageVideo::ID: {
      auto input_video = static_cast<td_api::inputMessageVideo *>(input_message_content.get());
      return std::move(input_video->caption_);
    }
    case td_api::inputMessageVoiceNote::ID: {
      auto input_voice_note = static_cast<td_api::inputMessageVoiceNote *>(input_message_content.get());
      return std::move(input_voice_note->caption_);
    }
    case td_api::inputMessageWidget::ID: {
      auto input_widget = static_cast<td_api::inputMessageWidget *>(input_message_content.get());
      return std::move(input_widget->caption_);
    }
    case td_api::inputMessageSharedWidget::ID: {
      auto input_widget = static_cast<td_api::inputMessageSharedWidget *>(input_message_content.get());
      return std::move(input_widget->caption_);
    }
    default:
      return nullptr;
  }
}

bool extract_input_invert_media(const td_api::object_ptr<td_api::InputMessageContent> &input_message_content) {
  switch (input_message_content->get_id()) {
    case td_api::inputMessageAnimation::ID: {
      auto input_animation = static_cast<const td_api::inputMessageAnimation *>(input_message_content.get());
      return input_animation->show_caption_above_media_;
    }
    case td_api::inputMessagePaidMedia::ID: {
      auto input_paid_media = static_cast<const td_api::inputMessagePaidMedia *>(input_message_content.get());
      return input_paid_media->show_caption_above_media_;
    }
    case td_api::inputMessagePhoto::ID: {
      auto input_photo = static_cast<const td_api::inputMessagePhoto *>(input_message_content.get());
      return input_photo->show_caption_above_media_;
    }
    case td_api::inputMessageVideo::ID: {
      auto input_video = static_cast<const td_api::inputMessageVideo *>(input_message_content.get());
      return input_video->show_caption_above_media_;
    }
    case td_api::inputMessageWidget::ID: {
      auto input_widget = static_cast<const td_api::inputMessageWidget *>(input_message_content.get());
      return input_widget->show_caption_above_media_;
    }
    case td_api::inputMessageSharedWidget::ID: {
      auto input_widget = static_cast<const td_api::inputMessageSharedWidget *>(input_message_content.get());
      return input_widget->show_caption_above_media_;
    }
    default:
      return false;
  }
}

static Result<InputMessageContent> create_input_message_content(
    DialogId dialog_id, tl_object_ptr<td_api::InputMessageContent> &&input_message_content, Td *td,
    FormattedText caption, FileId file_id, PhotoSize thumbnail, vector<FileId> sticker_file_ids, bool is_premium) {
  CHECK(input_message_content != nullptr);
  LOG(INFO) << "Create InputMessageContent with file " << file_id << " and thumbnail " << thumbnail.file_id;

  FileView file_view;
  string file_name;
  string mime_type;
  if (file_id.is_valid()) {
    file_view = td->file_manager_->get_file_view(file_id);
    auto suggested_path = file_view.suggested_path();
    const PathView path_view(suggested_path);
    file_name = path_view.file_name().str();
    mime_type = MimeType::from_extension(path_view.extension());
  }

  bool disable_web_page_preview = false;
  bool invert_media = false;
  bool clear_draft = false;
  unique_ptr<MessageContent> content;
  UserId via_bot_user_id;
  td_api::object_ptr<td_api::MessageSelfDestructType> self_destruct_type;
  string emoji;
  bool is_bot = td->auth_manager_->is_bot();
  bool is_secret = dialog_id.get_type() == DialogType::SecretChat;
  switch (input_message_content->get_id()) {
    case td_api::inputMessageText::ID: {
      TRY_RESULT(input_message_text,
                 process_input_message_text(td, dialog_id, std::move(input_message_content), is_bot));
      auto web_page_url = std::move(input_message_text.web_page_url);
      disable_web_page_preview = input_message_text.disable_web_page_preview;
      invert_media = input_message_text.show_above_text;
      clear_draft = input_message_text.clear_draft;

      if (is_bot && static_cast<int64>(utf8_length(input_message_text.text.text)) >
                        G()->get_option_integer("message_text_length_max")) {
        return Status::Error(400, "Message is too long");
      }

      WebPageId web_page_id;
      bool can_add_web_page_previews =
          dialog_id.get_type() != DialogType::Channel ||
          td->chat_manager_->get_channel_permissions(dialog_id.get_channel_id()).can_add_web_page_previews();
      if (!is_bot && !disable_web_page_preview && can_add_web_page_previews) {
        web_page_id = td->web_pages_manager_->get_web_page_by_url(
            web_page_url.empty() ? get_first_url(input_message_text.text).str() : web_page_url);
      }
      content = td::make_unique<MessageText>(std::move(input_message_text.text), web_page_id,
                                             input_message_text.force_small_media, input_message_text.force_large_media,
                                             false, std::move(web_page_url));
      break;
    }
    case td_api::inputMessageRichMessage::ID: {
      auto input_rich_message = static_cast<td_api::inputMessageRichMessage *>(input_message_content.get());
      clear_draft = input_rich_message->clear_draft_;
      TRY_RESULT(rich_message,
                 RichMessage::get_rich_message(td, dialog_id, std::move(input_rich_message->message_), is_bot));
      content = td::make_unique<MessageRichText>(std::move(rich_message));
      break;
    }
    case td_api::inputMessageAnimation::ID: {
      auto input_animation = static_cast<td_api::inputMessageAnimation *>(input_message_content.get());

      invert_media = input_animation->show_caption_above_media_ && !is_secret;

      bool has_stickers = !sticker_file_ids.empty();
      td->animations_manager_->create_animation(
          file_id, string(), std::move(thumbnail), AnimationSize(), has_stickers, std::move(sticker_file_ids),
          std::move(file_name), std::move(mime_type), input_animation->animation_->duration_,
          get_dimensions(input_animation->animation_->width_, input_animation->animation_->height_, nullptr), false);

      content = make_unique<MessageAnimation>(file_id, std::move(caption), input_animation->has_spoiler_ && !is_secret);
      break;
    }
    case td_api::inputMessageAudio::ID: {
      auto input_audio = static_cast<td_api::inputMessageAudio *>(input_message_content.get());

      if (!clean_input_string(input_audio->audio_->title_)) {
        return Status::Error(400, "Audio title must be encoded in UTF-8");
      }
      if (!clean_input_string(input_audio->audio_->performer_)) {
        return Status::Error(400, "Audio performer must be encoded in UTF-8");
      }

      td->audios_manager_->create_audio(file_id, string(), std::move(thumbnail), std::move(file_name),
                                        std::move(mime_type), input_audio->audio_->duration_,
                                        std::move(input_audio->audio_->title_),
                                        std::move(input_audio->audio_->performer_), 0, false);

      content = make_unique<MessageAudio>(file_id, std::move(caption));
      break;
    }
    case td_api::inputMessageDice::ID: {
      auto input_dice = static_cast<td_api::inputMessageDice *>(input_message_content.get());
      if (!clean_input_string(input_dice->emoji_)) {
        return Status::Error(400, "Dice emoji must be encoded in UTF-8");
      }
      content = td::make_unique<MessageDice>(input_dice->emoji_, 0, false, string(), string(), 0, 0);
      clear_draft = input_dice->clear_draft_;
      break;
    }
    case td_api::inputMessageDocument::ID:
      td->documents_manager_->create_document(file_id, string(), std::move(thumbnail), std::move(file_name),
                                              std::move(mime_type), Dimensions(), false);

      content = make_unique<MessageDocument>(file_id, std::move(caption));
      break;
    case td_api::inputMessagePaidMedia::ID: {
      auto input_paid_media = static_cast<td_api::inputMessagePaidMedia *>(input_message_content.get());

      invert_media = input_paid_media->show_caption_above_media_ && !is_secret;

      if (input_paid_media->star_count_ <= 0 ||
          input_paid_media->star_count_ >
              (is_bot ? 1000000 : td->option_manager_->get_option_integer("paid_media_message_star_count_max"))) {
        return Status::Error(400, "Invalid media price specified");
      }
      vector<MessageExtendedMedia> extended_media;
      for (auto &paid_media : input_paid_media->paid_media_) {
        TRY_RESULT(media, MessageExtendedMedia::get_message_extended_media(td, std::move(paid_media), dialog_id, true));
        if (media.is_empty()) {
          return Status::Error(400, "Paid media must be non-empty");
        }
        extended_media.push_back(std::move(media));
      }
      static constexpr size_t MAX_PAID_MEDIA = 10;  // server-side limit
      if (extended_media.empty() || extended_media.size() > MAX_PAID_MEDIA) {
        return Status::Error(400, "Invalid number of paid media specified");
      }

      if (!clean_input_string(input_paid_media->payload_)) {
        return Status::Error(400, "Paid media payload must be encoded in UTF-8");
      }
      content = td::make_unique<MessagePaidMedia>(std::move(extended_media), std::move(caption),
                                                  input_paid_media->star_count_, std::move(input_paid_media->payload_));
      break;
    }
    case td_api::inputMessagePhoto::ID: {
      auto input_photo = static_cast<td_api::inputMessagePhoto *>(input_message_content.get());

      invert_media = input_photo->show_caption_above_media_ && !is_secret;
      self_destruct_type = std::move(input_photo->self_destruct_type_);
      auto has_spoiler = input_photo->has_spoiler_ && !is_secret;

      TRY_RESULT(photo,
                 create_photo(td->file_manager_.get(), file_id, std::move(thumbnail), input_photo->photo_->width_,
                              input_photo->photo_->height_, std::move(sticker_file_ids)));

      FileId video_file_id;
      if (input_photo->photo_->video_ != nullptr) {
        auto video_file_type = self_destruct_type != nullptr ? FileType::SelfDestructingLivePhoto : FileType::LivePhoto;
        TRY_RESULT_ASSIGN(video_file_id,
                          td->file_manager_->get_input_file_id(video_file_type, input_photo->photo_->video_, dialog_id,
                                                               false, is_secret));
        td->videos_manager_->create_video(
            video_file_id, string(), PhotoSize(), AnimationSize(), false, vector<FileId>(), string(), "video/mp4", 0, 0,
            get_dimensions(input_photo->photo_->width_, input_photo->photo_->height_, nullptr), false, false, 0, 0.0,
            string(), false);
      }
      content = make_unique<MessagePhoto>(std::move(photo), video_file_id, std::move(caption), has_spoiler);
      break;
    }
    case td_api::inputMessageStakeDice::ID: {
      auto input_dice = static_cast<td_api::inputMessageStakeDice *>(input_message_content.get());
      if (!clean_input_string(input_dice->state_hash_)) {
        return Status::Error(400, "State hash must be encoded in UTF-8");
      }
      if (input_dice->state_hash_.empty()) {
        return Status::Error(400, "State hash must be non-empty");
      }
      string client_seed(32, '\0');
      Random::secure_bytes(client_seed);
      content = td::make_unique<MessageDice>(MessageDice::DEFAULT_EMOJI, 0, true, std::move(client_seed),
                                             std::move(input_dice->state_hash_), input_dice->stake_gram_amount_, -1);
      clear_draft = input_dice->clear_draft_;
      break;
    }
    case td_api::inputMessageSticker::ID: {
      auto input_sticker = static_cast<td_api::inputMessageSticker *>(input_message_content.get());

      if (!clean_input_string(input_sticker->emoji_)) {
        return Status::Error(400, "Sticker emoji must be encoded in UTF-8");
      }
      emoji = std::move(input_sticker->emoji_);

      td->stickers_manager_->create_sticker(
          file_id, FileId(), string(), std::move(thumbnail),
          get_dimensions(input_sticker->sticker_->width_, input_sticker->sticker_->height_, nullptr), nullptr, nullptr,
          StickerFormat::Unknown, nullptr);

      content = make_unique<MessageSticker>(file_id, is_premium);
      break;
    }
    case td_api::inputMessageVideo::ID: {
      auto input_video = static_cast<td_api::inputMessageVideo *>(input_message_content.get());

      invert_media = input_video->show_caption_above_media_ && !is_secret;
      self_destruct_type = std::move(input_video->self_destruct_type_);

      Photo cover;
      if (!is_secret && self_destruct_type == nullptr) {
        TRY_RESULT(cover_file_id, td->file_manager_->get_input_file_id(FileType::Photo, input_video->video_->cover_,
                                                                       dialog_id, true, is_secret, false));
        if (cover_file_id.is_valid()) {
          TRY_RESULT_ASSIGN(cover, create_photo(td->file_manager_.get(), cover_file_id, PhotoSize(),
                                                input_video->video_->width_, input_video->video_->height_, Auto()));
        }
      }

      bool has_stickers = !sticker_file_ids.empty();
      td->videos_manager_->create_video(
          file_id, string(), std::move(thumbnail), AnimationSize(), has_stickers, std::move(sticker_file_ids),
          std::move(file_name), std::move(mime_type), input_video->video_->duration_, input_video->video_->duration_,
          get_dimensions(input_video->video_->width_, input_video->video_->height_, nullptr),
          input_video->video_->supports_streaming_, false, 0, 0.0, string(), false);

      content = td::make_unique<MessageVideo>(
          file_id, vector<FileId>(), vector<FileId>(), vector<FileId>(), vector<FileId>(), std::move(cover),
          max(0, input_video->video_->start_timestamp_), std::move(caption), input_video->has_spoiler_ && !is_secret);
      break;
    }
    case td_api::inputMessageVideoNote::ID: {
      auto input_video_note = static_cast<td_api::inputMessageVideoNote *>(input_message_content.get());
      self_destruct_type = std::move(input_video_note->self_destruct_type_);

      auto length = input_video_note->video_note_->length_;
      if (length < 0 || length > 640) {
        return Status::Error(400, "Wrong video note length");
      }

      td->video_notes_manager_->create_video_note(file_id, string(), std::move(thumbnail),
                                                  input_video_note->video_note_->duration_,
                                                  get_dimensions(length, length, nullptr), string(), false);

      content = make_unique<MessageVideoNote>(file_id, false);
      break;
    }
    case td_api::inputMessageVoiceNote::ID: {
      auto input_voice_note = static_cast<td_api::inputMessageVoiceNote *>(input_message_content.get());
      self_destruct_type = std::move(input_voice_note->self_destruct_type_);

      td->voice_notes_manager_->create_voice_note(file_id, std::move(mime_type),
                                                  input_voice_note->voice_note_->duration_,
                                                  std::move(input_voice_note->voice_note_->waveform_), false);

      content = make_unique<MessageVoiceNote>(file_id, std::move(caption), false);
      break;
    }
    case td_api::inputMessageLiveLocation::ID: {
      TRY_RESULT(location, process_input_message_location(std::move(input_message_content)));
      content = make_unique<MessageLiveLocation>(std::move(location.location), location.live_period, location.heading,
                                                 location.proximity_alert_radius);
      break;
    }
    case td_api::inputMessageLocation::ID: {
      TRY_RESULT(location, process_input_message_location(std::move(input_message_content)));
      content = make_unique<MessageLocation>(std::move(location.location));
      break;
    }
    case td_api::inputMessageVenue::ID: {
      TRY_RESULT(venue, process_input_message_venue(std::move(input_message_content)));
      content = make_unique<MessageVenue>(std::move(venue));
      break;
    }
    case td_api::inputMessageContact::ID: {
      TRY_RESULT(contact, process_input_message_contact(td, std::move(input_message_content)));
      content = make_unique<MessageContact>(std::move(contact));
      break;
    }
    case td_api::inputMessageGame::ID: {
      TRY_RESULT(game, process_input_message_game(td->user_manager_.get(), std::move(input_message_content)));
      via_bot_user_id = game.get_bot_user_id();
      if (via_bot_user_id == td->user_manager_->get_my_id()) {
        via_bot_user_id = UserId();
      }

      content = make_unique<MessageGame>(std::move(game));
      break;
    }
    case td_api::inputMessageInvoice::ID: {
      if (!is_bot) {
        return Status::Error(400, "Invoices can be sent only by bots");
      }

      TRY_RESULT(input_invoice,
                 InputInvoice::process_input_message_invoice(std::move(input_message_content), td, dialog_id));
      content = make_unique<MessageInvoice>(std::move(input_invoice));
      break;
    }
    case td_api::inputMessagePoll::ID: {
      const size_t MAX_POLL_QUESTION_LENGTH = is_bot ? 300 : 255;  // server-side limit
      auto input_poll = static_cast<td_api::inputMessagePoll *>(input_message_content.get());
      TRY_RESULT(question,
                 get_formatted_text(td, dialog_id, std::move(input_poll->question_), is_bot, false, true, false));
      if (utf8_length(question.text) > MAX_POLL_QUESTION_LENGTH) {
        return Status::Error(400, PSLICE() << "Poll question length must not exceed " << MAX_POLL_QUESTION_LENGTH);
      }
      TRY_RESULT(media, get_input_poll_media(dialog_id, std::move(input_poll->media_), td, false));
      TRY_RESULT(options, PollOption::get_poll_options(td, dialog_id, std::move(input_poll->options_)));

      bool is_quiz = false;
      bool has_open_answers = false;
      vector<int32> correct_option_ids;
      FormattedText explanation;
      unique_ptr<MessageContent> explanation_media;
      if (input_poll->type_ == nullptr) {
        return Status::Error(400, "Poll type must be non-empty");
      }
      switch (input_poll->type_->get_id()) {
        case td_api::inputPollTypeRegular::ID: {
          auto type = td_api::move_object_as<td_api::inputPollTypeRegular>(input_poll->type_);
          has_open_answers = type->allow_adding_options_;
          break;
        }
        case td_api::inputPollTypeQuiz::ID: {
          auto type = td_api::move_object_as<td_api::inputPollTypeQuiz>(input_poll->type_);
          is_quiz = true;
          correct_option_ids = std::move(type->correct_option_ids_);
          TRY_STATUS(PollManager::check_quiz_correct_option_ids(correct_option_ids, options.size(), false));
          TRY_RESULT_ASSIGN(
              explanation, get_formatted_text(td, dialog_id, std::move(type->explanation_), is_bot, true, true, false));
          TRY_RESULT_ASSIGN(explanation_media,
                            get_input_poll_media(dialog_id, std::move(type->explanation_media_), td, false));
          break;
        }
        default:
          UNREACHABLE();
      }
      for (auto &country_code : input_poll->country_codes_) {
        if (country_code.size() != 2 || country_code[0] < 'A' || country_code[0] > 'Z' || country_code[1] < 'A' ||
            country_code[1] > 'Z') {
          return Status::Error(400, "Invalid country code specified");
        }
      }
      if (static_cast<int64>(input_poll->country_codes_.size()) >
          td->option_manager_->get_option_integer("poll_country_count_max")) {
        return Status::Error(400, "Too many countries specified");
      }
      if (!td->dialog_manager_->is_broadcast_channel(dialog_id) &&
          (input_poll->members_only_ || !input_poll->country_codes_.empty())) {
        return Status::Error(400, "Poll voters can be restricted only in channel chats");
      }

      int32 open_period = input_poll->open_period_;
      int32 close_date = input_poll->close_date_;
      if (open_period != 0) {
        close_date = 0;
      }
      bool is_closed = is_bot ? input_poll->is_closed_ : false;
      content = make_unique<MessagePoll>(
          td->poll_manager_->create_poll(
              std::move(question), std::move(options), input_poll->is_anonymous_, input_poll->allows_multiple_answers_,
              has_open_answers, !input_poll->allows_revoting_, input_poll->members_only_,
              std::move(input_poll->country_codes_), input_poll->shuffle_options_,
              input_poll->hide_results_until_closes_, is_quiz, std::move(correct_option_ids), std::move(explanation),
              std::move(explanation_media), open_period, close_date, is_closed),
          std::move(caption), std::move(media));
      break;
    }
    case td_api::inputMessageStory::ID: {
      auto input_story = static_cast<td_api::inputMessageStory *>(input_message_content.get());
      DialogId story_sender_dialog_id(input_story->story_poster_chat_id_);
      StoryId story_id(input_story->story_id_);
      StoryFullId story_full_id(story_sender_dialog_id, story_id);
      if (!td->story_manager_->have_story_force(story_full_id)) {
        return Status::Error(400, "Story not found");
      }
      if (!story_id.is_server()) {
        return Status::Error(400, "Story can't be forwarded");
      }
      if (td->dialog_manager_->get_input_peer(story_sender_dialog_id, AccessRights::Read) == nullptr) {
        return Status::Error(400, "Can't access the story");
      }
      content = make_unique<MessageStory>(story_full_id, false);
      break;
    }
    case td_api::inputMessageChecklist::ID: {
      auto input_to_do_list = static_cast<td_api::inputMessageChecklist *>(input_message_content.get());
      TRY_RESULT(to_do_list, ToDoList::get_to_do_list(td, dialog_id, std::move(input_to_do_list->checklist_)));
      content = td::make_unique<MessageToDoList>(std::move(to_do_list), vector<ToDoCompletion>());
      break;
    }
    case td_api::inputMessageWidget::ID: {
      auto input_widget = static_cast<td_api::inputMessageWidget *>(input_message_content.get());
      if (!is_bot) {
        return Status::Error(400, "Only bots can send widget messages");
      }
      if (input_widget->width_ < 0 || input_widget->height_ < 0) {
        return Status::Error(400, "Invalid widget size specified");
      }
      if (!clean_input_string(input_widget->html_)) {
        return Status::Error(400, "Widget HTML code must be encoded in UTF-8");
      }
      if (input_widget->html_.empty()) {
        return Status::Error(400, "Widget HTML code must be non-empty");
      }
      if (!clean_input_string(input_widget->public_data_)) {
        return Status::Error(400, "Widget public data must be encoded in UTF-8");
      }
      if (!clean_input_string(input_widget->chat_data_)) {
        return Status::Error(400, "Widget chat data must be encoded in UTF-8");
      }
      invert_media = input_widget->show_caption_above_media_ && !is_secret;
      auto widget =
          td::make_unique<MessageWidget>(input_widget->width_, input_widget->height_, std::move(input_widget->html_),
                                         std::move(input_widget->public_data_), 0, std::move(input_widget->chat_data_),
                                         0, std::move(caption), false, input_widget->allow_queries_, false);
      widget->is_shared = input_widget->is_shared_;
      content = std::move(widget);
      break;
    }
    case td_api::inputMessageSharedWidget::ID: {
      auto input_widget = static_cast<td_api::inputMessageSharedWidget *>(input_message_content.get());
      if (!is_bot) {
        return Status::Error(400, "Only bots can send widget messages");
      }
      if (input_widget->widget_id_ == 0) {
        return Status::Error(400, "Invalid widget identifier specified");
      }
      if (!clean_input_string(input_widget->chat_data_)) {
        return Status::Error(400, "Widget chat data must be encoded in UTF-8");
      }
      invert_media = input_widget->show_caption_above_media_ && !is_secret;
      content = td::make_unique<MessageWidget>(0, 0, string(), string(), 0, std::move(input_widget->chat_data_),
                                               input_widget->widget_id_, std::move(caption), false, false, false);
      break;
    }
    default:
      UNREACHABLE();
  }

  TRY_RESULT(ttl, MessageSelfDestructType::get_message_self_destruct_type(std::move(self_destruct_type)));
  if (!ttl.is_empty() && dialog_id.get_type() != DialogType::User) {
    return Status::Error(400, "Messages can self-destruct only in private chats");
  }

  return InputMessageContent{std::move(content), disable_web_page_preview, invert_media, clear_draft, ttl,
                             via_bot_user_id,    std::move(emoji)};
}

Result<InputMessageContent> get_input_message_content(
    DialogId dialog_id, tl_object_ptr<td_api::InputMessageContent> &&input_message_content, Td *td, bool is_premium) {
  if (input_message_content == nullptr) {
    return Status::Error(400, "Input message content must be non-empty");
  }

  td_api::object_ptr<td_api::InputFile> input_file;
  auto file_type = FileType::None;
  auto allow_get_by_hash = false;
  td_api::object_ptr<td_api::inputThumbnail> input_thumbnail;
  vector<FileId> sticker_file_ids;
  switch (input_message_content->get_id()) {
    case td_api::inputMessageAnimation::ID: {
      auto input_message = static_cast<td_api::inputMessageAnimation *>(input_message_content.get());
      auto *animation = input_message->animation_.get();
      if (animation == nullptr) {
        return Status::Error(400, "Animation must be non-empty");
      }
      file_type = FileType::Animation;
      input_file = std::move(animation->animation_);
      allow_get_by_hash = true;
      input_thumbnail = std::move(animation->thumbnail_);
      if (!animation->added_sticker_file_ids_.empty()) {
        sticker_file_ids = td->stickers_manager_->get_attached_sticker_file_ids(animation->added_sticker_file_ids_);
      }
      break;
    }
    case td_api::inputMessageAudio::ID: {
      auto input_message = static_cast<td_api::inputMessageAudio *>(input_message_content.get());
      auto *audio = input_message->audio_.get();
      if (audio == nullptr) {
        return Status::Error(400, "Audio must be non-empty");
      }
      file_type = FileType::Audio;
      input_file = std::move(audio->audio_);
      input_thumbnail = std::move(audio->album_cover_thumbnail_);
      break;
    }
    case td_api::inputMessageDocument::ID: {
      auto input_message = static_cast<td_api::inputMessageDocument *>(input_message_content.get());
      auto *document = input_message->document_.get();
      if (document == nullptr) {
        return Status::Error(400, "Document must be non-empty");
      }
      file_type = document->disable_content_type_detection_ ? FileType::DocumentAsFile : FileType::Document;
      input_file = std::move(document->document_);
      allow_get_by_hash = true;
      input_thumbnail = std::move(document->thumbnail_);
      break;
    }
    case td_api::inputMessagePhoto::ID: {
      auto input_message = static_cast<td_api::inputMessagePhoto *>(input_message_content.get());
      auto *photo = input_message->photo_.get();
      if (photo == nullptr) {
        return Status::Error(400, "Photo must be non-empty");
      }
      file_type = input_message->self_destruct_type_ != nullptr ? FileType::SelfDestructingPhoto : FileType::Photo;
      input_file = std::move(photo->photo_);
      input_thumbnail = std::move(photo->thumbnail_);
      if (!photo->added_sticker_file_ids_.empty()) {
        sticker_file_ids = td->stickers_manager_->get_attached_sticker_file_ids(photo->added_sticker_file_ids_);
      }
      break;
    }
    case td_api::inputMessageSticker::ID: {
      auto input_message = static_cast<td_api::inputMessageSticker *>(input_message_content.get());
      auto *sticker = input_message->sticker_.get();
      if (sticker == nullptr) {
        return Status::Error(400, "Sticker must be non-empty");
      }
      file_type = FileType::Sticker;
      input_file = std::move(sticker->sticker_);
      input_thumbnail = std::move(sticker->thumbnail_);
      break;
    }
    case td_api::inputMessageVideo::ID: {
      auto input_message = static_cast<td_api::inputMessageVideo *>(input_message_content.get());
      auto *video = input_message->video_.get();
      if (video == nullptr) {
        return Status::Error(400, "Video must be non-empty");
      }
      file_type = input_message->self_destruct_type_ != nullptr ? FileType::SelfDestructingVideo : FileType::Video;
      input_file = std::move(video->video_);
      input_thumbnail = std::move(video->thumbnail_);
      if (!video->added_sticker_file_ids_.empty()) {
        sticker_file_ids = td->stickers_manager_->get_attached_sticker_file_ids(video->added_sticker_file_ids_);
      }
      break;
    }
    case td_api::inputMessageVideoNote::ID: {
      auto input_message = static_cast<td_api::inputMessageVideoNote *>(input_message_content.get());
      auto *video_note = input_message->video_note_.get();
      if (video_note == nullptr) {
        return Status::Error(400, "Video note must be non-empty");
      }
      file_type =
          input_message->self_destruct_type_ != nullptr ? FileType::SelfDestructingVideoNote : FileType::VideoNote;
      input_file = std::move(video_note->video_note_);
      input_thumbnail = std::move(video_note->thumbnail_);
      break;
    }
    case td_api::inputMessageVoiceNote::ID: {
      auto input_message = static_cast<td_api::inputMessageVoiceNote *>(input_message_content.get());
      auto *voice_note = input_message->voice_note_.get();
      if (voice_note == nullptr) {
        return Status::Error(400, "Voice note must be non-empty");
      }
      file_type =
          input_message->self_destruct_type_ != nullptr ? FileType::SelfDestructingVoiceNote : FileType::VoiceNote;
      input_file = std::move(voice_note->voice_note_);
      break;
    }
    case td_api::inputMessageForwarded::ID:
      // must be processed by the caller if supported
      return Status::Error(400, "Unallowed message content specified");
    default:
      break;
  }
  // TODO path of files must be stored in bytes instead of UTF-8 string

  bool is_secret = dialog_id.get_type() == DialogType::SecretChat;

  FileId file_id;
  if (file_type != FileType::None) {
    TRY_RESULT_ASSIGN(file_id, td->file_manager_->get_input_file_id(file_type, input_file, dialog_id, false, is_secret,
                                                                    allow_get_by_hash));
    CHECK(file_id.is_valid());
  }

  bool is_bot = td->auth_manager_->is_bot();
  TRY_RESULT(caption, get_formatted_text(td, dialog_id, extract_input_caption(input_message_content), is_bot, true,
                                         false, false));
  if (is_bot && static_cast<int64>(utf8_length(caption.text)) > G()->get_option_integer("message_caption_length_max")) {
    return Status::Error(400, "Message caption is too long");
  }
  return create_input_message_content(
      dialog_id, std::move(input_message_content), td, std::move(caption), file_id,
      get_input_thumbnail_photo_size(td->file_manager_.get(), input_thumbnail.get(), dialog_id, is_secret),
      std::move(sticker_file_ids), is_premium);
}

Result<unique_ptr<MessageContent>> get_input_poll_media(DialogId dialog_id,
                                                        td_api::object_ptr<td_api::InputPollMedia> &&input_poll_media,
                                                        Td *td, bool for_option) {
  if (input_poll_media == nullptr) {
    return nullptr;
  }
  auto input_poll_media_id = input_poll_media->get_id();
  if (input_poll_media_id == td_api::inputPollMediaLink::ID) {
    auto content = td_api::move_object_as<td_api::inputPollMediaLink>(input_poll_media);
    if (!for_option) {
      return Status::Error(400, "Invalid poll media content specified");
    }
    if (!clean_input_string(content->url_)) {
      return Status::Error(400, "Poll option link must be encoded in UTF-8");
    }
    if (content->url_.empty()) {
      return Status::Error(400, "Poll option link must be non-empty");
    }
    WebPageId web_page_id;
    if (!td->auth_manager_->is_bot()) {
      web_page_id = td->web_pages_manager_->get_web_page_by_url(content->url_);
    }
    return td::make_unique<MessageText>(FormattedText(), web_page_id, false, false, false, std::move(content->url_));
  }
  auto input_message_content = [&]() -> td_api::object_ptr<td_api::InputMessageContent> {
    switch (input_poll_media_id) {
      case td_api::inputPollMediaAnimation::ID: {
        auto content = td_api::move_object_as<td_api::inputPollMediaAnimation>(input_poll_media);
        return td_api::make_object<td_api::inputMessageAnimation>(std::move(content->animation_), nullptr, false,
                                                                  false);
      }
      case td_api::inputPollMediaAudio::ID: {
        auto content = td_api::move_object_as<td_api::inputPollMediaAudio>(input_poll_media);
        return td_api::make_object<td_api::inputMessageAudio>(std::move(content->audio_), nullptr);
      }
      case td_api::inputPollMediaDocument::ID: {
        auto content = td_api::move_object_as<td_api::inputPollMediaDocument>(input_poll_media);
        return td_api::make_object<td_api::inputMessageDocument>(std::move(content->document_), nullptr);
      }
      case td_api::inputPollMediaLocation::ID: {
        auto content = td_api::move_object_as<td_api::inputPollMediaLocation>(input_poll_media);
        return td_api::make_object<td_api::inputMessageLocation>(std::move(content->location_));
      }
      case td_api::inputPollMediaPhoto::ID: {
        auto content = td_api::move_object_as<td_api::inputPollMediaPhoto>(input_poll_media);
        return td_api::make_object<td_api::inputMessagePhoto>(std::move(content->photo_), nullptr, false, nullptr,
                                                              false);
      }
      case td_api::inputPollMediaSticker::ID: {
        auto content = td_api::move_object_as<td_api::inputPollMediaSticker>(input_poll_media);
        return td_api::make_object<td_api::inputMessageSticker>(std::move(content->sticker_), string());
      }
      case td_api::inputPollMediaVenue::ID: {
        auto content = td_api::move_object_as<td_api::inputPollMediaVenue>(input_poll_media);
        return td_api::make_object<td_api::inputMessageVenue>(std::move(content->venue_));
      }
      case td_api::inputPollMediaVideo::ID: {
        auto content = td_api::move_object_as<td_api::inputPollMediaVideo>(input_poll_media);
        return td_api::make_object<td_api::inputMessageVideo>(std::move(content->video_), nullptr, false, nullptr,
                                                              false);
      }
      default:
        UNREACHABLE();
        return nullptr;
    }
  }();
  TRY_RESULT(media_content, get_input_message_content(dialog_id, std::move(input_message_content), td, false));
  if (for_option) {
    if (!is_allowed_poll_option_content(media_content.content->get_type())) {
      return Status::Error(400, "Invalid poll option media content specified");
    }
  } else {
    if (!is_allowed_poll_content(media_content.content->get_type())) {
      return Status::Error(400, "Invalid poll media content specified");
    }
  }
  return std::move(media_content.content);
}

Status check_message_group_message_contents(const vector<InputMessageContent> &message_contents) {
  static constexpr size_t MAX_GROUPED_MESSAGES = 10;  // server-side limit
  if (message_contents.size() > MAX_GROUPED_MESSAGES) {
    return Status::Error(400, "Too many messages to send as an album");
  }
  if (message_contents.empty()) {
    return Status::Error(400, "There are no messages to send");
  }

  std::unordered_set<MessageContentType, MessageContentTypeHash> message_content_types;
  for (const auto &message_content : message_contents) {
    auto message_content_type = message_content.content->get_type();
    if (!is_allowed_media_group_content(message_content_type)) {
      return Status::Error(400, "Invalid message content type");
    }
    if (message_content.invert_media != message_contents[0].invert_media) {
      return Status::Error(400, "Parameter show_caption_above_media must be the same for all messages");
    }
    message_content_types.insert(message_content_type);
  }
  if (message_content_types.size() > 1) {
    for (auto message_content_type : message_content_types) {
      if (is_homogenous_media_group_content(message_content_type)) {
        return Status::Error(400, PSLICE() << message_content_type << " can't be mixed with other media types");
      }
    }
  }
  return Status::OK();
}

bool can_message_content_have_input_media(const Td *td, const MessageContent *content, bool is_server) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Game:
      return is_server || static_cast<const MessageGame *>(content)->game.has_input_media();
    case MessageContentType::Poll:
      return td->poll_manager_->has_input_media(static_cast<const MessagePoll *>(content)->poll_id);
    case MessageContentType::Story: {
      auto story_full_id = static_cast<const MessageStory *>(content)->story_full_id;
      auto dialog_id = story_full_id.get_dialog_id();
      return td->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read) != nullptr;
    }
    case MessageContentType::Giveaway:
    case MessageContentType::GiveawayWinners:
      return is_server;
    case MessageContentType::PaidMedia:
      if (is_server) {
        return true;
      }
      for (const auto &media : static_cast<const MessagePaidMedia *>(content)->media) {
        if (!media.has_input_media()) {
          return false;
        }
      }
      return true;
    case MessageContentType::Unsupported:
    case MessageContentType::ChatCreate:
    case MessageContentType::ChatChangeTitle:
    case MessageContentType::ChatChangePhoto:
    case MessageContentType::ChatDeletePhoto:
    case MessageContentType::ChatDeleteHistory:
    case MessageContentType::ChatAddUsers:
    case MessageContentType::ChatJoinedByLink:
    case MessageContentType::ChatDeleteUser:
    case MessageContentType::ChatMigrateTo:
    case MessageContentType::ChannelCreate:
    case MessageContentType::ChannelMigrateFrom:
    case MessageContentType::PinMessage:
    case MessageContentType::GameScore:
    case MessageContentType::ScreenshotTaken:
    case MessageContentType::ChatSetTtl:
    case MessageContentType::Call:
    case MessageContentType::PaymentSuccessful:
    case MessageContentType::ContactRegistered:
    case MessageContentType::ExpiredPhoto:
    case MessageContentType::ExpiredVideo:
    case MessageContentType::CustomServiceAction:
    case MessageContentType::WebsiteConnected:
    case MessageContentType::PassportDataSent:
    case MessageContentType::PassportDataReceived:
    case MessageContentType::ProximityAlertTriggered:
    case MessageContentType::GroupCall:
    case MessageContentType::InviteToGroupCall:
    case MessageContentType::ChatSetTheme:
    case MessageContentType::WebViewDataSent:
    case MessageContentType::WebViewDataReceived:
    case MessageContentType::GiftPremium:
    case MessageContentType::TopicCreate:
    case MessageContentType::TopicEdit:
    case MessageContentType::SuggestProfilePhoto:
    case MessageContentType::WriteAccessAllowed:
    case MessageContentType::RequestedDialog:
    case MessageContentType::WebViewWriteAccessAllowed:
    case MessageContentType::SetBackground:
    case MessageContentType::WriteAccessAllowedByRequest:
    case MessageContentType::GiftCode:
    case MessageContentType::GiveawayLaunch:
    case MessageContentType::GiveawayResults:
    case MessageContentType::ExpiredVideoNote:
    case MessageContentType::ExpiredVoiceNote:
    case MessageContentType::BoostApply:
    case MessageContentType::DialogShared:
    case MessageContentType::PaymentRefunded:
    case MessageContentType::GiftStars:
    case MessageContentType::PrizeStars:
    case MessageContentType::StarGift:
    case MessageContentType::StarGiftUnique:
    case MessageContentType::PaidMessagesRefunded:
    case MessageContentType::PaidMessagesPrice:
    case MessageContentType::ConferenceCall:
    case MessageContentType::TodoCompletions:
    case MessageContentType::TodoAppendTasks:
    case MessageContentType::GiftTon:
    case MessageContentType::SuggestedPostSuccess:
    case MessageContentType::SuggestedPostRefund:
    case MessageContentType::SuggestedPostApproval:
    case MessageContentType::SuggestBirthday:
    case MessageContentType::StarGiftPurchaseOffer:
    case MessageContentType::StarGiftPurchaseOfferDeclined:
    case MessageContentType::NewCreatorPending:
    case MessageContentType::ChangeCreator:
    case MessageContentType::NoForwardsToggle:
    case MessageContentType::NoForwardsRequest:
    case MessageContentType::ManagedBotCreated:
    case MessageContentType::PollAppendAnswer:
    case MessageContentType::PollDeleteAnswer:
    case MessageContentType::ChangeCommunity:
    case MessageContentType::ChatJoinedViaCommunity:
    case MessageContentType::GramTransfer:
    case MessageContentType::WalletTonConnectRequest:
    case MessageContentType::UnpaidMessagesAllowedByLink:
    case MessageContentType::StarGiftOnchainOffer:
    case MessageContentType::BotInvite:
      return false;
    case MessageContentType::Animation:
    case MessageContentType::Audio:
    case MessageContentType::Contact:
    case MessageContentType::Dice:
    case MessageContentType::Document:
    case MessageContentType::Invoice:
    case MessageContentType::LiveLocation:
    case MessageContentType::Location:
    case MessageContentType::Photo:
    case MessageContentType::RichText:
    case MessageContentType::Sticker:
    case MessageContentType::Text:
    case MessageContentType::ToDoList:
    case MessageContentType::Venue:
    case MessageContentType::Video:
    case MessageContentType::VideoNote:
    case MessageContentType::VoiceNote:
    case MessageContentType::Widget:
      return true;
    default:
      UNREACHABLE();
  }
}

SecretInputMedia get_message_content_secret_input_media(
    const MessageContent *content, Td *td, telegram_api::object_ptr<telegram_api::InputEncryptedFile> input_file,
    BufferSlice thumbnail, int32 layer) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Animation: {
      const auto *m = static_cast<const MessageAnimation *>(content);
      return td->animations_manager_->get_secret_input_media(m->file_id, std::move(input_file), m->caption.text,
                                                             std::move(thumbnail), layer);
    }
    case MessageContentType::Audio: {
      const auto *m = static_cast<const MessageAudio *>(content);
      return td->audios_manager_->get_secret_input_media(m->file_id, std::move(input_file), m->caption.text,
                                                         std::move(thumbnail), layer);
    }
    case MessageContentType::Contact: {
      const auto *m = static_cast<const MessageContact *>(content);
      return m->contact.get_secret_input_media_contact();
    }
    case MessageContentType::Document: {
      const auto *m = static_cast<const MessageDocument *>(content);
      return td->documents_manager_->get_secret_input_media(m->file_id, std::move(input_file), m->caption.text,
                                                            std::move(thumbnail), layer);
    }
    case MessageContentType::Location: {
      const auto *m = static_cast<const MessageLocation *>(content);
      return m->location.get_secret_input_media_geo_point();
    }
    case MessageContentType::Photo: {
      const auto *m = static_cast<const MessagePhoto *>(content);
      // ignore m->video_file_id in secret chats
      return photo_get_secret_input_media(td->file_manager_.get(), m->photo, std::move(input_file), m->caption.text,
                                          std::move(thumbnail));
    }
    case MessageContentType::Sticker: {
      const auto *m = static_cast<const MessageSticker *>(content);
      return td->stickers_manager_->get_secret_input_media(m->file_id, std::move(input_file), std::move(thumbnail),
                                                           layer);
    }
    case MessageContentType::Text: {
      CHECK(input_file == nullptr);
      CHECK(thumbnail.empty());
      const auto *m = static_cast<const MessageText *>(content);
      if (m->web_page_url.empty()) {
        return SecretInputMedia{};
      }
      return SecretInputMedia{nullptr, make_tl_object<secret_api::decryptedMessageMediaWebPage>(m->web_page_url)};
    }
    case MessageContentType::Venue: {
      const auto *m = static_cast<const MessageVenue *>(content);
      return m->venue.get_secret_input_media_venue();
    }
    case MessageContentType::Video: {
      const auto *m = static_cast<const MessageVideo *>(content);
      return td->videos_manager_->get_secret_input_media(m->file_id, std::move(input_file), m->caption.text,
                                                         std::move(thumbnail), layer);
    }
    case MessageContentType::VideoNote: {
      const auto *m = static_cast<const MessageVideoNote *>(content);
      return td->video_notes_manager_->get_secret_input_media(m->file_id, std::move(input_file), std::move(thumbnail),
                                                              layer);
    }
    case MessageContentType::VoiceNote: {
      const auto *m = static_cast<const MessageVoiceNote *>(content);
      return td->voice_notes_manager_->get_secret_input_media(m->file_id, std::move(input_file), m->caption.text,
                                                              layer);
    }
    case MessageContentType::Dice:
    case MessageContentType::Game:
    case MessageContentType::Invoice:
    case MessageContentType::LiveLocation:
    case MessageContentType::Poll:
    case MessageContentType::Story:
    case MessageContentType::ToDoList:
    case MessageContentType::Unsupported:
    case MessageContentType::ChatCreate:
    case MessageContentType::ChatChangeTitle:
    case MessageContentType::ChatChangePhoto:
    case MessageContentType::ChatDeletePhoto:
    case MessageContentType::ChatDeleteHistory:
    case MessageContentType::ChatAddUsers:
    case MessageContentType::ChatJoinedByLink:
    case MessageContentType::ChatDeleteUser:
    case MessageContentType::ChatMigrateTo:
    case MessageContentType::ChannelCreate:
    case MessageContentType::ChannelMigrateFrom:
    case MessageContentType::PinMessage:
    case MessageContentType::GameScore:
    case MessageContentType::ScreenshotTaken:
    case MessageContentType::ChatSetTtl:
    case MessageContentType::Call:
    case MessageContentType::PaymentSuccessful:
    case MessageContentType::ContactRegistered:
    case MessageContentType::ExpiredPhoto:
    case MessageContentType::ExpiredVideo:
    case MessageContentType::CustomServiceAction:
    case MessageContentType::WebsiteConnected:
    case MessageContentType::PassportDataSent:
    case MessageContentType::PassportDataReceived:
    case MessageContentType::ProximityAlertTriggered:
    case MessageContentType::GroupCall:
    case MessageContentType::InviteToGroupCall:
    case MessageContentType::ChatSetTheme:
    case MessageContentType::WebViewDataSent:
    case MessageContentType::WebViewDataReceived:
    case MessageContentType::GiftPremium:
    case MessageContentType::TopicCreate:
    case MessageContentType::TopicEdit:
    case MessageContentType::SuggestProfilePhoto:
    case MessageContentType::WriteAccessAllowed:
    case MessageContentType::RequestedDialog:
    case MessageContentType::WebViewWriteAccessAllowed:
    case MessageContentType::SetBackground:
    case MessageContentType::WriteAccessAllowedByRequest:
    case MessageContentType::GiftCode:
    case MessageContentType::Giveaway:
    case MessageContentType::GiveawayLaunch:
    case MessageContentType::GiveawayResults:
    case MessageContentType::GiveawayWinners:
    case MessageContentType::ExpiredVideoNote:
    case MessageContentType::ExpiredVoiceNote:
    case MessageContentType::BoostApply:
    case MessageContentType::DialogShared:
    case MessageContentType::PaidMedia:
    case MessageContentType::PaymentRefunded:
    case MessageContentType::GiftStars:
    case MessageContentType::PrizeStars:
    case MessageContentType::StarGift:
    case MessageContentType::StarGiftUnique:
    case MessageContentType::PaidMessagesRefunded:
    case MessageContentType::PaidMessagesPrice:
    case MessageContentType::ConferenceCall:
    case MessageContentType::TodoCompletions:
    case MessageContentType::TodoAppendTasks:
    case MessageContentType::GiftTon:
    case MessageContentType::SuggestedPostSuccess:
    case MessageContentType::SuggestedPostRefund:
    case MessageContentType::SuggestedPostApproval:
    case MessageContentType::SuggestBirthday:
    case MessageContentType::StarGiftPurchaseOffer:
    case MessageContentType::StarGiftPurchaseOfferDeclined:
    case MessageContentType::NewCreatorPending:
    case MessageContentType::ChangeCreator:
    case MessageContentType::NoForwardsToggle:
    case MessageContentType::NoForwardsRequest:
    case MessageContentType::ManagedBotCreated:
    case MessageContentType::PollAppendAnswer:
    case MessageContentType::PollDeleteAnswer:
    case MessageContentType::RichText:
    case MessageContentType::ChangeCommunity:
    case MessageContentType::ChatJoinedViaCommunity:
    case MessageContentType::GramTransfer:
    case MessageContentType::WalletTonConnectRequest:
    case MessageContentType::UnpaidMessagesAllowedByLink:
    case MessageContentType::Widget:
    case MessageContentType::StarGiftOnchainOffer:
    case MessageContentType::BotInvite:
      break;
    default:
      UNREACHABLE();
  }
  return SecretInputMedia{};
}

static InputMedia get_message_content_input_media_impl(
    const MessageContent *content, int32 media_pos, Td *td,
    telegram_api::object_ptr<telegram_api::InputFile> input_file,
    telegram_api::object_ptr<telegram_api::InputFile> input_thumbnail, MessageSelfDestructType ttl,
    const string &emoji) {
  if (!can_message_content_have_input_media(td, content, false)) {
    return {};
  }
  auto content_type = content->get_type();
  if (media_pos >= 0) {
    CHECK(can_message_content_have_multiple_files(content_type));
  }
  switch (content_type) {
    case MessageContentType::Animation: {
      const auto *m = static_cast<const MessageAnimation *>(content);
      return td->animations_manager_->get_input_media(m->file_id, std::move(input_file), std::move(input_thumbnail),
                                                      m->has_spoiler);
    }
    case MessageContentType::Audio: {
      const auto *m = static_cast<const MessageAudio *>(content);
      return td->audios_manager_->get_input_media(m->file_id, std::move(input_file), std::move(input_thumbnail));
    }
    case MessageContentType::Contact: {
      const auto *m = static_cast<const MessageContact *>(content);
      return m->contact.get_input_media_contact();
    }
    case MessageContentType::Dice: {
      const auto *m = static_cast<const MessageDice *>(content);
      if (m->is_stake) {
        return telegram_api::make_object<telegram_api::inputMediaStakeDice>(m->state_hash, m->stake_ton_count,
                                                                            BufferSlice(m->seed));
      }
      return telegram_api::make_object<telegram_api::inputMediaDice>(m->emoji);
    }
    case MessageContentType::Document: {
      const auto *m = static_cast<const MessageDocument *>(content);
      return td->documents_manager_->get_input_media(m->file_id, std::move(input_file), std::move(input_thumbnail));
    }
    case MessageContentType::Game: {
      const auto *m = static_cast<const MessageGame *>(content);
      return m->game.get_input_media_game(td);
    }
    case MessageContentType::Invoice: {
      const auto *m = static_cast<const MessageInvoice *>(content);
      return m->input_invoice.get_input_media_invoice(td, std::move(input_file), std::move(input_thumbnail));
    }
    case MessageContentType::LiveLocation: {
      const auto *m = static_cast<const MessageLiveLocation *>(content);
      int32 flags = telegram_api::inputMediaGeoLive::PERIOD_MASK;
      if (m->heading != 0) {
        flags |= telegram_api::inputMediaGeoLive::HEADING_MASK;
      }
      flags |= telegram_api::inputMediaGeoLive::PROXIMITY_NOTIFICATION_RADIUS_MASK;
      return telegram_api::make_object<telegram_api::inputMediaGeoLive>(
          flags, false, m->location.get_input_geo_point(), m->heading, m->period, m->proximity_alert_radius);
    }
    case MessageContentType::Location: {
      const auto *m = static_cast<const MessageLocation *>(content);
      return m->location.get_input_media_geo_point();
    }
    case MessageContentType::PaidMedia: {
      const auto *m = static_cast<const MessagePaidMedia *>(content);
      if (media_pos >= 0) {
        CHECK(static_cast<size_t>(media_pos) < m->media.size());
        return m->media[media_pos].get_input_media(td, std::move(input_file), std::move(input_thumbnail));
      }
      CHECK(m->media.size() == 1u || (input_file == nullptr && input_thumbnail == nullptr));
      vector<telegram_api::object_ptr<telegram_api::InputMedia>> input_media;
      for (auto &extended_media : m->media) {
        auto media = extended_media.get_input_media(td, std::move(input_file), std::move(input_thumbnail));
        if (media == nullptr) {
          return {};
        }
        input_media.push_back(std::move(media));
      }
      return get_message_content_multi_input_media(content, td, std::move(input_media));
    }
    case MessageContentType::Photo: {
      const auto *m = static_cast<const MessagePhoto *>(content);
      return photo_get_input_media(td->file_manager_.get(), m->photo, std::move(input_file), ttl.get_input_ttl(),
                                   m->has_spoiler, m->video_file_id);
    }
    case MessageContentType::Poll: {
      const auto *m = static_cast<const MessagePoll *>(content);
      auto message_contents =
          td->poll_manager_->get_individual_message_content_refs(m->poll_id, m->attached_media.get());
      if (media_pos >= 0) {
        CHECK(static_cast<size_t>(media_pos) < message_contents.size());
        CHECK(message_contents[media_pos] != nullptr);
        return get_message_content_input_media_impl(message_contents[media_pos], -1, td, std::move(input_file),
                                                    std::move(input_thumbnail), ttl, emoji);
      }
      CHECK(input_file == nullptr && input_thumbnail == nullptr);
      vector<telegram_api::object_ptr<telegram_api::InputMedia>> input_media;
      for (auto &message_content : message_contents) {
        if (message_content == nullptr) {
          input_media.push_back(nullptr);
          continue;
        }
        if (message_content->get_type() == MessageContentType::Text) {
          const auto *text = static_cast<const MessageText *>(message_content);
          input_media.push_back(telegram_api::make_object<telegram_api::inputMediaWebPage>(
              0, text->force_large_media, text->force_small_media, true, text->web_page_url));
          continue;
        }
        auto media = get_message_content_input_media_impl(message_content, -1, td, nullptr, nullptr, ttl, emoji);
        if (media.media_ == nullptr) {
          return {};
        }
        input_media.push_back(std::move(media.media_));
      }
      return td->poll_manager_->get_input_media(m->poll_id, std::move(input_media));
    }
    case MessageContentType::RichText: {
      const auto *m = static_cast<const MessageRichText *>(content);
      if (media_pos >= 0) {
        return get_message_content_input_media_impl(m->rich_message.get_individual_message_content_ref(media_pos), -1,
                                                    td, std::move(input_file), std::move(input_thumbnail), ttl, emoji);
      }
      CHECK(input_file == nullptr && input_thumbnail == nullptr);
      return m->rich_message.get_input_rich_message(td);
    }
    case MessageContentType::Sticker: {
      const auto *m = static_cast<const MessageSticker *>(content);
      return td->stickers_manager_->get_input_media(m->file_id, std::move(input_file), std::move(input_thumbnail),
                                                    emoji);
    }
    case MessageContentType::Story: {
      const auto *m = static_cast<const MessageStory *>(content);
      return td->story_manager_->get_input_media(m->story_full_id);
    }
    case MessageContentType::ToDoList: {
      const auto *m = static_cast<const MessageToDoList *>(content);
      return m->list.get_input_media_todo(td->user_manager_.get());
    }
    case MessageContentType::Venue: {
      const auto *m = static_cast<const MessageVenue *>(content);
      return m->venue.get_input_media_venue();
    }
    case MessageContentType::Video: {
      const auto *m = static_cast<const MessageVideo *>(content);
      return td->videos_manager_->get_input_media(m->file_id, std::move(input_file), std::move(input_thumbnail),
                                                  m->cover, m->start_timestamp, ttl.get_input_ttl(), m->has_spoiler);
    }
    case MessageContentType::VideoNote: {
      const auto *m = static_cast<const MessageVideoNote *>(content);
      return td->video_notes_manager_->get_input_media(m->file_id, std::move(input_file), std::move(input_thumbnail),
                                                       ttl.get_input_ttl());
    }
    case MessageContentType::VoiceNote: {
      const auto *m = static_cast<const MessageVoiceNote *>(content);
      return td->voice_notes_manager_->get_input_media(m->file_id, std::move(input_file), ttl.get_input_ttl());
    }
    case MessageContentType::Widget: {
      const auto *m = static_cast<const MessageWidget *>(content);
      if (m->widget_id != 0) {
        return telegram_api::make_object<telegram_api::inputMediaWidgetId>(0, m->widget_id, m->chat_data);
      }
      return telegram_api::make_object<telegram_api::inputMediaWidget>(
          0, m->can_query, m->is_shared, m->width, m->height, m->html, m->public_data, m->chat_data);
    }
    case MessageContentType::Text:
    case MessageContentType::Unsupported:
    case MessageContentType::ChatCreate:
    case MessageContentType::ChatChangeTitle:
    case MessageContentType::ChatChangePhoto:
    case MessageContentType::ChatDeletePhoto:
    case MessageContentType::ChatDeleteHistory:
    case MessageContentType::ChatAddUsers:
    case MessageContentType::ChatJoinedByLink:
    case MessageContentType::ChatDeleteUser:
    case MessageContentType::ChatMigrateTo:
    case MessageContentType::ChannelCreate:
    case MessageContentType::ChannelMigrateFrom:
    case MessageContentType::PinMessage:
    case MessageContentType::GameScore:
    case MessageContentType::ScreenshotTaken:
    case MessageContentType::ChatSetTtl:
    case MessageContentType::Call:
    case MessageContentType::PaymentSuccessful:
    case MessageContentType::ContactRegistered:
    case MessageContentType::ExpiredPhoto:
    case MessageContentType::ExpiredVideo:
    case MessageContentType::CustomServiceAction:
    case MessageContentType::WebsiteConnected:
    case MessageContentType::PassportDataSent:
    case MessageContentType::PassportDataReceived:
    case MessageContentType::ProximityAlertTriggered:
    case MessageContentType::GroupCall:
    case MessageContentType::InviteToGroupCall:
    case MessageContentType::ChatSetTheme:
    case MessageContentType::WebViewDataSent:
    case MessageContentType::WebViewDataReceived:
    case MessageContentType::GiftPremium:
    case MessageContentType::TopicCreate:
    case MessageContentType::TopicEdit:
    case MessageContentType::SuggestProfilePhoto:
    case MessageContentType::WriteAccessAllowed:
    case MessageContentType::RequestedDialog:
    case MessageContentType::WebViewWriteAccessAllowed:
    case MessageContentType::SetBackground:
    case MessageContentType::WriteAccessAllowedByRequest:
    case MessageContentType::GiftCode:
    case MessageContentType::Giveaway:
    case MessageContentType::GiveawayLaunch:
    case MessageContentType::GiveawayResults:
    case MessageContentType::GiveawayWinners:
    case MessageContentType::ExpiredVideoNote:
    case MessageContentType::ExpiredVoiceNote:
    case MessageContentType::BoostApply:
    case MessageContentType::DialogShared:
    case MessageContentType::PaymentRefunded:
    case MessageContentType::GiftStars:
    case MessageContentType::PrizeStars:
    case MessageContentType::StarGift:
    case MessageContentType::StarGiftUnique:
    case MessageContentType::PaidMessagesRefunded:
    case MessageContentType::PaidMessagesPrice:
    case MessageContentType::ConferenceCall:
    case MessageContentType::TodoCompletions:
    case MessageContentType::TodoAppendTasks:
    case MessageContentType::GiftTon:
    case MessageContentType::SuggestedPostSuccess:
    case MessageContentType::SuggestedPostRefund:
    case MessageContentType::SuggestedPostApproval:
    case MessageContentType::SuggestBirthday:
    case MessageContentType::StarGiftPurchaseOffer:
    case MessageContentType::StarGiftPurchaseOfferDeclined:
    case MessageContentType::NewCreatorPending:
    case MessageContentType::ChangeCreator:
    case MessageContentType::NoForwardsToggle:
    case MessageContentType::NoForwardsRequest:
    case MessageContentType::ManagedBotCreated:
    case MessageContentType::PollAppendAnswer:
    case MessageContentType::PollDeleteAnswer:
    case MessageContentType::ChangeCommunity:
    case MessageContentType::ChatJoinedViaCommunity:
    case MessageContentType::GramTransfer:
    case MessageContentType::WalletTonConnectRequest:
    case MessageContentType::UnpaidMessagesAllowedByLink:
    case MessageContentType::StarGiftOnchainOffer:
    case MessageContentType::BotInvite:
      break;
    default:
      UNREACHABLE();
  }
  return {};
}

InputMedia get_message_content_multi_input_media(
    const MessageContent *content, Td *td, vector<telegram_api::object_ptr<telegram_api::InputMedia>> &&input_media) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Invoice: {
      const auto *m = static_cast<const MessageInvoice *>(content);
      CHECK(input_media.size() <= 1u);
      return m->input_invoice.get_input_media_invoice(td, input_media.empty() ? nullptr : std::move(input_media[0]));
    }
    case MessageContentType::PaidMedia: {
      const auto *m = static_cast<const MessagePaidMedia *>(content);
      return telegram_api::make_object<telegram_api::inputMediaPaidMedia>(0, m->star_count, std::move(input_media),
                                                                          m->payload);
    }
    case MessageContentType::Poll: {
      const auto *m = static_cast<const MessagePoll *>(content);
      return td->poll_manager_->get_input_media(m->poll_id, std::move(input_media));
    }
    case MessageContentType::RichText: {
      const auto *m = static_cast<const MessageRichText *>(content);
      auto input_rich_message = m->rich_message.get_input_rich_message(td, true, std::move(input_media));
      CHECK(input_rich_message != nullptr);
      return std::move(input_rich_message);
    }
    default:
      UNREACHABLE();
      return {};
  }
}

InputMedia get_message_content_input_media(const MessageContent *content, int32 media_pos, Td *td,
                                           telegram_api::object_ptr<telegram_api::InputFile> input_file,
                                           telegram_api::object_ptr<telegram_api::InputFile> input_thumbnail,
                                           FileUploadId file_upload_id, FileUploadId thumbnail_file_upload_id,
                                           MessageSelfDestructType ttl, const string &emoji, bool force) {
  bool had_input_file = input_file != nullptr;
  bool had_input_thumbnail = input_thumbnail != nullptr;
  auto input_media = get_message_content_input_media_impl(content, media_pos, td, std::move(input_file),
                                                          std::move(input_thumbnail), ttl, emoji);
  auto was_uploaded = FileManager::extract_was_uploaded(input_media);
  if (had_input_file) {
    if (!was_uploaded) {
      // if we had InputFile, but has failed to use it, then we need to immediately cancel file upload
      // so the next upload with the same file can succeed
      CHECK(file_upload_id.is_valid());
      td->file_manager_->cancel_upload(file_upload_id);
      if (had_input_thumbnail) {
        CHECK(thumbnail_file_upload_id.is_valid());
        td->file_manager_->cancel_upload(thumbnail_file_upload_id);
      }
    }
  } else {
    CHECK(!had_input_thumbnail);
  }
  if (!was_uploaded) {
    auto file_references = FileManager::extract_file_references(input_media);
    for (auto &file_reference : file_references) {
      if (file_reference == FileReferenceView::invalid_file_reference()) {
        if (!force) {
          LOG(INFO) << "Have invalid file reference for " << file_upload_id;
          return {};
        }
        LOG(ERROR) << "Have invalid file reference for " << file_upload_id << ", but we are forced to use it";
      }
    }
  }
  return input_media;
}

InputMedia get_message_content_input_media(const MessageContent *content, Td *td, MessageSelfDestructType ttl,
                                           const string &emoji, bool force, int32 media_pos) {
  auto input_media = get_message_content_input_media_impl(content, media_pos, td, nullptr, nullptr, ttl, emoji);
  auto file_references = FileManager::extract_file_references(input_media);
  for (size_t i = 0; i < file_references.size(); i++) {
    if (file_references[i] == FileReferenceView::invalid_file_reference()) {
      auto file_ids = get_message_content_any_file_ids(td, content);
      if (media_pos >= 0) {
        CHECK(static_cast<size_t>(media_pos) < file_ids.size());
        file_ids = vector<FileId>{file_ids[media_pos]};
      }
      CHECK(file_ids.size() == file_references.size());
      auto file_id = file_ids[i];
      if (!file_id.is_valid()) {
        continue;
      }
      if (!force) {
        LOG(INFO) << "File " << file_id << " has invalid file reference";
        return {};
      }
      LOG(ERROR) << "File " << file_id << " has invalid file reference, but we are forced to use it";
    }
  }
  return input_media;
}

telegram_api::object_ptr<telegram_api::InputMedia> get_message_content_input_media_web_page(
    const Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  if (content->get_type() != MessageContentType::Text) {
    return nullptr;
  }
  auto *text = static_cast<const MessageText *>(content);
  if (text->web_page_url.empty()) {
    return nullptr;
  }
  bool is_optional = !text->text.is_empty();
  return telegram_api::make_object<telegram_api::inputMediaWebPage>(0, text->force_large_media, text->force_small_media,
                                                                    is_optional, text->web_page_url);
}

bool is_uploaded_input_media(telegram_api::object_ptr<telegram_api::InputMedia> &input_media, bool disallow_animation) {
  CHECK(input_media != nullptr);
  LOG(DEBUG) << "Have " << to_string(input_media);
  switch (input_media->get_id()) {
    case telegram_api::inputMediaUploadedDocument::ID:
      if (disallow_animation) {
        static_cast<telegram_api::inputMediaUploadedDocument *>(input_media.get())->nosound_video_ = true;
      }
    // fallthrough
    case telegram_api::inputMediaUploadedPhoto::ID:
    case telegram_api::inputMediaDocumentExternal::ID:
    case telegram_api::inputMediaPhotoExternal::ID:
      return false;
    case telegram_api::inputMediaDocument::ID:
    case telegram_api::inputMediaPhoto::ID:
      return true;
    case telegram_api::inputMediaPaidMedia::ID:
    default:
      UNREACHABLE();
      return false;
  }
}

void delete_message_content_thumbnail(Td *td, MessageContent *content, int32 media_pos) {
  CHECK(content != nullptr);
  if (media_pos != -1) {
    CHECK(can_message_content_have_multiple_files(content->get_type()));
  }
  switch (content->get_type()) {
    case MessageContentType::Animation: {
      auto *m = static_cast<MessageAnimation *>(content);
      return td->animations_manager_->delete_animation_thumbnail(m->file_id);
    }
    case MessageContentType::Audio: {
      auto *m = static_cast<MessageAudio *>(content);
      return td->audios_manager_->delete_audio_thumbnail(m->file_id);
    }
    case MessageContentType::Document: {
      auto *m = static_cast<MessageDocument *>(content);
      return td->documents_manager_->delete_document_thumbnail(m->file_id);
    }
    case MessageContentType::Invoice: {
      auto *m = static_cast<MessageInvoice *>(content);
      return m->input_invoice.delete_thumbnail(td);
    }
    case MessageContentType::PaidMedia: {
      auto *m = static_cast<MessagePaidMedia *>(content);
      if (media_pos == -1) {
        CHECK(m->media.size() == 1u);
        media_pos = 0;
      } else {
        CHECK(static_cast<size_t>(media_pos) < m->media.size());
      }
      m->media[media_pos].delete_thumbnail(td);
      break;
    }
    case MessageContentType::Photo: {
      auto *m = static_cast<MessagePhoto *>(content);
      return photo_delete_thumbnail(m->photo);
    }
    case MessageContentType::Poll: {
      auto *m = static_cast<MessagePoll *>(content);
      delete_message_content_thumbnail(
          td, td->poll_manager_->get_individual_message_content(m->poll_id, m->attached_media, media_pos).get(), -1);
      break;
    }
    case MessageContentType::RichText: {
      auto *m = static_cast<MessageRichText *>(content);
      delete_message_content_thumbnail(td, m->rich_message.get_individual_message_content(media_pos).get(), -1);
      break;
    }
    case MessageContentType::Sticker: {
      auto *m = static_cast<MessageSticker *>(content);
      return td->stickers_manager_->delete_sticker_thumbnail(m->file_id);
    }
    case MessageContentType::Video: {
      auto *m = static_cast<MessageVideo *>(content);
      return td->videos_manager_->delete_video_thumbnail(m->file_id);
    }
    case MessageContentType::VideoNote: {
      auto *m = static_cast<MessageVideoNote *>(content);
      return td->video_notes_manager_->delete_video_note_thumbnail(m->file_id);
    }
    case MessageContentType::Contact:
    case MessageContentType::Dice:
    case MessageContentType::Game:
    case MessageContentType::LiveLocation:
    case MessageContentType::Location:
    case MessageContentType::Story:
    case MessageContentType::Venue:
    case MessageContentType::VoiceNote:
    case MessageContentType::Widget:
    case MessageContentType::Text:
    case MessageContentType::Unsupported:
    case MessageContentType::ChatCreate:
    case MessageContentType::ChatChangeTitle:
    case MessageContentType::ChatChangePhoto:
    case MessageContentType::ChatDeletePhoto:
    case MessageContentType::ChatDeleteHistory:
    case MessageContentType::ChatAddUsers:
    case MessageContentType::ChatJoinedByLink:
    case MessageContentType::ChatDeleteUser:
    case MessageContentType::ChatMigrateTo:
    case MessageContentType::ChannelCreate:
    case MessageContentType::ChannelMigrateFrom:
    case MessageContentType::PinMessage:
    case MessageContentType::GameScore:
    case MessageContentType::ScreenshotTaken:
    case MessageContentType::ChatSetTtl:
    case MessageContentType::Call:
    case MessageContentType::PaymentSuccessful:
    case MessageContentType::ContactRegistered:
    case MessageContentType::ExpiredPhoto:
    case MessageContentType::ExpiredVideo:
    case MessageContentType::CustomServiceAction:
    case MessageContentType::WebsiteConnected:
    case MessageContentType::PassportDataSent:
    case MessageContentType::PassportDataReceived:
    case MessageContentType::ProximityAlertTriggered:
    case MessageContentType::GroupCall:
    case MessageContentType::InviteToGroupCall:
    case MessageContentType::ChatSetTheme:
    case MessageContentType::WebViewDataSent:
    case MessageContentType::WebViewDataReceived:
    case MessageContentType::GiftPremium:
    case MessageContentType::TopicCreate:
    case MessageContentType::TopicEdit:
    case MessageContentType::SuggestProfilePhoto:
    case MessageContentType::WriteAccessAllowed:
    case MessageContentType::RequestedDialog:
    case MessageContentType::WebViewWriteAccessAllowed:
    case MessageContentType::SetBackground:
    case MessageContentType::WriteAccessAllowedByRequest:
    case MessageContentType::GiftCode:
    case MessageContentType::Giveaway:
    case MessageContentType::GiveawayLaunch:
    case MessageContentType::GiveawayResults:
    case MessageContentType::GiveawayWinners:
    case MessageContentType::ExpiredVideoNote:
    case MessageContentType::ExpiredVoiceNote:
    case MessageContentType::BoostApply:
    case MessageContentType::DialogShared:
    case MessageContentType::PaymentRefunded:
    case MessageContentType::GiftStars:
    case MessageContentType::PrizeStars:
    case MessageContentType::StarGift:
    case MessageContentType::StarGiftUnique:
    case MessageContentType::PaidMessagesRefunded:
    case MessageContentType::PaidMessagesPrice:
    case MessageContentType::ConferenceCall:
    case MessageContentType::ToDoList:
    case MessageContentType::TodoCompletions:
    case MessageContentType::TodoAppendTasks:
    case MessageContentType::GiftTon:
    case MessageContentType::SuggestedPostSuccess:
    case MessageContentType::SuggestedPostRefund:
    case MessageContentType::SuggestedPostApproval:
    case MessageContentType::SuggestBirthday:
    case MessageContentType::StarGiftPurchaseOffer:
    case MessageContentType::StarGiftPurchaseOfferDeclined:
    case MessageContentType::NewCreatorPending:
    case MessageContentType::ChangeCreator:
    case MessageContentType::NoForwardsToggle:
    case MessageContentType::NoForwardsRequest:
    case MessageContentType::ManagedBotCreated:
    case MessageContentType::PollAppendAnswer:
    case MessageContentType::PollDeleteAnswer:
    case MessageContentType::ChangeCommunity:
    case MessageContentType::ChatJoinedViaCommunity:
    case MessageContentType::GramTransfer:
    case MessageContentType::WalletTonConnectRequest:
    case MessageContentType::UnpaidMessagesAllowedByLink:
    case MessageContentType::StarGiftOnchainOffer:
    case MessageContentType::BotInvite:
      break;
    default:
      UNREACHABLE();
  }
}

Status can_send_message_content(DialogId dialog_id, const MessageContent *content, bool is_forward,
                                bool check_permissions, const Td *td) {
  CHECK(content != nullptr);
  auto dialog_type = dialog_id.get_type();
  RestrictedRights permissions = [&] {
    if (!check_permissions) {
      return RestrictedRights(true, true, true, true, true, true, true, true, true, true, true, true, true, true, true,
                              true, true, true, true, true, ChannelType::Unknown);
    }
    switch (dialog_type) {
      case DialogType::User:
        return td->user_manager_->get_user_default_permissions(dialog_id.get_user_id());
      case DialogType::Chat:
        return td->chat_manager_->get_chat_permissions(dialog_id.get_chat_id()).get_effective_restricted_rights();
      case DialogType::Channel:
        return td->chat_manager_->get_channel_permissions(dialog_id.get_channel_id()).get_effective_restricted_rights();
      case DialogType::SecretChat:
        return td->user_manager_->get_secret_chat_default_permissions(dialog_id.get_secret_chat_id());
      case DialogType::None:
      default:
        UNREACHABLE();
        return td->user_manager_->get_user_default_permissions(UserId());
    }
  }();

  auto content_type = content->get_type();
  if (dialog_type == DialogType::SecretChat && !can_send_message_content_to_secret_chat(content_type)) {
    return Status::Error(400, "Message can't be sent to a secret chat");
  }
  switch (content_type) {
    case MessageContentType::Animation:
      if (!permissions.can_send_animations()) {
        return Status::Error(400, "Not enough rights to send animations to the chat");
      }
      break;
    case MessageContentType::Audio:
      if (!permissions.can_send_audios()) {
        return Status::Error(400, "Not enough rights to send music to the chat");
      }
      break;
    case MessageContentType::Contact:
      if (!permissions.can_send_messages()) {
        return Status::Error(400, "Not enough rights to send contacts to the chat");
      }
      break;
    case MessageContentType::Dice:
      if (!permissions.can_send_stickers()) {
        return Status::Error(400, "Not enough rights to send dice to the chat");
      }
      break;
    case MessageContentType::Document:
      if (!permissions.can_send_documents()) {
        return Status::Error(400, "Not enough rights to send documents to the chat");
      }
      break;
    case MessageContentType::Game:
      if (dialog_type == DialogType::Channel) {
        auto channel_id = dialog_id.get_channel_id();
        if (td->chat_manager_->is_broadcast_channel(channel_id)) {
          // return Status::Error(400, "Games can't be sent to channel chats");
        }
        if (td->chat_manager_->is_monoforum_channel(channel_id)) {
          return Status::Error(400, "Games can't be sent to channel direct messages chats");
        }
      }
      if (!permissions.can_send_games()) {
        return Status::Error(400, "Not enough rights to send games to the chat");
      }
      break;
    case MessageContentType::Giveaway:
      if (!permissions.can_send_messages()) {
        return Status::Error(400, "Not enough rights to send giveaways to the chat");
      }
      break;
    case MessageContentType::GiveawayWinners:
      if (!permissions.can_send_messages()) {
        return Status::Error(400, "Not enough rights to send giveaway winners to the chat");
      }
      break;
    case MessageContentType::Invoice:
      if (!permissions.can_send_messages()) {
        return Status::Error(400, "Not enough rights to send invoice messages to the chat");
      }
      break;
    case MessageContentType::LiveLocation:
      if (!permissions.can_send_messages()) {
        return Status::Error(400, "Not enough rights to send live locations to the chat");
      }
      break;
    case MessageContentType::Location:
      if (!permissions.can_send_messages()) {
        return Status::Error(400, "Not enough rights to send locations to the chat");
      }
      break;
    case MessageContentType::PaidMedia:
      if (is_forward) {
        if (!permissions.can_send_photos() || !permissions.can_send_videos()) {
          return Status::Error(400, "Not enough rights to send paid media to the chat");
        }
      } else {
        if (!td->auth_manager_->is_bot() && (dialog_type != DialogType::Channel ||
                                             !td->chat_manager_->is_broadcast_channel(dialog_id.get_channel_id()))) {
          return Status::Error(400, "Paid media can be sent only in channel chats");
        }
      }
      break;
    case MessageContentType::Photo:
      if (!permissions.can_send_photos()) {
        return Status::Error(400, "Not enough rights to send photos to the chat");
      }
      break;
    case MessageContentType::Poll:
      if (!permissions.can_send_polls()) {
        return Status::Error(400, "Not enough rights to send polls to the chat");
      }
      if (dialog_type == DialogType::Channel) {
        auto channel_id = dialog_id.get_channel_id();
        if (td->chat_manager_->is_broadcast_channel(channel_id) &&
            !td->poll_manager_->get_poll_is_anonymous(static_cast<const MessagePoll *>(content)->poll_id)) {
          return Status::Error(400, "Non-anonymous polls can't be sent to channel chats");
        }
        if (td->chat_manager_->is_monoforum_channel(channel_id)) {
          return Status::Error(400, "Polls can't be sent to channel direct messages chats");
        }
      }
      if (dialog_type == DialogType::User && !is_forward && !td->auth_manager_->is_bot() &&
          !td->user_manager_->is_user_bot(dialog_id.get_user_id()) &&
          dialog_id != td->dialog_manager_->get_my_dialog_id()) {
        return Status::Error(400, "Polls can't be sent to the private chat");
      }
      break;
    case MessageContentType::RichText:
      if (!static_cast<const MessageRichText *>(content)->rich_message.can_send(permissions)) {
        return Status::Error(400, "Not enough rights to send the rich message to the chat");
      }
      break;
    case MessageContentType::Sticker:
      if (!permissions.can_send_stickers()) {
        return Status::Error(400, "Not enough rights to send stickers to the chat");
      }
      if (get_message_content_sticker_type(td, content) == StickerType::CustomEmoji) {
        return Status::Error(400, "Can't send emoji stickers in messages");
      }
      break;
    case MessageContentType::Story:
      if (!permissions.can_send_photos() || !permissions.can_send_videos()) {
        return Status::Error(400, "Not enough rights to send stories to the chat");
      }
      break;
    case MessageContentType::Text:
      if (!permissions.can_send_messages()) {
        return Status::Error(400, "Not enough rights to send text messages to the chat");
      }
      break;
    case MessageContentType::ToDoList:
      if (!permissions.can_send_polls()) {
        return Status::Error(400, "Not enough rights to send checklists to the chat");
      }
      if (dialog_type == DialogType::Channel) {
        auto channel_id = dialog_id.get_channel_id();
        if (td->chat_manager_->is_broadcast_channel(channel_id)) {
          return Status::Error(400, "Checklists can't be sent to channel chats");
        }
        if (td->chat_manager_->is_monoforum_channel(channel_id)) {
          return Status::Error(400, "Checklists can't be sent to channel direct messages chats");
        }
      }
      break;
    case MessageContentType::Venue:
      if (!permissions.can_send_messages()) {
        return Status::Error(400, "Not enough rights to send venues to the chat");
      }
      break;
    case MessageContentType::Video:
      if (!permissions.can_send_videos()) {
        return Status::Error(400, "Not enough rights to send videos to the chat");
      }
      break;
    case MessageContentType::VideoNote:
      if (!permissions.can_send_video_notes()) {
        return Status::Error(400, "Not enough rights to send video notes to the chat");
      }
      if (dialog_type == DialogType::User &&
          td->user_manager_->get_user_voice_messages_forbidden(dialog_id.get_user_id())) {
        return Status::Error(400, "User restricted receiving of video note messages");
      }
      break;
    case MessageContentType::VoiceNote:
      if (!permissions.can_send_voice_notes()) {
        return Status::Error(400, "Not enough rights to send voice notes to the chat");
      }
      if (dialog_type == DialogType::User &&
          td->user_manager_->get_user_voice_messages_forbidden(dialog_id.get_user_id())) {
        return Status::Error(400, "User restricted receiving of voice note messages");
      }
      break;
    case MessageContentType::Widget:
      if (!permissions.can_use_inline_bots()) {
        return Status::Error(400, "Not enough rights to send widgets to the chat");
      }
      break;
    case MessageContentType::Unsupported:
      break;
    case MessageContentType::None:
    case MessageContentType::ChatCreate:
    case MessageContentType::ChatChangeTitle:
    case MessageContentType::ChatChangePhoto:
    case MessageContentType::ChatDeletePhoto:
    case MessageContentType::ChatDeleteHistory:
    case MessageContentType::ChatAddUsers:
    case MessageContentType::ChatJoinedByLink:
    case MessageContentType::ChatDeleteUser:
    case MessageContentType::ChatMigrateTo:
    case MessageContentType::ChannelCreate:
    case MessageContentType::ChannelMigrateFrom:
    case MessageContentType::PinMessage:
    case MessageContentType::GameScore:
    case MessageContentType::ScreenshotTaken:
    case MessageContentType::ChatSetTtl:
    case MessageContentType::Call:
    case MessageContentType::PaymentSuccessful:
    case MessageContentType::ContactRegistered:
    case MessageContentType::ExpiredPhoto:
    case MessageContentType::ExpiredVideo:
    case MessageContentType::CustomServiceAction:
    case MessageContentType::WebsiteConnected:
    case MessageContentType::PassportDataSent:
    case MessageContentType::PassportDataReceived:
    case MessageContentType::ProximityAlertTriggered:
    case MessageContentType::GroupCall:
    case MessageContentType::InviteToGroupCall:
    case MessageContentType::ChatSetTheme:
    case MessageContentType::WebViewDataSent:
    case MessageContentType::WebViewDataReceived:
    case MessageContentType::GiftPremium:
    case MessageContentType::TopicCreate:
    case MessageContentType::TopicEdit:
    case MessageContentType::SuggestProfilePhoto:
    case MessageContentType::WriteAccessAllowed:
    case MessageContentType::RequestedDialog:
    case MessageContentType::WebViewWriteAccessAllowed:
    case MessageContentType::SetBackground:
    case MessageContentType::WriteAccessAllowedByRequest:
    case MessageContentType::GiftCode:
    case MessageContentType::GiveawayLaunch:
    case MessageContentType::GiveawayResults:
    case MessageContentType::ExpiredVideoNote:
    case MessageContentType::ExpiredVoiceNote:
    case MessageContentType::BoostApply:
    case MessageContentType::DialogShared:
    case MessageContentType::PaymentRefunded:
    case MessageContentType::GiftStars:
    case MessageContentType::PrizeStars:
    case MessageContentType::StarGift:
    case MessageContentType::StarGiftUnique:
    case MessageContentType::PaidMessagesRefunded:
    case MessageContentType::PaidMessagesPrice:
    case MessageContentType::ConferenceCall:
    case MessageContentType::TodoCompletions:
    case MessageContentType::TodoAppendTasks:
    case MessageContentType::GiftTon:
    case MessageContentType::SuggestedPostSuccess:
    case MessageContentType::SuggestedPostRefund:
    case MessageContentType::SuggestedPostApproval:
    case MessageContentType::SuggestBirthday:
    case MessageContentType::StarGiftPurchaseOffer:
    case MessageContentType::StarGiftPurchaseOfferDeclined:
    case MessageContentType::NewCreatorPending:
    case MessageContentType::ChangeCreator:
    case MessageContentType::NoForwardsToggle:
    case MessageContentType::NoForwardsRequest:
    case MessageContentType::ManagedBotCreated:
    case MessageContentType::PollAppendAnswer:
    case MessageContentType::PollDeleteAnswer:
    case MessageContentType::ChangeCommunity:
    case MessageContentType::ChatJoinedViaCommunity:
    case MessageContentType::GramTransfer:
    case MessageContentType::WalletTonConnectRequest:
    case MessageContentType::UnpaidMessagesAllowedByLink:
    case MessageContentType::StarGiftOnchainOffer:
    case MessageContentType::BotInvite:
      UNREACHABLE();
  }
  return Status::OK();
}

bool can_forward_message_content(const Td *td, const MessageContent *content, bool is_copy) {
  CHECK(content != nullptr);
  auto content_type = content->get_type();
  if (content_type == MessageContentType::Text) {
    auto *text = static_cast<const MessageText *>(content);
    // text must be non-empty if there is no link preview
    return !is_empty_string(text->text.text) || text->web_page_id.is_valid() || !text->web_page_url.empty();
  }
  if (content_type == MessageContentType::Poll) {
    auto *poll = static_cast<const MessagePoll *>(content);
    return !PollManager::is_local_poll_id(poll->poll_id);
  }
  if (content_type == MessageContentType::RichText) {
    return !is_copy || td->auth_manager_->is_bot() || td->option_manager_->get_option_boolean("is_premium");
  }
  if (is_copy) {
    if (content_type == MessageContentType::Giveaway || content_type == MessageContentType::GiveawayWinners ||
        content_type == MessageContentType::PaidMedia || content_type == MessageContentType::Invoice ||
        content_type == MessageContentType::Widget) {
      return false;
    }
    if (content_type == MessageContentType::Poll &&
        !td->poll_manager_->has_input_media(static_cast<const MessagePoll *>(content)->poll_id)) {
      return false;
    }
  }

  return !is_service_message_content(content_type) && content_type != MessageContentType::Unsupported &&
         !is_expired_message_content(content_type);
}

bool update_opened_message_content(MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::VideoNote: {
      auto video_note_content = static_cast<MessageVideoNote *>(content);
      if (video_note_content->is_viewed) {
        return false;
      }
      video_note_content->is_viewed = true;
      return true;
    }
    case MessageContentType::VoiceNote: {
      auto voice_note_content = static_cast<MessageVoiceNote *>(content);
      if (voice_note_content->is_listened) {
        return false;
      }
      voice_note_content->is_listened = true;
      return true;
    }
    default:
      return false;
  }
}

static int32 get_message_content_text_index_mask(const MessageContent *content) {
  CHECK(content != nullptr);
  const FormattedText *text = get_message_content_text(content);
  if (text == nullptr || content->get_type() == MessageContentType::Game) {
    return 0;
  }

  for (auto &entity : text->entities) {
    if (entity.type == MessageEntity::Type::Url || entity.type == MessageEntity::Type::EmailAddress ||
        entity.type == MessageEntity::Type::TextUrl) {
      return message_search_filter_index_mask(MessageSearchFilter::Url);
    }
  }
  return 0;
}

static int32 get_message_content_media_index_mask(const MessageContent *content, const Td *td, bool is_outgoing) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Animation:
      return message_search_filter_index_mask(MessageSearchFilter::Animation);
    case MessageContentType::Audio:
      return message_search_filter_index_mask(MessageSearchFilter::Audio);
    case MessageContentType::Document:
      return message_search_filter_index_mask(MessageSearchFilter::Document);
    case MessageContentType::Photo:
      return message_search_filter_index_mask(MessageSearchFilter::Photo) |
             message_search_filter_index_mask(MessageSearchFilter::PhotoAndVideo);
    case MessageContentType::Video:
      return message_search_filter_index_mask(MessageSearchFilter::Video) |
             message_search_filter_index_mask(MessageSearchFilter::PhotoAndVideo);
    case MessageContentType::VideoNote:
      return message_search_filter_index_mask(MessageSearchFilter::VideoNote) |
             message_search_filter_index_mask(MessageSearchFilter::VoiceAndVideoNote);
    case MessageContentType::VoiceNote:
      return message_search_filter_index_mask(MessageSearchFilter::VoiceNote) |
             message_search_filter_index_mask(MessageSearchFilter::VoiceAndVideoNote);
    case MessageContentType::ChatChangePhoto:
      return message_search_filter_index_mask(MessageSearchFilter::ChatPhoto);
    case MessageContentType::Call: {
      int32 index_mask = message_search_filter_index_mask(MessageSearchFilter::Call);
      const auto *m = static_cast<const MessageCall *>(content);
      if (!is_outgoing && (m->discard_reason.type_ == CallDiscardReason::Type::Declined ||
                           m->discard_reason.type_ == CallDiscardReason::Type::Missed)) {
        index_mask |= message_search_filter_index_mask(MessageSearchFilter::MissedCall);
      }
      return index_mask;
    }
    case MessageContentType::ConferenceCall: {
      int32 index_mask = message_search_filter_index_mask(MessageSearchFilter::Call);
      const auto *m = static_cast<const MessageConferenceCall *>(content);
      if (!is_outgoing && m->was_missed) {
        index_mask |= message_search_filter_index_mask(MessageSearchFilter::MissedCall);
      }
      return index_mask;
    }
    case MessageContentType::Poll:
      return message_search_filter_index_mask(MessageSearchFilter::Poll);
    case MessageContentType::RichText:
      return static_cast<const MessageRichText *>(content)->rich_message.get_index_mask();
    case MessageContentType::Text:
    case MessageContentType::Contact:
    case MessageContentType::Game:
    case MessageContentType::Invoice:
    case MessageContentType::LiveLocation:
    case MessageContentType::Location:
    case MessageContentType::Sticker:
    case MessageContentType::Story:
    case MessageContentType::Unsupported:
    case MessageContentType::Venue:
    case MessageContentType::Widget:
    case MessageContentType::ChatCreate:
    case MessageContentType::ChatChangeTitle:
    case MessageContentType::ChatDeletePhoto:
    case MessageContentType::ChatDeleteHistory:
    case MessageContentType::ChatAddUsers:
    case MessageContentType::ChatJoinedByLink:
    case MessageContentType::ChatDeleteUser:
    case MessageContentType::ChatMigrateTo:
    case MessageContentType::ChannelCreate:
    case MessageContentType::ChannelMigrateFrom:
    case MessageContentType::PinMessage:
    case MessageContentType::GameScore:
    case MessageContentType::ScreenshotTaken:
    case MessageContentType::ChatSetTtl:
    case MessageContentType::PaymentSuccessful:
    case MessageContentType::ContactRegistered:
    case MessageContentType::ExpiredPhoto:
    case MessageContentType::ExpiredVideo:
    case MessageContentType::CustomServiceAction:
    case MessageContentType::WebsiteConnected:
    case MessageContentType::PassportDataSent:
    case MessageContentType::PassportDataReceived:
    case MessageContentType::Dice:
    case MessageContentType::ProximityAlertTriggered:
    case MessageContentType::GroupCall:
    case MessageContentType::InviteToGroupCall:
    case MessageContentType::ChatSetTheme:
    case MessageContentType::WebViewDataSent:
    case MessageContentType::WebViewDataReceived:
    case MessageContentType::GiftPremium:
    case MessageContentType::TopicCreate:
    case MessageContentType::TopicEdit:
    case MessageContentType::SuggestProfilePhoto:
    case MessageContentType::WriteAccessAllowed:
    case MessageContentType::RequestedDialog:
    case MessageContentType::WebViewWriteAccessAllowed:
    case MessageContentType::SetBackground:
    case MessageContentType::WriteAccessAllowedByRequest:
    case MessageContentType::GiftCode:
    case MessageContentType::Giveaway:
    case MessageContentType::GiveawayLaunch:
    case MessageContentType::GiveawayResults:
    case MessageContentType::GiveawayWinners:
    case MessageContentType::ExpiredVideoNote:
    case MessageContentType::ExpiredVoiceNote:
    case MessageContentType::BoostApply:
    case MessageContentType::DialogShared:
    case MessageContentType::PaidMedia:
    case MessageContentType::PaymentRefunded:
    case MessageContentType::GiftStars:
    case MessageContentType::PrizeStars:
    case MessageContentType::StarGift:
    case MessageContentType::StarGiftUnique:
    case MessageContentType::PaidMessagesRefunded:
    case MessageContentType::PaidMessagesPrice:
    case MessageContentType::ToDoList:
    case MessageContentType::TodoCompletions:
    case MessageContentType::TodoAppendTasks:
    case MessageContentType::GiftTon:
    case MessageContentType::SuggestedPostSuccess:
    case MessageContentType::SuggestedPostRefund:
    case MessageContentType::SuggestedPostApproval:
    case MessageContentType::SuggestBirthday:
    case MessageContentType::StarGiftPurchaseOffer:
    case MessageContentType::StarGiftPurchaseOfferDeclined:
    case MessageContentType::NewCreatorPending:
    case MessageContentType::ChangeCreator:
    case MessageContentType::NoForwardsToggle:
    case MessageContentType::NoForwardsRequest:
    case MessageContentType::ManagedBotCreated:
    case MessageContentType::PollAppendAnswer:
    case MessageContentType::PollDeleteAnswer:
    case MessageContentType::ChangeCommunity:
    case MessageContentType::ChatJoinedViaCommunity:
    case MessageContentType::GramTransfer:
    case MessageContentType::WalletTonConnectRequest:
    case MessageContentType::UnpaidMessagesAllowedByLink:
    case MessageContentType::StarGiftOnchainOffer:
    case MessageContentType::BotInvite:
      return 0;
    default:
      UNREACHABLE();
      return 0;
  }
  return 0;
}

int32 get_message_content_index_mask(const MessageContent *content, const Td *td, bool is_outgoing) {
  return get_message_content_text_index_mask(content) | get_message_content_media_index_mask(content, td, is_outgoing);
}

vector<unique_ptr<MessageContent>> get_individual_message_contents(Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Invoice: {
      const auto *m = static_cast<const MessageInvoice *>(content);
      return m->input_invoice.get_individual_message_contents();
    }
    case MessageContentType::PaidMedia: {
      const auto *m = static_cast<const MessagePaidMedia *>(content);
      return transform(m->media, [](const MessageExtendedMedia &media) { return media.get_message_content(); });
    }
    case MessageContentType::Poll: {
      const auto *m = static_cast<const MessagePoll *>(content);
      return td->poll_manager_->get_individual_message_contents(m->poll_id, m->attached_media.get());
    }
    case MessageContentType::RichText: {
      const auto *m = static_cast<const MessageRichText *>(content);
      return m->rich_message.get_individual_message_contents(td);
    }
    default:
      UNREACHABLE();
      return {};
  }
}

StickerType get_message_content_sticker_type(const Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  CHECK(content->get_type() == MessageContentType::Sticker);
  return td->stickers_manager_->get_sticker_type(static_cast<const MessageSticker *>(content)->file_id);
}

MessageId get_message_content_pinned_message_id(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::PinMessage:
      return static_cast<const MessagePinMessage *>(content)->message_id;
    default:
      return MessageId();
  }
}

BackgroundInfo get_message_content_my_background_info(const MessageContent *content, bool is_outgoing) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::SetBackground: {
      const auto *set_background = static_cast<const MessageSetBackground *>(content);
      if (is_outgoing || set_background->for_both) {
        return set_background->background_info;
      }
      break;
    }
    default:
      break;
  }
  return BackgroundInfo();
}

ChatTheme get_message_content_chat_theme(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::ChatSetTheme:
      return static_cast<const MessageChatSetTheme *>(content)->chat_theme;
    default:
      return ChatTheme();
  }
}

MessageFullId get_message_content_replied_message_full_id(DialogId dialog_id, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::PinMessage:
      return {dialog_id, static_cast<const MessagePinMessage *>(content)->message_id};
    case MessageContentType::GameScore:
      return {dialog_id, static_cast<const MessageGameScore *>(content)->game_message_id};
    case MessageContentType::PaymentSuccessful: {
      auto *m = static_cast<const MessagePaymentSuccessful *>(content);
      if (!m->invoice_message_id.is_valid()) {
        return MessageFullId();
      }

      auto reply_in_dialog_id = m->invoice_dialog_id.is_valid() ? m->invoice_dialog_id : dialog_id;
      return {reply_in_dialog_id, m->invoice_message_id};
    }
    case MessageContentType::SetBackground: {
      auto *m = static_cast<const MessageSetBackground *>(content);
      if (!m->old_message_id.is_valid()) {
        return MessageFullId();
      }

      return {dialog_id, m->old_message_id};
    }
    case MessageContentType::GiveawayResults: {
      auto *m = static_cast<const MessageGiveawayResults *>(content);
      if (!m->giveaway_message_id.is_valid()) {
        return MessageFullId();
      }

      return {dialog_id, m->giveaway_message_id};
    }
    case MessageContentType::StarGiftUnique: {
      auto *m = static_cast<const MessageStarGiftUnique *>(content);
      if (!m->gift_message_id.is_valid()) {
        return MessageFullId();
      }

      return {dialog_id, m->gift_message_id};
    }
    case MessageContentType::TodoCompletions: {
      auto *m = static_cast<const MessageTodoCompletions *>(content);
      if (!m->to_do_message_id.is_valid()) {
        return MessageFullId();
      }

      return {dialog_id, m->to_do_message_id};
    }
    case MessageContentType::TodoAppendTasks: {
      auto *m = static_cast<const MessageTodoAppendTasks *>(content);
      if (!m->to_do_message_id.is_valid()) {
        return MessageFullId();
      }

      return {dialog_id, m->to_do_message_id};
    }
    case MessageContentType::SuggestedPostSuccess: {
      auto *m = static_cast<const MessageSuggestedPostSuccess *>(content);
      if (!m->suggested_post_message_id.is_valid()) {
        return MessageFullId();
      }

      return {dialog_id, m->suggested_post_message_id};
    }
    case MessageContentType::SuggestedPostRefund: {
      auto *m = static_cast<const MessageSuggestedPostRefund *>(content);
      if (!m->suggested_post_message_id.is_valid()) {
        return MessageFullId();
      }

      return {dialog_id, m->suggested_post_message_id};
    }
    case MessageContentType::SuggestedPostApproval: {
      auto *m = static_cast<const MessageSuggestedPostApproval *>(content);
      if (!m->suggested_post_message_id.is_valid()) {
        return MessageFullId();
      }

      return {dialog_id, m->suggested_post_message_id};
    }
    case MessageContentType::StarGiftPurchaseOfferDeclined: {
      auto *m = static_cast<const MessageStarGiftPurchaseOfferDeclined *>(content);
      if (!m->offer_message_id.is_valid()) {
        return MessageFullId();
      }

      return {dialog_id, m->offer_message_id};
    }
    case MessageContentType::NoForwardsToggle: {
      auto *m = static_cast<const MessageNoForwardsToggle *>(content);
      if (!m->request_message_id.is_valid()) {
        return MessageFullId();
      }

      return {dialog_id, m->request_message_id};
    }
    case MessageContentType::PollAppendAnswer: {
      auto *m = static_cast<const MessagePollAppendAnswer *>(content);
      if (!m->poll_message_id.is_valid()) {
        return MessageFullId();
      }

      return {dialog_id, m->poll_message_id};
    }
    case MessageContentType::PollDeleteAnswer: {
      auto *m = static_cast<const MessagePollDeleteAnswer *>(content);
      if (!m->poll_message_id.is_valid()) {
        return MessageFullId();
      }

      return {dialog_id, m->poll_message_id};
    }
    case MessageContentType::StarGiftOnchainOffer: {
      auto *m = static_cast<const MessageStarGiftOnchainOffer *>(content);
      if (!m->offer_message_id.is_valid()) {
        return MessageFullId();
      }

      return {dialog_id, m->offer_message_id};
    }
    // update getRepliedMessage documentation
    default:
      return MessageFullId();
  }
}

std::pair<InputGroupCallId, bool> get_message_content_group_call_info(const MessageContent *content) {
  CHECK(content != nullptr);
  CHECK(content->get_type() == MessageContentType::GroupCall);
  const auto *m = static_cast<const MessageGroupCall *>(content);
  return {m->input_group_call_id, m->duration >= 0};
}

vector<CustomEmojiId> get_message_content_custom_emoji_ids(const MessageContent *content) {
  vector<CustomEmojiId> custom_emoji_ids;
  const auto *text = get_message_content_text(content);
  if (text != nullptr) {
    for (auto &entity : text->entities) {
      if (entity.type == MessageEntity::Type::CustomEmoji) {
        custom_emoji_ids.push_back(entity.custom_emoji_id);
      }
    }
  } else {
    const auto *rich_message = get_message_content_rich_message(content);
    if (rich_message != nullptr) {
      custom_emoji_ids = rich_message->get_custom_emoji_ids();
    }
  }
  return custom_emoji_ids;
}

static vector<UserId> get_formatted_text_user_ids(const FormattedText *formatted_text) {
  vector<UserId> user_ids;
  if (formatted_text != nullptr) {
    for (auto &entity : formatted_text->entities) {
      if (entity.user_id.is_valid()) {
        user_ids.push_back(entity.user_id);
      }
    }
  }
  return user_ids;
}

vector<UserId> get_message_content_min_user_ids(const Td *td, const MessageContent *message_content) {
  CHECK(message_content != nullptr);
  switch (message_content->get_type()) {
    case MessageContentType::Text: {
      const auto *content = static_cast<const MessageText *>(message_content);
      auto user_ids = get_formatted_text_user_ids(&content->text);
      if (content->web_page_id.is_valid()) {
        combine(user_ids, td->web_pages_manager_->get_web_page_user_ids(content->web_page_id));
      }
      return user_ids;
    }
    case MessageContentType::Animation:
      break;
    case MessageContentType::Audio:
      break;
    case MessageContentType::Contact: {
      const auto *content = static_cast<const MessageContact *>(message_content);
      auto user_id = content->contact.get_user_id();
      if (user_id.is_valid()) {
        return {user_id};
      }
      break;
    }
    case MessageContentType::Document:
      break;
    case MessageContentType::Game: {
      const auto *content = static_cast<const MessageGame *>(message_content);
      auto user_id = content->game.get_bot_user_id();
      if (user_id.is_valid()) {
        return {user_id};
      }
      break;
    }
    case MessageContentType::Invoice:
      break;
    case MessageContentType::LiveLocation:
      break;
    case MessageContentType::Location:
      break;
    case MessageContentType::Photo:
      break;
    case MessageContentType::Sticker:
      break;
    case MessageContentType::Venue:
      break;
    case MessageContentType::Video:
      break;
    case MessageContentType::VideoNote:
      break;
    case MessageContentType::VoiceNote:
      break;
    case MessageContentType::ChatCreate: {
      const auto *content = static_cast<const MessageChatCreate *>(message_content);
      return content->participant_user_ids;
    }
    case MessageContentType::ChatChangeTitle:
      break;
    case MessageContentType::ChatChangePhoto:
      break;
    case MessageContentType::ChatDeletePhoto:
      break;
    case MessageContentType::ChatDeleteHistory:
      break;
    case MessageContentType::ChatAddUsers: {
      const auto *content = static_cast<const MessageChatAddUsers *>(message_content);
      return content->user_ids;
    }
    case MessageContentType::ChatJoinedByLink:
      break;
    case MessageContentType::ChatDeleteUser: {
      const auto *content = static_cast<const MessageChatDeleteUser *>(message_content);
      return {content->user_id};
    }
    case MessageContentType::ChatMigrateTo:
      break;
    case MessageContentType::ChannelCreate:
      break;
    case MessageContentType::ChannelMigrateFrom:
      break;
    case MessageContentType::PinMessage:
      break;
    case MessageContentType::GameScore:
      break;
    case MessageContentType::ScreenshotTaken:
      break;
    case MessageContentType::ChatSetTtl:
      // the content->from_user_id user can't be min
      break;
    case MessageContentType::Unsupported:
      break;
    case MessageContentType::Call:
      break;
    case MessageContentType::PaymentSuccessful:
      break;
    case MessageContentType::ContactRegistered:
      break;
    case MessageContentType::ExpiredPhoto:
      break;
    case MessageContentType::ExpiredVideo:
      break;
    case MessageContentType::CustomServiceAction:
      break;
    case MessageContentType::WebsiteConnected:
      break;
    case MessageContentType::PassportDataSent:
      break;
    case MessageContentType::PassportDataReceived:
      break;
    case MessageContentType::Poll:
      break;
    case MessageContentType::Dice:
      break;
    case MessageContentType::ProximityAlertTriggered: {
      const auto *content = static_cast<const MessageProximityAlertTriggered *>(message_content);
      vector<UserId> user_ids;
      if (content->traveler_dialog_id.get_type() == DialogType::User) {
        user_ids.push_back(content->traveler_dialog_id.get_user_id());
      }
      if (content->watcher_dialog_id.get_type() == DialogType::User) {
        user_ids.push_back(content->watcher_dialog_id.get_user_id());
      }
      return user_ids;
    }
    case MessageContentType::GroupCall:
      break;
    case MessageContentType::InviteToGroupCall: {
      const auto *content = static_cast<const MessageInviteToGroupCall *>(message_content);
      return content->user_ids;
    }
    case MessageContentType::ChatSetTheme:
      // private chats only
      break;
    case MessageContentType::WebViewDataSent:
      break;
    case MessageContentType::WebViewDataReceived:
      break;
    case MessageContentType::GiftPremium:
      break;
    case MessageContentType::TopicCreate:
      break;
    case MessageContentType::TopicEdit:
      break;
    case MessageContentType::SuggestProfilePhoto:
      break;
    case MessageContentType::WriteAccessAllowed:
      break;
    case MessageContentType::RequestedDialog:
      break;
    case MessageContentType::WebViewWriteAccessAllowed:
      break;
    case MessageContentType::SetBackground:
      break;
    case MessageContentType::Story: {
      const auto *content = static_cast<const MessageStory *>(message_content);
      auto dialog_id = content->story_full_id.get_dialog_id();
      if (dialog_id.get_type() == DialogType::User) {
        return {dialog_id.get_user_id()};
      }
      break;
    }
    case MessageContentType::WriteAccessAllowedByRequest:
      break;
    case MessageContentType::GiftCode:
      break;
    case MessageContentType::Giveaway:
      break;
    case MessageContentType::GiveawayLaunch:
      break;
    case MessageContentType::GiveawayResults:
      break;
    case MessageContentType::GiveawayWinners: {
      const auto *content = static_cast<const MessageGiveawayWinners *>(message_content);
      return content->winner_user_ids;
    }
    case MessageContentType::ExpiredVideoNote:
      break;
    case MessageContentType::ExpiredVoiceNote:
      break;
    case MessageContentType::BoostApply:
      break;
    case MessageContentType::DialogShared:
      // private chats only
      break;
    case MessageContentType::PaidMedia:
      break;
    case MessageContentType::PaymentRefunded:
      // private chats only
      break;
    case MessageContentType::GiftStars:
      break;
    case MessageContentType::PrizeStars:
      // private chats only
      break;
    case MessageContentType::StarGift:
      // private chats only
      break;
    case MessageContentType::StarGiftUnique:
      // private chats only
      break;
    case MessageContentType::PaidMessagesRefunded:
      break;
    case MessageContentType::PaidMessagesPrice:
      break;
    case MessageContentType::ConferenceCall:
      // private chats only
      break;
    case MessageContentType::ToDoList:
      break;
    case MessageContentType::TodoCompletions:
      break;
    case MessageContentType::TodoAppendTasks:
      break;
    case MessageContentType::GiftTon:
      break;
    case MessageContentType::SuggestedPostSuccess:
      break;
    case MessageContentType::SuggestedPostRefund:
      break;
    case MessageContentType::SuggestedPostApproval:
      break;
    case MessageContentType::SuggestBirthday:
      break;
    case MessageContentType::StarGiftPurchaseOffer:
      // private chats only
      break;
    case MessageContentType::StarGiftPurchaseOfferDeclined:
      // private chats only
      break;
    case MessageContentType::NewCreatorPending: {
      const auto *content = static_cast<const MessageNewCreatorPending *>(message_content);
      if (content->new_creator_user_id.is_valid()) {
        return {content->new_creator_user_id};
      }
      break;
    }
    case MessageContentType::ChangeCreator: {
      const auto *content = static_cast<const MessageChangeCreator *>(message_content);
      return {content->new_creator_user_id};
    }
    case MessageContentType::NoForwardsToggle:
      break;
    case MessageContentType::NoForwardsRequest:
      break;
    case MessageContentType::ManagedBotCreated: {
      const auto *content = static_cast<const MessageManagedBotCreated *>(message_content);
      return {content->bot_user_id};
    }
    case MessageContentType::PollAppendAnswer:
      break;
    case MessageContentType::PollDeleteAnswer:
      break;
    case MessageContentType::RichText: {
      const auto *content = static_cast<const MessageRichText *>(message_content);
      return content->rich_message.get_user_ids();
    }
    case MessageContentType::ChangeCommunity:
      break;
    case MessageContentType::ChatJoinedViaCommunity:
      break;
    case MessageContentType::GramTransfer:
      break;
    case MessageContentType::WalletTonConnectRequest:
      break;
    case MessageContentType::UnpaidMessagesAllowedByLink:
      break;
    case MessageContentType::Widget:
      break;
    case MessageContentType::StarGiftOnchainOffer:
      // private chats only
      break;
    case MessageContentType::BotInvite:
      // private chats only
      break;
    default:
      UNREACHABLE();
      break;
  }
  return get_formatted_text_user_ids(get_message_content_text(message_content));
}

vector<ChannelId> get_message_content_min_channel_ids(const Td *td, const MessageContent *message_content) {
  CHECK(message_content != nullptr);
  switch (message_content->get_type()) {
    case MessageContentType::Text: {
      const auto *content = static_cast<const MessageText *>(message_content);
      if (content->web_page_id.is_valid()) {
        return td->web_pages_manager_->get_web_page_channel_ids(content->web_page_id);
      }
      break;
    }
    case MessageContentType::ProximityAlertTriggered: {
      const auto *content = static_cast<const MessageProximityAlertTriggered *>(message_content);
      vector<ChannelId> channel_ids;
      if (content->traveler_dialog_id.get_type() == DialogType::Channel) {
        channel_ids.push_back(content->traveler_dialog_id.get_channel_id());
      }
      if (content->watcher_dialog_id.get_type() == DialogType::Channel) {
        channel_ids.push_back(content->watcher_dialog_id.get_channel_id());
      }
      return channel_ids;
    }
    case MessageContentType::Story: {
      const auto *content = static_cast<const MessageStory *>(message_content);
      auto dialog_id = content->story_full_id.get_dialog_id();
      if (dialog_id.get_type() == DialogType::Channel) {
        return {dialog_id.get_channel_id()};
      }
      break;
    }
    case MessageContentType::Giveaway: {
      const auto *content = static_cast<const MessageGiveaway *>(message_content);
      return content->giveaway_parameters.get_channel_ids();
    }
    case MessageContentType::GiveawayWinners: {
      const auto *content = static_cast<const MessageGiveawayWinners *>(message_content);
      return {content->boosted_channel_id};
    }
    default:
      break;
  }
  return {};
}

vector<UserId> get_message_content_added_user_ids(const MessageContent *content) {
  CHECK(content != nullptr);
  CHECK(content->get_type() == MessageContentType::ChatAddUsers);
  return static_cast<const MessageChatAddUsers *>(content)->user_ids;
}

UserId get_message_content_deleted_user_id(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::ChatDeleteUser:
      return static_cast<const MessageChatDeleteUser *>(content)->user_id;
    default:
      return UserId();
  }
}

telegram_api::object_ptr<telegram_api::inputPhoneCall> get_message_content_input_phone_call(
    const MessageContent *content) {
  CHECK(content != nullptr);
  CHECK(content->get_type() == MessageContentType::Call);
  auto call = static_cast<const MessageCall *>(content);
  if (call->call_access_hash == 0) {
    return nullptr;
  }
  return telegram_api::make_object<telegram_api::inputPhoneCall>(call->call_id, call->call_access_hash);
}

int32 get_message_content_live_location_period(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::LiveLocation:
      return static_cast<const MessageLiveLocation *>(content)->period;
    default:
      return 0;
  }
}

PollId get_message_content_poll_id(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Poll:
      return static_cast<const MessagePoll *>(content)->poll_id;
    default:
      return PollId();
  }
}

bool get_message_content_poll_is_anonymous(const Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Poll:
      return td->poll_manager_->get_poll_is_anonymous(static_cast<const MessagePoll *>(content)->poll_id);
    default:
      return false;
  }
}

bool get_message_content_poll_is_closed(const Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Poll:
      return td->poll_manager_->get_poll_is_closed(static_cast<const MessagePoll *>(content)->poll_id);
    default:
      return true;
  }
}

bool get_message_content_poll_can_view_stats(const Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Poll:
      return td->poll_manager_->get_poll_can_view_stats(static_cast<const MessagePoll *>(content)->poll_id);
    default:
      return false;
  }
}

bool get_message_content_poll_has_unread_votes(const Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Poll:
      return td->poll_manager_->get_poll_has_unread_votes(static_cast<const MessagePoll *>(content)->poll_id);
    default:
      return false;
  }
}

void remove_message_content_poll_has_unread_votes(Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Poll:
      return td->poll_manager_->remove_poll_has_unread_votes(static_cast<const MessagePoll *>(content)->poll_id);
    default:
      return;
  }
}

void get_message_content_poll_option_properties(Td *td, const MessageContent *content, const string &option_id,
                                                DialogId dialog_id, MessageId message_id, bool can_be_replied,
                                                bool can_be_replied_in_another_chat, bool can_get_link, bool is_forward,
                                                bool is_outgoing,
                                                Promise<td_api::object_ptr<td_api::pollOptionProperties>> &&promise) {
  CHECK(content != nullptr);
  CHECK(content->get_type() == MessageContentType::Poll);
  td->poll_manager_->get_poll_option_properties(static_cast<const MessagePoll *>(content)->poll_id, option_id,
                                                dialog_id, message_id, can_be_replied, can_be_replied_in_another_chat,
                                                can_get_link, is_forward, is_outgoing, std::move(promise));
}

bool get_message_content_to_do_list_others_can_append(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::ToDoList:
      return static_cast<const MessageToDoList *>(content)->list.get_others_can_append();
    default:
      return false;
  }
}

bool get_message_content_to_do_list_can_append_items(const Td *td, const MessageContent *content, int32 item_count) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::ToDoList:
      return static_cast<const MessageToDoList *>(content)->list.get_can_append_items(td, item_count);
    default:
      return false;
  }
}

bool get_message_content_to_do_list_others_can_complete(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::ToDoList:
      return static_cast<const MessageToDoList *>(content)->list.get_others_can_complete();
    default:
      return false;
  }
}

const Photo *get_message_content_photo(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Photo:
      return &static_cast<const MessagePhoto *>(content)->photo;
    default:
      return nullptr;
  }
}

WebPageId get_message_content_web_page_id(const MessageContent *content) {
  if (content != nullptr && content->get_type() == MessageContentType::Text) {
    return static_cast<const MessageText *>(content)->web_page_id;
  }
  return WebPageId();
}

bool has_message_content_web_page(const MessageContent *content) {
  CHECK(content != nullptr);
  if (content->get_type() == MessageContentType::Text) {
    return static_cast<const MessageText *>(content)->web_page_id.is_valid();
  }
  return false;
}

void remove_message_content_web_page(MessageContent *content) {
  CHECK(content != nullptr);
  CHECK(content->get_type() == MessageContentType::Text);
  auto message_text = static_cast<MessageText *>(content);
  message_text->web_page_id = WebPageId();
  message_text->force_small_media = false;
  message_text->force_large_media = false;
  message_text->skip_web_page_confirmation = false;
  message_text->web_page_url = string();
}

bool can_message_content_have_media_timestamp(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Audio:
    case MessageContentType::Story:
    case MessageContentType::Video:
    case MessageContentType::VideoNote:
    case MessageContentType::VoiceNote:
      return true;
    case MessageContentType::Invoice: {
      const auto *m = static_cast<const MessageInvoice *>(content);
      return m->input_invoice.has_media_timestamp();
    }
    default:
      return has_message_content_web_page(content);
  }
}

static void merge_location_access_hash(const Location &first, const Location &second) {
  if (second.get_access_hash() != 0) {
    first.set_access_hash(second.get_access_hash());
  } else {
    second.set_access_hash(first.get_access_hash());
  }
}

static bool need_message_text_changed_warning(const MessageText *old_content, const MessageText *new_content) {
  const int32 MAX_CUSTOM_ENTITY_COUNT = 100;  // server-side limit
  if (old_content->text.entities.size() > MAX_CUSTOM_ENTITY_COUNT) {
    return false;
  }
  if (new_content->text.text == "Unsupported characters" ||
      new_content->text.text == "This channel is blocked because it was used to spread pornographic content." ||
      begins_with(new_content->text.text,
                  "This group has been temporarily suspended to give its moderators time to clean up after users who "
                  "posted illegal pornographic content.")) {
    // message contained unsupported characters or is restricted, text is replaced
    return false;
  }
  if (/* old_message->message_id.is_yet_unsent() && */ !old_content->text.entities.empty() &&
      old_content->text.entities[0].offset == 0 &&
      (new_content->text.entities.empty() || new_content->text.entities[0] != old_content->text.entities[0]) &&
      old_content->text.text != new_content->text.text && ends_with(old_content->text.text, new_content->text.text)) {
    // server has deleted first entity and left-trimmed the message
    return false;
  }
  return true;
}

static bool need_message_entities_changed_warning(const vector<MessageEntity> &old_entities,
                                                  const vector<MessageEntity> &new_entities) {
  size_t old_pos = 0;
  size_t new_pos = 0;
  // compare entities, skipping some known to be different
  while (old_pos < old_entities.size() || new_pos < new_entities.size()) {
    // TODO remove after find_phone_numbers is implemented
    while (new_pos < new_entities.size() && new_entities[new_pos].type == MessageEntity::Type::PhoneNumber) {
      new_pos++;
    }

    if (old_pos < old_entities.size() && new_pos < new_entities.size() &&
        old_entities[old_pos] == new_entities[new_pos]) {
      old_pos++;
      new_pos++;
      continue;
    }
    if (old_pos < old_entities.size() && new_pos < new_entities.size() &&
        (old_entities[old_pos].type == MessageEntity::Type::Pre ||
         old_entities[old_pos].type == MessageEntity::Type::PreCode) &&
        new_entities[new_pos].type == MessageEntity::Type::PreCode && old_entities[old_pos].argument.empty() &&
        old_entities[old_pos].offset == new_entities[new_pos].offset &&
        old_entities[old_pos].length == new_entities[new_pos].length) {
      // server can add recognized language code
      old_pos++;
      new_pos++;
      continue;
    }

    if (old_pos < old_entities.size() && (old_entities[old_pos].type == MessageEntity::Type::MentionName ||
                                          old_entities[old_pos].type == MessageEntity::Type::CustomEmoji)) {
      // server can delete some MentionName and CustomEmoji entities
      old_pos++;
      continue;
    }

    if (old_pos < old_entities.size() || new_pos < new_entities.size()) {
      return true;
    }
  }

  return false;
}

static void merge_message_contents(Td *td, const MessageContent *old_content, MessageContent *new_content,
                                   bool need_message_changed_warning, DialogId dialog_id, bool need_merge_files,
                                   bool &is_content_changed, bool &need_update) {
  CHECK(old_content != nullptr);
  CHECK(new_content != nullptr);
  MessageContentType content_type = new_content->get_type();
  CHECK(old_content->get_type() == content_type);

  switch (content_type) {
    case MessageContentType::Text: {
      const auto *old_ = static_cast<const MessageText *>(old_content);
      const auto *new_ = static_cast<const MessageText *>(new_content);
      auto get_content_object = [td, dialog_id](const MessageContent *content) {
        return to_string(get_message_content_object(content, td, dialog_id, MessageId(), dialog_id, true, false, false,
                                                    DialogId(), -1, -1, false, false, std::numeric_limits<int32>::max(),
                                                    false, false, "merge_message_contents"));
      };
      if (old_->text.text != new_->text.text) {
        if (need_message_changed_warning && need_message_text_changed_warning(old_, new_)) {
          LOG(ERROR) << "Message text has changed for a message in " << dialog_id << " from "
                     << get_content_object(old_content) << " to " << get_content_object(new_content);
        }
      }
      if (old_->text.entities != new_->text.entities) {
        if (need_message_changed_warning && need_message_text_changed_warning(old_, new_) &&
            need_message_entities_changed_warning(old_->text.entities, new_->text.entities) &&
            td->option_manager_->get_option_integer("session_count") <= 1) {
          LOG(WARNING) << "Entities have changed for a message in " << dialog_id << " from "
                       << get_content_object(old_content) << " to " << get_content_object(new_content);
        }
      }
      break;
    }
    case MessageContentType::Animation: {
      const auto *old_ = static_cast<const MessageAnimation *>(old_content);
      const auto *new_ = static_cast<const MessageAnimation *>(new_content);
      if (old_->file_id != new_->file_id && need_merge_files) {
        td->animations_manager_->merge_animations(new_->file_id, old_->file_id);
      }
      break;
    }
    case MessageContentType::Audio: {
      const auto *old_ = static_cast<const MessageAudio *>(old_content);
      const auto *new_ = static_cast<const MessageAudio *>(new_content);
      if (old_->file_id != new_->file_id && need_merge_files) {
        td->audios_manager_->merge_audios(new_->file_id, old_->file_id);
      }
      break;
    }
    case MessageContentType::Document: {
      const auto *old_ = static_cast<const MessageDocument *>(old_content);
      const auto *new_ = static_cast<const MessageDocument *>(new_content);
      if (old_->file_id != new_->file_id && need_merge_files) {
        td->documents_manager_->merge_documents(new_->file_id, old_->file_id);
      }
      break;
    }
    case MessageContentType::Invoice: {
      const auto *old_ = static_cast<const MessageInvoice *>(old_content);
      auto *new_ = static_cast<MessageInvoice *>(new_content);
      new_->input_invoice.update_from(old_->input_invoice);
      break;
    }
    case MessageContentType::LiveLocation: {
      const auto *old_ = static_cast<const MessageLiveLocation *>(old_content);
      const auto *new_ = static_cast<const MessageLiveLocation *>(new_content);
      if (old_->location.get_access_hash() != new_->location.get_access_hash()) {
        merge_location_access_hash(old_->location, new_->location);
      }
      break;
    }
    case MessageContentType::Location: {
      const auto *old_ = static_cast<const MessageLocation *>(old_content);
      const auto *new_ = static_cast<const MessageLocation *>(new_content);
      if (old_->location.get_access_hash() != new_->location.get_access_hash()) {
        merge_location_access_hash(old_->location, new_->location);
      }
      break;
    }
    case MessageContentType::PaidMedia: {
      const auto *old_ = static_cast<const MessagePaidMedia *>(old_content);
      auto *new_ = static_cast<MessagePaidMedia *>(new_content);
      if (old_->media.size() != new_->media.size()) {
        LOG(ERROR) << "Had " << old_->media.size() << " paid media, but now have " << new_->media.size();
      } else {
        for (size_t i = 0; i < old_->media.size(); i++) {
          old_->media[i].merge_files(td, new_->media[i], dialog_id, need_merge_files, is_content_changed, need_update);
        }
      }
      break;
    }
    case MessageContentType::Photo: {
      const auto *old_ = static_cast<const MessagePhoto *>(old_content);
      auto *new_ = static_cast<MessagePhoto *>(new_content);
      merge_photos(td, &old_->photo, &new_->photo, dialog_id, need_merge_files, is_content_changed, need_update);
      break;
    }
    case MessageContentType::Poll: {
      const auto *old_ = static_cast<const MessagePoll *>(old_content);
      auto *new_ = static_cast<MessagePoll *>(new_content);
      const auto old_contents =
          td->poll_manager_->get_individual_message_content_refs(old_->poll_id, old_->attached_media.get());
      auto new_contents =
          td->poll_manager_->get_individual_message_content_refs(new_->poll_id, new_->attached_media.get());
      if (old_contents.size() != new_contents.size()) {
        LOG(ERROR) << "Had " << old_contents.size() << " poll media, but now have " << new_contents.size();
      } else {
        for (size_t i = 0; i < old_contents.size(); i++) {
          if (old_contents[i] == nullptr) {
            if (new_contents[i] != nullptr) {
              LOG(ERROR) << "Have " << new_contents[i]->get_type() << " as new content";
            }
            continue;
          }
          if (new_contents[i] == nullptr) {
            LOG(ERROR) << "Have " << old_contents[i]->get_type() << " as old content";
            continue;
          }
          if (old_contents[i]->get_type() != new_contents[i]->get_type()) {
            LOG(INFO) << "Have " << old_contents[i]->get_type() << " as old content, but "
                      << new_contents[i]->get_type() << " as new content";
            continue;
          }
          merge_message_contents(td, old_contents[i], new_contents[i], need_message_changed_warning, dialog_id,
                                 need_merge_files, is_content_changed, need_update);
        }
      }
      break;
    }
    case MessageContentType::RichText: {
      // can't merge media, because each media might have been used multiple times or aren't used at all
      /*
      const auto *old_ = static_cast<const MessageRichText *>(old_content);
      auto *new_ = static_cast<MessageRichText *>(new_content);
      const auto old_contents = old_->rich_message.get_individual_message_content_refs();
      auto new_contents = new_->rich_message.get_individual_message_content_refs();
      if (!new_->rich_message.is_full() || !old_->rich_message.is_full()) {
        break;
      }
      if (old_contents.size() == new_contents.size()) {
        for (size_t i = 0; i < old_contents.size(); i++) {
          if (old_contents[i]->get_type() != new_contents[i]->get_type()) {
            LOG(INFO) << "Have " << old_contents[i]->get_type() << " as old content, but "
                      << new_contents[i]->get_type() << " as new content";
            continue;
          }
          merge_message_contents(td, old_contents[i], new_contents[i], need_message_changed_warning, dialog_id,
                                 need_merge_files, is_content_changed, need_update);
        }
      }
      */
      break;
    }
    case MessageContentType::Sticker: {
      const auto *old_ = static_cast<const MessageSticker *>(old_content);
      const auto *new_ = static_cast<const MessageSticker *>(new_content);
      if (old_->file_id != new_->file_id && need_merge_files) {
        td->stickers_manager_->merge_stickers(new_->file_id, old_->file_id);
      }
      break;
    }
    case MessageContentType::Venue: {
      const auto *old_ = static_cast<const MessageVenue *>(old_content);
      const auto *new_ = static_cast<const MessageVenue *>(new_content);
      if (old_->venue.location().get_access_hash() != new_->venue.location().get_access_hash()) {
        merge_location_access_hash(old_->venue.location(), new_->venue.location());
      }
      break;
    }
    case MessageContentType::Video: {
      const auto *old_ = static_cast<const MessageVideo *>(old_content);
      const auto *new_ = static_cast<const MessageVideo *>(new_content);
      if (old_->file_id != new_->file_id && need_merge_files) {
        td->videos_manager_->merge_videos(new_->file_id, old_->file_id);
      }
      break;
    }
    case MessageContentType::VideoNote: {
      const auto *old_ = static_cast<const MessageVideoNote *>(old_content);
      auto *new_ = static_cast<MessageVideoNote *>(new_content);
      if (old_->file_id != new_->file_id && need_merge_files) {
        td->video_notes_manager_->merge_video_notes(new_->file_id, old_->file_id);
      }
      if (old_->is_viewed) {
        new_->is_viewed = true;
      }
      break;
    }
    case MessageContentType::VoiceNote: {
      const auto *old_ = static_cast<const MessageVoiceNote *>(old_content);
      auto *new_ = static_cast<MessageVoiceNote *>(new_content);
      if (old_->file_id != new_->file_id && need_merge_files) {
        td->voice_notes_manager_->merge_voice_notes(new_->file_id, old_->file_id);
      }
      if (old_->is_listened) {
        new_->is_listened = true;
      }
      break;
    }
    case MessageContentType::Contact:
    case MessageContentType::Game:
    case MessageContentType::ChatCreate:
    case MessageContentType::ChatChangeTitle:
    case MessageContentType::ChatChangePhoto:
    case MessageContentType::ChatDeletePhoto:
    case MessageContentType::ChatDeleteHistory:
    case MessageContentType::ChatAddUsers:
    case MessageContentType::ChatJoinedByLink:
    case MessageContentType::ChatDeleteUser:
    case MessageContentType::ChatMigrateTo:
    case MessageContentType::ChannelCreate:
    case MessageContentType::ChannelMigrateFrom:
    case MessageContentType::PinMessage:
    case MessageContentType::GameScore:
    case MessageContentType::ScreenshotTaken:
    case MessageContentType::ChatSetTtl:
    case MessageContentType::Unsupported:
    case MessageContentType::Call:
    case MessageContentType::PaymentSuccessful:
    case MessageContentType::ContactRegistered:
    case MessageContentType::ExpiredPhoto:
    case MessageContentType::ExpiredVideo:
    case MessageContentType::CustomServiceAction:
    case MessageContentType::WebsiteConnected:
    case MessageContentType::PassportDataSent:
    case MessageContentType::PassportDataReceived:
    case MessageContentType::Dice:
    case MessageContentType::ProximityAlertTriggered:
    case MessageContentType::GroupCall:
    case MessageContentType::InviteToGroupCall:
    case MessageContentType::ChatSetTheme:
    case MessageContentType::WebViewDataSent:
    case MessageContentType::WebViewDataReceived:
    case MessageContentType::GiftPremium:
    case MessageContentType::TopicCreate:
    case MessageContentType::TopicEdit:
    case MessageContentType::SuggestProfilePhoto:
    case MessageContentType::WriteAccessAllowed:
    case MessageContentType::RequestedDialog:
    case MessageContentType::WebViewWriteAccessAllowed:
    case MessageContentType::SetBackground:
    case MessageContentType::Story:
    case MessageContentType::WriteAccessAllowedByRequest:
    case MessageContentType::GiftCode:
    case MessageContentType::Giveaway:
    case MessageContentType::GiveawayLaunch:
    case MessageContentType::GiveawayResults:
    case MessageContentType::GiveawayWinners:
    case MessageContentType::ExpiredVideoNote:
    case MessageContentType::ExpiredVoiceNote:
    case MessageContentType::BoostApply:
    case MessageContentType::DialogShared:
    case MessageContentType::PaymentRefunded:
    case MessageContentType::GiftStars:
    case MessageContentType::PrizeStars:
    case MessageContentType::StarGift:
    case MessageContentType::StarGiftUnique:
    case MessageContentType::PaidMessagesRefunded:
    case MessageContentType::PaidMessagesPrice:
    case MessageContentType::ConferenceCall:
    case MessageContentType::ToDoList:
    case MessageContentType::TodoCompletions:
    case MessageContentType::TodoAppendTasks:
    case MessageContentType::GiftTon:
    case MessageContentType::SuggestedPostSuccess:
    case MessageContentType::SuggestedPostRefund:
    case MessageContentType::SuggestedPostApproval:
    case MessageContentType::SuggestBirthday:
    case MessageContentType::StarGiftPurchaseOffer:
    case MessageContentType::StarGiftPurchaseOfferDeclined:
    case MessageContentType::NewCreatorPending:
    case MessageContentType::ChangeCreator:
    case MessageContentType::NoForwardsToggle:
    case MessageContentType::NoForwardsRequest:
    case MessageContentType::ManagedBotCreated:
    case MessageContentType::PollAppendAnswer:
    case MessageContentType::PollDeleteAnswer:
    case MessageContentType::ChangeCommunity:
    case MessageContentType::ChatJoinedViaCommunity:
    case MessageContentType::GramTransfer:
    case MessageContentType::WalletTonConnectRequest:
    case MessageContentType::UnpaidMessagesAllowedByLink:
    case MessageContentType::Widget:
    case MessageContentType::StarGiftOnchainOffer:
    case MessageContentType::BotInvite:
      break;
    default:
      UNREACHABLE();
      break;
  }
}

bool merge_message_content_file_id(Td *td, MessageContent *message_content, FileId new_file_id) {
  CHECK(message_content != nullptr);
  if (!new_file_id.is_valid()) {
    return false;
  }

  // secret chats only
  LOG(INFO) << "Merge message content of a message with file " << new_file_id;
  MessageContentType content_type = message_content->get_type();
  switch (content_type) {
    case MessageContentType::Animation: {
      auto content = static_cast<MessageAnimation *>(message_content);
      if (new_file_id != content->file_id) {
        td->animations_manager_->merge_animations(new_file_id, content->file_id);
        content->file_id = new_file_id;
        return true;
      }
      break;
    }
    case MessageContentType::Audio: {
      auto content = static_cast<MessageAudio *>(message_content);
      if (new_file_id != content->file_id) {
        td->audios_manager_->merge_audios(new_file_id, content->file_id);
        content->file_id = new_file_id;
        return true;
      }
      break;
    }
    case MessageContentType::Document: {
      auto content = static_cast<MessageDocument *>(message_content);
      if (new_file_id != content->file_id) {
        td->documents_manager_->merge_documents(new_file_id, content->file_id);
        content->file_id = new_file_id;
        return true;
      }
      break;
    }
    case MessageContentType::Photo: {
      auto content = static_cast<MessagePhoto *>(message_content);
      Photo *photo = &content->photo;
      if (!photo->photos.empty() && photo->photos.back().type == 'i') {
        FileId &old_file_id = photo->photos.back().file_id;
        if (old_file_id != new_file_id) {
          LOG_STATUS(td->file_manager_->merge(new_file_id, old_file_id));
          old_file_id = new_file_id;
          return true;
        }
      }
      break;
    }
    case MessageContentType::Sticker: {
      auto content = static_cast<MessageSticker *>(message_content);
      if (new_file_id != content->file_id) {
        td->stickers_manager_->merge_stickers(new_file_id, content->file_id);
        content->file_id = new_file_id;
        return true;
      }
      break;
    }
    case MessageContentType::Video: {
      auto content = static_cast<MessageVideo *>(message_content);
      if (new_file_id != content->file_id) {
        td->videos_manager_->merge_videos(new_file_id, content->file_id);
        content->file_id = new_file_id;
        return true;
      }
      break;
    }
    case MessageContentType::VideoNote: {
      auto content = static_cast<MessageVideoNote *>(message_content);
      if (new_file_id != content->file_id) {
        td->video_notes_manager_->merge_video_notes(new_file_id, content->file_id);
        content->file_id = new_file_id;
        return true;
      }
      break;
    }
    case MessageContentType::VoiceNote: {
      auto content = static_cast<MessageVoiceNote *>(message_content);
      if (new_file_id != content->file_id) {
        td->voice_notes_manager_->merge_voice_notes(new_file_id, content->file_id);
        content->file_id = new_file_id;
        return true;
      }
      break;
    }
    case MessageContentType::Contact:
    case MessageContentType::Game:
    case MessageContentType::Invoice:
    case MessageContentType::LiveLocation:
    case MessageContentType::Location:
    case MessageContentType::PaidMedia:
    case MessageContentType::Story:
    case MessageContentType::Text:
    case MessageContentType::Venue:
    case MessageContentType::ChatCreate:
    case MessageContentType::ChatChangeTitle:
    case MessageContentType::ChatChangePhoto:
    case MessageContentType::ChatDeletePhoto:
    case MessageContentType::ChatDeleteHistory:
    case MessageContentType::ChatAddUsers:
    case MessageContentType::ChatJoinedByLink:
    case MessageContentType::ChatDeleteUser:
    case MessageContentType::ChatMigrateTo:
    case MessageContentType::ChannelCreate:
    case MessageContentType::ChannelMigrateFrom:
    case MessageContentType::PinMessage:
    case MessageContentType::GameScore:
    case MessageContentType::ScreenshotTaken:
    case MessageContentType::ChatSetTtl:
    case MessageContentType::Unsupported:
    case MessageContentType::Call:
    case MessageContentType::PaymentSuccessful:
    case MessageContentType::ContactRegistered:
    case MessageContentType::ExpiredPhoto:
    case MessageContentType::ExpiredVideo:
    case MessageContentType::CustomServiceAction:
    case MessageContentType::WebsiteConnected:
    case MessageContentType::PassportDataSent:
    case MessageContentType::PassportDataReceived:
    case MessageContentType::Poll:
    case MessageContentType::Dice:
    case MessageContentType::ProximityAlertTriggered:
    case MessageContentType::GroupCall:
    case MessageContentType::InviteToGroupCall:
    case MessageContentType::ChatSetTheme:
    case MessageContentType::WebViewDataSent:
    case MessageContentType::WebViewDataReceived:
    case MessageContentType::GiftPremium:
    case MessageContentType::TopicCreate:
    case MessageContentType::TopicEdit:
    case MessageContentType::SuggestProfilePhoto:
    case MessageContentType::WriteAccessAllowed:
    case MessageContentType::RequestedDialog:
    case MessageContentType::WebViewWriteAccessAllowed:
    case MessageContentType::SetBackground:
    case MessageContentType::WriteAccessAllowedByRequest:
    case MessageContentType::GiftCode:
    case MessageContentType::Giveaway:
    case MessageContentType::GiveawayLaunch:
    case MessageContentType::GiveawayResults:
    case MessageContentType::GiveawayWinners:
    case MessageContentType::ExpiredVideoNote:
    case MessageContentType::ExpiredVoiceNote:
    case MessageContentType::BoostApply:
    case MessageContentType::DialogShared:
    case MessageContentType::PaymentRefunded:
    case MessageContentType::GiftStars:
    case MessageContentType::PrizeStars:
    case MessageContentType::StarGift:
    case MessageContentType::StarGiftUnique:
    case MessageContentType::PaidMessagesRefunded:
    case MessageContentType::PaidMessagesPrice:
    case MessageContentType::ConferenceCall:
    case MessageContentType::ToDoList:
    case MessageContentType::TodoCompletions:
    case MessageContentType::TodoAppendTasks:
    case MessageContentType::GiftTon:
    case MessageContentType::SuggestedPostSuccess:
    case MessageContentType::SuggestedPostRefund:
    case MessageContentType::SuggestedPostApproval:
    case MessageContentType::SuggestBirthday:
    case MessageContentType::StarGiftPurchaseOffer:
    case MessageContentType::StarGiftPurchaseOfferDeclined:
    case MessageContentType::NewCreatorPending:
    case MessageContentType::ChangeCreator:
    case MessageContentType::NoForwardsToggle:
    case MessageContentType::NoForwardsRequest:
    case MessageContentType::ManagedBotCreated:
    case MessageContentType::PollAppendAnswer:
    case MessageContentType::PollDeleteAnswer:
    case MessageContentType::RichText:
    case MessageContentType::ChangeCommunity:
    case MessageContentType::ChatJoinedViaCommunity:
    case MessageContentType::GramTransfer:
    case MessageContentType::WalletTonConnectRequest:
    case MessageContentType::UnpaidMessagesAllowedByLink:
    case MessageContentType::Widget:
    case MessageContentType::StarGiftOnchainOffer:
    case MessageContentType::BotInvite:
      LOG(ERROR) << "Receive new file " << new_file_id << " in a sent message of the type " << content_type;
      break;
    default:
      UNREACHABLE();
      break;
  }
  return false;
}

bool are_message_contents_same(Td *td, const MessageContent *lhs_content, const MessageContent *rhs_content) {
  bool is_content_changed = false;
  bool need_update = false;
  compare_message_contents(td, lhs_content, rhs_content, is_content_changed, need_update);
  return !is_content_changed && !need_update;
}

void compare_message_contents(Td *td, const MessageContent *old_content, const MessageContent *new_content,
                              bool &is_content_changed, bool &need_update) {
  if (old_content == nullptr) {
    if (new_content != nullptr) {
      need_update = true;
    }
    return;
  }
  MessageContentType content_type = old_content->get_type();
  if (new_content == nullptr || new_content->get_type() != content_type) {
    need_update = true;
    return;
  }

  switch (content_type) {
    case MessageContentType::Text: {
      const auto *lhs = static_cast<const MessageText *>(old_content);
      const auto *rhs = static_cast<const MessageText *>(new_content);
      if (lhs->text.text != rhs->text.text || lhs->text.entities != rhs->text.entities ||
          lhs->web_page_url != rhs->web_page_url || lhs->force_small_media != rhs->force_small_media ||
          lhs->force_large_media != rhs->force_large_media) {
        need_update = true;
      } else if (lhs->web_page_id != rhs->web_page_id ||
                 lhs->skip_web_page_confirmation != rhs->skip_web_page_confirmation) {
        is_content_changed = true;
        if (td == nullptr || td->web_pages_manager_->have_web_page(lhs->web_page_id) ||
            td->web_pages_manager_->have_web_page(rhs->web_page_id)) {
          need_update = true;
        }
      }
      break;
    }
    case MessageContentType::Animation: {
      const auto *lhs = static_cast<const MessageAnimation *>(old_content);
      const auto *rhs = static_cast<const MessageAnimation *>(new_content);
      if (lhs->file_id != rhs->file_id || lhs->caption != rhs->caption || lhs->has_spoiler != rhs->has_spoiler) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::Audio: {
      const auto *lhs = static_cast<const MessageAudio *>(old_content);
      const auto *rhs = static_cast<const MessageAudio *>(new_content);
      if (lhs->file_id != rhs->file_id || lhs->caption != rhs->caption) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::Contact: {
      const auto *lhs = static_cast<const MessageContact *>(old_content);
      const auto *rhs = static_cast<const MessageContact *>(new_content);
      if (lhs->contact != rhs->contact) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::Document: {
      const auto *lhs = static_cast<const MessageDocument *>(old_content);
      const auto *rhs = static_cast<const MessageDocument *>(new_content);
      if (lhs->file_id != rhs->file_id || lhs->caption != rhs->caption) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::Game: {
      const auto *lhs = static_cast<const MessageGame *>(old_content);
      const auto *rhs = static_cast<const MessageGame *>(new_content);
      if (lhs->game != rhs->game) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::Invoice: {
      const auto *lhs = static_cast<const MessageInvoice *>(old_content);
      const auto *rhs = static_cast<const MessageInvoice *>(new_content);
      if (lhs->input_invoice != rhs->input_invoice) {
        need_update = true;
      } else if (lhs->input_invoice.is_equal_but_different(rhs->input_invoice)) {
        is_content_changed = true;
      }
      break;
    }
    case MessageContentType::LiveLocation: {
      const auto *lhs = static_cast<const MessageLiveLocation *>(old_content);
      const auto *rhs = static_cast<const MessageLiveLocation *>(new_content);
      if (lhs->location != rhs->location || lhs->period != rhs->period || lhs->heading != rhs->heading ||
          lhs->proximity_alert_radius != rhs->proximity_alert_radius) {
        need_update = true;
      } else if (lhs->location.get_access_hash() != rhs->location.get_access_hash()) {
        is_content_changed = true;
      }
      break;
    }
    case MessageContentType::Location: {
      const auto *lhs = static_cast<const MessageLocation *>(old_content);
      const auto *rhs = static_cast<const MessageLocation *>(new_content);
      if (lhs->location != rhs->location) {
        need_update = true;
      } else if (lhs->location.get_access_hash() != rhs->location.get_access_hash()) {
        is_content_changed = true;
      }
      break;
    }
    case MessageContentType::Photo: {
      const auto *lhs = static_cast<const MessagePhoto *>(old_content);
      const auto *rhs = static_cast<const MessagePhoto *>(new_content);
      if (lhs->video_file_id != rhs->video_file_id || lhs->caption != rhs->caption ||
          lhs->has_spoiler != rhs->has_spoiler) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::Sticker: {
      const auto *lhs = static_cast<const MessageSticker *>(old_content);
      const auto *rhs = static_cast<const MessageSticker *>(new_content);
      if (lhs->file_id != rhs->file_id || lhs->is_premium != rhs->is_premium) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::Venue: {
      const auto *lhs = static_cast<const MessageVenue *>(old_content);
      const auto *rhs = static_cast<const MessageVenue *>(new_content);
      if (lhs->venue != rhs->venue) {
        need_update = true;
      } else if (lhs->venue.location().get_access_hash() != rhs->venue.location().get_access_hash()) {
        is_content_changed = true;
      }
      break;
    }
    case MessageContentType::Video: {
      const auto *lhs = static_cast<const MessageVideo *>(old_content);
      const auto *rhs = static_cast<const MessageVideo *>(new_content);
      if (lhs->file_id != rhs->file_id || lhs->alternative_file_ids != rhs->alternative_file_ids ||
          lhs->hls_file_ids != rhs->hls_file_ids || lhs->storyboard_file_ids != rhs->storyboard_file_ids ||
          lhs->storyboard_map_file_ids != rhs->storyboard_map_file_ids || lhs->cover != rhs->cover ||
          lhs->start_timestamp != rhs->start_timestamp || lhs->caption != rhs->caption ||
          lhs->has_spoiler != rhs->has_spoiler) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::VideoNote: {
      const auto *lhs = static_cast<const MessageVideoNote *>(old_content);
      const auto *rhs = static_cast<const MessageVideoNote *>(new_content);
      if (lhs->file_id != rhs->file_id || lhs->is_viewed != rhs->is_viewed) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::VoiceNote: {
      const auto *lhs = static_cast<const MessageVoiceNote *>(old_content);
      const auto *rhs = static_cast<const MessageVoiceNote *>(new_content);
      if (lhs->file_id != rhs->file_id || lhs->caption != rhs->caption || lhs->is_listened != rhs->is_listened) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ChatCreate: {
      const auto *lhs = static_cast<const MessageChatCreate *>(old_content);
      const auto *rhs = static_cast<const MessageChatCreate *>(new_content);
      if (lhs->title != rhs->title || lhs->participant_user_ids != rhs->participant_user_ids) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ChatChangeTitle: {
      const auto *lhs = static_cast<const MessageChatChangeTitle *>(old_content);
      const auto *rhs = static_cast<const MessageChatChangeTitle *>(new_content);
      if (lhs->title != rhs->title) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ChatChangePhoto: {
      const auto *lhs = static_cast<const MessageChatChangePhoto *>(old_content);
      const auto *rhs = static_cast<const MessageChatChangePhoto *>(new_content);
      if (lhs->photo != rhs->photo) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ChatDeletePhoto:
      break;
    case MessageContentType::ChatDeleteHistory:
      break;
    case MessageContentType::ChatAddUsers: {
      const auto *lhs = static_cast<const MessageChatAddUsers *>(old_content);
      const auto *rhs = static_cast<const MessageChatAddUsers *>(new_content);
      if (lhs->user_ids != rhs->user_ids) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ChatJoinedByLink: {
      auto lhs = static_cast<const MessageChatJoinedByLink *>(old_content);
      auto rhs = static_cast<const MessageChatJoinedByLink *>(new_content);
      if (lhs->is_approved != rhs->is_approved) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ChatDeleteUser: {
      const auto *lhs = static_cast<const MessageChatDeleteUser *>(old_content);
      const auto *rhs = static_cast<const MessageChatDeleteUser *>(new_content);
      if (lhs->user_id != rhs->user_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ChatMigrateTo: {
      const auto *lhs = static_cast<const MessageChatMigrateTo *>(old_content);
      const auto *rhs = static_cast<const MessageChatMigrateTo *>(new_content);
      if (lhs->migrated_to_channel_id != rhs->migrated_to_channel_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ChannelCreate: {
      const auto *lhs = static_cast<const MessageChannelCreate *>(old_content);
      const auto *rhs = static_cast<const MessageChannelCreate *>(new_content);
      if (lhs->title != rhs->title) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ChannelMigrateFrom: {
      const auto *lhs = static_cast<const MessageChannelMigrateFrom *>(old_content);
      const auto *rhs = static_cast<const MessageChannelMigrateFrom *>(new_content);
      if (lhs->title != rhs->title || lhs->migrated_from_chat_id != rhs->migrated_from_chat_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::PinMessage: {
      const auto *lhs = static_cast<const MessagePinMessage *>(old_content);
      const auto *rhs = static_cast<const MessagePinMessage *>(new_content);
      if (lhs->message_id != rhs->message_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::GameScore: {
      const auto *lhs = static_cast<const MessageGameScore *>(old_content);
      const auto *rhs = static_cast<const MessageGameScore *>(new_content);
      if (lhs->game_message_id != rhs->game_message_id || lhs->game_id != rhs->game_id || lhs->score != rhs->score) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ScreenshotTaken:
      break;
    case MessageContentType::ChatSetTtl: {
      const auto *lhs = static_cast<const MessageChatSetTtl *>(old_content);
      const auto *rhs = static_cast<const MessageChatSetTtl *>(new_content);
      if (lhs->ttl != rhs->ttl || lhs->from_user_id != rhs->from_user_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::Unsupported: {
      const auto *lhs = static_cast<const MessageUnsupported *>(old_content);
      const auto *rhs = static_cast<const MessageUnsupported *>(new_content);
      if (lhs->version != rhs->version) {
        is_content_changed = true;
      }
      break;
    }
    case MessageContentType::Call: {
      const auto *lhs = static_cast<const MessageCall *>(old_content);
      const auto *rhs = static_cast<const MessageCall *>(new_content);
      if (lhs->duration != rhs->duration || lhs->discard_reason != rhs->discard_reason ||
          lhs->is_video != rhs->is_video || lhs->call_id != rhs->call_id ||
          lhs->call_access_hash != rhs->call_access_hash) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::PaymentSuccessful: {
      const auto *lhs = static_cast<const MessagePaymentSuccessful *>(old_content);
      const auto *rhs = static_cast<const MessagePaymentSuccessful *>(new_content);
      if (lhs->invoice_dialog_id != rhs->invoice_dialog_id || lhs->invoice_message_id != rhs->invoice_message_id ||
          lhs->currency != rhs->currency || lhs->total_amount != rhs->total_amount ||
          lhs->invoice_payload != rhs->invoice_payload || lhs->shipping_option_id != rhs->shipping_option_id ||
          lhs->telegram_payment_charge_id != rhs->telegram_payment_charge_id ||
          lhs->provider_payment_charge_id != rhs->provider_payment_charge_id ||
          ((lhs->order_info != nullptr || rhs->order_info != nullptr) &&
           (lhs->order_info == nullptr || rhs->order_info == nullptr || *lhs->order_info != *rhs->order_info)) ||
          lhs->is_recurring != rhs->is_recurring || lhs->is_first_recurring != rhs->is_first_recurring ||
          lhs->subscription_until_date != rhs->subscription_until_date) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ContactRegistered:
      break;
    case MessageContentType::ExpiredPhoto:
      break;
    case MessageContentType::ExpiredVideo:
      break;
    case MessageContentType::CustomServiceAction: {
      const auto *lhs = static_cast<const MessageCustomServiceAction *>(old_content);
      const auto *rhs = static_cast<const MessageCustomServiceAction *>(new_content);
      if (lhs->message != rhs->message) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::WebsiteConnected: {
      const auto *lhs = static_cast<const MessageWebsiteConnected *>(old_content);
      const auto *rhs = static_cast<const MessageWebsiteConnected *>(new_content);
      if (lhs->domain_name != rhs->domain_name) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::PassportDataSent: {
      const auto *lhs = static_cast<const MessagePassportDataSent *>(old_content);
      const auto *rhs = static_cast<const MessagePassportDataSent *>(new_content);
      if (lhs->types != rhs->types) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::PassportDataReceived: {
      const auto *lhs = static_cast<const MessagePassportDataReceived *>(old_content);
      const auto *rhs = static_cast<const MessagePassportDataReceived *>(new_content);
      if (lhs->values != rhs->values || lhs->credentials != rhs->credentials) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::Poll: {
      const auto *lhs = static_cast<const MessagePoll *>(old_content);
      const auto *rhs = static_cast<const MessagePoll *>(new_content);
      if (lhs->poll_id != rhs->poll_id || lhs->caption != rhs->caption) {
        need_update = true;
      }
      compare_message_contents(td, lhs->attached_media.get(), rhs->attached_media.get(), is_content_changed,
                               need_update);
      break;
    }
    case MessageContentType::Dice: {
      const auto *lhs = static_cast<const MessageDice *>(old_content);
      const auto *rhs = static_cast<const MessageDice *>(new_content);
      if (lhs->emoji != rhs->emoji || lhs->dice_value != rhs->dice_value || lhs->is_stake != rhs->is_stake ||
          lhs->stake_ton_count != rhs->stake_ton_count || lhs->prize_ton_count != rhs->prize_ton_count) {
        need_update = true;
      } else if (lhs->seed != rhs->seed || lhs->state_hash != rhs->state_hash) {
        is_content_changed = true;
      }
      break;
    }
    case MessageContentType::ProximityAlertTriggered: {
      const auto *lhs = static_cast<const MessageProximityAlertTriggered *>(old_content);
      const auto *rhs = static_cast<const MessageProximityAlertTriggered *>(new_content);
      if (lhs->traveler_dialog_id != rhs->traveler_dialog_id || lhs->watcher_dialog_id != rhs->watcher_dialog_id ||
          lhs->distance != rhs->distance) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::GroupCall: {
      const auto *lhs = static_cast<const MessageGroupCall *>(old_content);
      const auto *rhs = static_cast<const MessageGroupCall *>(new_content);
      if (lhs->input_group_call_id != rhs->input_group_call_id || lhs->duration != rhs->duration ||
          lhs->schedule_date != rhs->schedule_date) {
        need_update = true;
      } else if (!lhs->input_group_call_id.is_identical(rhs->input_group_call_id)) {
        is_content_changed = true;
      }
      break;
    }
    case MessageContentType::InviteToGroupCall: {
      const auto *lhs = static_cast<const MessageInviteToGroupCall *>(old_content);
      const auto *rhs = static_cast<const MessageInviteToGroupCall *>(new_content);
      if (lhs->input_group_call_id != rhs->input_group_call_id || lhs->user_ids != rhs->user_ids) {
        need_update = true;
      } else if (!lhs->input_group_call_id.is_identical(rhs->input_group_call_id)) {
        is_content_changed = true;
      }
      break;
    }
    case MessageContentType::ChatSetTheme: {
      const auto *lhs = static_cast<const MessageChatSetTheme *>(old_content);
      const auto *rhs = static_cast<const MessageChatSetTheme *>(new_content);
      if (lhs->chat_theme != rhs->chat_theme) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::WebViewDataSent: {
      const auto *lhs = static_cast<const MessageWebViewDataSent *>(old_content);
      const auto *rhs = static_cast<const MessageWebViewDataSent *>(new_content);
      if (lhs->button_text != rhs->button_text) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::WebViewDataReceived: {
      const auto *lhs = static_cast<const MessageWebViewDataReceived *>(old_content);
      const auto *rhs = static_cast<const MessageWebViewDataReceived *>(new_content);
      if (lhs->button_text != rhs->button_text || lhs->data != rhs->data) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::GiftPremium: {
      const auto *lhs = static_cast<const MessageGiftPremium *>(old_content);
      const auto *rhs = static_cast<const MessageGiftPremium *>(new_content);
      if (lhs->text != rhs->text || lhs->currency != rhs->currency || lhs->amount != rhs->amount ||
          lhs->crypto_currency != rhs->crypto_currency || lhs->crypto_amount != rhs->crypto_amount ||
          lhs->days != rhs->days) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::TopicCreate: {
      const auto *lhs = static_cast<const MessageTopicCreate *>(old_content);
      const auto *rhs = static_cast<const MessageTopicCreate *>(new_content);
      if (lhs->title != rhs->title || lhs->icon != rhs->icon || lhs->title_missing != rhs->title_missing) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::TopicEdit: {
      const auto *lhs = static_cast<const MessageTopicEdit *>(old_content);
      const auto *rhs = static_cast<const MessageTopicEdit *>(new_content);
      if (lhs->edited_data != rhs->edited_data) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::SuggestProfilePhoto: {
      const auto *lhs = static_cast<const MessageSuggestProfilePhoto *>(old_content);
      const auto *rhs = static_cast<const MessageSuggestProfilePhoto *>(new_content);
      if (lhs->photo != rhs->photo) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::WriteAccessAllowed:
      break;
    case MessageContentType::RequestedDialog: {
      const auto *lhs = static_cast<const MessageRequestedDialog *>(old_content);
      const auto *rhs = static_cast<const MessageRequestedDialog *>(new_content);
      if (lhs->shared_dialog_ids != rhs->shared_dialog_ids || lhs->button_id != rhs->button_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::WebViewWriteAccessAllowed: {
      const auto *lhs = static_cast<const MessageWebViewWriteAccessAllowed *>(old_content);
      const auto *rhs = static_cast<const MessageWebViewWriteAccessAllowed *>(new_content);
      if (lhs->web_app != rhs->web_app) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::SetBackground: {
      const auto *lhs = static_cast<const MessageSetBackground *>(old_content);
      const auto *rhs = static_cast<const MessageSetBackground *>(new_content);
      if (lhs->old_message_id != rhs->old_message_id || lhs->background_info != rhs->background_info ||
          lhs->for_both != rhs->for_both) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::Story: {
      const auto *lhs = static_cast<const MessageStory *>(old_content);
      const auto *rhs = static_cast<const MessageStory *>(new_content);
      if (lhs->story_full_id != rhs->story_full_id || lhs->via_mention != rhs->via_mention) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::WriteAccessAllowedByRequest:
      break;
    case MessageContentType::GiftCode: {
      const auto *lhs = static_cast<const MessageGiftCode *>(old_content);
      const auto *rhs = static_cast<const MessageGiftCode *>(new_content);
      if (lhs->creator_dialog_id != rhs->creator_dialog_id || lhs->text != rhs->text || lhs->days != rhs->days ||
          lhs->currency != rhs->currency || lhs->amount != rhs->amount ||
          lhs->crypto_currency != rhs->crypto_currency || lhs->crypto_amount != rhs->crypto_amount ||
          lhs->via_giveaway != rhs->via_giveaway || lhs->is_unclaimed != rhs->is_unclaimed || lhs->code != rhs->code) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::Giveaway: {
      const auto *lhs = static_cast<const MessageGiveaway *>(old_content);
      const auto *rhs = static_cast<const MessageGiveaway *>(new_content);
      if (lhs->giveaway_parameters != rhs->giveaway_parameters || lhs->quantity != rhs->quantity ||
          lhs->months != rhs->months || lhs->star_count != rhs->star_count) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::GiveawayLaunch: {
      const auto *lhs = static_cast<const MessageGiveawayLaunch *>(old_content);
      const auto *rhs = static_cast<const MessageGiveawayLaunch *>(new_content);
      if (lhs->star_count != rhs->star_count) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::GiveawayResults: {
      const auto *lhs = static_cast<const MessageGiveawayResults *>(old_content);
      const auto *rhs = static_cast<const MessageGiveawayResults *>(new_content);
      if (lhs->giveaway_message_id != rhs->giveaway_message_id || lhs->winner_count != rhs->winner_count ||
          lhs->unclaimed_count != rhs->unclaimed_count || lhs->is_star_giveaway != rhs->is_star_giveaway) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::GiveawayWinners: {
      const auto *lhs = static_cast<const MessageGiveawayWinners *>(old_content);
      const auto *rhs = static_cast<const MessageGiveawayWinners *>(new_content);
      if (lhs->giveaway_message_id != rhs->giveaway_message_id || lhs->boosted_channel_id != rhs->boosted_channel_id ||
          lhs->additional_dialog_count != rhs->additional_dialog_count || lhs->month_count != rhs->month_count ||
          lhs->star_count != rhs->star_count || lhs->prize_description != rhs->prize_description ||
          lhs->winners_selection_date != rhs->winners_selection_date ||
          lhs->only_new_subscribers != rhs->only_new_subscribers || lhs->was_refunded != rhs->was_refunded ||
          lhs->winner_count != rhs->winner_count || lhs->unclaimed_count != rhs->unclaimed_count ||
          lhs->winner_user_ids != rhs->winner_user_ids) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ExpiredVideoNote:
      break;
    case MessageContentType::ExpiredVoiceNote:
      break;
    case MessageContentType::BoostApply: {
      const auto *lhs = static_cast<const MessageBoostApply *>(old_content);
      const auto *rhs = static_cast<const MessageBoostApply *>(new_content);
      if (lhs->boost_count != rhs->boost_count) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::DialogShared: {
      const auto *lhs = static_cast<const MessageDialogShared *>(old_content);
      const auto *rhs = static_cast<const MessageDialogShared *>(new_content);
      if (lhs->shared_dialogs != rhs->shared_dialogs || lhs->button_id != rhs->button_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::PaidMedia: {
      const auto *lhs = static_cast<const MessagePaidMedia *>(old_content);
      const auto *rhs = static_cast<const MessagePaidMedia *>(new_content);
      if (lhs->caption != rhs->caption || lhs->star_count != rhs->star_count ||
          lhs->media.size() != rhs->media.size()) {
        need_update = true;
      } else {
        for (size_t i = 0; i < lhs->media.size(); i++) {
          if (lhs->media[i] != rhs->media[i]) {
            need_update = true;
          } else if (lhs->media[i].is_equal_but_different(rhs->media[i])) {
            is_content_changed = true;
          }
        }
        if (lhs->payload != rhs->payload) {
          is_content_changed = true;
        }
      }
      break;
    }
    case MessageContentType::PaymentRefunded: {
      const auto *lhs = static_cast<const MessagePaymentRefunded *>(old_content);
      const auto *rhs = static_cast<const MessagePaymentRefunded *>(new_content);
      if (lhs->dialog_id != rhs->dialog_id || lhs->currency != rhs->currency ||
          lhs->total_amount != rhs->total_amount || lhs->invoice_payload != rhs->invoice_payload ||
          lhs->telegram_payment_charge_id != rhs->telegram_payment_charge_id ||
          lhs->provider_payment_charge_id != rhs->provider_payment_charge_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::GiftStars: {
      const auto *lhs = static_cast<const MessageGiftStars *>(old_content);
      const auto *rhs = static_cast<const MessageGiftStars *>(new_content);
      if (lhs->currency != rhs->currency || lhs->amount != rhs->amount ||
          lhs->crypto_currency != rhs->crypto_currency || lhs->crypto_amount != rhs->crypto_amount ||
          lhs->star_count != rhs->star_count || lhs->transaction_id != rhs->transaction_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::PrizeStars: {
      const auto *lhs = static_cast<const MessagePrizeStars *>(old_content);
      const auto *rhs = static_cast<const MessagePrizeStars *>(new_content);
      if (lhs->star_count != rhs->star_count || lhs->transaction_id != rhs->transaction_id ||
          lhs->boosted_dialog_id != rhs->boosted_dialog_id || lhs->giveaway_message_id != rhs->giveaway_message_id ||
          lhs->is_unclaimed != rhs->is_unclaimed) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::StarGift: {
      const auto *lhs = static_cast<const MessageStarGift *>(old_content);
      const auto *rhs = static_cast<const MessageStarGift *>(new_content);
      if (lhs->star_gift != rhs->star_gift || lhs->sender_dialog_id != rhs->sender_dialog_id ||
          lhs->receiver_dialog_id != rhs->receiver_dialog_id || lhs->owner_dialog_id != rhs->owner_dialog_id ||
          lhs->saved_id != rhs->saved_id || lhs->text != rhs->text ||
          lhs->convert_star_count != rhs->convert_star_count || lhs->upgrade_star_count != rhs->upgrade_star_count ||
          lhs->gift_message_id != rhs->gift_message_id || lhs->upgrade_message_id != rhs->upgrade_message_id ||
          lhs->prepaid_upgrade_hash != rhs->prepaid_upgrade_hash || lhs->gift_num != rhs->gift_num ||
          lhs->name_hidden != rhs->name_hidden || lhs->is_saved != rhs->is_saved ||
          lhs->can_upgrade != rhs->can_upgrade || lhs->was_converted != rhs->was_converted ||
          lhs->was_upgraded != rhs->was_upgraded || lhs->was_refunded != rhs->was_refunded ||
          lhs->is_prepaid_upgrade != rhs->is_prepaid_upgrade || lhs->is_upgrade_separate != rhs->is_upgrade_separate ||
          lhs->is_auction_acquired != rhs->is_auction_acquired) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::StarGiftUnique: {
      const auto *lhs = static_cast<const MessageStarGiftUnique *>(old_content);
      const auto *rhs = static_cast<const MessageStarGiftUnique *>(new_content);
      if (lhs->gift_message_id != rhs->gift_message_id || lhs->star_gift != rhs->star_gift ||
          lhs->sender_dialog_id != rhs->sender_dialog_id || lhs->owner_dialog_id != rhs->owner_dialog_id ||
          lhs->saved_id != rhs->saved_id || lhs->resale_price != rhs->resale_price ||
          lhs->onchain_gram_amount != rhs->onchain_gram_amount ||
          lhs->transfer_star_count != rhs->transfer_star_count ||
          lhs->drop_original_details_star_count != rhs->drop_original_details_star_count ||
          lhs->can_transfer_at != rhs->can_transfer_at || lhs->can_resell_at != rhs->can_resell_at ||
          lhs->can_export_at != rhs->can_export_at || lhs->can_craft_at != rhs->can_craft_at ||
          lhs->name_hidden != rhs->name_hidden || lhs->is_saved != rhs->is_saved ||
          lhs->is_upgrade != rhs->is_upgrade || lhs->is_prepaid_upgrade != rhs->is_prepaid_upgrade ||
          lhs->is_assigned != rhs->is_assigned || lhs->from_offer != rhs->from_offer ||
          lhs->from_craft != rhs->from_craft || lhs->can_transfer != rhs->can_transfer ||
          lhs->was_transferred != rhs->was_transferred || lhs->was_refunded != rhs->was_refunded ||
          lhs->text != rhs->text) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::PaidMessagesRefunded: {
      const auto *lhs = static_cast<const MessagePaidMessagesRefunded *>(old_content);
      const auto *rhs = static_cast<const MessagePaidMessagesRefunded *>(new_content);
      if (lhs->message_count != rhs->message_count || lhs->star_count != rhs->star_count) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::PaidMessagesPrice: {
      const auto *lhs = static_cast<const MessagePaidMessagesPrice *>(old_content);
      const auto *rhs = static_cast<const MessagePaidMessagesPrice *>(new_content);
      if (lhs->star_count != rhs->star_count || lhs->broadcast_messages_allowed != rhs->broadcast_messages_allowed) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ConferenceCall: {
      const auto *lhs = static_cast<const MessageConferenceCall *>(old_content);
      const auto *rhs = static_cast<const MessageConferenceCall *>(new_content);
      if (lhs->duration != rhs->duration || lhs->other_participant_dialog_ids != rhs->other_participant_dialog_ids ||
          lhs->is_active != rhs->is_active || lhs->is_video != rhs->is_video || lhs->was_missed != rhs->was_missed) {
        need_update = true;
      } else if (lhs->call_id != rhs->call_id) {
        is_content_changed = true;
      }
      break;
    }
    case MessageContentType::ToDoList: {
      const auto *lhs = static_cast<const MessageToDoList *>(old_content);
      const auto *rhs = static_cast<const MessageToDoList *>(new_content);
      if (lhs->list != rhs->list || lhs->completions != rhs->completions) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::TodoCompletions: {
      const auto *lhs = static_cast<const MessageTodoCompletions *>(old_content);
      const auto *rhs = static_cast<const MessageTodoCompletions *>(new_content);
      if (lhs->to_do_message_id != rhs->to_do_message_id || lhs->completed_task_ids != rhs->completed_task_ids ||
          lhs->incompleted_task_ids != rhs->incompleted_task_ids) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::TodoAppendTasks: {
      const auto *lhs = static_cast<const MessageTodoAppendTasks *>(old_content);
      const auto *rhs = static_cast<const MessageTodoAppendTasks *>(new_content);
      if (lhs->to_do_message_id != rhs->to_do_message_id || lhs->items != rhs->items) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::GiftTon: {
      const auto *lhs = static_cast<const MessageGiftTon *>(old_content);
      const auto *rhs = static_cast<const MessageGiftTon *>(new_content);
      if (lhs->currency != rhs->currency || lhs->amount != rhs->amount ||
          lhs->crypto_currency != rhs->crypto_currency || lhs->crypto_amount != rhs->crypto_amount ||
          lhs->transaction_id != rhs->transaction_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::SuggestedPostSuccess: {
      const auto *lhs = static_cast<const MessageSuggestedPostSuccess *>(old_content);
      const auto *rhs = static_cast<const MessageSuggestedPostSuccess *>(new_content);
      if (lhs->suggested_post_message_id != rhs->suggested_post_message_id || lhs->amount != rhs->amount) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::SuggestedPostRefund: {
      const auto *lhs = static_cast<const MessageSuggestedPostRefund *>(old_content);
      const auto *rhs = static_cast<const MessageSuggestedPostRefund *>(new_content);
      if (lhs->suggested_post_message_id != rhs->suggested_post_message_id ||
          lhs->is_payer_initiated != rhs->is_payer_initiated) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::SuggestedPostApproval: {
      const auto *lhs = static_cast<const MessageSuggestedPostApproval *>(old_content);
      const auto *rhs = static_cast<const MessageSuggestedPostApproval *>(new_content);
      if (lhs->suggested_post_message_id != rhs->suggested_post_message_id || lhs->price != rhs->price ||
          lhs->comment != rhs->comment || lhs->send_date != rhs->send_date || lhs->is_rejected != rhs->is_rejected ||
          lhs->is_balance_too_low != rhs->is_balance_too_low) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::SuggestBirthday: {
      const auto *lhs = static_cast<const MessageSuggestBirthday *>(old_content);
      const auto *rhs = static_cast<const MessageSuggestBirthday *>(new_content);
      if (lhs->birthdate != rhs->birthdate) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::StarGiftPurchaseOffer: {
      const auto *lhs = static_cast<const MessageStarGiftPurchaseOffer *>(old_content);
      const auto *rhs = static_cast<const MessageStarGiftPurchaseOffer *>(new_content);
      if (lhs->star_gift != rhs->star_gift || lhs->price != rhs->price || lhs->expires_at != rhs->expires_at ||
          lhs->is_accepted != rhs->is_accepted || lhs->is_declined != rhs->is_declined) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::StarGiftPurchaseOfferDeclined: {
      const auto *lhs = static_cast<const MessageStarGiftPurchaseOfferDeclined *>(old_content);
      const auto *rhs = static_cast<const MessageStarGiftPurchaseOfferDeclined *>(new_content);
      if (lhs->star_gift != rhs->star_gift || lhs->price != rhs->price ||
          lhs->offer_message_id != rhs->offer_message_id || lhs->was_expired != rhs->was_expired) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::NewCreatorPending: {
      const auto *lhs = static_cast<const MessageNewCreatorPending *>(old_content);
      const auto *rhs = static_cast<const MessageNewCreatorPending *>(new_content);
      if (lhs->new_creator_user_id != rhs->new_creator_user_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ChangeCreator: {
      const auto *lhs = static_cast<const MessageChangeCreator *>(old_content);
      const auto *rhs = static_cast<const MessageChangeCreator *>(new_content);
      if (lhs->new_creator_user_id != rhs->new_creator_user_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::NoForwardsToggle: {
      const auto *lhs = static_cast<const MessageNoForwardsToggle *>(old_content);
      const auto *rhs = static_cast<const MessageNoForwardsToggle *>(new_content);
      if (lhs->request_message_id != rhs->request_message_id || lhs->prev_value != rhs->prev_value ||
          lhs->new_value != rhs->new_value) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::NoForwardsRequest: {
      const auto *lhs = static_cast<const MessageNoForwardsRequest *>(old_content);
      const auto *rhs = static_cast<const MessageNoForwardsRequest *>(new_content);
      if (lhs->is_expired != rhs->is_expired) {
        need_update = true;
      } else if (lhs->prev_value != rhs->prev_value || lhs->new_value != rhs->new_value) {
        is_content_changed = true;
      }
      break;
    }
    case MessageContentType::ManagedBotCreated: {
      const auto *lhs = static_cast<const MessageManagedBotCreated *>(old_content);
      const auto *rhs = static_cast<const MessageManagedBotCreated *>(new_content);
      if (lhs->bot_user_id != rhs->bot_user_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::PollAppendAnswer: {
      const auto *lhs = static_cast<const MessagePollAppendAnswer *>(old_content);
      const auto *rhs = static_cast<const MessagePollAppendAnswer *>(new_content);
      if (lhs->poll_message_id != rhs->poll_message_id || lhs->text != rhs->text || lhs->data != rhs->data) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::PollDeleteAnswer: {
      const auto *lhs = static_cast<const MessagePollDeleteAnswer *>(old_content);
      const auto *rhs = static_cast<const MessagePollDeleteAnswer *>(new_content);
      if (lhs->poll_message_id != rhs->poll_message_id || lhs->text != rhs->text || lhs->data != rhs->data) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::RichText: {
      const auto *lhs = static_cast<const MessageRichText *>(old_content);
      const auto *rhs = static_cast<const MessageRichText *>(new_content);
      RichMessage::compare(td, lhs->rich_message, rhs->rich_message, is_content_changed, need_update);
      break;
    }
    case MessageContentType::ChangeCommunity: {
      const auto *lhs = static_cast<const MessageChangeCommunity *>(old_content);
      const auto *rhs = static_cast<const MessageChangeCommunity *>(new_content);
      if (lhs->community_id != rhs->community_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::ChatJoinedViaCommunity: {
      const auto *lhs = static_cast<const MessageChatJoinedViaCommunity *>(old_content);
      const auto *rhs = static_cast<const MessageChatJoinedViaCommunity *>(new_content);
      if (lhs->community_id != rhs->community_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::GramTransfer: {
      const auto *lhs = static_cast<const MessageGramTransfer *>(old_content);
      const auto *rhs = static_cast<const MessageGramTransfer *>(new_content);
      if (lhs->amount != rhs->amount || lhs->peer_address != rhs->peer_address ||
          lhs->transaction_id != rhs->transaction_id || lhs->comment != rhs->comment ||
          lhs->is_comment_encrypted != rhs->is_comment_encrypted ||
          lhs->on_ramp_provider_name != rhs->on_ramp_provider_name) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::WalletTonConnectRequest: {
      const auto *lhs = static_cast<const MessageWalletTonConnectRequest *>(old_content);
      const auto *rhs = static_cast<const MessageWalletTonConnectRequest *>(new_content);
      if (lhs->session_id != rhs->session_id || lhs->expire_date != rhs->expire_date || lhs->topic != rhs->topic ||
          lhs->trace_id != rhs->trace_id || lhs->dapp_name != rhs->dapp_name || lhs->is_accepted != rhs->is_accepted ||
          lhs->is_declined != rhs->is_declined) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::UnpaidMessagesAllowedByLink:
      break;
    case MessageContentType::Widget: {
      const auto *lhs = static_cast<const MessageWidget *>(old_content);
      const auto *rhs = static_cast<const MessageWidget *>(new_content);
      if (lhs->width != rhs->width || lhs->height != rhs->height || lhs->html != rhs->html ||
          lhs->public_data != rhs->public_data || lhs->chat_data != rhs->chat_data ||
          lhs->widget_id != rhs->widget_id || lhs->caption != rhs->caption || lhs->is_copy != rhs->is_copy ||
          lhs->can_query != rhs->can_query || lhs->background_query != rhs->background_query ||
          lhs->is_shared != rhs->is_shared) {
        need_update = true;
      } else if (lhs->public_data_hash != rhs->public_data_hash) {
        is_content_changed = true;
      }
      break;
    }
    case MessageContentType::StarGiftOnchainOffer: {
      const auto *lhs = static_cast<const MessageStarGiftOnchainOffer *>(old_content);
      const auto *rhs = static_cast<const MessageStarGiftOnchainOffer *>(new_content);
      if (lhs->star_gift != rhs->star_gift || lhs->offer_address != rhs->offer_address || lhs->amount != rhs->amount ||
          lhs->buyer_refund != rhs->buyer_refund || lhs->fine != rhs->fine || lhs->fee_bps != rhs->fee_bps ||
          lhs->expires_at != rhs->expires_at || lhs->is_buyer != rhs->is_buyer || lhs->is_settled != rhs->is_settled ||
          lhs->is_accepted != rhs->is_accepted || lhs->is_declined != rhs->is_declined ||
          lhs->is_canceling != rhs->is_canceling || lhs->is_canceled != rhs->is_canceled ||
          lhs->is_expired != rhs->is_expired || lhs->offer_message_id != rhs->offer_message_id) {
        need_update = true;
      }
      break;
    }
    case MessageContentType::BotInvite: {
      const auto *lhs = static_cast<const MessageBotInvite *>(old_content);
      const auto *rhs = static_cast<const MessageBotInvite *>(new_content);
      if (lhs->inviter_user_id != rhs->inviter_user_id) {
        need_update = true;
      }
      break;
    }
    default:
      UNREACHABLE();
      break;
  }
}

static void update_message_content_file_id_remote(MessageContent *content, FileId file_id) {
  CHECK(content != nullptr);
  if (file_id.get_remote() == 0) {
    return;
  }
  FileId *old_file_id = [&] {
    switch (content->get_type()) {
      case MessageContentType::Animation:
        return &static_cast<MessageAnimation *>(content)->file_id;
      case MessageContentType::Audio:
        return &static_cast<MessageAudio *>(content)->file_id;
      case MessageContentType::Document:
        return &static_cast<MessageDocument *>(content)->file_id;
      case MessageContentType::Sticker:
        return &static_cast<MessageSticker *>(content)->file_id;
      case MessageContentType::Video:
        return &static_cast<MessageVideo *>(content)->file_id;
      case MessageContentType::VideoNote:
        return &static_cast<MessageVideoNote *>(content)->file_id;
      case MessageContentType::VoiceNote:
        return &static_cast<MessageVoiceNote *>(content)->file_id;
      case MessageContentType::PaidMedia:
      case MessageContentType::Poll:
      case MessageContentType::RichText:
        UNREACHABLE();
        return static_cast<FileId *>(nullptr);
      default:
        return static_cast<FileId *>(nullptr);
    }
  }();
  if (old_file_id != nullptr && *old_file_id == file_id && old_file_id->get_remote() == 0) {
    *old_file_id = file_id;
  }
}

static void update_message_content_file_id_remotes(Td *td, MessageContent *content, const vector<FileId> &file_ids) {
  CHECK(content != nullptr);
  auto content_type = content->get_type();
  if (content_type == MessageContentType::PaidMedia) {
    auto &media = static_cast<MessagePaidMedia *>(content)->media;
    if (file_ids.size() != media.size()) {
      return;
    }
    for (size_t i = 0; i < file_ids.size(); i++) {
      media[i].update_file_id_remote(file_ids[i]);
    }
    return;
  }
  if (content_type == MessageContentType::Poll) {
    auto *m = static_cast<MessagePoll *>(content);
    auto contents = td->poll_manager_->get_individual_message_content_refs(m->poll_id, m->attached_media.get());
    if (file_ids.size() != contents.size()) {
      return;
    }
    for (size_t i = 0; i < file_ids.size(); i++) {
      if (contents[i] != nullptr) {
        update_message_content_file_id_remote(contents[i], file_ids[i]);
      }
    }
    return;
  }
  if (content_type == MessageContentType::RichText) {
    auto *m = static_cast<MessageRichText *>(content);
    auto contents = m->rich_message.get_individual_message_content_refs();
    if (file_ids.size() != contents.size()) {
      return;
    }
    for (size_t i = 0; i < file_ids.size(); i++) {
      update_message_content_file_id_remote(contents[i], file_ids[i]);
    }
    return;
  }
  if (file_ids.size() != 1) {
    return;
  }
  update_message_content_file_id_remote(content, file_ids[0]);
}

static void try_merge_document_message_contents(Td *td, MessageContent *old_content, MessageContent *new_content,
                                                const vector<FileUploadId> &old_file_upload_ids) {
  auto old_content_type = old_content->get_type();
  auto new_content_type = new_content->get_type();
  CHECK(old_content_type != new_content_type);
  if (old_content->get_type() == MessageContentType::RichText ||
      new_content->get_type() == MessageContentType::RichText) {
    return;
  }
  auto new_file_ids = get_message_content_any_file_ids(td, new_content);
  if (new_file_ids.size() != old_file_upload_ids.size()) {
    return;
  }
  for (size_t i = 0; i < old_file_upload_ids.size(); i++) {
    td->file_manager_->try_merge_documents(new_file_ids[i], old_file_upload_ids[i].get_file_id());
  }
}

void merge_and_compare_message_contents(Td *td, MessageContent *old_content, MessageContent *new_content,
                                        bool need_message_changed_warning, DialogId dialog_id, bool need_merge_files,
                                        const vector<FileUploadId> &old_file_upload_ids, MessageSelfDestructType ttl,
                                        double ttl_expires_at, bool *is_content_secret, bool &is_content_changed,
                                        bool &need_update) {
  CHECK(old_content != nullptr);
  CHECK(new_content != nullptr);
  MessageContentType old_content_type = old_content->get_type();
  MessageContentType new_content_type = new_content->get_type();
  if (old_content_type != new_content_type) {
    if (ttl.is_valid() && ttl_expires_at > 0 && is_expired_message_content(new_content_type) &&
        get_expired_message_content_type(old_content_type) == new_content_type) {
      LOG(INFO) << "Do not apply expired message content early";
    } else {
      need_update = true;
      LOG(INFO) << "Message content has changed type from " << old_content_type << " to " << new_content_type;

      if (is_content_secret) {
        *is_content_secret = ttl.is_secret_message_content(new_content_type);
      }
    }

    if (need_merge_files) {
      try_merge_document_message_contents(td, old_content, new_content, old_file_upload_ids);
    }
  } else {
    merge_message_contents(td, old_content, new_content, need_message_changed_warning, dialog_id, need_merge_files,
                           is_content_changed, need_update);
    compare_message_contents(td, old_content, new_content, is_content_changed, need_update);
  }

  if (is_content_changed || need_update) {
    update_message_content_file_id_remotes(td, new_content, transform(old_file_upload_ids, [](auto &file_upload_id) {
                                             return file_upload_id.get_file_id();
                                           }));
  } else {
    update_message_content_file_id_remotes(td, old_content, get_message_content_any_file_ids(td, new_content));
  }
}

static bool can_be_animated_emoji(const FormattedText &text) {
  if (!is_emoji(text.text)) {
    return false;
  }
  if (text.entities.empty()) {
    return true;
  }
  if (text.entities.size() == 1 && text.entities[0].type == MessageEntity::Type::CustomEmoji &&
      text.entities[0].offset == 0 && static_cast<size_t>(text.entities[0].length) == utf8_utf16_length(text.text) &&
      text.entities[0].custom_emoji_id.is_valid()) {
    return true;
  }
  return false;
}

static CustomEmojiId get_custom_emoji_id(const FormattedText &text) {
  return text.entities.empty() ? CustomEmojiId() : text.entities[0].custom_emoji_id;
}

static bool need_register_message_content_for_bots(MessageContentType content_type) {
  return content_type == MessageContentType::Poll;
}

void register_message_content(Td *td, const MessageContent *content, MessageFullId message_full_id, int32 message_date,
                              const char *source) {
  CHECK(content != nullptr);
  auto content_type = content->get_type();
  if (td->auth_manager_->is_bot() && !need_register_message_content_for_bots(content_type)) {
    return;
  }
  switch (content_type) {
    case MessageContentType::Text: {
      auto text = static_cast<const MessageText *>(content);
      if (text->web_page_id.is_valid()) {
        td->web_pages_manager_->register_web_page(text->web_page_id, message_full_id, source);
      } else if (can_be_animated_emoji(text->text)) {
        td->stickers_manager_->register_emoji(text->text.text, get_custom_emoji_id(text->text), message_full_id, {}, {},
                                              source);
      }
      return;
    }
    case MessageContentType::VideoNote:
      return td->transcription_manager_->register_voice(static_cast<const MessageVideoNote *>(content)->file_id,
                                                        content_type, message_full_id, source);
    case MessageContentType::VoiceNote:
      return td->transcription_manager_->register_voice(static_cast<const MessageVoiceNote *>(content)->file_id,
                                                        content_type, message_full_id, source);
    case MessageContentType::Poll:
      return td->poll_manager_->register_poll(static_cast<const MessagePoll *>(content)->poll_id, message_full_id,
                                              source);
    case MessageContentType::Dice: {
      auto dice = static_cast<const MessageDice *>(content);
      return td->stickers_manager_->register_dice(dice->emoji, dice->dice_value, message_full_id, {}, source);
    }
    case MessageContentType::GiftPremium:
      return td->stickers_manager_->register_premium_gift(
          get_premium_duration_month_count(static_cast<const MessageGiftPremium *>(content)->days), 0, message_full_id,
          source);
    case MessageContentType::GiftCode:
      return td->stickers_manager_->register_premium_gift(
          get_premium_duration_month_count(static_cast<const MessageGiftCode *>(content)->days), 0, message_full_id,
          source);
    case MessageContentType::Giveaway: {
      auto giveaway = static_cast<const MessageGiveaway *>(content);
      return td->stickers_manager_->register_premium_gift(giveaway->months, giveaway->star_count, message_full_id,
                                                          source);
    }
    case MessageContentType::SuggestProfilePhoto:
      return td->user_manager_->register_suggested_profile_photo(
          static_cast<const MessageSuggestProfilePhoto *>(content)->photo);
    case MessageContentType::Story:
      return td->story_manager_->register_story(static_cast<const MessageStory *>(content)->story_full_id,
                                                message_full_id, {}, source);
    case MessageContentType::GiftStars: {
      auto star_count = static_cast<const MessageGiftStars *>(content)->star_count;
      return td->stickers_manager_->register_premium_gift(0, star_count, message_full_id, source);
    }
    case MessageContentType::PrizeStars: {
      auto star_count = static_cast<const MessagePrizeStars *>(content)->star_count;
      return td->stickers_manager_->register_premium_gift(0, star_count, message_full_id, source);
    }
    case MessageContentType::StarGift: {
      auto star_gift = static_cast<const MessageStarGift *>(content);
      td->star_gift_manager_->on_get_star_gift(star_gift->star_gift, false);
      return td->star_gift_manager_->register_gift(message_full_id, source);
    }
    case MessageContentType::StarGiftUnique: {
      auto star_gift = static_cast<const MessageStarGiftUnique *>(content);
      td->star_gift_manager_->on_get_star_gift(star_gift->star_gift, false);
      return td->star_gift_manager_->register_gift(message_full_id, source);
    }
    case MessageContentType::ConferenceCall:
      return td->group_call_manager_->register_group_call(message_full_id, source);
    case MessageContentType::GiftTon: {
      auto crypto_amount = static_cast<const MessageGiftTon *>(content)->crypto_amount;
      return td->stickers_manager_->register_ton_gift(crypto_amount, message_full_id, source);
    }
    case MessageContentType::StarGiftPurchaseOffer: {
      auto star_gift = static_cast<const MessageStarGiftPurchaseOffer *>(content);
      td->star_gift_manager_->on_get_star_gift(star_gift->star_gift, false);
      return td->star_gift_manager_->register_gift(message_full_id, source);
    }
    case MessageContentType::StarGiftPurchaseOfferDeclined: {
      auto star_gift = static_cast<const MessageStarGiftPurchaseOfferDeclined *>(content);
      td->star_gift_manager_->on_get_star_gift(star_gift->star_gift, false);
      return td->star_gift_manager_->register_gift(message_full_id, source);
    }
    case MessageContentType::StarGiftOnchainOffer: {
      auto star_gift = static_cast<const MessageStarGiftOnchainOffer *>(content);
      td->star_gift_manager_->on_get_star_gift(star_gift->star_gift, false);
      return td->star_gift_manager_->register_gift(message_full_id, source);
    }
    case MessageContentType::NoForwardsRequest: {
      auto m = static_cast<const MessageNoForwardsRequest *>(content);
      if (!m->is_expired) {
        td->user_manager_->register_noforwards_request(message_full_id, message_date);
      }
      return;
    }
    // don't forget to update reregister_message_content, register_reply_message_content,
    // register_quick_reply_message_content, register_welcome_message_content
    default:
      return;
  }
}

void reregister_message_content(Td *td, const MessageContent *old_content, const MessageContent *new_content,
                                MessageFullId message_full_id, int32 message_date, const char *source) {
  CHECK(old_content != nullptr);
  CHECK(new_content != nullptr);
  auto old_content_type = old_content->get_type();
  auto new_content_type = new_content->get_type();
  if (old_content_type == new_content_type) {
    if (td->auth_manager_->is_bot() && !need_register_message_content_for_bots(new_content_type)) {
      return;
    }
    switch (old_content_type) {
      case MessageContentType::Text: {
        auto old_text = static_cast<const MessageText *>(old_content);
        auto new_text = static_cast<const MessageText *>(new_content);
        if (old_text->web_page_id == new_text->web_page_id &&
            (old_text->text == new_text->text ||
             (!can_be_animated_emoji(old_text->text) && !can_be_animated_emoji(new_text->text)))) {
          return;
        }
        break;
      }
      case MessageContentType::VideoNote:
        if (static_cast<const MessageVideoNote *>(old_content)->file_id ==
            static_cast<const MessageVideoNote *>(new_content)->file_id) {
          return;
        }
        break;
      case MessageContentType::VoiceNote:
        if (static_cast<const MessageVoiceNote *>(old_content)->file_id ==
            static_cast<const MessageVoiceNote *>(new_content)->file_id) {
          return;
        }
        break;
      case MessageContentType::Poll:
        if (static_cast<const MessagePoll *>(old_content)->poll_id ==
            static_cast<const MessagePoll *>(new_content)->poll_id) {
          return;
        }
        break;
      case MessageContentType::Dice:
        if (static_cast<const MessageDice *>(old_content)->emoji ==
                static_cast<const MessageDice *>(new_content)->emoji &&
            static_cast<const MessageDice *>(old_content)->dice_value ==
                static_cast<const MessageDice *>(new_content)->dice_value) {
          return;
        }
        break;
      case MessageContentType::GiftPremium:
        if (get_premium_duration_month_count(static_cast<const MessageGiftPremium *>(old_content)->days) ==
            get_premium_duration_month_count(static_cast<const MessageGiftPremium *>(new_content)->days)) {
          return;
        }
        break;
      case MessageContentType::GiftCode:
        if (get_premium_duration_month_count(static_cast<const MessageGiftCode *>(old_content)->days) ==
            get_premium_duration_month_count(static_cast<const MessageGiftCode *>(new_content)->days)) {
          return;
        }
        break;
      case MessageContentType::Giveaway:
        if (static_cast<const MessageGiveaway *>(old_content)->months ==
                static_cast<const MessageGiveaway *>(new_content)->months &&
            static_cast<const MessageGiveaway *>(old_content)->star_count ==
                static_cast<const MessageGiveaway *>(new_content)->star_count) {
          return;
        }
        break;
      case MessageContentType::SuggestProfilePhoto:
        break;
      case MessageContentType::Story:
        if (static_cast<const MessageStory *>(old_content)->story_full_id ==
            static_cast<const MessageStory *>(new_content)->story_full_id) {
          return;
        }
        break;
      case MessageContentType::GiftStars:
        if (static_cast<const MessageGiftStars *>(old_content)->star_count ==
            static_cast<const MessageGiftStars *>(new_content)->star_count) {
          return;
        }
        break;
      case MessageContentType::PrizeStars:
        if (static_cast<const MessagePrizeStars *>(old_content)->star_count ==
            static_cast<const MessagePrizeStars *>(new_content)->star_count) {
          return;
        }
        break;
      case MessageContentType::StarGift:
        break;
      case MessageContentType::StarGiftUnique:
        break;
      case MessageContentType::ConferenceCall:
        // no need to reregister
        return;
      case MessageContentType::GiftTon:
        if (static_cast<const MessageGiftTon *>(old_content)->crypto_amount ==
            static_cast<const MessageGiftTon *>(new_content)->crypto_amount) {
          return;
        }
        break;
      case MessageContentType::StarGiftPurchaseOffer:
        break;
      case MessageContentType::StarGiftPurchaseOfferDeclined:
        break;
      case MessageContentType::StarGiftOnchainOffer:
        break;
      case MessageContentType::NoForwardsRequest:
        // always need to reregister the message because it depends on the current date
        break;
      default:
        return;
    }
  }
  unregister_message_content(td, old_content, message_full_id, source);
  register_message_content(td, new_content, message_full_id, message_date, source);
}

void unregister_message_content(Td *td, const MessageContent *content, MessageFullId message_full_id,
                                const char *source) {
  CHECK(content != nullptr);
  auto content_type = content->get_type();
  if (td->auth_manager_->is_bot() && !need_register_message_content_for_bots(content_type)) {
    return;
  }
  switch (content_type) {
    case MessageContentType::Text: {
      auto text = static_cast<const MessageText *>(content);
      if (text->web_page_id.is_valid()) {
        td->web_pages_manager_->unregister_web_page(text->web_page_id, message_full_id, source);
      } else if (can_be_animated_emoji(text->text)) {
        td->stickers_manager_->unregister_emoji(text->text.text, get_custom_emoji_id(text->text), message_full_id, {},
                                                {}, source);
      }
      return;
    }
    case MessageContentType::VideoNote:
      return td->transcription_manager_->unregister_voice(static_cast<const MessageVideoNote *>(content)->file_id,
                                                          content_type, message_full_id, source);
    case MessageContentType::VoiceNote:
      return td->transcription_manager_->unregister_voice(static_cast<const MessageVoiceNote *>(content)->file_id,
                                                          content_type, message_full_id, source);
    case MessageContentType::Poll:
      return td->poll_manager_->unregister_poll(static_cast<const MessagePoll *>(content)->poll_id, message_full_id,
                                                source);
    case MessageContentType::Dice: {
      auto dice = static_cast<const MessageDice *>(content);
      return td->stickers_manager_->unregister_dice(dice->emoji, dice->dice_value, message_full_id, {}, source);
    }
    case MessageContentType::GiftPremium:
      return td->stickers_manager_->unregister_premium_gift(
          get_premium_duration_month_count(static_cast<const MessageGiftPremium *>(content)->days), 0, message_full_id,
          source);
    case MessageContentType::GiftCode:
      return td->stickers_manager_->unregister_premium_gift(
          get_premium_duration_month_count(static_cast<const MessageGiftCode *>(content)->days), 0, message_full_id,
          source);
    case MessageContentType::Giveaway: {
      auto giveaway = static_cast<const MessageGiveaway *>(content);
      return td->stickers_manager_->unregister_premium_gift(giveaway->months, giveaway->star_count, message_full_id,
                                                            source);
    }
    case MessageContentType::Story:
      return td->story_manager_->unregister_story(static_cast<const MessageStory *>(content)->story_full_id,
                                                  message_full_id, {}, source);
    case MessageContentType::GiftStars: {
      auto star_count = static_cast<const MessageGiftStars *>(content)->star_count;
      return td->stickers_manager_->unregister_premium_gift(0, star_count, message_full_id, source);
    }
    case MessageContentType::PrizeStars: {
      auto star_count = static_cast<const MessagePrizeStars *>(content)->star_count;
      return td->stickers_manager_->unregister_premium_gift(0, star_count, message_full_id, source);
    }
    case MessageContentType::StarGift:
      return td->star_gift_manager_->unregister_gift(message_full_id, source);
    case MessageContentType::StarGiftUnique:
      return td->star_gift_manager_->unregister_gift(message_full_id, source);
    case MessageContentType::ConferenceCall:
      return td->group_call_manager_->unregister_group_call(message_full_id, source);
    case MessageContentType::GiftTon: {
      auto crypto_amount = static_cast<const MessageGiftTon *>(content)->crypto_amount;
      return td->stickers_manager_->unregister_ton_gift(crypto_amount, message_full_id, source);
    }
    case MessageContentType::StarGiftPurchaseOffer:
      return td->star_gift_manager_->unregister_gift(message_full_id, source);
    case MessageContentType::StarGiftPurchaseOfferDeclined:
      return td->star_gift_manager_->unregister_gift(message_full_id, source);
    case MessageContentType::StarGiftOnchainOffer:
      return td->star_gift_manager_->unregister_gift(message_full_id, source);
    case MessageContentType::NoForwardsRequest: {
      auto m = static_cast<const MessageNoForwardsRequest *>(content);
      if (!m->is_expired) {
        td->user_manager_->unregister_noforwards_request(message_full_id);
      }
      return;
    }
    default:
      return;
  }
}

void register_reply_message_content(Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Poll:
      return td->poll_manager_->register_reply_poll(static_cast<const MessagePoll *>(content)->poll_id);
    default:
      return;
  }
}

void unregister_reply_message_content(Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Poll:
      return td->poll_manager_->unregister_reply_poll(static_cast<const MessagePoll *>(content)->poll_id);
    default:
      return;
  }
}

void register_quick_reply_message_content(Td *td, const MessageContent *content,
                                          QuickReplyMessageFullId message_full_id, const char *source) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Text: {
      auto text = static_cast<const MessageText *>(content);
      if (text->web_page_id.is_valid()) {
        td->web_pages_manager_->register_quick_reply_web_page(text->web_page_id, message_full_id, source);
      } else if (can_be_animated_emoji(text->text)) {
        td->stickers_manager_->register_emoji(text->text.text, get_custom_emoji_id(text->text), {}, message_full_id, {},
                                              source);
      }
      return;
    }
    case MessageContentType::Poll:
      return td->poll_manager_->register_reply_poll(static_cast<const MessagePoll *>(content)->poll_id);
    case MessageContentType::Dice: {
      auto dice = static_cast<const MessageDice *>(content);
      return td->stickers_manager_->register_dice(dice->emoji, dice->dice_value, {}, message_full_id, source);
    }
    case MessageContentType::Story:
      return td->story_manager_->register_story(static_cast<const MessageStory *>(content)->story_full_id, {},
                                                message_full_id, source);
    default:
      return;
  }
}

void unregister_quick_reply_message_content(Td *td, const MessageContent *content,
                                            QuickReplyMessageFullId message_full_id, const char *source) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Text: {
      auto text = static_cast<const MessageText *>(content);
      if (text->web_page_id.is_valid()) {
        td->web_pages_manager_->unregister_quick_reply_web_page(text->web_page_id, message_full_id, source);
      } else if (can_be_animated_emoji(text->text)) {
        td->stickers_manager_->unregister_emoji(text->text.text, get_custom_emoji_id(text->text), {}, message_full_id,
                                                {}, source);
      }
      return;
    }
    case MessageContentType::Poll:
      return td->poll_manager_->unregister_reply_poll(static_cast<const MessagePoll *>(content)->poll_id);
    case MessageContentType::Dice: {
      auto dice = static_cast<const MessageDice *>(content);
      return td->stickers_manager_->unregister_dice(dice->emoji, dice->dice_value, {}, message_full_id, source);
    }
    case MessageContentType::Story:
      return td->story_manager_->unregister_story(static_cast<const MessageStory *>(content)->story_full_id, {},
                                                  message_full_id, source);
    default:
      return;
  }
}

void register_welcome_message_content(Td *td, const MessageContent *content, EphemeralMessageFullId message_full_id,
                                      const char *source) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Text: {
      auto text = static_cast<const MessageText *>(content);
      if (text->web_page_id.is_valid()) {
        td->web_pages_manager_->register_welcome_message_web_page(text->web_page_id, message_full_id, source);
      } else if (can_be_animated_emoji(text->text)) {
        td->stickers_manager_->register_emoji(text->text.text, get_custom_emoji_id(text->text), {}, {}, message_full_id,
                                              source);
      }
      return;
    }
    default:
      return;
  }
}

void unregister_welcome_message_content(Td *td, const MessageContent *content, EphemeralMessageFullId message_full_id,
                                        const char *source) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Text: {
      auto text = static_cast<const MessageText *>(content);
      if (text->web_page_id.is_valid()) {
        td->web_pages_manager_->unregister_welcome_message_web_page(text->web_page_id, message_full_id, source);
      } else if (can_be_animated_emoji(text->text)) {
        td->stickers_manager_->unregister_emoji(text->text.text, get_custom_emoji_id(text->text), {}, {},
                                                message_full_id, source);
      }
      return;
    }
    default:
      return;
  }
}

template <class ToT, class FromT>
static tl_object_ptr<ToT> secret_to_telegram(FromT &from);

// photoSizeEmpty type:string = PhotoSize;
static auto secret_to_telegram(secret_api::photoSizeEmpty &empty) {
  if (!clean_input_string(empty.type_)) {
    empty.type_.clear();
  }
  return make_tl_object<telegram_api::photoSizeEmpty>(empty.type_);
}

// photoSize type:string location:FileLocation w:int h:int size:int = PhotoSize;
static auto secret_to_telegram(secret_api::photoSize &photo_size) {
  if (!clean_input_string(photo_size.type_)) {
    photo_size.type_.clear();
  }
  return make_tl_object<telegram_api::photoSize>(photo_size.type_, photo_size.w_, photo_size.h_, photo_size.size_);
}

// photoCachedSize type:string location:FileLocation w:int h:int bytes:bytes = PhotoSize;
static auto secret_to_telegram(secret_api::photoCachedSize &photo_size) {
  if (!clean_input_string(photo_size.type_)) {
    photo_size.type_.clear();
  }
  return make_tl_object<telegram_api::photoCachedSize>(photo_size.type_, photo_size.w_, photo_size.h_,
                                                       photo_size.bytes_.clone());
}

// documentAttributeImageSize w:int h:int = DocumentAttribute;
static auto secret_to_telegram(secret_api::documentAttributeImageSize &image_size) {
  return telegram_api::make_object<telegram_api::documentAttributeImageSize>(image_size.w_, image_size.h_);
}

// documentAttributeAnimated = DocumentAttribute;
static auto secret_to_telegram(secret_api::documentAttributeAnimated &animated) {
  return telegram_api::make_object<telegram_api::documentAttributeAnimated>();
}

// documentAttributeSticker23 = DocumentAttribute;
static auto secret_to_telegram(secret_api::documentAttributeSticker23 &sticker) {
  return telegram_api::make_object<telegram_api::documentAttributeSticker>(
      0, false, "", make_tl_object<telegram_api::inputStickerSetEmpty>(), nullptr);
}

static auto secret_to_telegram(secret_api::inputStickerSetEmpty &sticker_set) {
  return make_tl_object<telegram_api::inputStickerSetEmpty>();
}

static auto secret_to_telegram(secret_api::inputStickerSetShortName &sticker_set) {
  if (!clean_input_string(sticker_set.short_name_)) {
    sticker_set.short_name_.clear();
  }
  return make_tl_object<telegram_api::inputStickerSetShortName>(sticker_set.short_name_);
}

// documentAttributeSticker alt:string stickerset:InputStickerSet = DocumentAttribute;
static auto secret_to_telegram(secret_api::documentAttributeSticker &sticker) {
  if (!clean_input_string(sticker.alt_)) {
    sticker.alt_.clear();
  }
  return telegram_api::make_object<telegram_api::documentAttributeSticker>(
      0, false, sticker.alt_, secret_to_telegram<telegram_api::InputStickerSet>(*sticker.stickerset_), nullptr);
}

// documentAttributeVideo23 duration:int w:int h:int = DocumentAttribute;
static auto secret_to_telegram(secret_api::documentAttributeVideo23 &video) {
  return telegram_api::make_object<telegram_api::documentAttributeVideo>(0, false, false, false, video.duration_,
                                                                         video.w_, video.h_, 0, 0.0, string());
}

// documentAttributeFilename file_name:string = DocumentAttribute;
static auto secret_to_telegram(secret_api::documentAttributeFilename &filename) {
  if (!clean_input_string(filename.file_name_)) {
    filename.file_name_.clear();
  }
  return telegram_api::make_object<telegram_api::documentAttributeFilename>(filename.file_name_);
}

// documentAttributeVideo flags:# round_message:flags.0?true duration:int w:int h:int = DocumentAttribute;
static auto secret_to_telegram(secret_api::documentAttributeVideo &video) {
  return telegram_api::make_object<telegram_api::documentAttributeVideo>(
      0, video.round_message_, false, false, video.duration_, video.w_, video.h_, 0, 0.0, string());
}

static auto telegram_documentAttributeAudio(bool is_voice_note, int duration, string title, string performer,
                                            BufferSlice waveform) {
  if (!clean_input_string(title)) {
    title.clear();
  }
  if (!clean_input_string(performer)) {
    performer.clear();
  }
  return telegram_api::make_object<telegram_api::documentAttributeAudio>(0, is_voice_note, duration, std::move(title),
                                                                         std::move(performer), std::move(waveform));
}

// documentAttributeAudio23 duration:int = DocumentAttribute;
static auto secret_to_telegram(secret_api::documentAttributeAudio23 &audio) {
  return telegram_documentAttributeAudio(false, audio.duration_, "", "", Auto());
}
// documentAttributeAudio45 duration:int title:string performer:string = DocumentAttribute;
static auto secret_to_telegram(secret_api::documentAttributeAudio45 &audio) {
  return telegram_documentAttributeAudio(false, audio.duration_, audio.title_, audio.performer_, Auto());
}

// documentAttributeAudio flags:# voice:flags.10?true duration:int title:flags.0?string
//    performer:flags.1?string waveform:flags.2?bytes = DocumentAttribute;
static auto secret_to_telegram(secret_api::documentAttributeAudio &audio) {
  return telegram_documentAttributeAudio(audio.voice_, audio.duration_, audio.title_, audio.performer_,
                                         audio.waveform_.clone());
}

static auto secret_to_telegram(std::vector<secret_api::object_ptr<secret_api::DocumentAttribute>> &attributes) {
  std::vector<telegram_api::object_ptr<telegram_api::DocumentAttribute>> res;
  for (auto &attribute : attributes) {
    auto telegram_attribute = secret_to_telegram<telegram_api::DocumentAttribute>(*attribute);
    if (telegram_attribute) {
      res.push_back(std::move(telegram_attribute));
    }
  }
  return res;
}

// decryptedMessageMediaExternalDocument id:long access_hash:long date:int mime_type:string size:int
// thumb:PhotoSize dc_id:int attributes:Vector<DocumentAttribute> = DecryptedMessageMedia;
static auto secret_to_telegram_document(secret_api::decryptedMessageMediaExternalDocument &from) {
  if (!clean_input_string(from.mime_type_)) {
    from.mime_type_.clear();
  }
  vector<telegram_api::object_ptr<telegram_api::PhotoSize>> thumbnails;
  thumbnails.push_back(secret_to_telegram<telegram_api::PhotoSize>(*from.thumb_));
  return make_tl_object<telegram_api::document>(0, from.id_, from.access_hash_, BufferSlice(), from.date_,
                                                from.mime_type_, from.size_, std::move(thumbnails), Auto(), from.dc_id_,
                                                secret_to_telegram(from.attributes_));
}

template <class ToT, class FromT>
static tl_object_ptr<ToT> secret_to_telegram(FromT &from) {
  tl_object_ptr<ToT> res;
  downcast_call(from, [&](auto &p) { res = secret_to_telegram(p); });
  return res;
}

static unique_ptr<MessageContent> get_document_message_content(
    Document &&parsed_document, FormattedText &&caption, bool is_opened, bool is_premium, bool has_spoiler,
    vector<FileId> &&alternative_file_ids, vector<FileId> &&hls_file_ids, vector<FileId> &&storyboard_file_ids,
    vector<FileId> &&storyboard_map_file_ids, Photo &&video_cover, int32 video_timestamp) {
  auto file_id = parsed_document.file_id;
  if (!parsed_document.is_empty()) {
    CHECK(file_id.is_valid());
  }
  if (!alternative_file_ids.empty() && parsed_document.type != Document::Type::Video) {
    LOG(ERROR) << "Receive alternative videos for " << parsed_document;
  }
  switch (parsed_document.type) {
    case Document::Type::Animation:
      return make_unique<MessageAnimation>(file_id, std::move(caption), has_spoiler);
    case Document::Type::Audio:
      return make_unique<MessageAudio>(file_id, std::move(caption));
    case Document::Type::General:
      return make_unique<MessageDocument>(file_id, std::move(caption));
    case Document::Type::Sticker:
      return make_unique<MessageSticker>(file_id, is_premium);
    case Document::Type::Unknown:
      return make_unique<MessageUnsupported>();
    case Document::Type::Video:
      return td::make_unique<MessageVideo>(file_id, std::move(alternative_file_ids), std::move(hls_file_ids),
                                           std::move(storyboard_file_ids), std::move(storyboard_map_file_ids),
                                           std::move(video_cover), video_timestamp, std::move(caption), has_spoiler);
    case Document::Type::VideoNote:
      return make_unique<MessageVideoNote>(file_id, is_opened);
    case Document::Type::VoiceNote:
      return make_unique<MessageVoiceNote>(file_id, std::move(caption), is_opened);
    default:
      UNREACHABLE();
      return nullptr;
  }
}

static unique_ptr<MessageContent> get_document_message_content(
    Td *td, tl_object_ptr<telegram_api::document> &&document, DialogId owner_dialog_id, bool is_self_destructing,
    FormattedText &&caption, bool is_opened, bool is_premium, bool has_spoiler, vector<FileId> &&alternative_file_ids,
    vector<FileId> &&hls_file_ids, vector<FileId> &&storyboard_file_ids, vector<FileId> &&storyboard_map_file_ids,
    Photo &&video_cover, int32 start_timestamp, MultiPromiseActor *load_data_multipromise_ptr) {
  return get_document_message_content(
      td->documents_manager_->on_get_document(std::move(document), owner_dialog_id, is_self_destructing, false,
                                              load_data_multipromise_ptr),
      std::move(caption), is_opened, is_premium, has_spoiler, std::move(alternative_file_ids), std::move(hls_file_ids),
      std::move(storyboard_file_ids), std::move(storyboard_map_file_ids), std::move(video_cover), start_timestamp);
}

unique_ptr<MessageContent> get_secret_message_content(
    Td *td, string message_text, unique_ptr<EncryptedFile> file,
    tl_object_ptr<secret_api::DecryptedMessageMedia> &&media_ptr,
    vector<tl_object_ptr<secret_api::MessageEntity>> &&secret_entities, DialogId owner_dialog_id,
    MultiPromiseActor &load_data_multipromise, bool is_premium) {
  int32 constructor_id = media_ptr == nullptr ? secret_api::decryptedMessageMediaEmpty::ID : media_ptr->get_id();
  auto caption = [&] {
    switch (constructor_id) {
      case secret_api::decryptedMessageMediaVideo::ID: {
        auto media = static_cast<secret_api::decryptedMessageMediaVideo *>(media_ptr.get());
        return std::move(media->caption_);
      }
      case secret_api::decryptedMessageMediaPhoto::ID: {
        auto media = static_cast<secret_api::decryptedMessageMediaPhoto *>(media_ptr.get());
        return std::move(media->caption_);
      }
      case secret_api::decryptedMessageMediaDocument46::ID: {
        auto media = static_cast<secret_api::decryptedMessageMediaDocument46 *>(media_ptr.get());
        return std::move(media->caption_);
      }
      case secret_api::decryptedMessageMediaDocument::ID: {
        auto media = static_cast<secret_api::decryptedMessageMediaDocument *>(media_ptr.get());
        return std::move(media->caption_);
      }
      default:
        return string();
    }
  }();
  if (!clean_input_string(caption)) {
    caption.clear();
  }

  if (message_text.empty()) {
    message_text = std::move(caption);
  } else if (!caption.empty()) {
    message_text = message_text + "\n\n" + caption;
  }

  auto entities = get_message_entities(td, std::move(secret_entities), is_premium, load_data_multipromise);
  auto status =
      fix_formatted_text(message_text, entities, true, false, false, true, td->auth_manager_->is_bot(), false);
  if (status.is_error()) {
    LOG(WARNING) << "Receive error " << status << " while parsing secret message \"" << message_text
                 << "\" with entities " << entities;
    if (!clean_input_string(message_text)) {
      message_text.clear();
    }
    entities = find_entities(message_text, true, td->auth_manager_->is_bot());
  }

  // support of old layer and old constructions
  switch (constructor_id) {
    case secret_api::decryptedMessageMediaDocument46::ID: {
      auto media = secret_api::move_object_as<secret_api::decryptedMessageMediaDocument46>(media_ptr);
      media_ptr = secret_api::make_object<secret_api::decryptedMessageMediaDocument>(
          std::move(media->thumb_), media->thumb_w_, media->thumb_h_, media->mime_type_, media->size_,
          std::move(media->key_), std::move(media->iv_), std::move(media->attributes_), string());

      constructor_id = secret_api::decryptedMessageMediaDocument::ID;
      break;
    }
    case secret_api::decryptedMessageMediaVideo::ID: {
      auto media = secret_api::move_object_as<secret_api::decryptedMessageMediaVideo>(media_ptr);
      vector<secret_api::object_ptr<secret_api::DocumentAttribute>> attributes;
      attributes.emplace_back(secret_api::make_object<secret_api::documentAttributeVideo>(0, false, media->duration_,
                                                                                          media->w_, media->h_));
      media_ptr = secret_api::make_object<secret_api::decryptedMessageMediaDocument>(
          std::move(media->thumb_), media->thumb_w_, media->thumb_h_, media->mime_type_, media->size_,
          std::move(media->key_), std::move(media->iv_), std::move(attributes), string());

      constructor_id = secret_api::decryptedMessageMediaDocument::ID;
      break;
    }
    default:
      break;
  }

  bool is_media_empty = false;
  switch (constructor_id) {
    case secret_api::decryptedMessageMediaEmpty::ID:
      if (message_text.empty()) {
        LOG(ERROR) << "Receive empty message text and media";
      }
      is_media_empty = true;
      break;
    case secret_api::decryptedMessageMediaGeoPoint::ID: {
      auto media = secret_api::move_object_as<secret_api::decryptedMessageMediaGeoPoint>(media_ptr);

      auto m = make_unique<MessageLocation>(Location(media));
      if (m->location.empty()) {
        is_media_empty = true;
        break;
      }

      return std::move(m);
    }
    case secret_api::decryptedMessageMediaVenue::ID: {
      auto media = secret_api::move_object_as<secret_api::decryptedMessageMediaVenue>(media_ptr);

      if (!clean_input_string(media->title_)) {
        media->title_.clear();
      }
      if (!clean_input_string(media->address_)) {
        media->address_.clear();
      }
      if (!clean_input_string(media->provider_)) {
        media->provider_.clear();
      }
      if (!clean_input_string(media->venue_id_)) {
        media->venue_id_.clear();
      }

      auto m = make_unique<MessageVenue>(Venue(Location(td, media->lat_, media->long_, 0.0, 0),
                                               std::move(media->title_), std::move(media->address_),
                                               std::move(media->provider_), std::move(media->venue_id_), string()));
      if (m->venue.empty()) {
        is_media_empty = true;
        break;
      }

      return std::move(m);
    }
    case secret_api::decryptedMessageMediaContact::ID: {
      auto media = secret_api::move_object_as<secret_api::decryptedMessageMediaContact>(media_ptr);
      if (!clean_input_string(media->phone_number_)) {
        media->phone_number_.clear();
      }
      if (!clean_input_string(media->first_name_)) {
        media->first_name_.clear();
      }
      if (!clean_input_string(media->last_name_)) {
        media->last_name_.clear();
      }
      return make_unique<MessageContact>(Contact(std::move(media->phone_number_), std::move(media->first_name_),
                                                 std::move(media->last_name_), string(), UserId()));
    }
    case secret_api::decryptedMessageMediaWebPage::ID: {
      auto media = secret_api::move_object_as<secret_api::decryptedMessageMediaWebPage>(media_ptr);
      if (!clean_input_string(media->url_)) {
        media->url_.clear();
      }
      auto r_http_url = parse_url(media->url_);
      if (r_http_url.is_error()) {
        is_media_empty = true;
        break;
      }
      auto url = r_http_url.ok().get_url();

      auto result = td::make_unique<MessageText>(FormattedText{std::move(message_text), std::move(entities)},
                                                 WebPageId(), false, false, false, url);
      td->web_pages_manager_->fetch_web_page_by_url(
          url,
          PromiseCreator::lambda([&web_page_id = result->web_page_id, promise = load_data_multipromise.get_promise()](
                                     Result<WebPageId> r_web_page_id) mutable {
            if (r_web_page_id.is_ok()) {
              web_page_id = r_web_page_id.move_as_ok();
            }
            promise.set_value(Unit());
          }));
      return std::move(result);
    }
    case secret_api::decryptedMessageMediaExternalDocument::ID: {
      auto media = secret_api::move_object_as<secret_api::decryptedMessageMediaExternalDocument>(media_ptr);
      return get_document_message_content(td, secret_to_telegram_document(*media), owner_dialog_id, false,
                                          FormattedText{std::move(message_text), std::move(entities)}, false,
                                          is_premium, false, {}, {}, {}, {}, Photo(), 0, &load_data_multipromise);
    }
    default:
      break;
  }
  if (file == nullptr && !is_media_empty) {
    LOG(ERROR) << "Receive secret message with media, but without a file";
    is_media_empty = true;
  }
  if (is_media_empty) {
    return create_text_message_content(std::move(message_text), std::move(entities), WebPageId(), false, false, false,
                                       string());
  }
  switch (constructor_id) {
    case secret_api::decryptedMessageMediaPhoto::ID: {
      auto media = secret_api::move_object_as<secret_api::decryptedMessageMediaPhoto>(media_ptr);
      return make_unique<MessagePhoto>(
          get_encrypted_file_photo(td->file_manager_.get(), std::move(file), std::move(media), owner_dialog_id),
          FileId(), FormattedText{std::move(message_text), std::move(entities)}, false);
    }
    case secret_api::decryptedMessageMediaDocument::ID: {
      auto media = secret_api::move_object_as<secret_api::decryptedMessageMediaDocument>(media_ptr);
      if (!clean_input_string(media->mime_type_)) {
        media->mime_type_.clear();
      }
      auto attributes = secret_to_telegram(media->attributes_);
      for (auto &attribute : attributes) {
        CHECK(attribute != nullptr);
        if (attribute->get_id() == telegram_api::documentAttributeSticker::ID) {
          auto attribute_sticker = static_cast<telegram_api::documentAttributeSticker *>(attribute.get());
          CHECK(attribute_sticker->stickerset_ != nullptr);
          if (attribute_sticker->stickerset_->get_id() != telegram_api::inputStickerSetEmpty::ID) {
            attribute_sticker->stickerset_ = telegram_api::make_object<telegram_api::inputStickerSetEmpty>();
          }
        }
      }

      media->attributes_.clear();
      auto document = td->documents_manager_->on_get_document(
          {std::move(file), std::move(media), std::move(attributes)}, owner_dialog_id, false, false);
      return get_document_message_content(std::move(document), {std::move(message_text), std::move(entities)}, false,
                                          false, false, {}, {}, {}, {}, Photo(), 0);
    }
    default:
      LOG(ERROR) << "Unsupported: " << to_string(media_ptr);
      return make_unique<MessageUnsupported>();
  }
}

unique_ptr<MessageContent> get_message_content(Td *td, FormattedText message_text,
                                               telegram_api::object_ptr<telegram_api::richMessage> &&rich_message,
                                               telegram_api::object_ptr<telegram_api::MessageMedia> &&media_ptr,
                                               DialogId owner_dialog_id, int32 message_date, bool is_content_read,
                                               UserId via_bot_user_id, MessageSelfDestructType *ttl,
                                               bool *disable_web_page_preview, const char *source) {
  if (!G()->close_flag() && !td->auth_manager_->was_authorized() && media_ptr != nullptr &&
      media_ptr->get_id() != telegram_api::messageMediaEmpty::ID) {
    LOG(ERROR) << "Receive without authorization from " << source << ": " << to_string(media_ptr);
    media_ptr = nullptr;
  }
  if (disable_web_page_preview != nullptr) {
    *disable_web_page_preview = false;
  }

  switch (media_ptr == nullptr ? telegram_api::messageMediaEmpty::ID : media_ptr->get_id()) {
    case telegram_api::messageMediaEmpty::ID:
      if (rich_message != nullptr) {
        if (!message_text.is_empty()) {
          LOG(ERROR) << "Receive both text and rich text in a message from " << owner_dialog_id;
        }
        return td::make_unique<MessageRichText>(RichMessage(td, std::move(rich_message), owner_dialog_id));
      }
      if (message_text.is_empty()) {
        LOG(ERROR) << "Receive empty message text and media from " << source;
      }
      if (disable_web_page_preview != nullptr && !get_first_url(message_text).empty()) {
        *disable_web_page_preview = true;
      }
      return td::make_unique<MessageText>(std::move(message_text), WebPageId(), false, false, false, string());
    case telegram_api::messageMediaPhoto::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaPhoto>(media_ptr);
      if (media->photo_ == nullptr) {
        if (media->ttl_seconds_ == 0) {
          LOG(ERROR) << "Receive messageMediaPhoto without photo and self-destruct timer from " << source << ": "
                     << oneline(to_string(media));
          break;
        }

        return make_unique<MessageExpiredPhoto>();
      }

      bool is_self_destructing = media->ttl_seconds_ != 0;
      auto photo = get_photo(td, std::move(media->photo_), owner_dialog_id,
                             is_self_destructing ? FileType::SelfDestructingPhoto : FileType::Photo);
      if (photo.is_empty()) {
        return make_unique<MessageExpiredPhoto>();
      }
      if (ttl != nullptr && is_self_destructing) {
        *ttl = MessageSelfDestructType(media->ttl_seconds_, true);
      }

      FileId video_file_id;
      if (media->live_photo_) {
        video_file_id = td->videos_manager_->get_live_photo_video_file_id(std::move(media->video_), owner_dialog_id,
                                                                          is_self_destructing);
      }
      return make_unique<MessagePhoto>(std::move(photo), video_file_id, std::move(message_text), media->spoiler_);
    }
    case telegram_api::messageMediaDice::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaDice>(media_ptr);
      bool is_stake = media->game_outcome_ != nullptr;
      if (is_stake && media->emoticon_ != MessageDice::DEFAULT_EMOJI) {
        return make_unique<MessageUnsupported>();
      }

      auto m = td::make_unique<MessageDice>(
          media->emoticon_, media->value_, is_stake, is_stake ? media->game_outcome_->seed_.as_slice().str() : string(),
          string(), is_stake ? TonAmount::get_ton_count(media->game_outcome_->stake_ton_amount_, false) : 0,
          is_stake ? TonAmount::get_ton_count(media->game_outcome_->ton_amount_, false) : 0);
      if (!m->is_valid()) {
        break;
      }

      return std::move(m);
    }
    case telegram_api::messageMediaGeo::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaGeo>(media_ptr);

      auto m = make_unique<MessageLocation>(Location(td, media->geo_));
      if (m->location.empty()) {
        break;
      }

      return std::move(m);
    }
    case telegram_api::messageMediaGeoLive::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaGeoLive>(media_ptr);
      auto location = Location(td, media->geo_);
      if (location.empty()) {
        break;
      }

      int32 period = media->period_;
      if (period <= 0) {
        LOG(ERROR) << "Receive wrong live location period = " << period << " from " << source;
        return make_unique<MessageLocation>(std::move(location));
      }
      return make_unique<MessageLiveLocation>(std::move(location), period, media->heading_,
                                              media->proximity_notification_radius_);
    }
    case telegram_api::messageMediaVenue::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaVenue>(media_ptr);
      auto m = make_unique<MessageVenue>(Venue(td, media->geo_, std::move(media->title_), std::move(media->address_),
                                               std::move(media->provider_), std::move(media->venue_id_),
                                               std::move(media->venue_type_)));
      if (m->venue.empty()) {
        break;
      }

      return std::move(m);
    }
    case telegram_api::messageMediaContact::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaContact>(media_ptr);
      if (media->user_id_ != 0) {
        td->user_manager_->get_user_id_object(UserId(media->user_id_),
                                              "MessageMediaContact");  // to ensure updateUser
      }
      return make_unique<MessageContact>(Contact(std::move(media->phone_number_), std::move(media->first_name_),
                                                 std::move(media->last_name_), std::move(media->vcard_),
                                                 UserId(media->user_id_)));
    }
    case telegram_api::messageMediaDocument::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaDocument>(media_ptr);
      if (media->document_ == nullptr) {
        if (media->ttl_seconds_ == 0) {
          LOG(ERROR) << "Receive messageMediaDocument without document and self-destruct timer from " << source << ": "
                     << oneline(to_string(media));
          break;
        }
        if (media->voice_) {
          return make_unique<MessageExpiredVoiceNote>();
        }
        if (media->round_) {
          return make_unique<MessageExpiredVideoNote>();
        }
        if (media->video_) {
          return make_unique<MessageExpiredVideo>();
        }
        LOG(ERROR) << "Receive messageMediaDocument without document and media type from " << source << ": "
                   << oneline(to_string(media));

        return make_unique<MessageExpiredVideo>();
      }

      auto document_ptr = std::move(media->document_);
      int32 document_id = document_ptr->get_id();
      if (document_id == telegram_api::documentEmpty::ID) {
        break;
      }
      CHECK(document_id == telegram_api::document::ID);

      bool is_self_destructing = media->ttl_seconds_ != 0;
      if (ttl != nullptr && is_self_destructing) {
        *ttl = MessageSelfDestructType(media->ttl_seconds_, true);
      }
      vector<FileId> alternative_file_ids;
      vector<FileId> hls_file_ids;
      vector<FileId> storyboard_file_ids;
      vector<FileId> storyboard_map_file_ids;
      for (auto &alt_document_ptr : media->alt_documents_) {
        int32 alt_document_id = alt_document_ptr->get_id();
        if (alt_document_id == telegram_api::documentEmpty::ID) {
          LOG(ERROR) << "Receive alternative " << to_string(alt_document_ptr);
        } else {
          CHECK(alt_document_id == telegram_api::document::ID);
          auto document = telegram_api::move_object_as<telegram_api::document>(alt_document_ptr);
          if (document->mime_type_ == "application/x-mpegurl") {
            auto parsed_document = td->documents_manager_->on_get_document(std::move(document), owner_dialog_id,
                                                                           is_self_destructing, false);
            if (parsed_document.is_empty() || parsed_document.type != Document::Type::General) {
              LOG(ERROR) << "Receive invalid HLS file " << parsed_document;
            } else {
              hls_file_ids.push_back(parsed_document.file_id);
            }
            continue;
          }
          if (document->mime_type_ == "application/x-tgstoryboard") {
            auto parsed_document = td->documents_manager_->on_get_document(std::move(document), owner_dialog_id,
                                                                           is_self_destructing, false);
            if (parsed_document.is_empty() || parsed_document.type != Document::Type::General) {
              LOG(ERROR) << "Receive invalid storyboard file " << parsed_document;
            } else {
              storyboard_file_ids.push_back(parsed_document.file_id);
            }
            continue;
          }
          if (document->mime_type_ == "application/x-tgstoryboardmap") {
            auto parsed_document = td->documents_manager_->on_get_document(std::move(document), owner_dialog_id,
                                                                           is_self_destructing, false);
            if (parsed_document.is_empty() || parsed_document.type != Document::Type::General) {
              LOG(ERROR) << "Receive invalid storyboard map file " << parsed_document;
            } else {
              storyboard_map_file_ids.push_back(parsed_document.file_id);
            }
            continue;
          }
          auto parsed_alt_document = td->documents_manager_->on_get_document(
              std::move(document), owner_dialog_id, is_self_destructing, false, nullptr, Document::Type::Video);
          if (parsed_alt_document.is_empty() || parsed_alt_document.type != Document::Type::Video) {
            LOG(ERROR) << "Receive invalid alternative video " << parsed_alt_document;
          } else {
            alternative_file_ids.push_back(parsed_alt_document.file_id);
          }
        }
      }
      Photo video_cover;
      if (media->video_cover_ != nullptr) {
        video_cover = get_photo(td, std::move(media->video_cover_), owner_dialog_id,
                                is_self_destructing ? FileType::SelfDestructingPhoto : FileType::Photo);
      }
      return get_document_message_content(
          td, telegram_api::move_object_as<telegram_api::document>(document_ptr), owner_dialog_id, is_self_destructing,
          std::move(message_text), is_content_read, !media->nopremium_, media->spoiler_,
          std::move(alternative_file_ids), std::move(hls_file_ids), std::move(storyboard_file_ids),
          std::move(storyboard_map_file_ids), std::move(video_cover), media->video_timestamp_, nullptr);
    }
    case telegram_api::messageMediaGame::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaGame>(media_ptr);

      auto m = make_unique<MessageGame>(
          Game(td, via_bot_user_id, std::move(media->game_), std::move(message_text), owner_dialog_id));
      if (m->game.is_empty()) {
        message_text = m->game.get_text();
        break;
      }
      return std::move(m);
    }
    case telegram_api::messageMediaInvoice::ID:
      return td::make_unique<MessageInvoice>(
          InputInvoice(telegram_api::move_object_as<telegram_api::messageMediaInvoice>(media_ptr), td, owner_dialog_id,
                       std::move(message_text)));
    case telegram_api::messageMediaWebPage::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaWebPage>(media_ptr);
      string web_page_url;
      if (media->manual_ || media->force_small_media_ || media->force_large_media_) {
        web_page_url = WebPagesManager::get_web_page_url(media->webpage_);
        if (web_page_url.empty()) {
          LOG(ERROR) << "Have no URL in " << to_string(media);
        }
      } else if (td->auth_manager_->is_bot()) {
        web_page_url = WebPagesManager::get_web_page_url(media->webpage_);
      }
      auto web_page_id = td->web_pages_manager_->on_get_web_page(std::move(media->webpage_), owner_dialog_id);
      return td::make_unique<MessageText>(std::move(message_text), web_page_id, media->force_small_media_,
                                          media->force_large_media_, media->safe_, std::move(web_page_url));
    }
    case telegram_api::messageMediaPoll::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaPoll>(media_ptr);
      auto poll_id =
          td->poll_manager_->on_get_poll(PollId(), std::move(media->poll_), std::move(media->results_), source);
      if (!poll_id.is_valid()) {
        break;
      }
      unique_ptr<MessageContent> attached_media;
      if (media->attached_media_ != nullptr) {
        attached_media =
            get_message_content(td, FormattedText(), nullptr, std::move(media->attached_media_), owner_dialog_id,
                                message_date, is_content_read, via_bot_user_id, nullptr, nullptr, "messageMediaPoll");
        if (!is_allowed_poll_content(attached_media->get_type())) {
          LOG(ERROR) << "Receive " << attached_media->get_type() << " in a poll";
          attached_media = nullptr;
        }
      }
      return make_unique<MessagePoll>(poll_id, std::move(message_text), std::move(attached_media));
    }
    case telegram_api::messageMediaStory::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaStory>(media_ptr);
      auto dialog_id = DialogId(media->peer_);
      auto story_id = StoryId(media->id_);
      auto story_full_id = StoryFullId(dialog_id, story_id);
      if (!story_full_id.is_server()) {
        LOG(ERROR) << "Receive " << to_string(media);
        break;
      }
      if (media->story_ != nullptr && !td->auth_manager_->is_bot()) {
        auto actual_story_id = td->story_manager_->on_get_story(dialog_id, std::move(media->story_));
        if (story_id != actual_story_id) {
          LOG(ERROR) << "Receive " << actual_story_id << " instead of " << story_id;
        }
      }
      td->dialog_manager_->force_create_dialog(dialog_id, "messageMediaStory", true);
      return make_unique<MessageStory>(story_full_id, media->via_mention_);
    }
    case telegram_api::messageMediaGiveaway::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaGiveaway>(media_ptr);
      vector<ChannelId> channel_ids;
      for (auto channel : media->channels_) {
        ChannelId channel_id(channel);
        if (channel_id.is_valid()) {
          channel_ids.push_back(channel_id);
          td->dialog_manager_->force_create_dialog(DialogId(channel_id), "messageMediaGiveaway", true);
        }
      }
      if (channel_ids.empty() || media->quantity_ <= 0 || (media->months_ <= 0 && media->stars_ <= 0) ||
          media->until_date_ <= 0) {
        if (message_date >= 1700000000) {  // approximate release date
          LOG(ERROR) << "Receive " << to_string(media);
        }
        break;
      }
      auto boosted_channel_id = channel_ids[0];
      channel_ids.erase(channel_ids.begin());
      return td::make_unique<MessageGiveaway>(
          GiveawayParameters{boosted_channel_id, std::move(channel_ids), media->only_new_subscribers_,
                             media->winners_are_visible_, media->until_date_, std::move(media->countries_iso2_),
                             std::move(media->prize_description_)},
          media->quantity_, media->months_, StarManager::get_star_count(media->stars_));
    }
    case telegram_api::messageMediaGiveawayResults::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaGiveawayResults>(media_ptr);
      auto giveaway_message_id = MessageId(ServerMessageId(media->launch_msg_id_));
      auto boosted_channel_id = ChannelId(media->channel_id_);
      if (!giveaway_message_id.is_valid() || !boosted_channel_id.is_valid() || media->additional_peers_count_ < 0 ||
          (media->months_ <= 0 && media->stars_ <= 0) || media->until_date_ <= 0 || media->winners_count_ < 0 ||
          media->unclaimed_count_ < 0) {
        LOG(ERROR) << "Receive " << to_string(media);
        break;
      }
      td->dialog_manager_->force_create_dialog(DialogId(boosted_channel_id), "messageMediaGiveawayResults", true);
      vector<UserId> winner_user_ids;
      for (auto winner : media->winners_) {
        UserId winner_user_id(winner);
        if (winner_user_id.is_valid()) {
          winner_user_ids.push_back(winner_user_id);
        } else {
          LOG(ERROR) << "Receive " << to_string(media);
          break;
        }
      }
      return td::make_unique<MessageGiveawayWinners>(
          giveaway_message_id, boosted_channel_id, media->additional_peers_count_, media->months_,
          StarManager::get_star_count(media->stars_), std::move(media->prize_description_), media->until_date_,
          media->only_new_subscribers_, media->refunded_, media->winners_count_, media->unclaimed_count_,
          std::move(winner_user_ids));
    }
    case telegram_api::messageMediaPaidMedia::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaPaidMedia>(media_ptr);
      auto extended_media = transform(std::move(media->extended_media_), [&](auto &&extended_media) {
        return MessageExtendedMedia(td, std::move(extended_media), owner_dialog_id);
      });
      return td::make_unique<MessagePaidMedia>(std::move(extended_media), std::move(message_text),
                                               StarManager::get_star_count(media->stars_amount_), string());
    }
    case telegram_api::messageMediaToDo::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaToDo>(media_ptr);
      auto completions = transform(std::move(media->completions_),
                                   [](auto &&completion) { return ToDoCompletion(std::move(completion)); });
      td::remove_if(completions, [](const auto &completion) { return !completion.is_valid(); });
      return td::make_unique<MessageToDoList>(ToDoList(td->user_manager_.get(), std::move(media->todo_), message_date),
                                              std::move(completions));
    }
    case telegram_api::messageMediaWidget::ID: {
      auto media = telegram_api::move_object_as<telegram_api::messageMediaWidget>(media_ptr);
      auto html = WidgetManager::get_widget_html(media->payload_.as_slice());
      if (html.empty()) {
        LOG(ERROR) << "Receive invalid widget payload";
        return make_unique<MessageUnsupported>();
      }
      return td::make_unique<MessageWidget>(max(0, media->width_), max(0, media->height_), std::move(html),
                                            std::move(media->public_data_), media->public_data_hash_,
                                            std::move(media->chat_data_), media->widget_id_, std::move(message_text),
                                            media->is_copy_, media->can_query_, media->background_query_);
    }
    case telegram_api::messageMediaUnsupported::ID:
      return make_unique<MessageUnsupported>();
    case telegram_api::messageMediaVideoStream::ID:
      LOG(ERROR) << "Receive " << to_string(media_ptr);
      return make_unique<MessageUnsupported>();
    default:
      UNREACHABLE();
  }

  // explicit empty media message
  if (disable_web_page_preview != nullptr && !get_first_url(message_text).empty()) {
    *disable_web_page_preview = true;
  }
  return td::make_unique<MessageText>(std::move(message_text), WebPageId(), false, false, false, string());
}

unique_ptr<MessageContent> dup_message_content(Td *td, DialogId dialog_id, const MessageContent *content,
                                               MessageContentDupType type, bool is_via_bot,
                                               MessageCopyOptions &&copy_options) {
  CHECK(content != nullptr);
  if (copy_options.send_copy) {
    CHECK(type == MessageContentDupType::Copy || type == MessageContentDupType::ServerCopy);
  }
  if (type != MessageContentDupType::Forward && type != MessageContentDupType::SendViaBot &&
      type != MessageContentDupType::SendQuickReply &&
      !can_message_content_have_input_media(td, content, type == MessageContentDupType::ServerCopy)) {
    return nullptr;
  }

  bool to_secret = dialog_id.get_type() == DialogType::SecretChat;
  if (to_secret && !can_send_message_content_to_secret_chat(content->get_type())) {
    return nullptr;
  }
  auto fix_file_id = [dialog_id, to_secret, file_manager = td->file_manager_.get()](FileId file_id) {
    auto file_view = file_manager->get_file_view(file_id);
    if (to_secret && !file_view.is_encrypted_secret()) {
      return file_manager->copy_file_id(file_id, FileType::Encrypted, dialog_id, "copy message content to secret");
    }
    return file_id;
  };

  auto replace_caption = (type == MessageContentDupType::Copy || type == MessageContentDupType::ServerCopy) &&
                         copy_options.replace_caption;
  switch (content->get_type()) {
    case MessageContentType::Animation: {
      auto result = make_unique<MessageAnimation>(*static_cast<const MessageAnimation *>(content));
      if (replace_caption) {
        result->caption = std::move(copy_options.new_caption);
      }
      auto file_id = fix_file_id(result->file_id);
      if (file_id != result->file_id) {
        result->file_id = td->animations_manager_->dup_animation(file_id, result->file_id);
      }
      return std::move(result);
    }
    case MessageContentType::Audio: {
      auto result = make_unique<MessageAudio>(*static_cast<const MessageAudio *>(content));
      if (replace_caption) {
        result->caption = std::move(copy_options.new_caption);
      }
      auto file_id = fix_file_id(result->file_id);
      if (file_id != result->file_id) {
        result->file_id = td->audios_manager_->dup_audio(file_id, result->file_id);
      }
      return std::move(result);
    }
    case MessageContentType::Contact:
      return make_unique<MessageContact>(*static_cast<const MessageContact *>(content));
    case MessageContentType::Dice: {
      auto old_content = static_cast<const MessageDice *>(content);
      if (old_content->is_stake) {
        switch (type) {
          case MessageContentDupType::Send:
            return td::make_unique<MessageDice>(old_content->emoji, 0, true, old_content->seed, old_content->state_hash,
                                                old_content->stake_ton_count, 0);
          case MessageContentDupType::SendViaBot:
            UNREACHABLE();
            break;
          case MessageContentDupType::SendQuickReply:
          case MessageContentDupType::Forward:
          case MessageContentDupType::ServerCopy:
            return td::make_unique<MessageDice>(old_content->emoji, old_content->dice_value, true, old_content->seed,
                                                old_content->state_hash, old_content->stake_ton_count,
                                                old_content->prize_ton_count);
          case MessageContentDupType::Copy:
            // copy as a regular dice
            break;
          default:
            UNREACHABLE();
        }
      }
      return td::make_unique<MessageDice>(old_content->emoji,
                                          type != MessageContentDupType::Forward ? 0 : old_content->dice_value, false,
                                          string(), string(), 0, 0);
    }
    case MessageContentType::Document: {
      auto result = make_unique<MessageDocument>(*static_cast<const MessageDocument *>(content));
      if (replace_caption) {
        result->caption = std::move(copy_options.new_caption);
      }
      auto file_id = fix_file_id(result->file_id);
      if (file_id != result->file_id) {
        result->file_id = td->documents_manager_->dup_document(file_id, result->file_id);
      }
      return std::move(result);
    }
    case MessageContentType::Game:
      return make_unique<MessageGame>(*static_cast<const MessageGame *>(content));
    case MessageContentType::Giveaway:
      if (type != MessageContentDupType::Forward) {
        return nullptr;
      }
      return make_unique<MessageGiveaway>(*static_cast<const MessageGiveaway *>(content));
    case MessageContentType::GiveawayWinners:
      if (type != MessageContentDupType::Forward) {
        return nullptr;
      }
      return make_unique<MessageGiveawayWinners>(*static_cast<const MessageGiveawayWinners *>(content));
    case MessageContentType::Invoice:
      if (type == MessageContentDupType::Copy) {
        return nullptr;
      }
      return make_unique<MessageInvoice>(*static_cast<const MessageInvoice *>(content));
    case MessageContentType::LiveLocation:
      if (!to_secret && (type == MessageContentDupType::Send || type == MessageContentDupType::SendViaBot ||
                         type == MessageContentDupType::SendQuickReply)) {
        return make_unique<MessageLiveLocation>(*static_cast<const MessageLiveLocation *>(content));
      } else {
        return make_unique<MessageLocation>(Location(static_cast<const MessageLiveLocation *>(content)->location));
      }
    case MessageContentType::Location:
      return make_unique<MessageLocation>(*static_cast<const MessageLocation *>(content));
    case MessageContentType::PaidMedia: {
      if (type == MessageContentDupType::Copy || type == MessageContentDupType::ServerCopy) {
        return nullptr;
      }
      CHECK(!to_secret);
      auto result = make_unique<MessagePaidMedia>(*static_cast<const MessagePaidMedia *>(content));
      if (replace_caption) {
        result->caption = std::move(copy_options.new_caption);
      }
      return std::move(result);
    }
    case MessageContentType::Photo: {
      auto result = make_unique<MessagePhoto>(*static_cast<const MessagePhoto *>(content));
      if (replace_caption) {
        result->caption = std::move(copy_options.new_caption);
      }

      CHECK(!result->photo.photos.empty());
      if (!to_secret) {
        return std::move(result);
      }

      result->photo = dup_photo(result->photo);
      result->photo.photos.back().file_id = fix_file_id(result->photo.photos.back().file_id);
      result->video_file_id = FileId();
      return std::move(result);
    }
    case MessageContentType::Poll: {
      auto message_poll = static_cast<const MessagePoll *>(content);
      auto poll_id = message_poll->poll_id;
      if (type == MessageContentDupType::Copy || type == MessageContentDupType::ServerCopy) {
        poll_id = td->poll_manager_->dup_poll(dialog_id, poll_id);
      }
      unique_ptr<MessageContent> attached_media;
      if (message_poll->attached_media != nullptr) {
        attached_media = dup_message_content(td, dialog_id, message_poll->attached_media.get(), type, is_via_bot,
                                             MessageCopyOptions(copy_options.send_copy, false));
      }
      return make_unique<MessagePoll>(poll_id, FormattedText(message_poll->caption), std::move(attached_media));
    }
    case MessageContentType::RichText: {
      CHECK(!to_secret);
      const auto *message_rich_text = static_cast<const MessageRichText *>(content);
      return make_unique<MessageRichText>(message_rich_text->rich_message.clone(td, dialog_id, type, is_via_bot));
    }
    case MessageContentType::Sticker: {
      auto result = make_unique<MessageSticker>(*static_cast<const MessageSticker *>(content));
      result->is_premium = td->option_manager_->get_option_boolean("is_premium");
      if (to_secret && !td->stickers_manager_->has_secret_input_media(result->file_id)) {
        auto file_id = fix_file_id(result->file_id);
        if (file_id != result->file_id) {
          result->file_id = td->stickers_manager_->dup_sticker(file_id, result->file_id);
        }
      }
      return std::move(result);
    }
    case MessageContentType::Story:
      return make_unique<MessageStory>(static_cast<const MessageStory *>(content)->story_full_id, false);
    case MessageContentType::Text: {
      auto result = td::make_unique<MessageText>(*static_cast<const MessageText *>(content));
      if (type == MessageContentDupType::Copy || type == MessageContentDupType::ServerCopy) {
        remove_unallowed_entities(td, result->text, dialog_id);
      }
      return std::move(result);
    }
    case MessageContentType::ToDoList: {
      auto result = make_unique<MessageToDoList>(*static_cast<const MessageToDoList *>(content));
      if (type == MessageContentDupType::Copy || type == MessageContentDupType::ServerCopy ||
          type == MessageContentDupType::SendQuickReply) {
        result->completions.clear();
      }
      return result;
    }
    case MessageContentType::Unsupported:
      if (type == MessageContentDupType::SendViaBot || type == MessageContentDupType::SendQuickReply) {
        return make_unique<MessageUnsupported>();
      }
      return nullptr;
    case MessageContentType::Venue:
      return make_unique<MessageVenue>(*static_cast<const MessageVenue *>(content));
    case MessageContentType::Video: {
      auto result = make_unique<MessageVideo>(*static_cast<const MessageVideo *>(content));
      if (replace_caption) {
        result->caption = std::move(copy_options.new_caption);
      }
      auto file_id = fix_file_id(result->file_id);
      if (file_id != result->file_id) {
        result->file_id = td->videos_manager_->dup_video(file_id, result->file_id);
      }
      return std::move(result);
    }
    case MessageContentType::VideoNote: {
      auto result = make_unique<MessageVideoNote>(*static_cast<const MessageVideoNote *>(content));
      result->is_viewed = false;
      auto file_id = fix_file_id(result->file_id);
      if (file_id != result->file_id) {
        result->file_id = td->video_notes_manager_->dup_video_note(file_id, result->file_id);
      }
      return std::move(result);
    }
    case MessageContentType::VoiceNote: {
      auto result = make_unique<MessageVoiceNote>(*static_cast<const MessageVoiceNote *>(content));
      if (replace_caption) {
        result->caption = std::move(copy_options.new_caption);
      }
      result->is_listened = false;
      auto file_id = fix_file_id(result->file_id);
      if (file_id != result->file_id) {
        result->file_id = td->voice_notes_manager_->dup_voice_note(file_id, result->file_id);
      }
      return std::move(result);
    }
    case MessageContentType::Widget: {
      if (type == MessageContentDupType::Copy || type == MessageContentDupType::ServerCopy) {
        return nullptr;
      }
      auto result = make_unique<MessageWidget>(*static_cast<const MessageWidget *>(content));
      if (replace_caption) {
        result->caption = std::move(copy_options.new_caption);
      }
      if (type == MessageContentDupType::Forward) {
        result->chat_data.clear();
        result->is_copy = true;
        result->can_query = false;
        result->background_query = false;
      }
      return std::move(result);
    }
    case MessageContentType::ChatCreate:
    case MessageContentType::ChatChangeTitle:
    case MessageContentType::ChatChangePhoto:
    case MessageContentType::ChatDeletePhoto:
    case MessageContentType::ChatDeleteHistory:
    case MessageContentType::ChatAddUsers:
    case MessageContentType::ChatJoinedByLink:
    case MessageContentType::ChatDeleteUser:
    case MessageContentType::ChatMigrateTo:
    case MessageContentType::ChannelCreate:
    case MessageContentType::ChannelMigrateFrom:
    case MessageContentType::PinMessage:
    case MessageContentType::GameScore:
    case MessageContentType::ScreenshotTaken:
    case MessageContentType::ChatSetTtl:
    case MessageContentType::Call:
    case MessageContentType::PaymentSuccessful:
    case MessageContentType::ContactRegistered:
    case MessageContentType::ExpiredPhoto:
    case MessageContentType::ExpiredVideo:
    case MessageContentType::CustomServiceAction:
    case MessageContentType::WebsiteConnected:
    case MessageContentType::PassportDataSent:
    case MessageContentType::PassportDataReceived:
    case MessageContentType::ProximityAlertTriggered:
    case MessageContentType::GroupCall:
    case MessageContentType::InviteToGroupCall:
    case MessageContentType::ChatSetTheme:
    case MessageContentType::WebViewDataSent:
    case MessageContentType::WebViewDataReceived:
    case MessageContentType::GiftPremium:
    case MessageContentType::TopicCreate:
    case MessageContentType::TopicEdit:
    case MessageContentType::SuggestProfilePhoto:
    case MessageContentType::WriteAccessAllowed:
    case MessageContentType::RequestedDialog:
    case MessageContentType::WebViewWriteAccessAllowed:
    case MessageContentType::SetBackground:
    case MessageContentType::WriteAccessAllowedByRequest:
    case MessageContentType::GiftCode:
    case MessageContentType::GiveawayLaunch:
    case MessageContentType::GiveawayResults:
    case MessageContentType::ExpiredVideoNote:
    case MessageContentType::ExpiredVoiceNote:
    case MessageContentType::BoostApply:
    case MessageContentType::DialogShared:
    case MessageContentType::PaymentRefunded:
    case MessageContentType::GiftStars:
    case MessageContentType::PrizeStars:
    case MessageContentType::StarGift:
    case MessageContentType::StarGiftUnique:
    case MessageContentType::PaidMessagesRefunded:
    case MessageContentType::PaidMessagesPrice:
    case MessageContentType::ConferenceCall:
    case MessageContentType::TodoCompletions:
    case MessageContentType::TodoAppendTasks:
    case MessageContentType::GiftTon:
    case MessageContentType::SuggestedPostSuccess:
    case MessageContentType::SuggestedPostRefund:
    case MessageContentType::SuggestedPostApproval:
    case MessageContentType::SuggestBirthday:
    case MessageContentType::StarGiftPurchaseOffer:
    case MessageContentType::StarGiftPurchaseOfferDeclined:
    case MessageContentType::NewCreatorPending:
    case MessageContentType::ChangeCreator:
    case MessageContentType::NoForwardsToggle:
    case MessageContentType::NoForwardsRequest:
    case MessageContentType::ManagedBotCreated:
    case MessageContentType::PollAppendAnswer:
    case MessageContentType::PollDeleteAnswer:
    case MessageContentType::ChangeCommunity:
    case MessageContentType::ChatJoinedViaCommunity:
    case MessageContentType::GramTransfer:
    case MessageContentType::WalletTonConnectRequest:
    case MessageContentType::UnpaidMessagesAllowedByLink:
    case MessageContentType::StarGiftOnchainOffer:
    case MessageContentType::BotInvite:
      return nullptr;
    default:
      UNREACHABLE();
  }
  UNREACHABLE();
  return nullptr;
}

unique_ptr<MessageContent> get_action_message_content(Td *td, tl_object_ptr<telegram_api::MessageAction> &&action_ptr,
                                                      DialogId owner_dialog_id, int32 message_date,
                                                      const RepliedMessageInfo &replied_message_info,
                                                      bool is_business_message) {
  CHECK(action_ptr != nullptr);
  if (is_business_message) {
    switch (action_ptr->get_id()) {
      case telegram_api::messageActionEmpty::ID:
      case telegram_api::messageActionChatCreate::ID:
      case telegram_api::messageActionChatEditTitle::ID:
      case telegram_api::messageActionChatEditPhoto::ID:
      case telegram_api::messageActionChatDeletePhoto::ID:
      case telegram_api::messageActionChatAddUser::ID:
      case telegram_api::messageActionChatJoinedByLink::ID:
      case telegram_api::messageActionChatDeleteUser::ID:
      case telegram_api::messageActionChatMigrateTo::ID:
      case telegram_api::messageActionChannelCreate::ID:
      case telegram_api::messageActionChannelMigrateFrom::ID:
      case telegram_api::messageActionSecureValuesSentMe::ID:
      case telegram_api::messageActionGroupCall::ID:
      case telegram_api::messageActionInviteToGroupCall::ID:
      case telegram_api::messageActionGroupCallScheduled::ID:
      case telegram_api::messageActionChatJoinedByRequest::ID:
      case telegram_api::messageActionWebViewDataSentMe::ID:
      case telegram_api::messageActionGiveawayLaunch::ID:
      case telegram_api::messageActionGiveawayResults::ID:
      case telegram_api::messageActionBoostApply::ID:
      case telegram_api::messageActionPaidMessagesPrice::ID:
      case telegram_api::messageActionSuggestedPostApproval::ID:
      case telegram_api::messageActionSuggestedPostSuccess::ID:
      case telegram_api::messageActionSuggestedPostRefund::ID:
      case telegram_api::messageActionNewCreatorPending::ID:
      case telegram_api::messageActionChangeCreator::ID:
      case telegram_api::messageActionChatJoinedViaCommunity::ID:
      case telegram_api::messageActionWalletTonConnectRequest::ID:
        LOG(ERROR) << "Receive business " << to_string(action_ptr);
        break;
      case telegram_api::messageActionHistoryClear::ID:
      case telegram_api::messageActionPinMessage::ID:
      case telegram_api::messageActionGameScore::ID:
      case telegram_api::messageActionPhoneCall::ID:
      case telegram_api::messageActionPaymentSent::ID:
      case telegram_api::messageActionPaymentSentMe::ID:
      case telegram_api::messageActionScreenshotTaken::ID:
      case telegram_api::messageActionCustomAction::ID:
      case telegram_api::messageActionContactSignUp::ID:
      case telegram_api::messageActionGeoProximityReached::ID:
      case telegram_api::messageActionSetMessagesTTL::ID:
      case telegram_api::messageActionSetChatTheme::ID:
      case telegram_api::messageActionGiftPremium::ID:
      case telegram_api::messageActionSuggestProfilePhoto::ID:
      case telegram_api::messageActionSetChatWallPaper::ID:
      case telegram_api::messageActionGiftCode::ID:
      case telegram_api::messageActionRequestedPeerSentMe::ID:
      case telegram_api::messageActionPaymentRefunded::ID:
      case telegram_api::messageActionGiftStars::ID:
      case telegram_api::messageActionPrizeStars::ID:
      case telegram_api::messageActionStarGift::ID:
      case telegram_api::messageActionStarGiftUnique::ID:
      case telegram_api::messageActionPaidMessagesRefunded::ID:
      case telegram_api::messageActionConferenceCall::ID:
      case telegram_api::messageActionTodoCompletions::ID:
      case telegram_api::messageActionTodoAppendTasks::ID:
      case telegram_api::messageActionGiftTon::ID:
      case telegram_api::messageActionSuggestBirthday::ID:
      case telegram_api::messageActionStarGiftPurchaseOffer::ID:
      case telegram_api::messageActionStarGiftPurchaseOfferDeclined::ID:
      case telegram_api::messageActionNoForwardsToggle::ID:
      case telegram_api::messageActionNoForwardsRequest::ID:
      case telegram_api::messageActionPollAppendAnswer::ID:
      case telegram_api::messageActionPollDeleteAnswer::ID:
      case telegram_api::messageActionGramTransfer::ID:
      case telegram_api::messageActionNoPaidMessagesTokenUsed::ID:
      case telegram_api::messageActionStarGiftOnchainOffer::ID:
        // ok
        break;
      case telegram_api::messageActionBotAllowed::ID:
      case telegram_api::messageActionSecureValuesSent::ID:
      case telegram_api::messageActionWebViewDataSent::ID:
      case telegram_api::messageActionTopicCreate::ID:
      case telegram_api::messageActionTopicEdit::ID:
      case telegram_api::messageActionRequestedPeer::ID:
      case telegram_api::messageActionManagedBotCreated::ID:
      case telegram_api::messageActionChangeCommunity::ID:
      case telegram_api::messageActionBotInvite::ID:
        // ok in chats with bots
        if (owner_dialog_id.get_type() == DialogType::User) {
          auto user_id = owner_dialog_id.get_user_id();
          if (!td->user_manager_->is_user_bot(user_id) && !td->user_manager_->is_user_deleted(user_id)) {
            LOG(ERROR) << "Receive in " << owner_dialog_id << " business " << to_string(action_ptr);
          }
        } else {
          LOG(ERROR) << "Receive in " << owner_dialog_id << " business " << to_string(action_ptr);
        }
        break;
      default:
        UNREACHABLE();
    }
  }
  switch (action_ptr->get_id()) {
    case telegram_api::messageActionHistoryClear::ID:
    case telegram_api::messageActionPinMessage::ID:
    case telegram_api::messageActionGameScore::ID:
    case telegram_api::messageActionPaymentSent::ID:
    case telegram_api::messageActionPaymentSentMe::ID:
    case telegram_api::messageActionGeoProximityReached::ID:
    case telegram_api::messageActionTopicEdit::ID:
    case telegram_api::messageActionSetChatWallPaper::ID:
    case telegram_api::messageActionGiveawayResults::ID:
    case telegram_api::messageActionRequestedPeerSentMe::ID:
    case telegram_api::messageActionRequestedPeer::ID:
    case telegram_api::messageActionStarGiftUnique::ID:
    case telegram_api::messageActionTodoCompletions::ID:
    case telegram_api::messageActionTodoAppendTasks::ID:
    case telegram_api::messageActionSuggestedPostApproval::ID:
    case telegram_api::messageActionSuggestedPostSuccess::ID:
    case telegram_api::messageActionSuggestedPostRefund::ID:
    case telegram_api::messageActionStarGiftPurchaseOfferDeclined::ID:
    case telegram_api::messageActionNoForwardsToggle::ID:
    case telegram_api::messageActionPollAppendAnswer::ID:
    case telegram_api::messageActionPollDeleteAnswer::ID:
    case telegram_api::messageActionStarGiftOnchainOffer::ID:
      // ok
      break;
    default:
      if (!replied_message_info.is_empty()) {
        LOG(ERROR) << "Receive " << replied_message_info << " with " << to_string(action_ptr);
      }
  }
  switch (action_ptr->get_id()) {
    case telegram_api::messageActionEmpty::ID:
      LOG(ERROR) << "Receive empty message action in " << owner_dialog_id;
      break;
    case telegram_api::messageActionChatCreate::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionChatCreate>(action_ptr);

      vector<UserId> participant_user_ids;
      participant_user_ids.reserve(action->users_.size());
      for (auto &user : action->users_) {
        UserId user_id(user);
        if (user_id.is_valid()) {
          participant_user_ids.push_back(user_id);
        } else {
          LOG(ERROR) << "Receive messageActionChatCreate with invalid " << user_id << " in " << owner_dialog_id;
        }
      }

      return td::make_unique<MessageChatCreate>(std::move(action->title_), std::move(participant_user_ids));
    }
    case telegram_api::messageActionChatEditTitle::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionChatEditTitle>(action_ptr);
      return td::make_unique<MessageChatChangeTitle>(std::move(action->title_));
    }
    case telegram_api::messageActionChatEditPhoto::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionChatEditPhoto>(action_ptr);
      auto photo = get_photo(td, std::move(action->photo_), owner_dialog_id);
      if (photo.is_empty()) {
        break;
      }
      return make_unique<MessageChatChangePhoto>(std::move(photo));
    }
    case telegram_api::messageActionChatDeletePhoto::ID:
      return make_unique<MessageChatDeletePhoto>();
    case telegram_api::messageActionHistoryClear::ID:
      return make_unique<MessageChatDeleteHistory>();
    case telegram_api::messageActionChatAddUser::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionChatAddUser>(action_ptr);

      vector<UserId> user_ids;
      user_ids.reserve(action->users_.size());
      for (auto &user : action->users_) {
        UserId user_id(user);
        if (user_id.is_valid()) {
          user_ids.push_back(user_id);
        } else {
          LOG(ERROR) << "Receive messageActionChatAddUser with invalid " << user_id << " in " << owner_dialog_id;
        }
      }

      return td::make_unique<MessageChatAddUsers>(std::move(user_ids));
    }
    case telegram_api::messageActionChatJoinedByLink::ID:
      return make_unique<MessageChatJoinedByLink>(false);
    case telegram_api::messageActionChatDeleteUser::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionChatDeleteUser>(action_ptr);

      UserId user_id(action->user_id_);
      if (!user_id.is_valid()) {
        LOG(ERROR) << "Receive messageActionChatDeleteUser with invalid " << user_id << " in " << owner_dialog_id;
        break;
      }

      return make_unique<MessageChatDeleteUser>(user_id);
    }
    case telegram_api::messageActionChatMigrateTo::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionChatMigrateTo>(action_ptr);

      ChannelId migrated_to_channel_id(action->channel_id_);
      if (!migrated_to_channel_id.is_valid()) {
        LOG(ERROR) << "Receive messageActionChatMigrateTo with invalid " << migrated_to_channel_id << " in "
                   << owner_dialog_id;
        break;
      }

      return make_unique<MessageChatMigrateTo>(migrated_to_channel_id);
    }
    case telegram_api::messageActionChannelCreate::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionChannelCreate>(action_ptr);
      return td::make_unique<MessageChannelCreate>(std::move(action->title_));
    }
    case telegram_api::messageActionChannelMigrateFrom::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionChannelMigrateFrom>(action_ptr);
      ChatId chat_id(action->chat_id_);
      LOG_IF(ERROR, !chat_id.is_valid()) << "Receive messageActionChannelMigrateFrom with invalid " << chat_id << " in "
                                         << owner_dialog_id;

      return td::make_unique<MessageChannelMigrateFrom>(std::move(action->title_), chat_id);
    }
    case telegram_api::messageActionPinMessage::ID: {
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid()) {
        // possible in basic groups
        LOG(INFO) << "Receive pinned message with " << reply_to_message_id << " in " << owner_dialog_id;
        reply_to_message_id = MessageId();
      }
      return make_unique<MessagePinMessage>(reply_to_message_id);
    }
    case telegram_api::messageActionGameScore::ID: {
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid()) {
        // possible in basic groups
        LOG(INFO) << "Receive game score with " << reply_to_message_id << " in " << owner_dialog_id;
        reply_to_message_id = MessageId();
      }
      auto action = telegram_api::move_object_as<telegram_api::messageActionGameScore>(action_ptr);
      return make_unique<MessageGameScore>(reply_to_message_id, action->game_id_, action->score_);
    }
    case telegram_api::messageActionPhoneCall::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionPhoneCall>(action_ptr);
      auto duration = action->duration_;
      if (duration < 0) {
        LOG(ERROR) << "Receive invalid " << oneline(to_string(action));
        break;
      }
      auto call_access_hash = CallActor::get_recent_call_access_hash(action->call_id_);
      return make_unique<MessageCall>(action->call_id_, call_access_hash, duration,
                                      get_call_discard_reason(action->reason_), action->video_);
    }
    case telegram_api::messageActionPaymentSent::ID: {
      if (!is_business_message && td->auth_manager_->is_bot()) {
        LOG(ERROR) << "Receive MessageActionPaymentSent in " << owner_dialog_id;
        break;
      }
      auto action = telegram_api::move_object_as<telegram_api::messageActionPaymentSent>(action_ptr);
      auto message_full_id = replied_message_info.get_reply_message_full_id(DialogId(), true);
      if (!message_full_id.get_message_id().is_valid()) {
        if (message_full_id.get_message_id() != MessageId()) {
          LOG(ERROR) << "Receive successful payment message with " << message_full_id << " in " << owner_dialog_id;
        }
        message_full_id = {};
      }
      if (action->total_amount_ <= 0 || !check_currency_amount(action->total_amount_)) {
        LOG(ERROR) << "Receive invalid total amount " << action->total_amount_;
        action->total_amount_ = 0;
      }
      return td::make_unique<MessagePaymentSuccessful>(
          message_full_id.get_dialog_id(), message_full_id.get_message_id(), std::move(action->currency_),
          action->total_amount_, std::move(action->invoice_slug_), action->subscription_until_date_,
          action->recurring_used_, action->recurring_init_);
    }
    case telegram_api::messageActionPaymentSentMe::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionPaymentSentMe>(action_ptr);
      // ignore replied_message_info
      if (action->charge_->id_.empty() && action->charge_->provider_charge_id_.empty()) {
        LOG(ERROR) << "Receive successful payment message without charge identifiers in " << owner_dialog_id;
        break;
      }
      if (action->total_amount_ <= 0 || !check_currency_amount(action->total_amount_)) {
        LOG(ERROR) << "Receive invalid total amount " << action->total_amount_;
        action->total_amount_ = 0;
      }
      auto result = td::make_unique<MessagePaymentSuccessful>(DialogId(), MessageId(), std::move(action->currency_),
                                                              action->total_amount_, action->payload_.as_slice().str(),
                                                              action->subscription_until_date_, action->recurring_used_,
                                                              action->recurring_init_);
      result->shipping_option_id = std::move(action->shipping_option_id_);
      result->order_info = get_order_info(std::move(action->info_));
      result->telegram_payment_charge_id = std::move(action->charge_->id_);
      result->provider_payment_charge_id = std::move(action->charge_->provider_charge_id_);
      return std::move(result);
    }
    case telegram_api::messageActionScreenshotTaken::ID:
      return make_unique<MessageScreenshotTaken>();
    case telegram_api::messageActionCustomAction::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionCustomAction>(action_ptr);
      return td::make_unique<MessageCustomServiceAction>(std::move(action->message_));
    }
    case telegram_api::messageActionBotAllowed::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionBotAllowed>(action_ptr);
      if (action->attach_menu_) {
        return td::make_unique<MessageWriteAccessAllowed>();
      }
      if (!action->domain_.empty()) {
        return td::make_unique<MessageWebsiteConnected>(std::move(action->domain_));
      }
      if (action->app_ != nullptr && action->app_->get_id() == telegram_api::botApp::ID) {
        return td::make_unique<MessageWebViewWriteAccessAllowed>(
            WebApp(td, telegram_api::move_object_as<telegram_api::botApp>(action->app_), owner_dialog_id));
      }
      if (action->from_request_) {
        return td::make_unique<MessageWriteAccessAllowedByRequest>();
      }
      break;
    }
    case telegram_api::messageActionSecureValuesSent::ID: {
      LOG_IF(ERROR, td->auth_manager_->is_bot()) << "Receive MessageActionSecureValuesSent in " << owner_dialog_id;
      auto action = telegram_api::move_object_as<telegram_api::messageActionSecureValuesSent>(action_ptr);
      return td::make_unique<MessagePassportDataSent>(get_secure_value_types(action->types_));
    }
    case telegram_api::messageActionSecureValuesSentMe::ID: {
      LOG_IF(ERROR, !td->auth_manager_->is_bot()) << "Receive MessageActionSecureValuesSentMe in " << owner_dialog_id;
      auto action = telegram_api::move_object_as<telegram_api::messageActionSecureValuesSentMe>(action_ptr);
      return td::make_unique<MessagePassportDataReceived>(
          get_encrypted_secure_values(td->file_manager_.get(), std::move(action->values_)),
          get_encrypted_secure_credentials(std::move(action->credentials_)));
    }
    case telegram_api::messageActionContactSignUp::ID:
      if (!is_business_message && td->auth_manager_->is_bot()) {
        LOG(ERROR) << "Receive ContactRegistered in " << owner_dialog_id;
      }
      return td::make_unique<MessageContactRegistered>();
    case telegram_api::messageActionGeoProximityReached::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionGeoProximityReached>(action_ptr);
      DialogId traveler_dialog_id(action->from_id_);
      DialogId watcher_dialog_id(action->to_id_);
      int32 distance = action->distance_;
      if (!traveler_dialog_id.is_valid() || !watcher_dialog_id.is_valid() || distance < 0) {
        LOG(ERROR) << "Receive invalid " << oneline(to_string(action));
        break;
      }
      // ignore replied_message_info

      return make_unique<MessageProximityAlertTriggered>(traveler_dialog_id, watcher_dialog_id, distance);
    }
    case telegram_api::messageActionGroupCall::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionGroupCall>(action_ptr);
      int32 duration = -1;
      if ((action->flags_ & telegram_api::messageActionGroupCall::DURATION_MASK) != 0) {
        duration = action->duration_;
        if (duration < 0) {
          LOG(ERROR) << "Receive invalid " << oneline(to_string(action));
          break;
        }
      }
      return make_unique<MessageGroupCall>(InputGroupCallId(action->call_), duration, -1);
    }
    case telegram_api::messageActionInviteToGroupCall::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionInviteToGroupCall>(action_ptr);

      vector<UserId> user_ids;
      user_ids.reserve(action->users_.size());
      for (auto &user : action->users_) {
        UserId user_id(user);
        if (user_id.is_valid()) {
          user_ids.push_back(user_id);
        } else {
          LOG(ERROR) << "Receive messageActionInviteToGroupCall with invalid " << user_id << " in " << owner_dialog_id;
        }
      }

      return td::make_unique<MessageInviteToGroupCall>(InputGroupCallId(action->call_), std::move(user_ids));
    }
    case telegram_api::messageActionSetMessagesTTL::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionSetMessagesTTL>(action_ptr);
      UserId from_user_id(action->auto_setting_from_);
      if (action->period_ < 0 || !(from_user_id == UserId() || from_user_id.is_valid())) {
        LOG(ERROR) << "Receive invalid " << oneline(to_string(action));
        break;
      }
      return make_unique<MessageChatSetTtl>(action->period_, from_user_id);
    }
    case telegram_api::messageActionGroupCallScheduled::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionGroupCallScheduled>(action_ptr);
      if (action->schedule_date_ <= 0) {
        LOG(ERROR) << "Receive wrong schedule_date = " << action->schedule_date_;
        break;
      }
      return make_unique<MessageGroupCall>(InputGroupCallId(action->call_), -1, action->schedule_date_);
    }
    case telegram_api::messageActionSetChatTheme::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionSetChatTheme>(action_ptr);
      return td::make_unique<MessageChatSetTheme>(ChatTheme(td, std::move(action->theme_)));
    }
    case telegram_api::messageActionChatJoinedByRequest::ID:
      return make_unique<MessageChatJoinedByLink>(true);
    case telegram_api::messageActionWebViewDataSent::ID: {
      if (td->auth_manager_->is_bot()) {
        LOG(ERROR) << "Receive messageActionWebViewDataSent in " << owner_dialog_id;
        break;
      }
      auto action = telegram_api::move_object_as<telegram_api::messageActionWebViewDataSent>(action_ptr);
      return td::make_unique<MessageWebViewDataSent>(std::move(action->text_));
    }
    case telegram_api::messageActionWebViewDataSentMe::ID: {
      if (!td->auth_manager_->is_bot()) {
        LOG(ERROR) << "Receive messageActionWebViewDataSentMe in " << owner_dialog_id;
        break;
      }
      auto action = telegram_api::move_object_as<telegram_api::messageActionWebViewDataSentMe>(action_ptr);
      return td::make_unique<MessageWebViewDataReceived>(std::move(action->text_), std::move(action->data_));
    }
    case telegram_api::messageActionGiftPremium::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionGiftPremium>(action_ptr);
      if (action->amount_ <= 0 || !check_currency_amount(action->amount_)) {
        LOG(ERROR) << "Receive invalid premium gift price " << action->amount_;
        action->amount_ = 0;
      }
      if (action->crypto_currency_.empty()) {
        if (action->crypto_amount_ != 0) {
          LOG(ERROR) << "Receive premium gift crypto price " << action->crypto_amount_ << " without currency";
          action->crypto_amount_ = 0;
        }
      } else if (action->crypto_amount_ <= 0) {
        LOG(ERROR) << "Receive invalid premium gift crypto amount " << action->crypto_amount_;
        action->crypto_amount_ = 0;
      }
      auto text = get_formatted_text(td->user_manager_.get(), std::move(action->message_), true, false,
                                     "messageActionGiftPremium");
      return td::make_unique<MessageGiftPremium>(std::move(text), std::move(action->currency_), action->amount_,
                                                 std::move(action->crypto_currency_), action->crypto_amount_,
                                                 action->days_);
    }
    case telegram_api::messageActionTopicCreate::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionTopicCreate>(action_ptr);
      return td::make_unique<MessageTopicCreate>(std::move(action->title_),
                                                 ForumTopicIcon(action->icon_color_, action->icon_emoji_id_),
                                                 action->title_missing_);
    }
    case telegram_api::messageActionTopicEdit::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionTopicEdit>(action_ptr);
      auto edit_icon_custom_emoji_id = (action->flags_ & telegram_api::messageActionTopicEdit::ICON_EMOJI_ID_MASK) != 0;
      auto edit_is_closed = (action->flags_ & telegram_api::messageActionTopicEdit::CLOSED_MASK) != 0;
      auto edit_is_hidden = (action->flags_ & telegram_api::messageActionTopicEdit::HIDDEN_MASK) != 0;
      // ignore replied_message_info
      return td::make_unique<MessageTopicEdit>(
          ForumTopicEditedData{std::move(action->title_), edit_icon_custom_emoji_id, action->icon_emoji_id_,
                               edit_is_closed, action->closed_, edit_is_hidden, action->hidden_});
    }
    case telegram_api::messageActionSuggestProfilePhoto::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionSuggestProfilePhoto>(action_ptr);
      auto photo = get_photo(td, std::move(action->photo_), owner_dialog_id);
      if (photo.is_empty()) {
        break;
      }
      return make_unique<MessageSuggestProfilePhoto>(std::move(photo));
    }
    case telegram_api::messageActionRequestedPeer::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionRequestedPeer>(action_ptr);
      // ignore replied_message_info
      vector<DialogId> shared_dialog_ids;
      for (const auto &peer : action->peers_) {
        DialogId dialog_id(peer);
        if (dialog_id.is_valid()) {
          shared_dialog_ids.push_back(dialog_id);
        }
      }
      if (shared_dialog_ids.size() > 1) {
        for (auto dialog_id : shared_dialog_ids) {
          if (dialog_id.get_type() != DialogType::User) {
            shared_dialog_ids.clear();
            break;
          }
        }
      }
      if (shared_dialog_ids.empty() || shared_dialog_ids.size() != action->peers_.size()) {
        LOG(ERROR) << "Receive invalid " << oneline(to_string(action));
        break;
      }
      if (!td->auth_manager_->is_bot() && shared_dialog_ids[0].get_type() != DialogType::User) {
        td->dialog_manager_->force_create_dialog(shared_dialog_ids[0], "messageActionRequestedPeer", true);
      }

      return td::make_unique<MessageRequestedDialog>(std::move(shared_dialog_ids), action->button_id_);
    }
    case telegram_api::messageActionSetChatWallPaper::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionSetChatWallPaper>(action_ptr);
      BackgroundInfo background_info(td, std::move(action->wallpaper_), true, false);
      if (!background_info.is_valid()) {
        break;
      }
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid() || !action->same_) {
        reply_to_message_id = MessageId();
      }
      return make_unique<MessageSetBackground>(reply_to_message_id, std::move(background_info), action->for_both_);
    }
    case telegram_api::messageActionGiveawayLaunch::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionGiveawayLaunch>(action_ptr);
      return td::make_unique<MessageGiveawayLaunch>(StarManager::get_star_count(action->stars_));
    }
    case telegram_api::messageActionGiftCode::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionGiftCode>(action_ptr);
      DialogId dialog_id;
      if (action->boost_peer_ != nullptr) {
        dialog_id = DialogId(action->boost_peer_);
        if (!dialog_id.is_valid()) {
          LOG(ERROR) << "Receive invalid " << oneline(to_string(action));
          break;
        }
        if (dialog_id.get_type() != DialogType::User) {
          td->dialog_manager_->force_create_dialog(dialog_id, "messageActionGiftCode", true);
        }
      }
      auto text = get_formatted_text(td->user_manager_.get(), std::move(action->message_), true, false,
                                     "messageActionGiftCode");
      return td::make_unique<MessageGiftCode>(dialog_id, std::move(text), action->days_, std::move(action->currency_),
                                              action->amount_, std::move(action->crypto_currency_),
                                              action->crypto_amount_, action->via_giveaway_, action->unclaimed_,
                                              std::move(action->slug_));
    }
    case telegram_api::messageActionGiveawayResults::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionGiveawayResults>(action_ptr);
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid() && reply_to_message_id != MessageId()) {
        LOG(ERROR) << "Receive giveaway results message with " << reply_to_message_id << " in " << owner_dialog_id;
        reply_to_message_id = MessageId();
      }
      return td::make_unique<MessageGiveawayResults>(reply_to_message_id, action->winners_count_,
                                                     action->unclaimed_count_,
                                                     StarManager::get_star_count(action->stars_));
    }
    case telegram_api::messageActionBoostApply::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionBoostApply>(action_ptr);
      return make_unique<MessageBoostApply>(max(action->boosts_, 0));
    }
    case telegram_api::messageActionRequestedPeerSentMe::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionRequestedPeerSentMe>(action_ptr);
      // ignore replied_message_info
      vector<SharedDialog> shared_dialogs;
      for (auto &peer : action->peers_) {
        SharedDialog shared_dialog(td, std::move(peer));
        if (shared_dialog.is_valid()) {
          shared_dialogs.push_back(std::move(shared_dialog));
        }
      }
      if (shared_dialogs.size() > 1) {
        for (const auto &shared_dialog : shared_dialogs) {
          if (!shared_dialog.is_user()) {
            shared_dialogs.clear();
            break;
          }
        }
      }
      if (shared_dialogs.empty() || shared_dialogs.size() != action->peers_.size()) {
        LOG(ERROR) << "Receive invalid " << oneline(to_string(action));
        break;
      }

      return td::make_unique<MessageDialogShared>(std::move(shared_dialogs), action->button_id_);
    }
    case telegram_api::messageActionPaymentRefunded::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionPaymentRefunded>(action_ptr);
      if (action->total_amount_ <= 0 || !check_currency_amount(action->total_amount_)) {
        LOG(ERROR) << "Receive invalid refunded payment amount " << action->total_amount_;
        action->total_amount_ = 0;
      }
      return td::make_unique<MessagePaymentRefunded>(DialogId(action->peer_), std::move(action->currency_),
                                                     action->total_amount_, action->payload_.as_slice().str(),
                                                     std::move(action->charge_->id_),
                                                     std::move(action->charge_->provider_charge_id_));
    }
    case telegram_api::messageActionGiftStars::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionGiftStars>(action_ptr);
      if (action->amount_ <= 0 || !check_currency_amount(action->amount_)) {
        LOG(ERROR) << "Receive invalid gifted star price " << action->amount_;
        action->amount_ = 0;
      }
      if (action->crypto_currency_.empty()) {
        if (action->crypto_amount_ != 0) {
          LOG(ERROR) << "Receive gifted star crypto price " << action->crypto_amount_ << " without currency";
          action->crypto_amount_ = 0;
        }
      } else if (action->crypto_amount_ <= 0) {
        LOG(ERROR) << "Receive invalid gifted star crypto amount " << action->crypto_amount_;
        action->crypto_amount_ = 0;
      }
      return td::make_unique<MessageGiftStars>(
          std::move(action->currency_), action->amount_, std::move(action->crypto_currency_), action->crypto_amount_,
          StarManager::get_star_count(action->stars_), std::move(action->transaction_id_));
    }
    case telegram_api::messageActionPrizeStars::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionPrizeStars>(action_ptr);
      DialogId boosted_dialog_id = DialogId(action->boost_peer_);
      if (!boosted_dialog_id.is_valid()) {
        LOG(ERROR) << "Receive invalid " << oneline(to_string(action));
        break;
      }
      td->dialog_manager_->force_create_dialog(boosted_dialog_id, "messageActionPrizeStars", true);
      return td::make_unique<MessagePrizeStars>(
          StarManager::get_star_count(action->stars_), std::move(action->transaction_id_), boosted_dialog_id,
          MessageId(ServerMessageId(action->giveaway_msg_id_)), action->unclaimed_);
    }
    case telegram_api::messageActionStarGift::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionStarGift>(action_ptr);
      StarGift star_gift(td, std::move(action->gift_), false);
      if (!star_gift.is_valid() || star_gift.is_unique()) {
        break;
      }
      auto upgrade_message_id = MessageId(ServerMessageId(action->upgrade_msg_id_));
      if (upgrade_message_id != MessageId() && !upgrade_message_id.is_valid()) {
        LOG(ERROR) << "Receive " << upgrade_message_id;
        upgrade_message_id = MessageId();
      }
      auto gift_message_id = MessageId(ServerMessageId(action->gift_msg_id_));
      if (gift_message_id != MessageId() && !gift_message_id.is_valid()) {
        LOG(ERROR) << "Receive " << gift_message_id;
        gift_message_id = MessageId();
      }
      FormattedText text = get_formatted_text(td->user_manager_.get(), std::move(action->message_), true, false,
                                              "messageActionStarGift");
      DialogId gift_sender_dialog_id;
      DialogId gift_receiver_dialog_id;
      DialogId gift_owner_dialog_id;
      int64 saved_id = 0;
      if (action->from_id_ != nullptr) {
        gift_sender_dialog_id = DialogId(action->from_id_);
      }
      if (action->to_id_ != nullptr) {
        gift_receiver_dialog_id = DialogId(action->to_id_);
      }
      if (action->peer_ != nullptr) {
        gift_owner_dialog_id = DialogId(action->peer_);
        saved_id = action->saved_id_;
      }
      return td::make_unique<MessageStarGift>(
          std::move(star_gift), gift_sender_dialog_id, gift_receiver_dialog_id, gift_owner_dialog_id, saved_id,
          std::move(text), StarManager::get_star_count(action->convert_stars_),
          StarManager::get_star_count(action->upgrade_stars_), gift_message_id, upgrade_message_id,
          std::move(action->prepaid_upgrade_hash_), action->gift_num_, action->name_hidden_, action->saved_,
          action->can_upgrade_, action->converted_, action->upgraded_, action->refunded_, action->prepaid_upgrade_,
          action->upgrade_separate_, action->auction_acquired_);
    }
    case telegram_api::messageActionStarGiftUnique::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionStarGiftUnique>(action_ptr);
      StarGift star_gift(td, std::move(action->gift_), true);
      if (!star_gift.is_valid() || star_gift.is_unique() == action->refunded_) {
        break;
      }
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid() && reply_to_message_id != MessageId()) {
        LOG(ERROR) << "Receive unique gift message with " << reply_to_message_id << " in " << owner_dialog_id;
        reply_to_message_id = MessageId();
      } else if (reply_to_message_id != MessageId() && action->resale_amount_ != nullptr && !action->from_offer_) {
        if (message_date >= 1754000000) {
          LOG(ERROR) << "Receive " << replied_message_info << " in " << owner_dialog_id << " for " << to_string(action);
        }
        reply_to_message_id = MessageId();
      }
      DialogId gift_sender_dialog_id;
      DialogId gift_owner_dialog_id;
      int64 saved_id = 0;
      if (action->from_id_ != nullptr) {
        gift_sender_dialog_id = DialogId(action->from_id_);
      }
      if (action->peer_ != nullptr) {
        gift_owner_dialog_id = DialogId(action->peer_);
        saved_id = action->saved_id_;
      }
      StarGiftResalePrice resale_price;
      int64 onchain_gram_amount = 0;
      if (action->assigned_ && action->resale_amount_ != nullptr &&
          action->resale_amount_->get_id() == telegram_api::starsTonAmount::ID) {
        // on-chain purchase; the exact price can't be represented as StarGiftResalePrice
        onchain_gram_amount =
            TonAmount(telegram_api::move_object_as<telegram_api::starsTonAmount>(action->resale_amount_), false)
                .get_ton_amount();
      } else {
        resale_price = StarGiftResalePrice(std::move(action->resale_amount_));
      }
      FormattedText text = get_formatted_text(td->user_manager_.get(), std::move(action->message_), true, false,
                                              "messageActionStarGiftUnique");
      return td::make_unique<MessageStarGiftUnique>(
          reply_to_message_id, std::move(star_gift), gift_sender_dialog_id, gift_owner_dialog_id, saved_id,
          std::move(resale_price), onchain_gram_amount, StarManager::get_star_count(action->transfer_stars_),
          StarManager::get_star_count(action->drop_original_details_stars_), max(0, action->can_transfer_at_),
          max(0, action->can_resell_at_), max(0, action->can_export_at_), max(0, action->can_craft_at_),
          action->name_hidden_, action->saved_, action->upgrade_, action->prepaid_upgrade_, action->assigned_,
          action->from_offer_, action->craft_,
          (action->flags_ & telegram_api::messageActionStarGiftUnique::TRANSFER_STARS_MASK) != 0, action->transferred_,
          action->refunded_, std::move(text));
    }
    case telegram_api::messageActionPaidMessagesRefunded::ID: {
      auto action = move_tl_object_as<telegram_api::messageActionPaidMessagesRefunded>(action_ptr);
      return td::make_unique<MessagePaidMessagesRefunded>(max(0, action->count_),
                                                          StarManager::get_star_count(action->stars_));
    }
    case telegram_api::messageActionPaidMessagesPrice::ID: {
      auto action = move_tl_object_as<telegram_api::messageActionPaidMessagesPrice>(action_ptr);
      return td::make_unique<MessagePaidMessagesPrice>(StarManager::get_star_count(action->stars_),
                                                       action->broadcast_messages_allowed_);
    }
    case telegram_api::messageActionConferenceCall::ID: {
      auto action = move_tl_object_as<telegram_api::messageActionConferenceCall>(action_ptr);
      vector<DialogId> other_participant_dialog_ids;
      for (const auto &peer : action->other_participants_) {
        auto dialog_id = DialogId(peer);
        if (!dialog_id.is_valid()) {
          LOG(ERROR) << "Receive invalid " << dialog_id;
          continue;
        }
        if (dialog_id.get_type() != DialogType::User) {
          td->dialog_manager_->force_create_dialog(dialog_id, "messageActionConferenceCall", true);
        }
        other_participant_dialog_ids.push_back(dialog_id);
      }
      return td::make_unique<MessageConferenceCall>(action->call_id_, max(0, action->duration_),
                                                    std::move(other_participant_dialog_ids), action->active_,
                                                    action->video_, action->missed_);
    }
    case telegram_api::messageActionTodoCompletions::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionTodoCompletions>(action_ptr);
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid() && reply_to_message_id != MessageId()) {
        LOG(ERROR) << "Receive checklist task marks change message with " << reply_to_message_id << " in "
                   << owner_dialog_id;
        reply_to_message_id = MessageId();
      }
      return td::make_unique<MessageTodoCompletions>(reply_to_message_id, std::move(action->completed_),
                                                     std::move(action->incompleted_));
    }
    case telegram_api::messageActionTodoAppendTasks::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionTodoAppendTasks>(action_ptr);
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid() && reply_to_message_id != MessageId()) {
        LOG(ERROR) << "Receive checklist task addition message with " << reply_to_message_id << " in "
                   << owner_dialog_id;
        reply_to_message_id = MessageId();
      }
      auto items =
          transform(std::move(action->list_), [message_date, user_manager = td->user_manager_.get()](auto &&item) {
            return ToDoItem(user_manager, std::move(item), message_date);
          });
      return td::make_unique<MessageTodoAppendTasks>(reply_to_message_id, std::move(items));
    }
    case telegram_api::messageActionSuggestedPostApproval::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionSuggestedPostApproval>(action_ptr);
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid() && reply_to_message_id != MessageId()) {
        LOG(ERROR) << "Receive suggested post refund message with " << reply_to_message_id << " in " << owner_dialog_id;
        reply_to_message_id = MessageId();
      }
      return td::make_unique<MessageSuggestedPostApproval>(
          reply_to_message_id, SuggestedPostPrice(std::move(action->price_)), std::move(action->reject_comment_),
          action->schedule_date_, action->rejected_, action->balance_too_low_);
    }
    case telegram_api::messageActionSuggestedPostSuccess::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionSuggestedPostSuccess>(action_ptr);
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid() && reply_to_message_id != MessageId()) {
        LOG(ERROR) << "Receive suggested post success message with " << reply_to_message_id << " in "
                   << owner_dialog_id;
        reply_to_message_id = MessageId();
      }
      return td::make_unique<MessageSuggestedPostSuccess>(reply_to_message_id,
                                                          CurrencyAmount(std::move(action->price_), false));
    }
    case telegram_api::messageActionSuggestedPostRefund::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionSuggestedPostRefund>(action_ptr);
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid() && reply_to_message_id != MessageId()) {
        LOG(ERROR) << "Receive suggested post refund message with " << reply_to_message_id << " in " << owner_dialog_id;
        reply_to_message_id = MessageId();
      }
      return td::make_unique<MessageSuggestedPostRefund>(reply_to_message_id, action->payer_initiated_);
    }
    case telegram_api::messageActionGiftTon::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionGiftTon>(action_ptr);
      if (action->amount_ <= 0 || !check_currency_amount(action->amount_)) {
        LOG(ERROR) << "Receive invalid gifted TON price " << action->amount_;
        action->amount_ = 0;
      }
      if (action->crypto_currency_.empty()) {
        if (action->crypto_amount_ != 0) {
          LOG(ERROR) << "Receive gifted TON crypto price " << action->crypto_amount_ << " without currency";
          action->crypto_amount_ = 0;
        }
      } else if (action->crypto_amount_ <= 0) {
        LOG(ERROR) << "Receive invalid gifted TON crypto amount " << action->crypto_amount_;
        action->crypto_amount_ = 0;
      }
      return td::make_unique<MessageGiftTon>(std::move(action->currency_), action->amount_,
                                             std::move(action->crypto_currency_), action->crypto_amount_,
                                             std::move(action->transaction_id_));
    }
    case telegram_api::messageActionSuggestBirthday::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionSuggestBirthday>(action_ptr);
      return td::make_unique<MessageSuggestBirthday>(Birthdate(std::move(action->birthday_)));
    }
    case telegram_api::messageActionStarGiftPurchaseOffer::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionStarGiftPurchaseOffer>(action_ptr);
      StarGift star_gift(td, std::move(action->gift_), true);
      if (!star_gift.is_valid() || !star_gift.is_unique()) {
        break;
      }
      return td::make_unique<MessageStarGiftPurchaseOffer>(
          std::move(star_gift), StarGiftResalePrice(std::move(action->price_)), max(0, action->expires_at_),
          action->accepted_, action->declined_);
    }
    case telegram_api::messageActionStarGiftPurchaseOfferDeclined::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionStarGiftPurchaseOfferDeclined>(action_ptr);
      StarGift star_gift(td, std::move(action->gift_), true);
      if (!star_gift.is_valid() || !star_gift.is_unique()) {
        break;
      }
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid() && reply_to_message_id != MessageId()) {
        LOG(ERROR) << "Receive gift purchase offer decline with " << reply_to_message_id << " in " << owner_dialog_id;
        reply_to_message_id = MessageId();
      }
      return td::make_unique<MessageStarGiftPurchaseOfferDeclined>(
          std::move(star_gift), StarGiftResalePrice(std::move(action->price_)), reply_to_message_id, action->expired_);
    }
    case telegram_api::messageActionNewCreatorPending::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionNewCreatorPending>(action_ptr);
      auto new_creator_user_id = UserId(action->new_creator_id_);
      if (!new_creator_user_id.is_valid() && new_creator_user_id != UserId()) {
        LOG(ERROR) << "Receive " << new_creator_user_id;
        new_creator_user_id = UserId();
      }
      return td::make_unique<MessageNewCreatorPending>(new_creator_user_id);
    }
    case telegram_api::messageActionChangeCreator::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionChangeCreator>(action_ptr);
      auto new_creator_user_id = UserId(action->new_creator_id_);
      if (!new_creator_user_id.is_valid()) {
        LOG(ERROR) << "Receive " << new_creator_user_id;
        break;
      }
      return td::make_unique<MessageChangeCreator>(new_creator_user_id);
    }
    case telegram_api::messageActionNoForwardsToggle::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionNoForwardsToggle>(action_ptr);
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid() && reply_to_message_id != MessageId()) {
        LOG(ERROR) << "Receive protected content toggle with " << reply_to_message_id << " in " << owner_dialog_id;
        reply_to_message_id = MessageId();
      }
      return td::make_unique<MessageNoForwardsToggle>(reply_to_message_id, action->prev_value_, action->new_value_);
    }
    case telegram_api::messageActionNoForwardsRequest::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionNoForwardsRequest>(action_ptr);
      if (!action->prev_value_ || action->new_value_) {
        LOG(ERROR) << "Receive " << to_string(action);
        break;
      }
      return td::make_unique<MessageNoForwardsRequest>(action->expired_, action->prev_value_, action->new_value_);
    }
    case telegram_api::messageActionPollAppendAnswer::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionPollAppendAnswer>(action_ptr);
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid()) {
        LOG(ERROR) << "Receive poll option addition with " << reply_to_message_id << " in " << owner_dialog_id;
        break;
      }
      vector<std::pair<ChannelId, MinChannel>> min_channels;
      PollOption option(td, std::move(action->answer_), min_channels);
      return td::make_unique<MessagePollAppendAnswer>(reply_to_message_id, option.get_text(), option.get_data());
    }
    case telegram_api::messageActionPollDeleteAnswer::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionPollDeleteAnswer>(action_ptr);
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid()) {
        LOG(ERROR) << "Receive poll option deletion with " << reply_to_message_id << " in " << owner_dialog_id;
        break;
      }
      vector<std::pair<ChannelId, MinChannel>> min_channels;
      PollOption option(td, std::move(action->answer_), min_channels);
      return td::make_unique<MessagePollDeleteAnswer>(reply_to_message_id, option.get_text(), option.get_data());
    }
    case telegram_api::messageActionManagedBotCreated::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionManagedBotCreated>(action_ptr);
      auto bot_user_id = UserId(action->bot_id_);
      if (!bot_user_id.is_valid()) {
        LOG(ERROR) << "Receive " << bot_user_id;
        break;
      }
      return td::make_unique<MessageManagedBotCreated>(bot_user_id);
    }
    case telegram_api::messageActionChangeCommunity::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionChangeCommunity>(action_ptr);
      auto community_id = CommunityId(action->community_id_);
      if (!community_id.is_valid()) {
        community_id = {};
      }
      return td::make_unique<MessageChangeCommunity>(community_id);
    }
    case telegram_api::messageActionChatJoinedViaCommunity::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionChatJoinedViaCommunity>(action_ptr);
      auto community_id = CommunityId(action->community_id_);
      if (!community_id.is_valid()) {
        LOG(ERROR) << "Receive " << to_string(action);
        break;
      }
      return td::make_unique<MessageChatJoinedViaCommunity>(community_id);
    }
    case telegram_api::messageActionGramTransfer::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionGramTransfer>(action_ptr);
      if (action->amount_ <= 0) {
        LOG(ERROR) << "Receive " << to_string(action);
        action->amount_ = 0;
      }
      if (action->peer_address_.empty() || action->transaction_id_.empty()) {
        LOG(ERROR) << "Receive " << to_string(action);
      }
      return td::make_unique<MessageGramTransfer>(action->amount_, std::move(action->peer_address_),
                                                  std::move(action->transaction_id_), std::move(action->comment_),
                                                  action->comment_encrypted_, std::move(action->onramp_provider_name_));
    }
    case telegram_api::messageActionWalletTonConnectRequest::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionWalletTonConnectRequest>(action_ptr);
      return td::make_unique<MessageWalletTonConnectRequest>(
          action->session_id_, action->expires_, std::move(action->topic_), std::move(action->trace_id_),
          std::move(action->dapp_name_), action->accepted_, action->declined_);
    }
    case telegram_api::messageActionNoPaidMessagesTokenUsed::ID:
      return td::make_unique<MessageUnpaidMessagesAllowedByLink>();
    case telegram_api::messageActionStarGiftOnchainOffer::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionStarGiftOnchainOffer>(action_ptr);
      StarGift star_gift(td, std::move(action->gift_), true);
      if (!star_gift.is_valid() || !star_gift.is_unique()) {
        break;
      }
      auto buyer_refund = (action->flags_ & telegram_api::messageActionStarGiftOnchainOffer::BUYER_REFUND_MASK) != 0
                              ? max(action->buyer_refund_, static_cast<int64>(0))
                              : static_cast<int64>(-1);
      auto fine = (action->flags_ & telegram_api::messageActionStarGiftOnchainOffer::FINE_MASK) != 0
                      ? max(action->fine_, static_cast<int64>(0))
                      : static_cast<int64>(-1);
      auto reply_to_message_id = replied_message_info.get_same_chat_reply_to_message_id(true);
      if (!reply_to_message_id.is_valid() && reply_to_message_id != MessageId()) {
        LOG(ERROR) << "Receive on-chain gift purchase offer with " << reply_to_message_id << " in " << owner_dialog_id;
        reply_to_message_id = MessageId();
      }
      return td::make_unique<MessageStarGiftOnchainOffer>(
          std::move(star_gift), std::move(action->offer_address_), max(action->amount_, static_cast<int64>(0)),
          buyer_refund, fine, max(action->fee_bps_, 0), max(action->expires_at_, 0), reply_to_message_id,
          action->buyer_, action->settled_, action->accepted_, action->declined_, action->cancelling_,
          action->cancelled_, action->expired_);
    }
    case telegram_api::messageActionBotInvite::ID: {
      auto action = telegram_api::move_object_as<telegram_api::messageActionBotInvite>(action_ptr);
      auto inviter_user_id = UserId(action->inviter_id_);
      if (!inviter_user_id.is_valid()) {
        LOG(ERROR) << "Receive " << inviter_user_id;
        break;
      }
      return td::make_unique<MessageBotInvite>(inviter_user_id);
    }
    default:
      UNREACHABLE();
  }
  // explicit empty or wrong action
  return td::make_unique<MessageUnsupported>();
}

td_api::object_ptr<td_api::MessageContent> get_message_content_object(
    const MessageContent *content, Td *td, DialogId dialog_id, MessageId message_id, DialogId initial_dialog_id,
    bool is_real_message_content, bool is_outgoing, bool is_forward, DialogId sender_dialog_id, int32 message_date,
    int32 initial_date, bool is_content_secret, bool skip_bot_commands, int32 max_media_timestamp, bool invert_media,
    bool disable_web_page_preview, const char *source) {
  CHECK(content != nullptr);
  auto is_server =
      message_id != MessageId() && message_id.is_any_server() && dialog_id.get_type() != DialogType::SecretChat;
  auto get_text_object = [&](const FormattedText &text) {
    return get_formatted_text_object(is_server ? td->user_manager_.get() : nullptr, text, skip_bot_commands,
                                     max_media_timestamp);
  };
  switch (content->get_type()) {
    case MessageContentType::Animation: {
      const auto *m = static_cast<const MessageAnimation *>(content);
      return make_tl_object<td_api::messageAnimation>(td->animations_manager_->get_animation_object(m->file_id),
                                                      get_text_object(m->caption), invert_media, m->has_spoiler,
                                                      is_content_secret);
    }
    case MessageContentType::Audio: {
      const auto *m = static_cast<const MessageAudio *>(content);
      return make_tl_object<td_api::messageAudio>(td->audios_manager_->get_audio_object(m->file_id),
                                                  get_text_object(m->caption));
    }
    case MessageContentType::Contact: {
      const auto *m = static_cast<const MessageContact *>(content);
      return make_tl_object<td_api::messageContact>(m->contact.get_contact_object(td));
    }
    case MessageContentType::Document: {
      const auto *m = static_cast<const MessageDocument *>(content);
      return make_tl_object<td_api::messageDocument>(
          td->documents_manager_->get_document_object(m->file_id, PhotoFormat::Jpeg), get_text_object(m->caption));
    }
    case MessageContentType::Game: {
      const auto *m = static_cast<const MessageGame *>(content);
      return make_tl_object<td_api::messageGame>(m->game.get_game_object(td, is_server, skip_bot_commands));
    }
    case MessageContentType::Invoice: {
      const auto *m = static_cast<const MessageInvoice *>(content);
      return m->input_invoice.get_message_invoice_object(td, is_server, skip_bot_commands, max_media_timestamp);
    }
    case MessageContentType::LiveLocation: {
      const auto *m = static_cast<const MessageLiveLocation *>(content);
      CHECK(m->period > 0);
      auto passed = max(G()->unix_time() - message_date, 0);
      auto expires_in = m->period == std::numeric_limits<int32>::max() ? m->period : max(0, m->period - passed);
      auto heading = expires_in == 0 ? 0 : m->heading;
      auto proximity_alert_radius = expires_in == 0 ? 0 : m->proximity_alert_radius;
      return make_tl_object<td_api::messageLiveLocation>(
          td_api::make_object<td_api::liveLocation>(m->location.get_location_object(), m->period, heading,
                                                    proximity_alert_radius),
          expires_in);
    }
    case MessageContentType::Location: {
      const auto *m = static_cast<const MessageLocation *>(content);
      return make_tl_object<td_api::messageLocation>(m->location.get_location_object());
    }
    case MessageContentType::Photo: {
      const auto *m = static_cast<const MessagePhoto *>(content);
      auto photo = get_photo_object(td->file_manager_.get(), m->photo);
      if (photo == nullptr) {
        LOG(ERROR) << "Have empty " << m->photo << " in " << message_id << " in " << dialog_id << " from " << source;
        return make_tl_object<td_api::messageExpiredPhoto>();
      }
      return make_tl_object<td_api::messagePhoto>(
          std::move(photo), td->videos_manager_->get_video_object(m->video_file_id), get_text_object(m->caption),
          invert_media, m->has_spoiler, is_content_secret);
    }
    case MessageContentType::Sticker: {
      const auto *m = static_cast<const MessageSticker *>(content);
      auto sticker = td->stickers_manager_->get_sticker_object(m->file_id);
      CHECK(sticker != nullptr);
      auto is_premium =
          m->is_premium && sticker->full_type_->get_id() == td_api::stickerFullTypeRegular::ID &&
          static_cast<const td_api::stickerFullTypeRegular *>(sticker->full_type_.get())->premium_animation_ != nullptr;
      return make_tl_object<td_api::messageSticker>(std::move(sticker), is_premium);
    }
    case MessageContentType::Text: {
      const auto *m = static_cast<const MessageText *>(content);
      if (can_be_animated_emoji(m->text) && !m->web_page_id.is_valid()) {
        auto animated_emoji =
            td->stickers_manager_->get_animated_emoji_object(m->text.text, get_custom_emoji_id(m->text));
        if (animated_emoji != nullptr) {
          return td_api::make_object<td_api::messageAnimatedEmoji>(std::move(animated_emoji), m->text.text);
        }
      }
      auto web_page = td->web_pages_manager_->get_link_preview_object(
          m->web_page_id, m->force_small_media, m->force_large_media, m->skip_web_page_confirmation, invert_media);
      if (web_page != nullptr && !web_page->skip_confirmation_ && is_visible_url(m->text, web_page->url_)) {
        web_page->skip_confirmation_ = true;
      }
      if (web_page == nullptr && get_first_url(m->text).empty()) {
        disable_web_page_preview = false;
      } else if (disable_web_page_preview && web_page != nullptr) {
        LOG(ERROR) << "Have " << m->web_page_id << " in " << message_id << " in " << dialog_id
                   << " with link preview disabled from " << source;
        web_page = nullptr;
      }
      td_api::object_ptr<td_api::linkPreviewOptions> link_preview_options;
      if (disable_web_page_preview || !m->web_page_url.empty() || m->force_small_media || m->force_large_media ||
          invert_media) {
        link_preview_options = td_api::make_object<td_api::linkPreviewOptions>(
            disable_web_page_preview, m->web_page_url, m->force_small_media, m->force_large_media, invert_media);
      }
      return make_tl_object<td_api::messageText>(get_text_object(m->text), std::move(web_page),
                                                 std::move(link_preview_options));
    }
    case MessageContentType::Unsupported:
      return make_tl_object<td_api::messageUnsupported>();
    case MessageContentType::Venue: {
      const auto *m = static_cast<const MessageVenue *>(content);
      return make_tl_object<td_api::messageVenue>(m->venue.get_venue_object());
    }
    case MessageContentType::Video: {
      const auto *m = static_cast<const MessageVideo *>(content);
      vector<td_api::object_ptr<td_api::alternativeVideo>> alternative_videos;
      vector<td_api::object_ptr<td_api::videoStoryboard>> storyboards;
      if (!td->option_manager_->get_option_boolean("video_ignore_alt_documents")) {
        for (auto file_id : m->alternative_file_ids) {
          auto video = td->videos_manager_->get_alternative_video_object(file_id, m->hls_file_ids);
          if (video != nullptr) {
            alternative_videos.push_back(std::move(video));
          }
        }
        for (auto file_id : m->storyboard_file_ids) {
          auto storyboard = td->documents_manager_->get_video_storyboard_object(file_id, m->storyboard_map_file_ids);
          if (storyboard != nullptr) {
            storyboards.push_back(std::move(storyboard));
          }
        }
      }
      return make_tl_object<td_api::messageVideo>(
          td->videos_manager_->get_video_object(m->file_id, m->alternative_file_ids), std::move(alternative_videos),
          std::move(storyboards), get_photo_object(td->file_manager_.get(), m->cover), m->start_timestamp,
          get_text_object(m->caption), invert_media, m->has_spoiler, is_content_secret);
    }
    case MessageContentType::VideoNote: {
      const auto *m = static_cast<const MessageVideoNote *>(content);
      return make_tl_object<td_api::messageVideoNote>(td->video_notes_manager_->get_video_note_object(m->file_id),
                                                      m->is_viewed, is_content_secret);
    }
    case MessageContentType::VoiceNote: {
      const auto *m = static_cast<const MessageVoiceNote *>(content);
      return make_tl_object<td_api::messageVoiceNote>(td->voice_notes_manager_->get_voice_note_object(m->file_id),
                                                      get_text_object(m->caption), m->is_listened);
    }
    case MessageContentType::ChatCreate: {
      const auto *m = static_cast<const MessageChatCreate *>(content);
      return make_tl_object<td_api::messageBasicGroupChatCreate>(
          m->title, td->user_manager_->get_user_ids_object(m->participant_user_ids, "MessageChatCreate"));
    }
    case MessageContentType::ChatChangeTitle: {
      const auto *m = static_cast<const MessageChatChangeTitle *>(content);
      return make_tl_object<td_api::messageChatChangeTitle>(m->title);
    }
    case MessageContentType::ChatChangePhoto: {
      const auto *m = static_cast<const MessageChatChangePhoto *>(content);
      auto photo = get_chat_photo_object(td->file_manager_.get(), m->photo);
      if (photo == nullptr) {
        LOG(ERROR) << "Have empty chat " << m->photo << " in " << message_id << " in " << dialog_id << " from "
                   << source;
        return make_tl_object<td_api::messageChatDeletePhoto>();
      }
      return make_tl_object<td_api::messageChatChangePhoto>(std::move(photo));
    }
    case MessageContentType::ChatDeletePhoto:
      return make_tl_object<td_api::messageChatDeletePhoto>();
    case MessageContentType::ChatDeleteHistory:
      return make_tl_object<td_api::messageUnsupported>();
    case MessageContentType::ChatAddUsers: {
      const auto *m = static_cast<const MessageChatAddUsers *>(content);
      return make_tl_object<td_api::messageChatAddMembers>(
          td->user_manager_->get_user_ids_object(m->user_ids, "MessageChatAddUsers"));
    }
    case MessageContentType::ChatJoinedByLink: {
      const MessageChatJoinedByLink *m = static_cast<const MessageChatJoinedByLink *>(content);
      if (m->is_approved) {
        return make_tl_object<td_api::messageChatJoinByRequest>();
      }
      return make_tl_object<td_api::messageChatJoinByLink>();
    }
    case MessageContentType::ChatDeleteUser: {
      const auto *m = static_cast<const MessageChatDeleteUser *>(content);
      return make_tl_object<td_api::messageChatDeleteMember>(
          td->user_manager_->get_user_id_object(m->user_id, "MessageChatDeleteMember"));
    }
    case MessageContentType::ChatMigrateTo: {
      const auto *m = static_cast<const MessageChatMigrateTo *>(content);
      return make_tl_object<td_api::messageChatUpgradeTo>(
          td->chat_manager_->get_supergroup_id_object(m->migrated_to_channel_id, "MessageChatUpgradeTo"));
    }
    case MessageContentType::ChannelCreate: {
      const auto *m = static_cast<const MessageChannelCreate *>(content);
      return make_tl_object<td_api::messageSupergroupChatCreate>(m->title);
    }
    case MessageContentType::ChannelMigrateFrom: {
      const auto *m = static_cast<const MessageChannelMigrateFrom *>(content);
      return make_tl_object<td_api::messageChatUpgradeFrom>(
          m->title, td->chat_manager_->get_basic_group_id_object(m->migrated_from_chat_id, "MessageChatUpgradeFrom"));
    }
    case MessageContentType::PinMessage: {
      const auto *m = static_cast<const MessagePinMessage *>(content);
      return make_tl_object<td_api::messagePinMessage>(m->message_id.get());
    }
    case MessageContentType::GameScore: {
      const auto *m = static_cast<const MessageGameScore *>(content);
      return make_tl_object<td_api::messageGameScore>(m->game_message_id.get(), m->game_id, m->score);
    }
    case MessageContentType::ScreenshotTaken:
      return make_tl_object<td_api::messageScreenshotTaken>();
    case MessageContentType::ChatSetTtl: {
      const auto *m = static_cast<const MessageChatSetTtl *>(content);
      return make_tl_object<td_api::messageChatSetMessageAutoDeleteTime>(
          m->ttl, td->user_manager_->get_user_id_object(m->from_user_id, "MessageChatSetTtl"));
    }
    case MessageContentType::Call: {
      const auto *m = static_cast<const MessageCall *>(content);
      return make_tl_object<td_api::messageCall>(m->call_access_hash == 0 ? static_cast<int64>(0) : m->call_id,
                                                 m->is_video, get_call_discard_reason_object(m->discard_reason),
                                                 m->duration);
    }
    case MessageContentType::PaymentSuccessful: {
      const auto *m = static_cast<const MessagePaymentSuccessful *>(content);
      if (!m->telegram_payment_charge_id.empty() || !m->provider_payment_charge_id.empty()) {
        return make_tl_object<td_api::messagePaymentSuccessfulBot>(
            m->currency, m->total_amount, m->subscription_until_date, m->is_recurring, m->is_first_recurring,
            m->invoice_payload, m->shipping_option_id, get_order_info_object(m->order_info),
            m->telegram_payment_charge_id, m->provider_payment_charge_id);
      } else {
        auto invoice_dialog_id = m->invoice_dialog_id.is_valid() ? m->invoice_dialog_id : dialog_id;
        return make_tl_object<td_api::messagePaymentSuccessful>(
            td->dialog_manager_->get_chat_id_object(invoice_dialog_id, "messagePaymentSuccessful"),
            m->invoice_message_id.get(), m->currency, m->total_amount, m->subscription_until_date, m->is_recurring,
            m->is_first_recurring, m->invoice_payload);
      }
    }
    case MessageContentType::ContactRegistered:
      return make_tl_object<td_api::messageContactRegistered>();
    case MessageContentType::ExpiredPhoto:
      return make_tl_object<td_api::messageExpiredPhoto>();
    case MessageContentType::ExpiredVideo:
      return make_tl_object<td_api::messageExpiredVideo>();
    case MessageContentType::CustomServiceAction: {
      const auto *m = static_cast<const MessageCustomServiceAction *>(content);
      return make_tl_object<td_api::messageCustomServiceAction>(m->message);
    }
    case MessageContentType::WebsiteConnected: {
      const auto *m = static_cast<const MessageWebsiteConnected *>(content);
      return td_api::make_object<td_api::messageBotWriteAccessAllowed>(
          td_api::make_object<td_api::botWriteAccessAllowReasonConnectedWebsite>(m->domain_name));
    }
    case MessageContentType::PassportDataSent: {
      const auto *m = static_cast<const MessagePassportDataSent *>(content);
      return make_tl_object<td_api::messagePassportDataSent>(get_passport_element_types_object(m->types));
    }
    case MessageContentType::PassportDataReceived: {
      const auto *m = static_cast<const MessagePassportDataReceived *>(content);
      return make_tl_object<td_api::messagePassportDataReceived>(
          get_encrypted_passport_element_object(td->file_manager_.get(), m->values),
          get_encrypted_credentials_object(m->credentials));
    }
    case MessageContentType::Poll: {
      const auto *m = static_cast<const MessagePoll *>(content);
      auto can_add_option = !td->auth_manager_->is_bot() && !is_forward && message_id.is_server() &&
                            td->dialog_manager_->have_input_peer(dialog_id, false, AccessRights::Read) &&
                            td->poll_manager_->get_poll_can_add_option(m->poll_id) && is_real_message_content;
      return make_tl_object<td_api::messagePoll>(
          td->poll_manager_->get_poll_object(m->poll_id, dialog_id, message_id, initial_dialog_id, initial_date,
                                             is_real_message_content),
          get_text_object(m->caption), get_poll_media_object(m->attached_media.get(), td), can_add_option);
    }
    case MessageContentType::Dice: {
      const auto *m = static_cast<const MessageDice *>(content);
      auto initial_state = td->stickers_manager_->get_dice_stickers_object(m->emoji, 0);
      auto final_state =
          m->dice_value == 0 ? nullptr : td->stickers_manager_->get_dice_stickers_object(m->emoji, m->dice_value);
      auto success_animation_frame_number =
          td->stickers_manager_->get_dice_success_animation_frame_number(m->emoji, m->dice_value);
      if (m->is_stake) {
        return td_api::make_object<td_api::messageStakeDice>(std::move(initial_state), std::move(final_state),
                                                             m->dice_value, m->stake_ton_count, m->prize_ton_count);
      }
      return td_api::make_object<td_api::messageDice>(std::move(initial_state), std::move(final_state), m->emoji,
                                                      m->dice_value, success_animation_frame_number);
    }
    case MessageContentType::ProximityAlertTriggered: {
      const auto *m = static_cast<const MessageProximityAlertTriggered *>(content);
      return make_tl_object<td_api::messageProximityAlertTriggered>(
          get_message_sender_object(td, m->traveler_dialog_id, "messageProximityAlertTriggered 1"),
          get_message_sender_object(td, m->watcher_dialog_id, "messageProximityAlertTriggered 2"), m->distance);
    }
    case MessageContentType::GroupCall: {
      const auto *m = static_cast<const MessageGroupCall *>(content);
      if (m->duration >= 0) {
        return make_tl_object<td_api::messageVideoChatEnded>(m->duration);
      } else {
        auto group_call_id =
            td->group_call_manager_->get_group_call_id(m->input_group_call_id, DialogId(), false).get();
        if (m->schedule_date > 0) {
          return make_tl_object<td_api::messageVideoChatScheduled>(group_call_id, m->schedule_date);
        } else {
          return make_tl_object<td_api::messageVideoChatStarted>(group_call_id);
        }
      }
    }
    case MessageContentType::InviteToGroupCall: {
      const auto *m = static_cast<const MessageInviteToGroupCall *>(content);
      return make_tl_object<td_api::messageInviteVideoChatParticipants>(
          td->group_call_manager_->get_group_call_id(m->input_group_call_id, DialogId(), false).get(),
          td->user_manager_->get_user_ids_object(m->user_ids, "MessageInviteToGroupCall"));
    }
    case MessageContentType::ChatSetTheme: {
      const auto *m = static_cast<const MessageChatSetTheme *>(content);
      return make_tl_object<td_api::messageChatSetTheme>(m->chat_theme.get_chat_theme_object(td));
    }
    case MessageContentType::WebViewDataSent: {
      const auto *m = static_cast<const MessageWebViewDataSent *>(content);
      return make_tl_object<td_api::messageWebAppDataSent>(m->button_text);
    }
    case MessageContentType::WebViewDataReceived: {
      const auto *m = static_cast<const MessageWebViewDataReceived *>(content);
      return make_tl_object<td_api::messageWebAppDataReceived>(m->button_text, m->data);
    }
    case MessageContentType::GiftPremium: {
      const auto *m = static_cast<const MessageGiftPremium *>(content);
      int64 gifter_user_id = 0;
      int64 receiver_user_id = 0;
      if (dialog_id.get_type() == DialogType::User) {
        auto user_id = dialog_id.get_user_id();
        if (is_outgoing) {
          receiver_user_id = td->user_manager_->get_user_id_object(user_id, "MessageGiftPremium 2");
        } else {
          if (user_id != UserManager::get_service_notifications_user_id() && !td->user_manager_->is_user_bot(user_id) &&
              !td->user_manager_->is_user_support(user_id)) {
            gifter_user_id = td->user_manager_->get_user_id_object(user_id, "MessageGiftPremium 3");
          }
        }
      } else {
        LOG(ERROR) << "Receive gifted premium in " << message_id << " in " << dialog_id << " from " << source;
      }
      auto month_count = get_premium_duration_month_count(m->days);
      return td_api::make_object<td_api::messageGiftedPremium>(
          gifter_user_id, receiver_user_id, get_text_object(m->text), m->currency, m->amount, m->crypto_currency,
          m->crypto_amount,
          get_premium_duration_day_count(month_count) == m->days || m->days % 30 == 0 ? month_count : 0, m->days,
          td->stickers_manager_->get_premium_gift_sticker_object(month_count, 0));
    }
    case MessageContentType::TopicCreate: {
      const auto *m = static_cast<const MessageTopicCreate *>(content);
      return td_api::make_object<td_api::messageForumTopicCreated>(m->title, m->title_missing,
                                                                   m->icon.get_forum_topic_icon_object());
    }
    case MessageContentType::TopicEdit: {
      const auto *m = static_cast<const MessageTopicEdit *>(content);
      return m->edited_data.get_edited_data_message_content_object();
    }
    case MessageContentType::SuggestProfilePhoto: {
      const auto *m = static_cast<const MessageSuggestProfilePhoto *>(content);
      auto photo = get_chat_photo_object(td->file_manager_.get(), m->photo);
      if (photo == nullptr) {
        LOG(ERROR) << "Have empty suggested profile " << m->photo << " in " << message_id << " in " << dialog_id
                   << " from " << source;
        return make_tl_object<td_api::messageUnsupported>();
      }
      return make_tl_object<td_api::messageSuggestProfilePhoto>(std::move(photo));
    }
    case MessageContentType::WriteAccessAllowed:
      return td_api::make_object<td_api::messageBotWriteAccessAllowed>(
          td_api::make_object<td_api::botWriteAccessAllowReasonAddedToAttachmentMenu>());
    case MessageContentType::RequestedDialog: {
      const auto *m = static_cast<const MessageRequestedDialog *>(content);
      CHECK(!m->shared_dialog_ids.empty());
      if (m->shared_dialog_ids[0].get_type() == DialogType::User) {
        vector<td_api::object_ptr<td_api::sharedUser>> users;
        for (auto shared_dialog_id : m->shared_dialog_ids) {
          users.push_back(SharedDialog(shared_dialog_id).get_shared_user_object(td));
        }
        return make_tl_object<td_api::messageUsersShared>(std::move(users), m->button_id);
      }
      CHECK(m->shared_dialog_ids.size() == 1);
      return make_tl_object<td_api::messageChatShared>(SharedDialog(m->shared_dialog_ids[0]).get_shared_chat_object(td),
                                                       m->button_id);
    }
    case MessageContentType::WebViewWriteAccessAllowed: {
      const auto *m = static_cast<const MessageWebViewWriteAccessAllowed *>(content);
      return td_api::make_object<td_api::messageBotWriteAccessAllowed>(
          td_api::make_object<td_api::botWriteAccessAllowReasonLaunchedWebApp>(m->web_app.get_web_app_object(td)));
    }
    case MessageContentType::SetBackground: {
      const auto *m = static_cast<const MessageSetBackground *>(content);
      return td_api::make_object<td_api::messageChatSetBackground>(
          m->old_message_id.get(), m->background_info.get_chat_background_object(td), !m->for_both);
    }
    case MessageContentType::Story: {
      const auto *m = static_cast<const MessageStory *>(content);
      return td_api::make_object<td_api::messageStory>(
          td->dialog_manager_->get_chat_id_object(m->story_full_id.get_dialog_id(), "messageStory"),
          m->story_full_id.get_story_id().get(), m->via_mention);
    }
    case MessageContentType::WriteAccessAllowedByRequest:
      return td_api::make_object<td_api::messageBotWriteAccessAllowed>(
          td_api::make_object<td_api::botWriteAccessAllowReasonAcceptedRequest>());
    case MessageContentType::GiftCode: {
      const auto *m = static_cast<const MessageGiftCode *>(content);
      auto month_count = get_premium_duration_month_count(m->days);
      return td_api::make_object<td_api::messagePremiumGiftCode>(
          m->creator_dialog_id.is_valid()
              ? get_message_sender_object(td, m->creator_dialog_id, "messagePremiumGiftCode")
              : nullptr,
          get_text_object(m->text), m->via_giveaway, m->is_unclaimed, m->currency, m->amount, m->crypto_currency,
          m->crypto_amount,
          get_premium_duration_day_count(month_count) == m->days || m->days % 30 == 0 ? month_count : 0, m->days,
          td->stickers_manager_->get_premium_gift_sticker_object(month_count, 0), m->code);
    }
    case MessageContentType::Giveaway: {
      const auto *m = static_cast<const MessageGiveaway *>(content);
      td_api::object_ptr<td_api::GiveawayPrize> prize;
      if (m->months != 0) {
        prize = td_api::make_object<td_api::giveawayPrizePremium>(m->months);
      } else {
        prize = td_api::make_object<td_api::giveawayPrizeStars>(m->star_count);
      }
      return td_api::make_object<td_api::messageGiveaway>(
          m->giveaway_parameters.get_giveaway_parameters_object(td), m->quantity, std::move(prize),
          td->stickers_manager_->get_premium_gift_sticker_object(m->months, m->star_count));
    }
    case MessageContentType::GiveawayLaunch: {
      const auto *m = static_cast<const MessageGiveawayLaunch *>(content);
      return td_api::make_object<td_api::messageGiveawayCreated>(m->star_count);
    }
    case MessageContentType::GiveawayResults: {
      const auto *m = static_cast<const MessageGiveawayResults *>(content);
      return td_api::make_object<td_api::messageGiveawayCompleted>(m->giveaway_message_id.get(), m->winner_count,
                                                                   m->is_star_giveaway, m->unclaimed_count);
    }
    case MessageContentType::GiveawayWinners: {
      const auto *m = static_cast<const MessageGiveawayWinners *>(content);
      td_api::object_ptr<td_api::GiveawayPrize> prize;
      if (m->month_count != 0) {
        prize = td_api::make_object<td_api::giveawayPrizePremium>(m->month_count);
      } else {
        prize = td_api::make_object<td_api::giveawayPrizeStars>(m->star_count);
      }
      return td_api::make_object<td_api::messageGiveawayWinners>(
          td->dialog_manager_->get_chat_id_object(DialogId(m->boosted_channel_id), "messageGiveawayWinners"),
          m->giveaway_message_id.get(), m->additional_dialog_count, m->winners_selection_date, m->only_new_subscribers,
          m->was_refunded, std::move(prize), m->prize_description, m->winner_count,
          td->user_manager_->get_user_ids_object(m->winner_user_ids, "messageGiveawayWinners"), m->unclaimed_count);
    }
    case MessageContentType::ExpiredVideoNote:
      return make_tl_object<td_api::messageExpiredVideoNote>();
    case MessageContentType::ExpiredVoiceNote:
      return make_tl_object<td_api::messageExpiredVoiceNote>();
    case MessageContentType::BoostApply: {
      const auto *m = static_cast<const MessageBoostApply *>(content);
      return td_api::make_object<td_api::messageChatBoost>(m->boost_count);
    }
    case MessageContentType::DialogShared: {
      const auto *m = static_cast<const MessageDialogShared *>(content);
      CHECK(!m->shared_dialogs.empty());
      if (m->shared_dialogs[0].is_user()) {
        vector<td_api::object_ptr<td_api::sharedUser>> users;
        for (const auto &shared_dialog : m->shared_dialogs) {
          users.push_back(shared_dialog.get_shared_user_object(td));
        }
        return td_api::make_object<td_api::messageUsersShared>(std::move(users), m->button_id);
      }
      CHECK(m->shared_dialogs.size() == 1);
      return td_api::make_object<td_api::messageChatShared>(m->shared_dialogs[0].get_shared_chat_object(td),
                                                            m->button_id);
    }
    case MessageContentType::PaidMedia: {
      const auto *m = static_cast<const MessagePaidMedia *>(content);
      return td_api::make_object<td_api::messagePaidMedia>(
          m->star_count, transform(m->media, [&](const auto &media) { return media.get_paid_media_object(td); }),
          get_text_object(m->caption), invert_media);
    }
    case MessageContentType::PaymentRefunded: {
      const auto *m = static_cast<const MessagePaymentRefunded *>(content);
      return td_api::make_object<td_api::messagePaymentRefunded>(
          get_message_sender_object(td, m->dialog_id, "messagePaymentRefunded"), m->currency, m->total_amount,
          m->invoice_payload, m->telegram_payment_charge_id, m->provider_payment_charge_id);
    }
    case MessageContentType::GiftStars: {
      const auto *m = static_cast<const MessageGiftStars *>(content);
      int64 gifter_user_id = 0;
      int64 receiver_user_id = 0;
      if (dialog_id.get_type() == DialogType::User) {
        auto user_id = dialog_id.get_user_id();
        if (is_outgoing) {
          receiver_user_id = td->user_manager_->get_user_id_object(user_id, "MessageGiftStars 2");
        } else {
          if (user_id != UserManager::get_service_notifications_user_id() && !td->user_manager_->is_user_bot(user_id) &&
              !td->user_manager_->is_user_support(user_id)) {
            gifter_user_id = td->user_manager_->get_user_id_object(user_id, "MessageGiftStars 3");
          }
        }
      } else {
        LOG(ERROR) << "Receive gifted stars in " << message_id << " in " << dialog_id << " from " << source;
      }
      return td_api::make_object<td_api::messageGiftedStars>(
          gifter_user_id, receiver_user_id, m->currency, m->amount, m->crypto_currency, m->crypto_amount, m->star_count,
          m->transaction_id, td->stickers_manager_->get_premium_gift_sticker_object(0, m->star_count));
    }
    case MessageContentType::PrizeStars: {
      const auto *m = static_cast<const MessagePrizeStars *>(content);
      return td_api::make_object<td_api::messageGiveawayPrizeStars>(
          m->star_count, m->transaction_id,
          td->dialog_manager_->get_chat_id_object(m->boosted_dialog_id, "messageGiveawayPrizeStars"),
          m->giveaway_message_id.get(), m->is_unclaimed,
          td->stickers_manager_->get_premium_gift_sticker_object(0, m->star_count));
    }
    case MessageContentType::StarGift: {
      const auto *m = static_cast<const MessageStarGift *>(content);
      StarGiftId star_gift_id;
      DialogId receiver_dialog_id;
      if (m->receiver_dialog_id != DialogId()) {
        receiver_dialog_id = m->receiver_dialog_id;
      } else if (m->owner_dialog_id != DialogId()) {
        receiver_dialog_id = m->owner_dialog_id;
      } else {
        receiver_dialog_id = is_outgoing ? dialog_id : td->dialog_manager_->get_my_dialog_id();
      }
      if (m->owner_dialog_id != DialogId() && !m->is_prepaid_upgrade) {
        star_gift_id = StarGiftId(m->owner_dialog_id, m->saved_id);
      } else {
        auto gift_message_id = m->gift_message_id != MessageId() ? m->gift_message_id : message_id;
        if (!is_outgoing && is_server && gift_message_id.is_server() && dialog_id.get_type() == DialogType::User &&
            dialog_id.get_user_id() != UserManager::get_service_notifications_user_id()) {
          star_gift_id = StarGiftId(gift_message_id.get_server_message_id());
        }
      }
      if (m->is_auction_acquired) {
        star_gift_id = {};
        sender_dialog_id = td->dialog_manager_->get_my_dialog_id();
      } else if (m->sender_dialog_id != DialogId()) {
        sender_dialog_id = m->sender_dialog_id;
      } else if (m->is_prepaid_upgrade && is_outgoing) {
        sender_dialog_id = DialogId();
      }
      auto owner_dialog_id = star_gift_id.get_dialog_id(td);
      bool is_owned = td->auth_manager_->is_bot() || owner_dialog_id == td->dialog_manager_->get_my_dialog_id() ||
                      (owner_dialog_id.get_type() == DialogType::Channel &&
                       td->chat_manager_->get_channel_status(owner_dialog_id.get_channel_id()).is_creator());
      bool can_be_deleted = is_owned && star_gift_id.is_valid() && m->star_gift.can_be_deleted() && !m->was_converted &&
                            !m->was_upgraded && !m->was_refunded;
      return td_api::make_object<td_api::messageGift>(
          m->star_gift.get_gift_object(td),
          sender_dialog_id == DialogId() ? nullptr
                                         : get_message_sender_object(td, sender_dialog_id, "messageGift sender"),
          get_message_sender_object(td, receiver_dialog_id, "messageGift receiver"), star_gift_id.get_star_gift_id(),
          get_text_object(m->text), m->gift_num, m->convert_star_count, m->upgrade_star_count, m->is_upgrade_separate,
          m->is_auction_acquired, m->name_hidden, m->is_saved, m->is_prepaid_upgrade, m->can_upgrade, can_be_deleted,
          m->was_converted, m->was_upgraded, m->was_refunded,
          StarGiftId(m->upgrade_message_id.get_server_message_id()).get_star_gift_id(), m->prepaid_upgrade_hash);
    }
    case MessageContentType::StarGiftUnique: {
      const auto *m = static_cast<const MessageStarGiftUnique *>(content);
      if (m->sender_dialog_id != DialogId()) {
        sender_dialog_id = m->sender_dialog_id;
      }
      DialogId receiver_dialog_id;
      if (m->owner_dialog_id != DialogId()) {
        receiver_dialog_id = m->owner_dialog_id;
      } else {
        receiver_dialog_id = m->is_upgrade != is_outgoing ? dialog_id : td->dialog_manager_->get_my_dialog_id();
      }
      auto origin = [&]() -> td_api::object_ptr<td_api::UpgradedGiftOrigin> {
        if (m->from_craft) {
          return td_api::make_object<td_api::upgradedGiftOriginCraft>();
        }
        if (m->is_assigned) {
          auto gram_amount = m->onchain_gram_amount;
          if (gram_amount == 0 && m->resale_price.is_ton()) {
            gram_amount = m->resale_price.get_ton_count();
          }
          if (gram_amount == 0) {
            return td_api::make_object<td_api::upgradedGiftOriginBlockchain>();
          }
          if (m->from_offer) {
            return td_api::make_object<td_api::upgradedGiftOriginOnChainOffer>(gram_amount);
          }
          return td_api::make_object<td_api::upgradedGiftOriginOnChainResale>(gram_amount);
        }
        if (m->from_offer) {
          return td_api::make_object<td_api::upgradedGiftOriginOffer>(m->resale_price.get_gift_resale_price_object(td));
        }
        if (m->is_prepaid_upgrade) {
          return td_api::make_object<td_api::upgradedGiftOriginPrepaidUpgrade>();
        }
        if (!m->resale_price.is_empty()) {
          return td_api::make_object<td_api::upgradedGiftOriginResale>(
              m->resale_price.get_gift_resale_price_object(td));
        }
        if (m->is_upgrade) {
          return td_api::make_object<td_api::upgradedGiftOriginUpgrade>(m->gift_message_id.get());
        }
        return td_api::make_object<td_api::upgradedGiftOriginTransfer>();
      }();
      if (m->was_refunded) {
        return td_api::make_object<td_api::messageRefundedUpgradedGift>(
            m->star_gift.get_gift_object(td),
            get_message_sender_object(td, sender_dialog_id, "messageRefundedUpgradedGift sender"),
            get_message_sender_object(td, receiver_dialog_id, "messageRefundedUpgradedGift receiver"),
            std::move(origin));
      }
      StarGiftId star_gift_id;
      if (m->owner_dialog_id != DialogId() && !m->is_prepaid_upgrade) {
        star_gift_id = StarGiftId(m->owner_dialog_id, m->saved_id);
      } else if (dialog_id.get_type() == DialogType::User &&
                 m->is_upgrade == (is_outgoing || dialog_id == td->dialog_manager_->get_my_dialog_id()) && is_server &&
                 message_id.is_server()) {
        auto user_id = dialog_id.get_user_id();
        if (user_id != UserManager::get_service_notifications_user_id() || m->is_upgrade) {
          star_gift_id = StarGiftId(message_id.get_server_message_id());
        }
      }
      return td_api::make_object<td_api::messageUpgradedGift>(
          m->star_gift.get_upgraded_gift_object(td),
          sender_dialog_id == DialogId(UserManager::get_service_notifications_user_id())
              ? nullptr
              : get_message_sender_object(td, sender_dialog_id, "messageUpgradedGift sender"),
          get_message_sender_object(td, receiver_dialog_id, "messageUpgradedGift receiver"), std::move(origin),
          star_gift_id.get_star_gift_id(), get_text_object(m->text), m->name_hidden, m->is_saved, m->can_transfer,
          m->was_transferred, m->transfer_star_count, m->drop_original_details_star_count, m->can_transfer_at,
          m->can_resell_at, m->can_export_at, m->can_craft_at);
    }
    case MessageContentType::PaidMessagesRefunded: {
      const auto *m = static_cast<const MessagePaidMessagesRefunded *>(content);
      return td_api::make_object<td_api::messagePaidMessagesRefunded>(m->message_count, m->star_count);
    }
    case MessageContentType::PaidMessagesPrice: {
      const auto *m = static_cast<const MessagePaidMessagesPrice *>(content);
      if (td->dialog_manager_->is_broadcast_channel(dialog_id)) {
        return td_api::make_object<td_api::messageDirectMessagePriceChanged>(
            m->broadcast_messages_allowed, !m->broadcast_messages_allowed ? 0 : m->star_count);
      }
      return td_api::make_object<td_api::messagePaidMessagePriceChanged>(m->star_count);
    }
    case MessageContentType::ConferenceCall: {
      const auto *m = static_cast<const MessageConferenceCall *>(content);
      vector<td_api::object_ptr<td_api::MessageSender>> other_participant_ids;
      for (auto participant_dialog_id : m->other_participant_dialog_ids) {
        other_participant_ids.push_back(get_message_sender_object(td, participant_dialog_id, "messageGroupCall"));
      }
      return td_api::make_object<td_api::messageGroupCall>(m->call_id, m->is_active, m->was_missed, m->is_video,
                                                           m->duration, std::move(other_participant_ids));
    }
    case MessageContentType::ToDoList: {
      const auto *m = static_cast<const MessageToDoList *>(content);
      return td_api::make_object<td_api::messageChecklist>(m->list.get_checklist_object(
          td, m->completions, dialog_id, message_id, is_outgoing, is_forward, is_real_message_content));
    }
    case MessageContentType::TodoCompletions: {
      const auto *m = static_cast<const MessageTodoCompletions *>(content);
      return td_api::make_object<td_api::messageChecklistTasksDone>(
          m->to_do_message_id.get(), vector<int32>(m->completed_task_ids), vector<int32>(m->incompleted_task_ids));
    }
    case MessageContentType::TodoAppendTasks: {
      const auto *m = static_cast<const MessageTodoAppendTasks *>(content);
      return td_api::make_object<td_api::messageChecklistTasksAdded>(
          m->to_do_message_id.get(),
          transform(m->items, [td](const ToDoItem &item) { return item.get_checklist_task_object(td, {}); }));
    }
    case MessageContentType::GiftTon: {
      const auto *m = static_cast<const MessageGiftTon *>(content);
      int64 gifter_user_id = 0;
      int64 receiver_user_id = 0;
      if (dialog_id.get_type() == DialogType::User) {
        auto user_id = dialog_id.get_user_id();
        if (is_outgoing) {
          receiver_user_id = td->user_manager_->get_user_id_object(user_id, "MessageGiftStars 2");
        } else {
          if (user_id != UserManager::get_service_notifications_user_id() && !td->user_manager_->is_user_bot(user_id) &&
              !td->user_manager_->is_user_support(user_id)) {
            gifter_user_id = td->user_manager_->get_user_id_object(user_id, "MessageGiftStars 3");
          }
        }
      } else {
        LOG(ERROR) << "Receive gifted TON in " << message_id << " in " << dialog_id << " from " << source;
      }
      return td_api::make_object<td_api::messageGiftedGrams>(
          gifter_user_id, receiver_user_id, m->crypto_amount, m->transaction_id,
          td->stickers_manager_->get_ton_gift_sticker_object(m->crypto_amount));
    }
    case MessageContentType::SuggestedPostSuccess: {
      const auto *m = static_cast<const MessageSuggestedPostSuccess *>(content);
      return td_api::make_object<td_api::messageSuggestedPostPaid>(m->suggested_post_message_id.get(),
                                                                   m->amount.get_star_amount().get_star_amount_object(),
                                                                   m->amount.get_ton_amount().get_ton_amount());
    }
    case MessageContentType::SuggestedPostRefund: {
      const auto *m = static_cast<const MessageSuggestedPostRefund *>(content);
      auto reason = [&]() -> td_api::object_ptr<td_api::SuggestedPostRefundReason> {
        if (m->is_payer_initiated) {
          return td_api::make_object<td_api::suggestedPostRefundReasonPaymentRefunded>();
        }
        return td_api::make_object<td_api::suggestedPostRefundReasonPostDeleted>();
      }();
      return td_api::make_object<td_api::messageSuggestedPostRefunded>(m->suggested_post_message_id.get(),
                                                                       std::move(reason));
    }
    case MessageContentType::SuggestedPostApproval: {
      const auto *m = static_cast<const MessageSuggestedPostApproval *>(content);
      if (m->is_balance_too_low) {
        auto price = m->price.get_suggested_post_price_object();
        if (price == nullptr) {
          LOG(ERROR) << "Have no price for messageSuggestedPostApprovalFailed in " << message_id << " in " << dialog_id
                     << " from " << source;
          price = td_api::make_object<td_api::suggestedPostPriceStar>(1);
        }
        return td_api::make_object<td_api::messageSuggestedPostApprovalFailed>(m->suggested_post_message_id.get(),
                                                                               std::move(price));
      }
      if (m->is_rejected) {
        return td_api::make_object<td_api::messageSuggestedPostDeclined>(m->suggested_post_message_id.get(),
                                                                         m->comment);
      }
      return td_api::make_object<td_api::messageSuggestedPostApproved>(
          m->suggested_post_message_id.get(), m->price.get_suggested_post_price_object(), m->send_date);
    }
    case MessageContentType::SuggestBirthday: {
      const auto *m = static_cast<const MessageSuggestBirthday *>(content);
      auto birthdate = m->birthdate.get_birthdate_object();
      if (birthdate == nullptr) {
        LOG(ERROR) << "Have empty birthdate in " << message_id << " in " << dialog_id << " from " << source;
        birthdate = td_api::make_object<td_api::birthdate>(1, 1, 0);
      }
      return td_api::make_object<td_api::messageSuggestBirthdate>(std::move(birthdate));
    }
    case MessageContentType::StarGiftPurchaseOffer: {
      const auto *m = static_cast<const MessageStarGiftPurchaseOffer *>(content);
      auto state = [&]() -> td_api::object_ptr<td_api::GiftPurchaseOfferState> {
        if (m->is_accepted) {
          return td_api::make_object<td_api::giftPurchaseOfferStateAccepted>();
        }
        if (m->is_declined) {
          return td_api::make_object<td_api::giftPurchaseOfferStateRejected>();
        }
        return td_api::make_object<td_api::giftPurchaseOfferStatePending>();
      }();
      return td_api::make_object<td_api::messageUpgradedGiftPurchaseOffer>(
          m->star_gift.get_upgraded_gift_object(td), std::move(state), m->price.get_gift_resale_price_object(td),
          m->expires_at);
    }
    case MessageContentType::StarGiftPurchaseOfferDeclined: {
      const auto *m = static_cast<const MessageStarGiftPurchaseOfferDeclined *>(content);
      return td_api::make_object<td_api::messageUpgradedGiftPurchaseOfferRejected>(
          m->star_gift.get_upgraded_gift_object(td), m->price.get_gift_resale_price_object(td),
          m->offer_message_id.get(), m->was_expired);
    }
    case MessageContentType::NewCreatorPending: {
      const auto *m = static_cast<const MessageNewCreatorPending *>(content);
      return td_api::make_object<td_api::messageChatOwnerLeft>(
          td->user_manager_->get_user_id_object(m->new_creator_user_id, "messageChatOwnerLeft"));
    }
    case MessageContentType::ChangeCreator: {
      const auto *m = static_cast<const MessageChangeCreator *>(content);
      return td_api::make_object<td_api::messageChatOwnerChanged>(
          td->user_manager_->get_user_id_object(m->new_creator_user_id, "messageChatOwnerChanged"));
    }
    case MessageContentType::NoForwardsToggle: {
      const auto *m = static_cast<const MessageNoForwardsToggle *>(content);
      return td_api::make_object<td_api::messageChatHasProtectedContentToggled>(m->request_message_id.get(),
                                                                                m->prev_value, m->new_value);
    }
    case MessageContentType::NoForwardsRequest: {
      const auto *m = static_cast<const MessageNoForwardsRequest *>(content);
      auto duration = td->option_manager_->get_option_integer("has_protected_content_disable_request_duration");
      bool is_expired = m->is_expired || G()->unix_time() >= message_date + duration;
      return td_api::make_object<td_api::messageChatHasProtectedContentDisableRequested>(is_expired);
    }
    case MessageContentType::ManagedBotCreated: {
      const auto *m = static_cast<const MessageManagedBotCreated *>(content);
      UserId manager_bot_user_id;
      if (dialog_id.get_type() == DialogType::User) {
        manager_bot_user_id = is_outgoing ? dialog_id.get_user_id() : td->user_manager_->get_my_id();
      } else {
        LOG(ERROR) << "Have messageManagedBotCreated in " << dialog_id;
        manager_bot_user_id = td->user_manager_->get_my_id();
      }
      return td_api::make_object<td_api::messageManagedBotCreated>(
          td->user_manager_->get_user_id_object(m->bot_user_id, "messageManagedBotCreated"),
          td->user_manager_->get_user_id_object(manager_bot_user_id, "messageManagedBotCreated 2"));
    }
    case MessageContentType::PollAppendAnswer: {
      const auto *m = static_cast<const MessagePollAppendAnswer *>(content);
      return td_api::make_object<td_api::messagePollOptionAdded>(m->poll_message_id.get(),
                                                                 check_utf8(m->data) ? m->data : base64_encode(m->data),
                                                                 get_formatted_text_object(nullptr, m->text, true, -1));
    }
    case MessageContentType::PollDeleteAnswer: {
      const auto *m = static_cast<const MessagePollDeleteAnswer *>(content);
      return td_api::make_object<td_api::messagePollOptionDeleted>(
          m->poll_message_id.get(), check_utf8(m->data) ? m->data : base64_encode(m->data),
          get_formatted_text_object(nullptr, m->text, true, -1));
    }
    case MessageContentType::RichText: {
      const auto *m = static_cast<const MessageRichText *>(content);
      return td_api::make_object<td_api::messageRichMessage>(
          m->rich_message.get_rich_message_object(td, skip_bot_commands));
    }
    case MessageContentType::ChangeCommunity: {
      const auto *m = static_cast<const MessageChangeCommunity *>(content);
      if (m->community_id.is_valid()) {
        return td_api::make_object<td_api::messageChatAddedToCommunity>(
            td->community_manager_->get_community_id_object(m->community_id, "messageChatAddedToCommunity"));
      } else {
        return td_api::make_object<td_api::messageChatRemovedFromCommunity>();
      }
    }
    case MessageContentType::ChatJoinedViaCommunity: {
      const auto *m = static_cast<const MessageChatJoinedViaCommunity *>(content);
      return td_api::make_object<td_api::messageChatJoinFromCommunity>(
          td->community_manager_->get_community_id_object(m->community_id, "messageChatJoinFromCommunity"));
    }
    case MessageContentType::GramTransfer: {
      const auto *m = static_cast<const MessageGramTransfer *>(content);
      UserId sender_user_id;
      if (dialog_id.get_type() == DialogType::User) {
        if (is_outgoing) {
          sender_user_id = td->user_manager_->get_my_id();
        } else {
          auto user_id = dialog_id.get_user_id();
          if (user_id != UserManager::get_service_notifications_user_id()) {
            sender_user_id = user_id;
          }
        }
      } else {
        LOG(ERROR) << "Receive TON wallet transfer in " << message_id << " in " << dialog_id << " from " << source;
      }
      return td_api::make_object<td_api::messageTonWalletTransfer>(
          td->user_manager_->get_user_id_object(sender_user_id, "messageTonWalletTransfer"), m->transaction_id,
          m->peer_address, m->amount, m->comment, m->is_comment_encrypted, m->on_ramp_provider_name);
    }
    case MessageContentType::WalletTonConnectRequest: {
      const auto *m = static_cast<const MessageWalletTonConnectRequest *>(content);
      auto state = [&]() -> td_api::object_ptr<td_api::TonConnectRequestState> {
        if (m->is_accepted) {
          return td_api::make_object<td_api::tonConnectRequestStateAccepted>();
        }
        if (m->is_declined) {
          return td_api::make_object<td_api::tonConnectRequestStateRejected>();
        }
        return td_api::make_object<td_api::tonConnectRequestStatePending>(m->expire_date);
      }();
      return td_api::make_object<td_api::messageTonConnectRequest>(m->session_id, std::move(state), m->dapp_name,
                                                                   m->topic, m->trace_id);
    }
    case MessageContentType::UnpaidMessagesAllowedByLink:
      return td_api::make_object<td_api::messageUnpaidMessagesAllowedByLink>();
    case MessageContentType::Widget: {
      const auto *m = static_cast<const MessageWidget *>(content);
      return td_api::make_object<td_api::messageWidget>(m->width, m->height, m->html, m->public_data, m->chat_data,
                                                        m->widget_id, get_text_object(m->caption), invert_media,
                                                        m->is_copy, m->can_query, m->background_query);
    }
    case MessageContentType::StarGiftOnchainOffer: {
      const auto *m = static_cast<const MessageStarGiftOnchainOffer *>(content);
      auto state = [&]() -> td_api::object_ptr<td_api::GiftOnChainPurchaseOfferState> {
        if (m->is_accepted) {
          return td_api::make_object<td_api::giftOnChainPurchaseOfferStateAccepted>();
        }
        if (m->is_declined) {
          return td_api::make_object<td_api::giftOnChainPurchaseOfferStateDeclined>(m->buyer_refund);
        }
        if (m->is_canceled) {
          return td_api::make_object<td_api::giftOnChainPurchaseOfferStateCanceled>(m->buyer_refund, m->fine);
        }
        if (m->is_expired) {
          return td_api::make_object<td_api::giftOnChainPurchaseOfferStateExpired>(m->buyer_refund);
        }
        if (m->is_settled) {
          return td_api::make_object<td_api::giftOnChainPurchaseOfferStateSettled>();
        }
        if (m->is_canceling) {
          return td_api::make_object<td_api::giftOnChainPurchaseOfferStateCanceling>();
        }
        return td_api::make_object<td_api::giftOnChainPurchaseOfferStatePending>();
      }();
      return td_api::make_object<td_api::messageUpgradedGiftOnChainPurchaseOffer>(
          m->star_gift.get_upgraded_gift_object(td), m->is_buyer, std::move(state), m->offer_address, m->amount,
          m->fee_bps, m->expires_at, m->offer_message_id.get());
    }
    case MessageContentType::BotInvite: {
      const auto *m = static_cast<const MessageBotInvite *>(content);
      return td_api::make_object<td_api::messageBotInvite>(
          td->user_manager_->get_user_id_object(m->inviter_user_id, "messageBotInvite"));
    }
    default:
      UNREACHABLE();
      return nullptr;
  }
  UNREACHABLE();
  return nullptr;
}

td_api::object_ptr<td_api::PollMedia> get_poll_media_object(const MessageContent *content, Td *td) {
  if (content == nullptr) {
    return nullptr;
  }
  switch (content->get_type()) {
    case MessageContentType::Animation: {
      const auto *m = static_cast<const MessageAnimation *>(content);
      return td_api::make_object<td_api::pollMediaAnimation>(td->animations_manager_->get_animation_object(m->file_id));
    }
    case MessageContentType::Audio: {
      const auto *m = static_cast<const MessageAudio *>(content);
      return td_api::make_object<td_api::pollMediaAudio>(td->audios_manager_->get_audio_object(m->file_id));
    }
    case MessageContentType::Document: {
      const auto *m = static_cast<const MessageDocument *>(content);
      return td_api::make_object<td_api::pollMediaDocument>(
          td->documents_manager_->get_document_object(m->file_id, PhotoFormat::Jpeg));
    }
    case MessageContentType::Location: {
      const auto *m = static_cast<const MessageLocation *>(content);
      return td_api::make_object<td_api::pollMediaLocation>(m->location.get_location_object());
    }
    case MessageContentType::Photo: {
      const auto *m = static_cast<const MessagePhoto *>(content);
      auto photo = get_photo_object(td->file_manager_.get(), m->photo);
      if (photo == nullptr) {
        LOG(ERROR) << "Have empty " << m->photo;
        return nullptr;
      }
      return td_api::make_object<td_api::pollMediaPhoto>(std::move(photo),
                                                         td->videos_manager_->get_video_object(m->video_file_id));
    }
    case MessageContentType::Sticker: {
      const auto *m = static_cast<const MessageSticker *>(content);
      auto sticker = td->stickers_manager_->get_sticker_object(m->file_id);
      CHECK(sticker != nullptr);
      return td_api::make_object<td_api::pollMediaSticker>(std::move(sticker));
    }
    case MessageContentType::Text: {
      const auto *m = static_cast<const MessageText *>(content);
      auto web_page = td->web_pages_manager_->get_link_preview_object(
          m->web_page_id, m->force_small_media, m->force_large_media, m->skip_web_page_confirmation, false);
      return td_api::make_object<td_api::pollMediaLink>(m->web_page_url, std::move(web_page));
    }
    case MessageContentType::Venue: {
      const auto *m = static_cast<const MessageVenue *>(content);
      return td_api::make_object<td_api::pollMediaVenue>(m->venue.get_venue_object());
    }
    case MessageContentType::Video: {
      const auto *m = static_cast<const MessageVideo *>(content);
      vector<td_api::object_ptr<td_api::alternativeVideo>> alternative_videos;
      vector<td_api::object_ptr<td_api::videoStoryboard>> storyboards;
      if (!td->option_manager_->get_option_boolean("video_ignore_alt_documents")) {
        for (auto file_id : m->alternative_file_ids) {
          auto video = td->videos_manager_->get_alternative_video_object(file_id, m->hls_file_ids);
          if (video != nullptr) {
            alternative_videos.push_back(std::move(video));
          }
        }
        for (auto file_id : m->storyboard_file_ids) {
          auto storyboard = td->documents_manager_->get_video_storyboard_object(file_id, m->storyboard_map_file_ids);
          if (storyboard != nullptr) {
            storyboards.push_back(std::move(storyboard));
          }
        }
      }
      return td_api::make_object<td_api::pollMediaVideo>(
          td->videos_manager_->get_video_object(m->file_id, m->alternative_file_ids), std::move(alternative_videos),
          std::move(storyboards), get_photo_object(td->file_manager_.get(), m->cover), m->start_timestamp);
    }
    default:
      return nullptr;
  }
}

td_api::object_ptr<td_api::upgradeGiftResult> get_message_content_upgrade_gift_result_object(
    const MessageContent *content, Td *td, DialogId dialog_id, MessageId message_id) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::StarGiftUnique: {
      const auto *m = static_cast<const MessageStarGiftUnique *>(content);
      if (m->was_refunded) {
        return nullptr;
      }
      StarGiftId star_gift_id;
      if (m->owner_dialog_id != DialogId()) {
        star_gift_id = StarGiftId(m->owner_dialog_id, m->saved_id);
      } else if (dialog_id.get_type() == DialogType::User && message_id.is_server()) {
        star_gift_id = StarGiftId(message_id.get_server_message_id());
      }
      return td_api::make_object<td_api::upgradeGiftResult>(
          m->star_gift.get_upgraded_gift_object(td), star_gift_id.get_star_gift_id(), m->is_saved, m->can_transfer,
          m->transfer_star_count, m->drop_original_details_star_count, m->can_transfer_at, m->can_resell_at,
          m->can_export_at);
    }
    default:
      UNREACHABLE();
      return nullptr;
  }
}

td_api::object_ptr<td_api::CraftGiftResult> get_message_content_craft_gift_result_object(const MessageContent *content,
                                                                                         Td *td, MessageId message_id) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::StarGiftUnique: {
      const auto *m = static_cast<const MessageStarGiftUnique *>(content);
      if (m->was_refunded) {
        return nullptr;
      }
      StarGiftId star_gift_id = StarGiftId(message_id.get_server_message_id());
      return td_api::make_object<td_api::craftGiftResultSuccess>(m->star_gift.get_upgraded_gift_object(td),
                                                                 star_gift_id.get_star_gift_id());
    }
    default:
      UNREACHABLE();
      return nullptr;
  }
}

bool get_message_content_has_bot_commands(const MessageContent *content) {
  const auto *text = get_message_content_text(content);
  if (text != nullptr) {
    return has_bot_commands(text);
  }
  const auto *rich_message = get_message_content_rich_message(content);
  if (rich_message != nullptr) {
    return rich_message->has_bot_commands();
  }
  return false;
}

FormattedText *get_message_content_text_mutable(MessageContent *content) {
  return const_cast<FormattedText *>(get_message_content_text(content));
}

const FormattedText *get_message_content_text(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Text:
      return &static_cast<const MessageText *>(content)->text;
    case MessageContentType::Game:
      return &static_cast<const MessageGame *>(content)->game.get_text();
    case MessageContentType::GiftPremium:
      return &static_cast<const MessageGiftPremium *>(content)->text;
    case MessageContentType::GiftCode:
      return &static_cast<const MessageGiftCode *>(content)->text;
    case MessageContentType::Poll:
      return &static_cast<const MessagePoll *>(content)->caption;
    case MessageContentType::StarGift:
      return &static_cast<const MessageStarGift *>(content)->text;
    default:
      return get_message_content_caption(content);
  }
}

const FormattedText *get_message_content_caption(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Animation:
      return &static_cast<const MessageAnimation *>(content)->caption;
    case MessageContentType::Audio:
      return &static_cast<const MessageAudio *>(content)->caption;
    case MessageContentType::Document:
      return &static_cast<const MessageDocument *>(content)->caption;
    case MessageContentType::Invoice:
      return static_cast<const MessageInvoice *>(content)->input_invoice.get_caption();
    case MessageContentType::PaidMedia:
      return &static_cast<const MessagePaidMedia *>(content)->caption;
    case MessageContentType::Photo:
      return &static_cast<const MessagePhoto *>(content)->caption;
    case MessageContentType::Video:
      return &static_cast<const MessageVideo *>(content)->caption;
    case MessageContentType::VoiceNote:
      return &static_cast<const MessageVoiceNote *>(content)->caption;
    case MessageContentType::Widget:
      return &static_cast<const MessageWidget *>(content)->caption;
    default:
      return nullptr;
  }
}

const RichMessage *get_message_content_rich_message(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::RichText:
      return &static_cast<const MessageRichText *>(content)->rich_message;
    default:
      return nullptr;
  }
}

static bool get_message_content_has_spoiler(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Animation:
      return static_cast<const MessageAnimation *>(content)->has_spoiler;
    case MessageContentType::Photo:
      return static_cast<const MessagePhoto *>(content)->has_spoiler;
    case MessageContentType::Video:
      return static_cast<const MessageVideo *>(content)->has_spoiler;
    default:
      return false;
  }
}

static void set_message_content_has_spoiler(MessageContent *content, bool has_spoiler) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Animation:
      static_cast<MessageAnimation *>(content)->has_spoiler = has_spoiler;
      break;
    case MessageContentType::Photo:
      static_cast<MessagePhoto *>(content)->has_spoiler = has_spoiler;
      break;
    case MessageContentType::Video:
      static_cast<MessageVideo *>(content)->has_spoiler = has_spoiler;
      break;
    default:
      break;
  }
}

// a photo can't be replaced with a document and vice versa in a poll or in a rich message
static bool can_replace_uploaded_message_content(const MessageContent *old_content, const MessageContent *new_content) {
  auto old_content_type = old_content->get_type();
  auto new_content_type = new_content->get_type();
  return can_be_uploaded_message_content(new_content_type) &&
         (old_content_type == MessageContentType::Photo) == (new_content_type == MessageContentType::Photo);
}

unique_ptr<MessageContent> get_uploaded_message_content(
    Td *td, const MessageContent *old_content, int32 media_pos,
    telegram_api::object_ptr<telegram_api::MessageMedia> &&media_ptr, DialogId owner_dialog_id, int32 message_date,
    bool &is_content_changed, bool &need_update, const char *source) {
  CHECK(old_content != nullptr);
  if (media_pos >= 0) {
    auto old_content_type = old_content->get_type();
    CHECK(can_message_content_have_multiple_files(old_content_type));
    switch (old_content_type) {
      case MessageContentType::PaidMedia: {
        auto paid_media = static_cast<const MessagePaidMedia *>(old_content);
        CHECK(static_cast<size_t>(media_pos) < paid_media->media.size());
        auto content = make_unique<MessagePaidMedia>(*paid_media);
        auto media = MessageExtendedMedia(td, std::move(media_ptr), owner_dialog_id);
        if (!media.has_input_media()) {
          if (!media.is_unsupported()) {
            LOG(ERROR) << "Receive invalid uploaded paid media";
          }
        } else {
          content->media[media_pos].merge_files(td, media, owner_dialog_id, true, is_content_changed, need_update);
        }
        return std::move(content);
      }
      case MessageContentType::Poll: {
        auto m =
            dup_message_content(td, DialogId(), old_content, MessageContentDupType::Send, false, MessageCopyOptions());
        CHECK(m->get_type() == MessageContentType::Poll);
        auto poll = static_cast<MessagePoll *>(m.get());
        auto new_content = get_message_content(td, FormattedText(), nullptr, std::move(media_ptr), owner_dialog_id,
                                               message_date, false, UserId(), nullptr, nullptr, source);
        auto &content =
            td->poll_manager_->get_individual_message_content(poll->poll_id, poll->attached_media, media_pos);
        CHECK(content != nullptr);
        if (!can_replace_uploaded_message_content(content.get(), new_content.get())) {
          LOG(ERROR) << "Receive " << new_content->get_type() << " instead of " << content->get_type();
          return nullptr;
        }
        if (content->get_type() == new_content->get_type()) {
          merge_message_contents(td, content.get(), new_content.get(), false, owner_dialog_id, true, is_content_changed,
                                 need_update);
        } else {
          need_update = true;
        }
        content = std::move(new_content);
        return m;
      }
      case MessageContentType::RichText: {
        auto m =
            dup_message_content(td, DialogId(), old_content, MessageContentDupType::Send, false, MessageCopyOptions());
        CHECK(m->get_type() == MessageContentType::RichText);
        auto *rich_text = static_cast<MessageRichText *>(m.get());
        auto new_content = get_message_content(td, FormattedText(), nullptr, std::move(media_ptr), owner_dialog_id,
                                               message_date, false, UserId(), nullptr, nullptr, source);
        auto &content = rich_text->rich_message.get_individual_message_content(media_pos);
        CHECK(content != nullptr);
        if (!can_replace_uploaded_message_content(content.get(), new_content.get())) {
          LOG(ERROR) << "Receive " << new_content->get_type() << " instead of " << content->get_type();
          return nullptr;
        }
        if (content->get_type() == new_content->get_type()) {
          merge_message_contents(td, content.get(), new_content.get(), false, owner_dialog_id, true, is_content_changed,
                                 need_update);
        } else {
          need_update = true;
        }
        content = std::move(new_content);
        return m;
      }
      default:
        UNREACHABLE();
    }
  }
  auto caption = get_message_content_caption(old_content);
  auto has_spoiler = get_message_content_has_spoiler(old_content);
  auto content = get_message_content(td, caption == nullptr ? FormattedText() : *caption, nullptr, std::move(media_ptr),
                                     owner_dialog_id, message_date, false, UserId(), nullptr, nullptr, source);
  if (!can_be_uploaded_message_content(content->get_type())) {
    LOG(ERROR) << "Receive " << content->get_type() << " instead of " << old_content->get_type();
    return nullptr;
  }
  set_message_content_has_spoiler(content.get(), has_spoiler);
  return content;
}

int64 get_message_content_star_count(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::PaidMedia:
      return static_cast<const MessagePaidMedia *>(content)->star_count;
    default:
      return 0;
  }
}

int32 get_message_content_duration(const MessageContent *content, const Td *td) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Animation: {
      auto animation_file_id = static_cast<const MessageAnimation *>(content)->file_id;
      return td->animations_manager_->get_animation_duration(animation_file_id);
    }
    case MessageContentType::Audio: {
      auto audio_file_id = static_cast<const MessageAudio *>(content)->file_id;
      return td->audios_manager_->get_audio_duration(audio_file_id);
    }
    case MessageContentType::Invoice:
      return static_cast<const MessageInvoice *>(content)->input_invoice.get_duration(td);
    case MessageContentType::PaidMedia: {
      int32 result = -1;
      for (const auto &media : static_cast<const MessagePaidMedia *>(content)->media) {
        result = max(result, media.get_duration(td));
      }
      return result;
    }
    case MessageContentType::Poll: {
      const auto *m = static_cast<const MessagePoll *>(content);
      int32 result = -1;
      for (const auto *poll_content :
           td->poll_manager_->get_individual_message_content_refs(m->poll_id, m->attached_media.get())) {
        if (poll_content != nullptr) {
          result = max(result, get_message_content_duration(poll_content, td));
        }
      }
      return result;
    }
    case MessageContentType::RichText: {
      const auto *m = static_cast<const MessageRichText *>(content);
      int32 result = -1;
      for (const auto *rich_text_content : m->rich_message.get_individual_message_content_refs()) {
        result = max(result, get_message_content_duration(rich_text_content, td));
      }
      return result;
    }
    case MessageContentType::Video: {
      auto video_file_id = static_cast<const MessageVideo *>(content)->file_id;
      return td->videos_manager_->get_video_duration(video_file_id);
    }
    case MessageContentType::VideoNote: {
      auto video_note_file_id = static_cast<const MessageVideoNote *>(content)->file_id;
      return td->video_notes_manager_->get_video_note_duration(video_note_file_id);
    }
    case MessageContentType::VoiceNote: {
      auto voice_file_id = static_cast<const MessageVoiceNote *>(content)->file_id;
      return td->voice_notes_manager_->get_voice_note_duration(voice_file_id);
    }
    default:
      return -1;
  }
}

int32 get_message_content_media_duration(const MessageContent *content, const Td *td) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Audio: {
      auto audio_file_id = static_cast<const MessageAudio *>(content)->file_id;
      return td->audios_manager_->get_audio_duration(audio_file_id);
    }
    case MessageContentType::Invoice:
      return static_cast<const MessageInvoice *>(content)->input_invoice.get_duration(td);
    case MessageContentType::Story: {
      auto story_full_id = static_cast<const MessageStory *>(content)->story_full_id;
      return td->story_manager_->get_story_duration(story_full_id);
    }
    case MessageContentType::Text: {
      auto web_page_id = static_cast<const MessageText *>(content)->web_page_id;
      return td->web_pages_manager_->get_web_page_media_duration(web_page_id);
    }
    case MessageContentType::Video: {
      auto video_file_id = static_cast<const MessageVideo *>(content)->file_id;
      return td->videos_manager_->get_video_duration(video_file_id);
    }
    case MessageContentType::VideoNote: {
      auto video_note_file_id = static_cast<const MessageVideoNote *>(content)->file_id;
      return td->video_notes_manager_->get_video_note_duration(video_note_file_id);
    }
    case MessageContentType::VoiceNote: {
      auto voice_file_id = static_cast<const MessageVoiceNote *>(content)->file_id;
      return td->voice_notes_manager_->get_voice_note_duration(voice_file_id);
    }
    default:
      return -1;
  }
}

bool has_message_content_cover(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Photo:
      return static_cast<const MessagePhoto *>(content)->video_file_id.is_valid();
    case MessageContentType::Video: {
      const auto *cover = &static_cast<const MessageVideo *>(content)->cover;
      if (cover->is_empty()) {
        return false;
      }
      return true;
    }
    default:
      return false;
  }
}

vector<MessageCover> get_message_content_need_to_upload_covers(Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Photo: {
      auto video_file_id = static_cast<const MessagePhoto *>(content)->video_file_id;
      if (!video_file_id.is_valid() || td->videos_manager_->get_video_cover_input_media(
                                           video_file_id, td->auth_manager_->is_bot(), false) != nullptr) {
        break;
      }
      return {MessageCover(video_file_id)};
    }
    case MessageContentType::Video: {
      const auto &cover = static_cast<const MessageVideo *>(content)->cover;
      if (cover.is_empty() ||
          photo_get_cover_input_media(td->file_manager_.get(), cover, td->auth_manager_->is_bot(), false) != nullptr) {
        break;
      }
      return {MessageCover(cover)};
    }
    case MessageContentType::Invoice: {
      auto cover = static_cast<const MessageInvoice *>(content)->input_invoice.get_need_to_upload_cover(td);
      if (cover.is_empty()) {
        break;
      }
      return {std::move(cover)};
    }
    case MessageContentType::PaidMedia: {
      vector<MessageCover> result;
      for (const auto &media : static_cast<const MessagePaidMedia *>(content)->media) {
        auto cover = media.get_need_to_upload_cover(td);
        if (!cover.is_empty()) {
          result.push_back(std::move(cover));
        }
      }
      return result;
    }
    case MessageContentType::Poll: {
      const auto *m = static_cast<const MessagePoll *>(content);
      vector<MessageCover> result;
      for (const auto *poll_content :
           td->poll_manager_->get_individual_message_content_refs(m->poll_id, m->attached_media.get())) {
        if (poll_content != nullptr) {
          append(result, get_message_content_need_to_upload_covers(td, poll_content));
        }
      }
      return result;
    }
    case MessageContentType::RichText: {
      const auto *m = static_cast<const MessageRichText *>(content);
      vector<MessageCover> result;
      for (const auto *rich_text_content : m->rich_message.get_individual_message_content_refs()) {
        append(result, get_message_content_need_to_upload_covers(td, rich_text_content));
      }
      return result;
    }
    default:
      break;
  }
  return {};
}

FileId get_message_content_any_file_id(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Animation:
      return static_cast<const MessageAnimation *>(content)->file_id;
    case MessageContentType::Audio:
      return static_cast<const MessageAudio *>(content)->file_id;
    case MessageContentType::Document:
      return static_cast<const MessageDocument *>(content)->file_id;
    case MessageContentType::Invoice:
      return static_cast<const MessageInvoice *>(content)->input_invoice.get_any_file_id();
    case MessageContentType::Photo:
      return get_photo_any_file_id(static_cast<const MessagePhoto *>(content)->photo);
    case MessageContentType::Sticker:
      return static_cast<const MessageSticker *>(content)->file_id;
    case MessageContentType::Video:
      return static_cast<const MessageVideo *>(content)->file_id;
    case MessageContentType::VideoNote:
      return static_cast<const MessageVideoNote *>(content)->file_id;
    case MessageContentType::VoiceNote:
      return static_cast<const MessageVoiceNote *>(content)->file_id;
    case MessageContentType::PaidMedia:
    case MessageContentType::Poll:
    case MessageContentType::RichText:
      UNREACHABLE();
      break;
    default:
      break;
  }
  return FileId();
}

vector<FileId> get_message_content_any_file_ids(const Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  auto content_type = content->get_type();
  if (content_type == MessageContentType::PaidMedia) {
    return transform(static_cast<const MessagePaidMedia *>(content)->media,
                     [](const MessageExtendedMedia &media) { return media.get_any_file_id(); });
  }
  if (content_type == MessageContentType::Poll) {
    const auto *m = static_cast<const MessagePoll *>(content);
    vector<FileId> file_ids;
    for (const auto *poll_content :
         td->poll_manager_->get_individual_message_content_refs(m->poll_id, m->attached_media.get())) {
      file_ids.push_back(poll_content != nullptr ? get_message_content_any_file_id(poll_content) : FileId());
    }
    return file_ids;
  }
  if (content_type == MessageContentType::RichText) {
    const auto *m = static_cast<const MessageRichText *>(content);
    return m->rich_message.get_any_file_ids();
  }
  auto file_id = get_message_content_any_file_id(content);
  if (file_id.is_valid()) {
    return {file_id};
  }
  return {};
}

FileId get_message_content_cover_any_file_id(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Photo:
      return static_cast<const MessagePhoto *>(content)->video_file_id;
    case MessageContentType::Video: {
      auto video = static_cast<const MessageVideo *>(content);
      if (!video->cover.is_empty()) {
        return get_photo_any_file_id(video->cover);
      }
      break;
    }
    case MessageContentType::PaidMedia:
    case MessageContentType::Poll:
    case MessageContentType::RichText:
      UNREACHABLE();
      break;
    default:
      break;
  }
  return {};
}

vector<FileId> get_message_content_cover_any_file_ids(const Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Photo: {
      auto video_file_id = static_cast<const MessagePhoto *>(content)->video_file_id;
      if (!video_file_id.is_valid()) {
        break;
      }
      return {video_file_id};
    }
    case MessageContentType::Video: {
      auto video = static_cast<const MessageVideo *>(content);
      if (!video->cover.is_empty()) {
        return {get_photo_any_file_id(video->cover)};
      }
      break;
    }
    case MessageContentType::PaidMedia:
      return transform(static_cast<const MessagePaidMedia *>(content)->media,
                       [](const MessageExtendedMedia &media) { return media.get_cover_any_file_id(); });
    case MessageContentType::Poll: {
      const auto *m = static_cast<const MessagePoll *>(content);
      vector<FileId> file_ids;
      for (const auto *poll_content :
           td->poll_manager_->get_individual_message_content_refs(m->poll_id, m->attached_media.get())) {
        file_ids.push_back(poll_content != nullptr ? get_message_content_cover_any_file_id(poll_content) : FileId());
      }
      return file_ids;
    }
    case MessageContentType::RichText: {
      const auto *m = static_cast<const MessageRichText *>(content);
      return m->rich_message.get_cover_any_file_ids();
    }
    default:
      break;
  }
  return {};
}

FileId get_message_content_thumbnail_file_id(const MessageContent *content, const Td *td) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Animation:
      return td->animations_manager_->get_animation_thumbnail_file_id(
          static_cast<const MessageAnimation *>(content)->file_id);
    case MessageContentType::Audio:
      return td->audios_manager_->get_audio_thumbnail_file_id(static_cast<const MessageAudio *>(content)->file_id);
    case MessageContentType::Document:
      return td->documents_manager_->get_document_thumbnail_file_id(
          static_cast<const MessageDocument *>(content)->file_id);
    case MessageContentType::Invoice:
      return static_cast<const MessageInvoice *>(content)->input_invoice.get_thumbnail_file_id(td);
    case MessageContentType::Photo:
      return get_photo_thumbnail_file_id(static_cast<const MessagePhoto *>(content)->photo);
    case MessageContentType::Sticker:
      return td->stickers_manager_->get_sticker_thumbnail_file_id(
          static_cast<const MessageSticker *>(content)->file_id);
    case MessageContentType::Video:
      return td->videos_manager_->get_video_thumbnail_file_id(static_cast<const MessageVideo *>(content)->file_id);
    case MessageContentType::VideoNote:
      return td->video_notes_manager_->get_video_note_thumbnail_file_id(
          static_cast<const MessageVideoNote *>(content)->file_id);
    case MessageContentType::VoiceNote:
      return FileId();
    case MessageContentType::PaidMedia:
    case MessageContentType::Poll:
    case MessageContentType::RichText:
      UNREACHABLE();
      return FileId();
    default:
      break;
  }
  return FileId();
}

vector<FileId> get_message_content_thumbnail_file_ids(const MessageContent *content, const Td *td) {
  CHECK(content != nullptr);
  auto content_type = content->get_type();
  if (content_type == MessageContentType::PaidMedia) {
    return transform(static_cast<const MessagePaidMedia *>(content)->media,
                     [&](const MessageExtendedMedia &media) { return media.get_thumbnail_file_id(td); });
  }
  if (content_type == MessageContentType::Poll) {
    const auto *m = static_cast<const MessagePoll *>(content);
    vector<FileId> file_ids;
    for (const auto *poll_content :
         td->poll_manager_->get_individual_message_content_refs(m->poll_id, m->attached_media.get())) {
      file_ids.push_back(poll_content != nullptr ? get_message_content_thumbnail_file_id(poll_content, td) : FileId());
    }
    return file_ids;
  }
  if (content_type == MessageContentType::RichText) {
    const auto *m = static_cast<const MessageRichText *>(content);
    vector<FileId> file_ids;
    for (const auto *rich_text_content : m->rich_message.get_individual_message_content_refs()) {
      file_ids.push_back(get_message_content_thumbnail_file_id(rich_text_content, td));
    }
    return file_ids;
  }
  auto file_id = get_message_content_thumbnail_file_id(content, td);
  if (file_id.is_valid()) {
    return {file_id};
  }
  return {};
}

vector<FileId> get_message_content_file_ids(const MessageContent *content, const Td *td) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Photo: {
      const auto *photo = static_cast<const MessagePhoto *>(content);
      auto file_ids = photo_get_file_ids(photo->photo);
      if (photo->video_file_id.is_valid()) {
        Document(Document::Type::Video, photo->video_file_id).append_file_ids(td, file_ids);
      }
      return file_ids;
    }
    case MessageContentType::Animation:
    case MessageContentType::Audio:
    case MessageContentType::Document:
    case MessageContentType::Sticker:
    case MessageContentType::VideoNote:
    case MessageContentType::VoiceNote: {
      auto document_type = [&] {
        switch (content->get_type()) {
          case MessageContentType::Animation:
            return Document::Type::Animation;
          case MessageContentType::Audio:
            return Document::Type::Audio;
          case MessageContentType::Document:
            return Document::Type::General;
          case MessageContentType::Sticker:
            return Document::Type::Sticker;
          case MessageContentType::VideoNote:
            return Document::Type::VideoNote;
          case MessageContentType::VoiceNote:
            return Document::Type::VoiceNote;
          default:
            UNREACHABLE();
            return Document::Type::Unknown;
        }
      }();
      return Document(document_type, get_message_content_any_file_id(content)).get_file_ids(td);
    }
    case MessageContentType::Video: {
      auto video = static_cast<const MessageVideo *>(content);
      auto file_ids = Document(Document::Type::Video, video->file_id).get_file_ids(td);
      for (auto file_id : video->alternative_file_ids) {
        Document(Document::Type::Video, file_id).append_file_ids(td, file_ids);
      }
      for (auto file_id : video->hls_file_ids) {
        Document(Document::Type::General, file_id).append_file_ids(td, file_ids);
      }
      for (auto file_id : video->storyboard_file_ids) {
        Document(Document::Type::General, file_id).append_file_ids(td, file_ids);
      }
      for (auto file_id : video->storyboard_map_file_ids) {
        Document(Document::Type::General, file_id).append_file_ids(td, file_ids);
      }
      photo_append_file_ids(video->cover, file_ids);
      return file_ids;
    }
    case MessageContentType::Game:
      return static_cast<const MessageGame *>(content)->game.get_file_ids(td);
    case MessageContentType::Invoice:
      return static_cast<const MessageInvoice *>(content)->input_invoice.get_file_ids(td);
    case MessageContentType::ChatChangePhoto:
      return photo_get_file_ids(static_cast<const MessageChatChangePhoto *>(content)->photo);
    case MessageContentType::PassportDataReceived: {
      vector<FileId> file_ids;
      for (auto &value : static_cast<const MessagePassportDataReceived *>(content)->values) {
        auto process_encrypted_secure_file = [&file_ids](const EncryptedSecureFile &file) {
          if (file.file.file_id.is_valid()) {
            file_ids.push_back(file.file.file_id);
          }
        };
        for (auto &file : value.files) {
          process_encrypted_secure_file(file);
        }
        process_encrypted_secure_file(value.front_side);
        process_encrypted_secure_file(value.reverse_side);
        process_encrypted_secure_file(value.selfie);
        for (auto &file : value.translations) {
          process_encrypted_secure_file(file);
        }
      }
      return file_ids;
    }
    case MessageContentType::SuggestProfilePhoto:
      return photo_get_file_ids(static_cast<const MessageSuggestProfilePhoto *>(content)->photo);
    case MessageContentType::WebViewWriteAccessAllowed:
      return static_cast<const MessageWebViewWriteAccessAllowed *>(content)->web_app.get_file_ids(td);
    case MessageContentType::SetBackground:
      // background file references are repaired independently
      return {};
    case MessageContentType::Story:
      // story file references are repaired independently
      return {};
    case MessageContentType::PaidMedia: {
      vector<FileId> file_ids;
      for (const auto &media : static_cast<const MessagePaidMedia *>(content)->media) {
        media.append_file_ids(td, file_ids);
      }
      return file_ids;
    }
    case MessageContentType::Poll: {
      auto poll = static_cast<const MessagePoll *>(content);
      auto file_ids = td->poll_manager_->get_poll_file_ids(poll->poll_id);
      if (poll->attached_media != nullptr) {
        append(file_ids, get_message_content_file_ids(poll->attached_media.get(), td));
      }
      return file_ids;
    }
    case MessageContentType::RichText: {
      auto rich_text = static_cast<const MessageRichText *>(content);
      vector<FileId> file_ids;
      rich_text->rich_message.append_file_ids(td, file_ids);
      return file_ids;
    }
    default:
      return {};
  }
}

StoryFullId get_message_content_story_full_id(const Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Text:
      return td->web_pages_manager_->get_web_page_story_full_id(static_cast<const MessageText *>(content)->web_page_id);
    case MessageContentType::Story:
      return static_cast<const MessageStory *>(content)->story_full_id;
    default:
      return StoryFullId();
  }
}

string get_message_content_search_text(const Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Text: {
      const auto *m = static_cast<const MessageText *>(content);
      if (!m->web_page_id.is_valid()) {
        return m->text.text;
      }
      return PSTRING() << m->text.text << ' ' << td->web_pages_manager_->get_web_page_search_text(m->web_page_id);
    }
    case MessageContentType::RichText: {
      const auto *m = static_cast<const MessageRichText *>(content);
      string result;
      m->rich_message.for_each_text([&result](Slice text) {
        if (!result.empty()) {
          result += ' ';
        }
        result.append(text.data(), text.size());
      });
      return result;
    }
    case MessageContentType::Animation: {
      const auto *m = static_cast<const MessageAnimation *>(content);
      return PSTRING() << td->animations_manager_->get_animation_search_text(m->file_id) << ' ' << m->caption.text;
    }
    case MessageContentType::Audio: {
      const auto *m = static_cast<const MessageAudio *>(content);
      return PSTRING() << td->audios_manager_->get_audio_search_text(m->file_id) << ' ' << m->caption.text;
    }
    case MessageContentType::Document: {
      const auto *m = static_cast<const MessageDocument *>(content);
      return PSTRING() << td->documents_manager_->get_document_search_text(m->file_id) << ' ' << m->caption.text;
    }
    case MessageContentType::Invoice: {
      const auto *m = static_cast<const MessageInvoice *>(content);
      return m->input_invoice.get_caption()->text;
    }
    case MessageContentType::PaidMedia: {
      const auto *m = static_cast<const MessagePaidMedia *>(content);
      return m->caption.text;
    }
    case MessageContentType::Photo: {
      const auto *m = static_cast<const MessagePhoto *>(content);
      return m->caption.text;
    }
    case MessageContentType::Video: {
      const auto *m = static_cast<const MessageVideo *>(content);
      return PSTRING() << td->videos_manager_->get_video_search_text(m->file_id) << ' ' << m->caption.text;
    }
    case MessageContentType::Poll: {
      const auto *m = static_cast<const MessagePoll *>(content);
      return PSTRING() << td->poll_manager_->get_poll_search_text(m->poll_id) << ' ' << m->caption.text;
    }
    case MessageContentType::TopicCreate: {
      const auto *m = static_cast<const MessageTopicCreate *>(content);
      return m->title;
    }
    case MessageContentType::TopicEdit: {
      const auto *m = static_cast<const MessageTopicEdit *>(content);
      return m->edited_data.get_title();
    }
    case MessageContentType::GiftPremium: {
      const auto *m = static_cast<const MessageGiftPremium *>(content);
      return m->text.text;
    }
    case MessageContentType::GiftCode: {
      const auto *m = static_cast<const MessageGiftCode *>(content);
      return m->text.text;
    }
    case MessageContentType::StarGift: {
      const auto *m = static_cast<const MessageStarGift *>(content);
      return m->text.text;
    }
    case MessageContentType::StarGiftUnique: {
      const auto *m = static_cast<const MessageStarGiftUnique *>(content);
      return m->text.text;
    }
    case MessageContentType::ToDoList: {
      const auto *m = static_cast<const MessageToDoList *>(content);
      return m->list.get_search_text();
    }
    case MessageContentType::Widget:
      return static_cast<const MessageWidget *>(content)->caption.text;
    case MessageContentType::Contact:
    case MessageContentType::Game:
    case MessageContentType::LiveLocation:
    case MessageContentType::Location:
    case MessageContentType::Sticker:
    case MessageContentType::Story:
    case MessageContentType::Unsupported:
    case MessageContentType::Venue:
    case MessageContentType::VideoNote:
    case MessageContentType::VoiceNote:
    case MessageContentType::ChatCreate:
    case MessageContentType::ChatChangeTitle:
    case MessageContentType::ChatChangePhoto:
    case MessageContentType::ChatDeletePhoto:
    case MessageContentType::ChatDeleteHistory:
    case MessageContentType::ChatAddUsers:
    case MessageContentType::ChatJoinedByLink:
    case MessageContentType::ChatDeleteUser:
    case MessageContentType::ChatMigrateTo:
    case MessageContentType::ChannelCreate:
    case MessageContentType::ChannelMigrateFrom:
    case MessageContentType::PinMessage:
    case MessageContentType::GameScore:
    case MessageContentType::ScreenshotTaken:
    case MessageContentType::ChatSetTtl:
    case MessageContentType::Call:
    case MessageContentType::PaymentSuccessful:
    case MessageContentType::ContactRegistered:
    case MessageContentType::ExpiredPhoto:
    case MessageContentType::ExpiredVideo:
    case MessageContentType::CustomServiceAction:
    case MessageContentType::WebsiteConnected:
    case MessageContentType::PassportDataSent:
    case MessageContentType::PassportDataReceived:
    case MessageContentType::Dice:
    case MessageContentType::ProximityAlertTriggered:
    case MessageContentType::GroupCall:
    case MessageContentType::InviteToGroupCall:
    case MessageContentType::ChatSetTheme:
    case MessageContentType::WebViewDataSent:
    case MessageContentType::WebViewDataReceived:
    case MessageContentType::SuggestProfilePhoto:
    case MessageContentType::WriteAccessAllowed:
    case MessageContentType::RequestedDialog:
    case MessageContentType::WebViewWriteAccessAllowed:
    case MessageContentType::SetBackground:
    case MessageContentType::WriteAccessAllowedByRequest:
    case MessageContentType::Giveaway:
    case MessageContentType::GiveawayLaunch:
    case MessageContentType::GiveawayResults:
    case MessageContentType::GiveawayWinners:
    case MessageContentType::ExpiredVideoNote:
    case MessageContentType::ExpiredVoiceNote:
    case MessageContentType::BoostApply:
    case MessageContentType::DialogShared:
    case MessageContentType::PaymentRefunded:
    case MessageContentType::GiftStars:
    case MessageContentType::PrizeStars:
    case MessageContentType::PaidMessagesRefunded:
    case MessageContentType::PaidMessagesPrice:
    case MessageContentType::ConferenceCall:
    case MessageContentType::TodoCompletions:
    case MessageContentType::TodoAppendTasks:
    case MessageContentType::GiftTon:
    case MessageContentType::SuggestedPostSuccess:
    case MessageContentType::SuggestedPostRefund:
    case MessageContentType::SuggestedPostApproval:
    case MessageContentType::SuggestBirthday:
    case MessageContentType::StarGiftPurchaseOffer:
    case MessageContentType::StarGiftPurchaseOfferDeclined:
    case MessageContentType::NewCreatorPending:
    case MessageContentType::ChangeCreator:
    case MessageContentType::NoForwardsToggle:
    case MessageContentType::NoForwardsRequest:
    case MessageContentType::ManagedBotCreated:
    case MessageContentType::PollAppendAnswer:
    case MessageContentType::PollDeleteAnswer:
    case MessageContentType::ChangeCommunity:
    case MessageContentType::ChatJoinedViaCommunity:
    case MessageContentType::GramTransfer:
    case MessageContentType::WalletTonConnectRequest:
    case MessageContentType::UnpaidMessagesAllowedByLink:
    case MessageContentType::StarGiftOnchainOffer:
    case MessageContentType::BotInvite:
      return string();
    default:
      UNREACHABLE();
      return string();
  }
}

int64 get_message_content_stake_ton_count(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Dice:
      return static_cast<const MessageDice *>(content)->stake_ton_count;
    default:
      return 0;
  }
}

int64 get_message_content_prize_ton_count(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Dice:
      return static_cast<const MessageDice *>(content)->prize_ton_count;
    default:
      return 0;
  }
}

void extract_message_content_authentication_codes(const MessageContent *content, vector<string> &authentication_codes) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Text:
      find_authentication_codes(static_cast<const MessageText *>(content)->text.text, authentication_codes);
      return;
    case MessageContentType::RichText:
      static_cast<const MessageRichText *>(content)->rich_message.for_each_text(
          [&](Slice text) { find_authentication_codes(text, authentication_codes); });
      return;
    default:
      return;
  }
}

void update_message_content_widget_data(MessageContent *content, string &&public_data, int64 public_data_hash,
                                        string &&chat_data, bool update_chat_data, bool &is_content_changed,
                                        bool &need_update) {
  CHECK(content != nullptr);
  if (content->get_type() != MessageContentType::Widget) {
    if (content->get_type() != MessageContentType::Unsupported) {
      LOG(ERROR) << "Receive widget data for a message of type " << content->get_type();
    }
    return;
  }
  auto *m = static_cast<MessageWidget *>(content);
  if (m->public_data != public_data) {
    m->public_data = std::move(public_data);
    need_update = true;
  }
  if (update_chat_data && m->chat_data != chat_data) {
    m->chat_data = std::move(chat_data);
    need_update = true;
  }
  if (m->public_data_hash != public_data_hash) {
    m->public_data_hash = public_data_hash;
    is_content_changed = true;
  }
}

std::pair<string, int64> get_message_content_widget_public_data(const MessageContent *content) {
  CHECK(content != nullptr);
  CHECK(content->get_type() == MessageContentType::Widget);
  const auto *m = static_cast<const MessageWidget *>(content);
  return {m->public_data, m->public_data_hash};
}

bool update_message_content_extended_media(
    MessageContent *content, vector<telegram_api::object_ptr<telegram_api::MessageExtendedMedia>> extended_media,
    DialogId owner_dialog_id, Td *td) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Invoice:
      if (extended_media.size() != 1) {
        LOG(ERROR) << "Receive " << extended_media.size() << " extended media in " << owner_dialog_id;
        return false;
      }
      return static_cast<MessageInvoice *>(content)->input_invoice.update_extended_media(std::move(extended_media[0]),
                                                                                         owner_dialog_id, td);
    case MessageContentType::PaidMedia: {
      auto &media = static_cast<MessagePaidMedia *>(content)->media;
      if (extended_media.size() != media.size()) {
        LOG(ERROR) << "Receive " << extended_media.size() << " paid media instead of " << media.size() << " in "
                   << owner_dialog_id;
        return false;
      }
      bool result = false;
      for (size_t i = 0; i < media.size(); i++) {
        if (media[i].update_to(td, std::move(extended_media[i]), owner_dialog_id)) {
          result = true;
        }
      }
      return result;
    }
    case MessageContentType::Unsupported:
      return false;
    default:
      LOG(ERROR) << "Receive updateMessageExtendedMedia for a message of type " << content->get_type() << " in "
                 << owner_dialog_id;
      return false;
  }
}

bool need_poll_message_content_extended_media(const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Invoice:
      return static_cast<const MessageInvoice *>(content)->input_invoice.need_poll_extended_media();
    case MessageContentType::PaidMedia: {
      const auto &media = static_cast<const MessagePaidMedia *>(content)->media;
      for (auto &extended_media : media) {
        if (extended_media.need_poll()) {
          return true;
        }
      }
      return false;
    }
    default:
      return false;
  }
}

bool need_poll_conference_call_message_content(const MessageContent *content) {
  CHECK(content != nullptr);
  CHECK(content->get_type() == MessageContentType::ConferenceCall);
  const auto *call = static_cast<const MessageConferenceCall *>(content);
  return call->duration == 0 && !call->is_active && !call->was_missed;
}

void set_message_content_video_start_timestamp(MessageContent *content, int32 start_timestamp) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Video:
      static_cast<MessageVideo *>(content)->start_timestamp = start_timestamp;
      return;
    default:
      return;
  }
}

void get_message_content_animated_emoji_click_sticker(const MessageContent *content, MessageFullId message_full_id,
                                                      Td *td, Promise<td_api::object_ptr<td_api::sticker>> &&promise) {
  CHECK(content != nullptr);
  if (content->get_type() != MessageContentType::Text) {
    return promise.set_error(400, "Message is not an animated emoji message");
  }

  const auto &text = static_cast<const MessageText *>(content)->text;
  if (!can_be_animated_emoji(text)) {
    return promise.set_error(400, "Message is not an animated emoji message");
  }
  td->stickers_manager_->get_animated_emoji_click_sticker(text.text, message_full_id, std::move(promise));
}

void on_message_content_animated_emoji_clicked(const MessageContent *content, MessageFullId message_full_id, Td *td,
                                               string &&emoji, string &&data) {
  CHECK(content != nullptr);
  if (content->get_type() != MessageContentType::Text) {
    return;
  }

  remove_emoji_modifiers_in_place(emoji);
  auto &text = static_cast<const MessageText *>(content)->text;
  if (!text.entities.empty() || remove_emoji_modifiers(text.text) != emoji) {
    return;
  }
  auto error = td->stickers_manager_->on_animated_emoji_message_clicked(std::move(emoji), message_full_id, data);
  if (error.is_error()) {
    LOG(WARNING) << "Failed to process animated emoji click with data \"" << data << "\": " << error;
  }
}

bool need_reget_message_content(const Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Unsupported: {
      const auto *m = static_cast<const MessageUnsupported *>(content);
      return m->version != MessageUnsupported::CURRENT_VERSION;
    }
    case MessageContentType::Invoice: {
      const auto *m = static_cast<const MessageInvoice *>(content);
      return m->input_invoice.need_reget();
    }
    case MessageContentType::PaidMedia: {
      const auto *m = static_cast<const MessagePaidMedia *>(content);
      for (const auto &media : m->media) {
        if (media.need_reget()) {
          return true;
        }
      }
      return false;
    }
    case MessageContentType::Poll: {
      const auto *m = static_cast<const MessagePoll *>(content);
      for (const auto *poll_content :
           td->poll_manager_->get_individual_message_content_refs(m->poll_id, m->attached_media.get())) {
        if (poll_content != nullptr && need_reget_message_content(td, poll_content)) {
          return true;
        }
      }
      return false;
    }
    case MessageContentType::Video: {
      const auto *m = static_cast<const MessageVideo *>(content);
      for (auto file_id : m->alternative_file_ids) {
        const string &mime_type = td->videos_manager_->get_video_mime_type(file_id);
        if (mime_type == "application/x-tgstoryboard" || mime_type == "application/x-tgstoryboardmap") {
          return true;
        }
      }
      return false;
    }
    case MessageContentType::RichText: {
      const auto *m = static_cast<const MessageRichText *>(content);
      return m->rich_message.need_reget();
    }
    default:
      return false;
  }
}

bool need_delay_message_content_notification(const MessageContent *content, UserId my_user_id) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::ChatChangeTitle:
    case MessageContentType::ChatChangePhoto:
    case MessageContentType::ChatDeletePhoto:
    case MessageContentType::ChatJoinedByLink:
      return true;
    case MessageContentType::ChatAddUsers: {
      auto &added_user_ids = static_cast<const MessageChatAddUsers *>(content)->user_ids;
      return !td::contains(added_user_ids, my_user_id);
    }
    case MessageContentType::ChatDeleteUser:
      return static_cast<const MessageChatDeleteUser *>(content)->user_id != my_user_id;
    default:
      return false;
  }
}

void update_expired_message_content(unique_ptr<MessageContent> &content) {
  switch (content->get_type()) {
    case MessageContentType::Photo:
      content = make_unique<MessageExpiredPhoto>();
      break;
    case MessageContentType::Video:
      content = make_unique<MessageExpiredVideo>();
      break;
    case MessageContentType::Unsupported:
      // can happen if message content file identifier is broken
      break;
    case MessageContentType::VideoNote:
      content = make_unique<MessageExpiredVideoNote>();
      break;
    case MessageContentType::VoiceNote:
      content = make_unique<MessageExpiredVoiceNote>();
      break;
    case MessageContentType::ExpiredPhoto:
    case MessageContentType::ExpiredVideo:
    case MessageContentType::ExpiredVideoNote:
    case MessageContentType::ExpiredVoiceNote:
      // can happen if message content has been reget from somewhere
      break;
    case MessageContentType::Animation:
    case MessageContentType::Audio:
    case MessageContentType::Document:
    case MessageContentType::Sticker:
      // can happen if server will send a document with a wrong content
      content = make_unique<MessageExpiredVideo>();
      break;
    default:
      UNREACHABLE();
  }
}

void update_failed_to_send_message_content(Td *td, unique_ptr<MessageContent> &content) {
  // do not forget about failed to send message forwards
  switch (content->get_type()) {
    case MessageContentType::Poll: {
      const auto *message_poll = static_cast<const MessagePoll *>(content.get());
      if (PollManager::is_local_poll_id(message_poll->poll_id)) {
        td->poll_manager_->stop_local_poll(message_poll->poll_id);
      }
      break;
    }
    default:
      // nothing to do
      break;
  }
}

void add_message_content_dependencies(Dependencies &dependencies, const MessageContent *message_content,
                                      UserId my_user_id, bool is_bot) {
  CHECK(message_content != nullptr);
  switch (message_content->get_type()) {
    case MessageContentType::Text: {
      const auto *content = static_cast<const MessageText *>(message_content);
      dependencies.add(content->web_page_id);
      break;
    }
    case MessageContentType::Animation:
      break;
    case MessageContentType::Audio:
      break;
    case MessageContentType::Contact: {
      const auto *content = static_cast<const MessageContact *>(message_content);
      dependencies.add(content->contact.get_user_id());
      break;
    }
    case MessageContentType::Document:
      break;
    case MessageContentType::Game: {
      const auto *content = static_cast<const MessageGame *>(message_content);
      dependencies.add(content->game.get_bot_user_id());
      break;
    }
    case MessageContentType::Invoice:
      break;
    case MessageContentType::LiveLocation:
      break;
    case MessageContentType::Location:
      break;
    case MessageContentType::Photo:
      break;
    case MessageContentType::Sticker:
      break;
    case MessageContentType::Venue:
      break;
    case MessageContentType::Video:
      break;
    case MessageContentType::VideoNote:
      break;
    case MessageContentType::VoiceNote:
      break;
    case MessageContentType::ChatCreate: {
      const auto *content = static_cast<const MessageChatCreate *>(message_content);
      for (auto &participant_user_id : content->participant_user_ids) {
        dependencies.add(participant_user_id);
      }
      break;
    }
    case MessageContentType::ChatChangeTitle:
      break;
    case MessageContentType::ChatChangePhoto:
      break;
    case MessageContentType::ChatDeletePhoto:
      break;
    case MessageContentType::ChatDeleteHistory:
      break;
    case MessageContentType::ChatAddUsers: {
      const auto *content = static_cast<const MessageChatAddUsers *>(message_content);
      for (auto &user_id : content->user_ids) {
        dependencies.add(user_id);
      }
      break;
    }
    case MessageContentType::ChatJoinedByLink:
      break;
    case MessageContentType::ChatDeleteUser: {
      const auto *content = static_cast<const MessageChatDeleteUser *>(message_content);
      dependencies.add(content->user_id);
      break;
    }
    case MessageContentType::ChatMigrateTo: {
      const auto *content = static_cast<const MessageChatMigrateTo *>(message_content);
      dependencies.add(content->migrated_to_channel_id);
      break;
    }
    case MessageContentType::ChannelCreate:
      break;
    case MessageContentType::ChannelMigrateFrom: {
      const auto *content = static_cast<const MessageChannelMigrateFrom *>(message_content);
      dependencies.add(content->migrated_from_chat_id);
      break;
    }
    case MessageContentType::PinMessage:
      break;
    case MessageContentType::GameScore:
      break;
    case MessageContentType::ScreenshotTaken:
      break;
    case MessageContentType::ChatSetTtl: {
      const auto *content = static_cast<const MessageChatSetTtl *>(message_content);
      dependencies.add(content->from_user_id);
      break;
    }
    case MessageContentType::Unsupported:
      break;
    case MessageContentType::Call:
      break;
    case MessageContentType::PaymentSuccessful: {
      const auto *content = static_cast<const MessagePaymentSuccessful *>(message_content);
      dependencies.add_dialog_and_dependencies(content->invoice_dialog_id);
      break;
    }
    case MessageContentType::ContactRegistered:
      break;
    case MessageContentType::ExpiredPhoto:
      break;
    case MessageContentType::ExpiredVideo:
      break;
    case MessageContentType::CustomServiceAction:
      break;
    case MessageContentType::WebsiteConnected:
      break;
    case MessageContentType::PassportDataSent:
      break;
    case MessageContentType::PassportDataReceived:
      break;
    case MessageContentType::Poll: {
      const auto *content = static_cast<const MessagePoll *>(message_content);
      // no need to add poll dependencies, because they are forcibly loaded with the poll
      if (content->attached_media != nullptr) {
        add_message_content_dependencies(dependencies, content->attached_media.get(), my_user_id, is_bot);
      }
      break;
    }
    case MessageContentType::Dice:
      break;
    case MessageContentType::ProximityAlertTriggered: {
      const auto *content = static_cast<const MessageProximityAlertTriggered *>(message_content);
      dependencies.add_message_sender_dependencies(content->traveler_dialog_id);
      dependencies.add_message_sender_dependencies(content->watcher_dialog_id);
      break;
    }
    case MessageContentType::GroupCall:
      break;
    case MessageContentType::InviteToGroupCall: {
      const auto *content = static_cast<const MessageInviteToGroupCall *>(message_content);
      for (auto &user_id : content->user_ids) {
        dependencies.add(user_id);
      }
      break;
    }
    case MessageContentType::ChatSetTheme: {
      const auto *content = static_cast<const MessageChatSetTheme *>(message_content);
      content->chat_theme.add_dependencies(dependencies);
      break;
    }
    case MessageContentType::WebViewDataSent:
      break;
    case MessageContentType::WebViewDataReceived:
      break;
    case MessageContentType::GiftPremium:
      break;
    case MessageContentType::TopicCreate:
      break;
    case MessageContentType::TopicEdit:
      break;
    case MessageContentType::SuggestProfilePhoto:
      break;
    case MessageContentType::WriteAccessAllowed:
      break;
    case MessageContentType::RequestedDialog: {
      const auto *content = static_cast<const MessageRequestedDialog *>(message_content);
      if (!is_bot) {
        for (auto dialog_id : content->shared_dialog_ids) {
          if (dialog_id.get_type() == DialogType::User) {
            dependencies.add(dialog_id.get_user_id());
          } else {
            dependencies.add_dialog_and_dependencies(dialog_id);
          }
        }
      }
      break;
    }
    case MessageContentType::WebViewWriteAccessAllowed:
      break;
    case MessageContentType::SetBackground:
      break;
    case MessageContentType::Story: {
      const auto *content = static_cast<const MessageStory *>(message_content);
      dependencies.add(content->story_full_id);
      break;
    }
    case MessageContentType::WriteAccessAllowedByRequest:
      break;
    case MessageContentType::GiftCode: {
      const auto *content = static_cast<const MessageGiftCode *>(message_content);
      dependencies.add_message_sender_dependencies(content->creator_dialog_id);
      break;
    }
    case MessageContentType::Giveaway: {
      const auto *content = static_cast<const MessageGiveaway *>(message_content);
      content->giveaway_parameters.add_dependencies(dependencies);
      break;
    }
    case MessageContentType::GiveawayLaunch:
      break;
    case MessageContentType::GiveawayResults:
      break;
    case MessageContentType::GiveawayWinners: {
      const auto *content = static_cast<const MessageGiveawayWinners *>(message_content);
      dependencies.add_dialog_and_dependencies(DialogId(content->boosted_channel_id));
      for (auto &user_id : content->winner_user_ids) {
        dependencies.add(user_id);
      }
      break;
    }
    case MessageContentType::ExpiredVideoNote:
      break;
    case MessageContentType::ExpiredVoiceNote:
      break;
    case MessageContentType::BoostApply:
      break;
    case MessageContentType::DialogShared:
      break;
    case MessageContentType::PaidMedia:
      break;
    case MessageContentType::PaymentRefunded: {
      const auto *content = static_cast<const MessagePaymentRefunded *>(message_content);
      dependencies.add_message_sender_dependencies(content->dialog_id);
      break;
    }
    case MessageContentType::GiftStars:
      break;
    case MessageContentType::PrizeStars: {
      const auto *content = static_cast<const MessagePrizeStars *>(message_content);
      dependencies.add_dialog_and_dependencies(content->boosted_dialog_id);
      break;
    }
    case MessageContentType::StarGift: {
      const auto *content = static_cast<const MessageStarGift *>(message_content);
      content->star_gift.add_dependencies(dependencies);
      dependencies.add_message_sender_dependencies(content->sender_dialog_id);
      dependencies.add_message_sender_dependencies(content->receiver_dialog_id);
      dependencies.add_message_sender_dependencies(content->owner_dialog_id);
      if ((content->receiver_dialog_id == DialogId() && content->owner_dialog_id == DialogId()) ||
          content->is_auction_acquired) {
        // possible sender or receiver
        dependencies.add(my_user_id);
      }
      add_formatted_text_dependencies(dependencies, &content->text);
      break;
    }
    case MessageContentType::StarGiftUnique: {
      const auto *content = static_cast<const MessageStarGiftUnique *>(message_content);
      content->star_gift.add_dependencies(dependencies);
      dependencies.add_message_sender_dependencies(content->sender_dialog_id);
      dependencies.add_message_sender_dependencies(content->owner_dialog_id);
      if (content->owner_dialog_id == DialogId()) {
        // possible receiver
        dependencies.add(my_user_id);
      }
      add_formatted_text_dependencies(dependencies, &content->text);
      break;
    }
    case MessageContentType::PaidMessagesRefunded:
      break;
    case MessageContentType::PaidMessagesPrice:
      break;
    case MessageContentType::ConferenceCall: {
      const auto *content = static_cast<const MessageConferenceCall *>(message_content);
      for (auto dialog_id : content->other_participant_dialog_ids) {
        dependencies.add_message_sender_dependencies(dialog_id);
      }
      break;
    }
    case MessageContentType::ToDoList: {
      const auto *content = static_cast<const MessageToDoList *>(message_content);
      content->list.add_dependencies(dependencies);
      for (const auto &completion : content->completions) {
        completion.add_dependencies(dependencies);
      }
      break;
    }
    case MessageContentType::TodoCompletions:
      break;
    case MessageContentType::TodoAppendTasks:
      break;
    case MessageContentType::GiftTon:
      break;
    case MessageContentType::SuggestedPostSuccess:
      break;
    case MessageContentType::SuggestedPostRefund:
      break;
    case MessageContentType::SuggestedPostApproval:
      break;
    case MessageContentType::SuggestBirthday:
      break;
    case MessageContentType::StarGiftPurchaseOffer: {
      const auto *content = static_cast<const MessageStarGiftPurchaseOffer *>(message_content);
      content->star_gift.add_dependencies(dependencies);
      break;
    }
    case MessageContentType::StarGiftPurchaseOfferDeclined: {
      const auto *content = static_cast<const MessageStarGiftPurchaseOfferDeclined *>(message_content);
      content->star_gift.add_dependencies(dependencies);
      break;
    }
    case MessageContentType::NewCreatorPending: {
      const auto *content = static_cast<const MessageNewCreatorPending *>(message_content);
      dependencies.add(content->new_creator_user_id);
      break;
    }
    case MessageContentType::ChangeCreator: {
      const auto *content = static_cast<const MessageChangeCreator *>(message_content);
      dependencies.add(content->new_creator_user_id);
      break;
    }
    case MessageContentType::NoForwardsToggle:
      break;
    case MessageContentType::NoForwardsRequest:
      break;
    case MessageContentType::ManagedBotCreated: {
      const auto *content = static_cast<const MessageManagedBotCreated *>(message_content);
      dependencies.add(content->bot_user_id);
      dependencies.add(my_user_id);
      break;
    }
    case MessageContentType::PollAppendAnswer:
      break;
    case MessageContentType::PollDeleteAnswer:
      break;
    case MessageContentType::RichText: {
      const auto *content = static_cast<const MessageRichText *>(message_content);
      content->rich_message.add_dependencies(dependencies);
      break;
    }
    case MessageContentType::ChangeCommunity: {
      const auto *content = static_cast<const MessageChangeCommunity *>(message_content);
      dependencies.add(content->community_id);
      break;
    }
    case MessageContentType::ChatJoinedViaCommunity: {
      const auto *content = static_cast<const MessageChatJoinedViaCommunity *>(message_content);
      dependencies.add(content->community_id);
      break;
    }
    case MessageContentType::GramTransfer:
      dependencies.add(my_user_id);
      break;
    case MessageContentType::WalletTonConnectRequest:
      break;
    case MessageContentType::UnpaidMessagesAllowedByLink:
      break;
    case MessageContentType::Widget:
      break;
    case MessageContentType::StarGiftOnchainOffer: {
      const auto *content = static_cast<const MessageStarGiftOnchainOffer *>(message_content);
      content->star_gift.add_dependencies(dependencies);
      break;
    }
    case MessageContentType::BotInvite: {
      const auto *content = static_cast<const MessageBotInvite *>(message_content);
      dependencies.add(content->inviter_user_id);
      break;
    }
    default:
      UNREACHABLE();
      break;
  }
  add_formatted_text_dependencies(dependencies, get_message_content_text(message_content));
}

void apply_updates_from_service_message_content(Td *td, const MessageContent *content, DialogId dialog_id,
                                                ForumTopicId forum_topic_id, DialogId sender_dialog_id) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::TopicEdit:
      if (forum_topic_id.is_valid()) {
        return td->forum_topic_manager_->on_forum_topic_edited(
            dialog_id, forum_topic_id, static_cast<const MessageTopicEdit *>(content)->edited_data);
      }
      return;
    case MessageContentType::NoForwardsToggle:
      if (dialog_id.get_type() == DialogType::User) {
        bool new_value = static_cast<const MessageNoForwardsToggle *>(content)->new_value;
        return td->user_manager_->on_update_user_noforwards(dialog_id.get_user_id(),
                                                            sender_dialog_id == td->dialog_manager_->get_my_dialog_id(),
                                                            new_value, sender_dialog_id == dialog_id, new_value);
      }
      return;
    case MessageContentType::PollAppendAnswer:
    case MessageContentType::PollDeleteAnswer:
      return td->messages_manager_->get_message_from_server(
          get_message_content_replied_message_full_id(dialog_id, content), Promise<Unit>(),
          "apply_updates_from_service_message_content");
    case MessageContentType::ChangeCommunity: {
      auto community_id = static_cast<const MessageChangeCommunity *>(content)->community_id;
      switch (dialog_id.get_type()) {
        case DialogType::User:
          if (td->user_manager_->is_user_bot(dialog_id.get_user_id())) {
            td->user_manager_->on_update_user_linked_community_id(dialog_id.get_user_id(), community_id);
          }
          return;
        case DialogType::Channel:
          td->chat_manager_->on_update_channel_linked_community_id(dialog_id.get_channel_id(), community_id);
          return;
        default:
          LOG(ERROR) << "Receive ChangeCommunity in " << dialog_id;
          return;
      }
    }
    default:
      // nothing to do
      return;
  }
}

void on_sent_message_content(Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  switch (content->get_type()) {
    case MessageContentType::Animation:
      return td->animations_manager_->add_saved_animation_by_id(get_message_content_any_file_id(content));
    case MessageContentType::Sticker:
      return td->stickers_manager_->add_recent_sticker_by_id(false, get_message_content_any_file_id(content));
    default:
      // nothing to do
      return;
  }
}

void move_message_content_sticker_set_to_top(Td *td, const MessageContent *content) {
  CHECK(content != nullptr);
  if (content->get_type() == MessageContentType::Sticker) {
    td->stickers_manager_->move_sticker_set_to_top_by_sticker_id(get_message_content_any_file_id(content));
    return;
  }

  auto custom_emoji_ids = get_message_content_custom_emoji_ids(content);
  if (!custom_emoji_ids.empty()) {
    td->stickers_manager_->move_sticker_set_to_top_by_custom_emoji_ids(custom_emoji_ids);
  }
}

void on_dialog_used(TopDialogCategory category, DialogId dialog_id, int32 date) {
  send_closure(G()->top_dialog_manager(), &TopDialogManager::on_dialog_used, category, dialog_id, date);
}

void update_used_hashtags(Td *td, const MessageContent *content) {
  const FormattedText *text = get_message_content_text(content);
  if (text == nullptr || text->is_empty()) {
    const auto *rich_message = get_message_content_rich_message(content);
    if (rich_message != nullptr) {
      for (const auto &hashtag : rich_message->get_hashtags()) {
        send_closure(td->hashtag_hints_, &HashtagHints::hashtag_used, hashtag);
      }
    }
    return;
  }

  const unsigned char *ptr = Slice(text->text).ubegin();
  const unsigned char *end = Slice(text->text).uend();
  int32 utf16_pos = 0;
  uint32 skipped_code = 0;
  for (auto &entity : text->entities) {
    if (entity.type != MessageEntity::Type::Hashtag) {
      continue;
    }
    while (utf16_pos < entity.offset && ptr < end) {
      utf16_pos += 1 + (ptr[0] >= 0xf0);
      ptr = next_utf8_unsafe(ptr, &skipped_code);
    }
    CHECK(utf16_pos == entity.offset);
    auto from = ptr;

    while (utf16_pos < entity.offset + entity.length && ptr < end) {
      utf16_pos += 1 + (ptr[0] >= 0xf0);
      ptr = next_utf8_unsafe(ptr, &skipped_code);
    }
    CHECK(utf16_pos == entity.offset + entity.length);
    auto to = ptr;

    send_closure(td->hashtag_hints_, &HashtagHints::hashtag_used, Slice(from + 1, to).str());
  }
}

}  // namespace td

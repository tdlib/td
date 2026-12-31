//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2027
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/TranscriptionManager.h"

#include "td/telegram/AccessRights.h"
#include "td/telegram/AuthManager.h"
#include "td/telegram/DialogId.h"
#include "td/telegram/DialogManager.h"
#include "td/telegram/Document.h"
#include "td/telegram/DocumentsManager.h"
#include "td/telegram/FileReferenceManager.h"
#include "td/telegram/files/FileManager.h"
#include "td/telegram/files/FileType.h"
#include "td/telegram/Global.h"
#include "td/telegram/logevent/LogEvent.h"
#include "td/telegram/MessagesManager.h"
#include "td/telegram/PhotoFormat.h"
#include "td/telegram/Td.h"
#include "td/telegram/TdDb.h"
#include "td/telegram/VideoNotesManager.h"
#include "td/telegram/VoiceNotesManager.h"

#include "td/utils/algorithm.h"
#include "td/utils/buffer.h"
#include "td/utils/logging.h"
#include "td/utils/tl_helpers.h"

#include <memory>

namespace td {

class GetTranscriptionLangsQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::speechRecognitionLanguages>> promise_;
  DialogId dialog_id_;

 public:
  explicit GetTranscriptionLangsQuery(Promise<td_api::object_ptr<td_api::speechRecognitionLanguages>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(DialogId dialog_id) {
    dialog_id_ = dialog_id;
    telegram_api::object_ptr<telegram_api::InputPeer> input_peer;
    if (dialog_id != DialogId()) {
      input_peer = td_->dialog_manager_->get_input_peer(dialog_id, AccessRights::Read);
      CHECK(input_peer != nullptr);
    }
    send_query(G()->net_query_creator().create(telegram_api::messages_getTranscriptionLangs(0, std::move(input_peer))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_getTranscriptionLangs>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto language_codes = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for GetTranscriptionLangsQuery: " << language_codes;
    td::remove_if(language_codes, [](const string &language_code) { return language_code.empty(); });
    promise_.set_value(td_api::make_object<td_api::speechRecognitionLanguages>(std::move(language_codes)));
  }

  void on_error(Status status) final {
    if (dialog_id_ != DialogId()) {
      td_->dialog_manager_->on_get_dialog_error(dialog_id_, status, "GetTranscriptionLangsQuery");
    }
    promise_.set_error(std::move(status));
  }
};

class GetTranscriptionModelsQuery final : public Td::ResultHandler {
  Promise<td_api::object_ptr<td_api::speechRecognitionModels>> promise_;
  int32 version_ = 0;

 public:
  explicit GetTranscriptionModelsQuery(Promise<td_api::object_ptr<td_api::speechRecognitionModels>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(int32 version) {
    version_ = version;
    send_query(G()->net_query_creator().create(telegram_api::messages_getTranscriptionModels(version)));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_getTranscriptionModels>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto models = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for GetTranscriptionModelsQuery: " << to_string(models);
    promise_.set_value(td_->transcription_manager_->get_speech_recognition_models_object(version_, std::move(models)));
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

class TranscribeAudioFileQuery final : public Td::ResultHandler {
  Promise<telegram_api::object_ptr<telegram_api::messages_transcribedAudio>> promise_;

 public:
  explicit TranscribeAudioFileQuery(
      Promise<telegram_api::object_ptr<telegram_api::messages_transcribedAudio>> &&promise)
      : promise_(std::move(promise)) {
  }

  void send(telegram_api::object_ptr<telegram_api::InputFile> &&input_file) {
    auto query = G()->net_query_creator().create(telegram_api::messages_transcribeAudioFile(std::move(input_file)));
    query->total_timeout_limit_ = 8;
    send_query(std::move(query));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::messages_transcribeAudioFile>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto result = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for TranscribeAudioFileQuery: " << to_string(result);
    promise_.set_value(std::move(result));
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

void TranscriptionManager::TrialParameters::update_left_tries() {
  if (next_reset_date_ <= G()->unix_time()) {
    next_reset_date_ = 0;
    left_tries_ = weekly_number_;
  } else if (left_tries_ > weekly_number_) {
    left_tries_ = weekly_number_;
  }
}

template <class StorerT>
void TranscriptionManager::TrialParameters::store(StorerT &storer) const {
  bool has_weekly_number = weekly_number_ != 0;
  bool has_duration_max = duration_max_ != 0;
  bool has_left_tries = left_tries_ != 0;
  bool has_next_reset_date = next_reset_date_ != 0;
  BEGIN_STORE_FLAGS();
  STORE_FLAG(has_weekly_number);
  STORE_FLAG(has_duration_max);
  STORE_FLAG(has_left_tries);
  STORE_FLAG(has_next_reset_date);
  END_STORE_FLAGS();
  if (has_weekly_number) {
    td::store(weekly_number_, storer);
  }
  if (has_duration_max) {
    td::store(duration_max_, storer);
  }
  if (has_left_tries) {
    td::store(left_tries_, storer);
  }
  if (has_next_reset_date) {
    td::store(next_reset_date_, storer);
  }
}

template <class ParserT>
void TranscriptionManager::TrialParameters::parse(ParserT &parser) {
  bool has_weekly_number;
  bool has_duration_max;
  bool has_left_tries;
  bool has_next_reset_date;
  BEGIN_PARSE_FLAGS();
  PARSE_FLAG(has_weekly_number);
  PARSE_FLAG(has_duration_max);
  PARSE_FLAG(has_left_tries);
  PARSE_FLAG(has_next_reset_date);
  END_PARSE_FLAGS();
  if (has_weekly_number) {
    td::parse(weekly_number_, parser);
  }
  if (has_duration_max) {
    td::parse(duration_max_, parser);
  }
  if (has_left_tries) {
    td::parse(left_tries_, parser);
  }
  if (has_next_reset_date) {
    td::parse(next_reset_date_, parser);
  }
}

bool operator==(const TranscriptionManager::TrialParameters &lhs, const TranscriptionManager::TrialParameters &rhs) {
  return lhs.weekly_number_ == rhs.weekly_number_ && lhs.duration_max_ == rhs.duration_max_ &&
         lhs.left_tries_ == rhs.left_tries_ && lhs.next_reset_date_ == rhs.next_reset_date_;
}

TranscriptionManager::TranscriptionManager(Td *td, ActorShared<> parent) : td_(td), parent_(std::move(parent)) {
  load_trial_parameters();

  pending_audio_transcription_timeout_.set_callback(on_pending_audio_transcription_timeout_callback);
  pending_audio_transcription_timeout_.set_callback_data(static_cast<void *>(td_));
}

TranscriptionManager::~TranscriptionManager() {
  Scheduler::instance()->destroy_on_scheduler(G()->get_gc_scheduler_id(), voice_messages_, message_file_ids_);
}

void TranscriptionManager::tear_down() {
  parent_.reset();
}

void TranscriptionManager::on_pending_audio_transcription_timeout_callback(void *td, int64 transcription_id) {
  if (G()->close_flag()) {
    return;
  }
  CHECK(td != nullptr);
  if (!static_cast<Td *>(td)->auth_manager_->is_authorized()) {
    return;
  }

  auto transcription_manager = static_cast<Td *>(td)->transcription_manager_.get();
  send_closure_later(transcription_manager->actor_id(transcription_manager),
                     &TranscriptionManager::on_pending_audio_transcription_failed, transcription_id,
                     Status::Error(500, "Timeout expired"));
}

string TranscriptionManager::get_trial_parameters_database_key() {
  return "speech_recognition_trial";
}

void TranscriptionManager::load_trial_parameters() {
  if (!td_->auth_manager_->is_authorized() || td_->auth_manager_->is_bot()) {
    return;
  }

  auto log_event_string = G()->td_db()->get_binlog_pmc()->get(get_trial_parameters_database_key());
  if (!log_event_string.empty()) {
    auto status = log_event_parse(trial_parameters_, log_event_string);
    if (status.is_ok()) {
      trial_parameters_.update_left_tries();
    } else {
      LOG(ERROR) << "Failed to parse speech recognition trial parameters from binlog: " << status;
      trial_parameters_ = TrialParameters();
      save_trial_parameters();
    }
  }
  send_update_speech_recognition_trial();
  set_speech_recognition_trial_timeout();
}

void TranscriptionManager::save_trial_parameters() {
  G()->td_db()->get_binlog_pmc()->set(get_trial_parameters_database_key(),
                                      log_event_store(trial_parameters_, false).as_slice().str());
}

void TranscriptionManager::on_update_trial_parameters(int32 weekly_number, int32 duration_max, int32 cooldown_until) {
  if (!td_->auth_manager_->is_authorized()) {
    return;
  }
  CHECK(!td_->auth_manager_->is_bot());
  TrialParameters new_trial_parameters;
  new_trial_parameters.weekly_number_ = max(0, weekly_number);
  new_trial_parameters.duration_max_ = max(0, duration_max);
  new_trial_parameters.next_reset_date_ = cooldown_until > 0 ? cooldown_until : trial_parameters_.next_reset_date_;
  new_trial_parameters.left_tries_ = trial_parameters_.left_tries_;
  set_trial_parameters(new_trial_parameters);
}

void TranscriptionManager::set_trial_parameters(TrialParameters new_trial_parameters) {
  if (!td_->auth_manager_->is_authorized()) {
    return;
  }
  new_trial_parameters.update_left_tries();
  if (new_trial_parameters == trial_parameters_) {
    return;
  }

  trial_parameters_ = std::move(new_trial_parameters);
  send_update_speech_recognition_trial();
  set_speech_recognition_trial_timeout();
  save_trial_parameters();
}

void TranscriptionManager::set_speech_recognition_trial_timeout() {
  if (trial_parameters_.next_reset_date_ == 0) {
    trial_parameters_timeout_.cancel_timeout();
  } else {
    trial_parameters_timeout_.set_callback(std::move(trial_parameters_timeout_static));
    trial_parameters_timeout_.set_callback_data(static_cast<void *>(td_));
    trial_parameters_timeout_.set_timeout_in(trial_parameters_.next_reset_date_ - G()->unix_time() + 1);
  }
}

void TranscriptionManager::trial_parameters_timeout_static(void *td) {
  if (G()->close_flag()) {
    return;
  }

  CHECK(td != nullptr);
  static_cast<Td *>(td)->transcription_manager_->on_trial_parameters_timeout();
}

void TranscriptionManager::on_trial_parameters_timeout() {
  if (!td_->auth_manager_->is_authorized()) {
    return;
  }
  CHECK(!td_->auth_manager_->is_bot());
  set_trial_parameters(trial_parameters_);
}

void TranscriptionManager::send_update_speech_recognition_trial() const {
  send_closure(G()->td(), &Td::send_update, get_update_speech_recognition_trial_object());
}

td_api::object_ptr<td_api::updateSpeechRecognitionTrial>
TranscriptionManager::get_update_speech_recognition_trial_object() const {
  CHECK(td_->auth_manager_->is_authorized());
  CHECK(!td_->auth_manager_->is_bot());
  return trial_parameters_.get_update_speech_recognition_trial_object();
}

td_api::object_ptr<td_api::updateSpeechRecognitionTrial>
TranscriptionManager::TrialParameters::get_update_speech_recognition_trial_object() const {
  return td_api::make_object<td_api::updateSpeechRecognitionTrial>(duration_max_, weekly_number_, left_tries_,
                                                                   next_reset_date_);
}

void TranscriptionManager::register_voice(FileId file_id, MessageContentType content_type,
                                          MessageFullId message_full_id, const char *source) {
  if (td_->auth_manager_->is_bot() || message_full_id.get_message_id().is_scheduled() ||
      !message_full_id.get_message_id().is_server() ||
      message_full_id.get_dialog_id().get_type() == DialogType::SecretChat) {
    return;
  }
  LOG(INFO) << "Register voice " << file_id << " from " << message_full_id << " from " << source;
  CHECK(file_id.is_valid());
  bool is_inserted = voice_messages_[file_id].emplace(message_full_id).second;
  LOG_CHECK(is_inserted) << source << ' ' << file_id << ' ' << message_full_id;
  is_inserted = message_file_ids_.emplace(message_full_id, FileInfo(content_type, file_id)).second;
  CHECK(is_inserted);
}

void TranscriptionManager::unregister_voice(FileId file_id, MessageContentType content_type,
                                            MessageFullId message_full_id, const char *source) {
  if (td_->auth_manager_->is_bot() || message_full_id.get_message_id().is_scheduled() ||
      !message_full_id.get_message_id().is_server() ||
      message_full_id.get_dialog_id().get_type() == DialogType::SecretChat) {
    return;
  }
  LOG(INFO) << "Unregister voice " << file_id << " from " << message_full_id << " from " << source;
  CHECK(file_id.is_valid());
  auto &message_full_ids = voice_messages_[file_id];
  auto is_deleted = message_full_ids.erase(message_full_id) > 0;
  LOG_CHECK(is_deleted) << source << ' ' << file_id << ' ' << message_full_id;
  if (message_full_ids.empty()) {
    voice_messages_.erase(file_id);
  }
  is_deleted = message_file_ids_.erase(message_full_id) > 0;
  CHECK(is_deleted);
}

TranscriptionInfo *TranscriptionManager::get_transcription_info(const FileInfo &file_info, bool allow_creation) {
  switch (file_info.first) {
    case MessageContentType::VideoNote:
      return td_->video_notes_manager_->get_video_note_transcription_info(file_info.second, allow_creation);
    case MessageContentType::VoiceNote:
      return td_->voice_notes_manager_->get_voice_note_transcription_info(file_info.second, allow_creation);
    default:
      UNREACHABLE();
      return nullptr;
  }
}

void TranscriptionManager::recognize_speech(MessageFullId message_full_id, Promise<Unit> &&promise) {
  if (!td_->messages_manager_->have_message_force(message_full_id, "recognize_speech")) {
    return promise.set_error(400, "Message not found");
  }

  auto it = message_file_ids_.find(message_full_id);
  if (it == message_file_ids_.end()) {
    return promise.set_error(400, "Message can't be transcribed");
  }

  auto *transcription_info = get_transcription_info(it->second, true);
  auto handler = [actor_id = actor_id(this), file_info = it->second](
                     Result<telegram_api::object_ptr<telegram_api::messages_transcribedAudio>> r_audio) {
    send_closure(actor_id, &TranscriptionManager::on_transcribed_audio, file_info, std::move(r_audio));
  };
  if (transcription_info->recognize_speech(td_, message_full_id, std::move(promise), std::move(handler))) {
    on_transcription_updated(it->second.second);
  }
}

void TranscriptionManager::on_transcribed_audio(
    FileInfo file_info, Result<telegram_api::object_ptr<telegram_api::messages_transcribedAudio>> r_audio) {
  if (G()->close_flag() || !td_->auth_manager_->is_authorized()) {
    return;
  }
  if (r_audio.is_error()) {
    auto error = r_audio.move_as_error();
    on_transcribed_audio_update(file_info, true, error.clone());
    on_transcription_error(error);
    return;
  }
  auto audio = r_audio.move_as_ok();
  if (audio->transcription_id_ == 0) {
    return on_transcribed_audio_update(file_info, true, Status::Error(500, "Receive no transcription identifier"));
  }
  auto update = telegram_api::make_object<telegram_api::updateTranscribedAudio>();
  update->text_ = std::move(audio->text_);
  update->transcription_id_ = audio->transcription_id_;
  update->pending_ = audio->pending_;
  on_transcribed_audio_update(file_info, true, std::move(update));

  on_transcription_trial_parameters(audio.get());
}

void TranscriptionManager::on_transcription_error(const Status &error) {
  auto retry_after = Global::get_retry_after(error);
  if (retry_after > 0 && trial_parameters_.left_tries_ > 0) {
    TrialParameters new_trial_parameters = trial_parameters_;
    new_trial_parameters.next_reset_date_ = G()->unix_time() + retry_after;
    new_trial_parameters.left_tries_ = 0;
    set_trial_parameters(new_trial_parameters);
  }
}

void TranscriptionManager::on_transcription_trial_parameters(const telegram_api::messages_transcribedAudio *audio) {
  if ((audio->flags_ & telegram_api::messages_transcribedAudio::TRIAL_REMAINS_NUM_MASK) != 0) {
    TrialParameters new_trial_parameters = trial_parameters_;
    new_trial_parameters.next_reset_date_ = max(0, audio->trial_remains_until_date_);
    new_trial_parameters.left_tries_ = audio->trial_remains_num_;
    set_trial_parameters(new_trial_parameters);
  }
}

void TranscriptionManager::on_transcribed_audio_update(
    FileInfo file_info, bool is_initial,
    Result<telegram_api::object_ptr<telegram_api::updateTranscribedAudio>> r_update) {
  if (G()->close_flag() || !td_->auth_manager_->is_authorized()) {
    return;
  }

  auto *transcription_info = get_transcription_info(file_info, false);
  CHECK(transcription_info != nullptr);
  if (r_update.is_error()) {
    auto promises = transcription_info->on_failed_transcription(r_update.move_as_error());
    on_transcription_updated(file_info.second);
    set_promises(promises);
    return;
  }
  auto update = r_update.move_as_ok();
  auto transcription_id = update->transcription_id_;
  if (!update->pending_) {
    auto promises = transcription_info->on_final_transcription(std::move(update->text_), transcription_id);
    on_transcription_completed(file_info.second);
    set_promises(promises);
  } else {
    auto is_changed = transcription_info->on_partial_transcription(std::move(update->text_), transcription_id);
    if (is_changed) {
      on_transcription_updated(file_info.second);
    }

    if (is_initial) {
      subscribe_to_transcribed_audio_updates(
          transcription_id, [actor_id = actor_id(this), file_info](
                                Result<telegram_api::object_ptr<telegram_api::updateTranscribedAudio>> r_update) {
            send_closure(actor_id, &TranscriptionManager::on_transcribed_audio_update, file_info, false,
                         std::move(r_update));
          });
    }
  }
}

void TranscriptionManager::on_transcription_updated(FileId file_id) {
  auto it = voice_messages_.find(file_id);
  if (it != voice_messages_.end()) {
    for (const auto &message_full_id : it->second) {
      td_->messages_manager_->on_external_update_message_content(message_full_id, "on_transcription_updated");
    }
  }
}

void TranscriptionManager::on_transcription_completed(FileId file_id) {
  auto it = voice_messages_.find(file_id);
  if (it != voice_messages_.end()) {
    for (const auto &message_full_id : it->second) {
      td_->messages_manager_->on_update_message_content(message_full_id);
    }
  }
}

void TranscriptionManager::rate_speech_recognition(MessageFullId message_full_id, bool is_good,
                                                   Promise<Unit> &&promise) {
  if (!td_->messages_manager_->have_message_force(message_full_id, "rate_speech_recognition")) {
    return promise.set_error(400, "Message not found");
  }

  auto it = message_file_ids_.find(message_full_id);
  if (it == message_file_ids_.end()) {
    return promise.set_error(400, "Message can't be transcribed");
  }

  const auto *transcription_info = get_transcription_info(it->second, false);
  if (transcription_info == nullptr) {
    return promise.set_value(Unit());
  }
  transcription_info->rate_speech_recognition(td_, message_full_id, is_good, std::move(promise));
}

void TranscriptionManager::recognize_speech_in_file(td_api::object_ptr<td_api::InputFile> &&audio_file,
                                                    int64 recognition_id,
                                                    Promise<td_api::object_ptr<td_api::text>> &&promise) {
  TRY_RESULT_PROMISE(
      promise, file_id,
      td_->file_manager_->get_input_file_id(FileType::SpeechRecognitionAudio, audio_file, DialogId(), false, false));
  FileUploadId file_upload_id(file_id, FileManager::get_internal_upload_id());
  auto &transcription = audio_file_transcriptions_[file_upload_id];
  CHECK(!transcription.promise_);
  transcription.recognition_id_ = recognition_id;
  transcription.promise_ = std::move(promise);

  FileView file_view = td_->file_manager_->get_file_view(file_id);
  if (file_view.is_encrypted()) {
    return finish_audio_file_transcription(file_upload_id, Status::Error(400, "Can't use encrypted file"));
  }
  if (!file_view.has_full_local_location() && !file_view.has_generate_location()) {
    return finish_audio_file_transcription(file_upload_id,
                                           Status::Error(400, "Need local or generate location to upload the file"));
  }

  class UploadAudioFileCallback final : public FileManager::UploadCallback {
    ActorId<TranscriptionManager> actor_id_;

   public:
    explicit UploadAudioFileCallback(ActorId<TranscriptionManager> actor_id) : actor_id_(actor_id) {
    }

    void on_upload_ok(FileUploadId file_upload_id, telegram_api::object_ptr<telegram_api::InputFile> input_file) final {
      send_closure_later(actor_id_, &TranscriptionManager::on_upload_audio_file, file_upload_id, std::move(input_file));
    }

    void on_upload_error(FileUploadId file_upload_id, Status error) final {
      send_closure_later(actor_id_, &TranscriptionManager::on_upload_audio_file_error, file_upload_id,
                         std::move(error));
    }
  };

  LOG(INFO) << "Upload audio " << file_upload_id << " for speech recognition";
  td_->file_manager_->upload(file_upload_id, std::make_shared<UploadAudioFileCallback>(actor_id(this)), 1, 0);
}

void TranscriptionManager::on_upload_audio_file(FileUploadId file_upload_id,
                                                telegram_api::object_ptr<telegram_api::InputFile> input_file) {
  if (G()->close_flag()) {
    return finish_audio_file_transcription(file_upload_id, G()->close_status());
  }
  LOG(INFO) << "Audio " << file_upload_id << " has been uploaded";
  if (input_file == nullptr) {
    return finish_audio_file_transcription(file_upload_id, Status::Error(500, "Failed to reupload the file"));
  }

  td_->create_handler<TranscribeAudioFileQuery>(
         PromiseCreator::lambda([actor_id = actor_id(this), file_upload_id](
                                    Result<telegram_api::object_ptr<telegram_api::messages_transcribedAudio>> r_audio) {
           send_closure(actor_id, &TranscriptionManager::on_transcribed_audio_file, file_upload_id, std::move(r_audio));
         }))
      ->send(std::move(input_file));
}

void TranscriptionManager::on_upload_audio_file_error(FileUploadId file_upload_id, Status status) {
  LOG(INFO) << "Audio " << file_upload_id << " has upload error " << status;
  CHECK(status.is_error());
  finish_audio_file_transcription(file_upload_id,
                                  Status::Error(status.code() > 0 ? status.code() : 500, status.message()));
}

void TranscriptionManager::on_transcribed_audio_file(
    FileUploadId file_upload_id, Result<telegram_api::object_ptr<telegram_api::messages_transcribedAudio>> r_audio) {
  if (G()->close_flag()) {
    return finish_audio_file_transcription(file_upload_id, G()->close_status());
  }
  if (r_audio.is_error()) {
    on_transcription_error(r_audio.error());
    return finish_audio_file_transcription(file_upload_id, r_audio.move_as_error());
  }
  auto audio = r_audio.move_as_ok();
  on_transcription_trial_parameters(audio.get());
  if (audio->transcription_id_ == 0) {
    return finish_audio_file_transcription(file_upload_id, Status::Error(500, "Receive no transcription identifier"));
  }
  if (!audio->pending_) {
    return finish_audio_file_transcription(file_upload_id, std::move(audio->text_));
  }
  on_partial_audio_file_transcription(file_upload_id, std::move(audio->text_));
  subscribe_to_transcribed_audio_updates(
      audio->transcription_id_, [actor_id = actor_id(this), file_upload_id](
                                    Result<telegram_api::object_ptr<telegram_api::updateTranscribedAudio>> r_update) {
        send_closure(actor_id, &TranscriptionManager::on_transcribed_audio_file_update, file_upload_id,
                     std::move(r_update));
      });
}

void TranscriptionManager::on_transcribed_audio_file_update(
    FileUploadId file_upload_id, Result<telegram_api::object_ptr<telegram_api::updateTranscribedAudio>> r_update) {
  if (r_update.is_error()) {
    return finish_audio_file_transcription(file_upload_id, r_update.move_as_error());
  }
  auto update = r_update.move_as_ok();
  if (!update->pending_) {
    finish_audio_file_transcription(file_upload_id, std::move(update->text_));
  } else {
    on_partial_audio_file_transcription(file_upload_id, std::move(update->text_));
  }
}

void TranscriptionManager::on_partial_audio_file_transcription(FileUploadId file_upload_id,
                                                               string &&partial_text) const {
  auto it = audio_file_transcriptions_.find(file_upload_id);
  CHECK(it != audio_file_transcriptions_.end());
  auto recognition_id = it->second.recognition_id_;
  if (recognition_id == 0) {
    return;
  }
  send_closure(G()->td(), &Td::send_update,
               td_api::make_object<td_api::updateSpeechRecognitionInFile>(recognition_id, std::move(partial_text)));
}

void TranscriptionManager::finish_audio_file_transcription(FileUploadId file_upload_id, Result<string> r_text) {
  auto it = audio_file_transcriptions_.find(file_upload_id);
  CHECK(it != audio_file_transcriptions_.end());
  auto promise = std::move(it->second.promise_);
  audio_file_transcriptions_.erase(it);

  td_->file_manager_->delete_partial_remote_location(file_upload_id);
  auto file_id = file_upload_id.get_file_id();
  if (td_->file_manager_->get_file_view(file_id).get_type() == FileType::SpeechRecognitionAudio) {
    td_->file_manager_->delete_file(file_id, Promise<Unit>(), "finish_audio_file_transcription");
  }

  if (r_text.is_error()) {
    return promise.set_error(r_text.move_as_error());
  }
  promise.set_value(td_api::make_object<td_api::text>(r_text.move_as_ok()));
}

void TranscriptionManager::get_speech_recognition_languages(
    DialogId dialog_id, Promise<td_api::object_ptr<td_api::speechRecognitionLanguages>> &&promise) {
  if (dialog_id != DialogId()) {
    TRY_STATUS_PROMISE(promise, td_->dialog_manager_->check_dialog_access(dialog_id, false, AccessRights::Read,
                                                                          "get_speech_recognition_languages"));
  }
  td_->create_handler<GetTranscriptionLangsQuery>(std::move(promise))->send(dialog_id);
}

void TranscriptionManager::get_speech_recognition_models(
    int32 version, Promise<td_api::object_ptr<td_api::speechRecognitionModels>> &&promise) {
  if (version <= 0) {
    return promise.set_error(400, "Invalid version specified");
  }
  td_->create_handler<GetTranscriptionModelsQuery>(std::move(promise))->send(version);
}

void TranscriptionManager::reload_speech_recognition_models(int32 version, Promise<Unit> &&promise) {
  get_speech_recognition_models(
      version, PromiseCreator::lambda([promise = std::move(promise)](
                                          Result<td_api::object_ptr<td_api::speechRecognitionModels>> result) mutable {
        if (result.is_error()) {
          promise.set_error(result.move_as_error());
        } else {
          promise.set_value(Unit());
        }
      }));
}

FileSourceId TranscriptionManager::get_speech_recognition_models_file_source_id(int32 version) {
  if (version <= 0) {
    return FileSourceId();
  }
  auto &source_id = speech_recognition_models_file_source_ids_[version];
  if (!source_id.is_valid()) {
    source_id = td_->file_reference_manager_->create_speech_recognition_models_file_source(version);
  }
  VLOG(file_references) << "Return " << source_id << " for speech recognition models " << version;
  return source_id;
}

td_api::object_ptr<td_api::speechRecognitionModels> TranscriptionManager::get_speech_recognition_models_object(
    int32 version, vector<telegram_api::object_ptr<telegram_api::transcriptionModel>> &&models) {
  vector<td_api::object_ptr<td_api::speechRecognitionModel>> result;
  td_api::object_ptr<td_api::document> language_detection_model;
  td_api::object_ptr<td_api::document> voice_activity_detection_model;
  td_api::object_ptr<td_api::document> paragraph_splitting_model;
  vector<FileId> file_ids;
  for (auto &model : models) {
    td::remove_if(model->languages_, [](const string &language_code) { return language_code.empty(); });
    td_api::object_ptr<td_api::document> *special_model = nullptr;
    if (td::contains(model->languages_, "tinylid")) {
      special_model = &language_detection_model;
    } else if (td::contains(model->languages_, "silero-vad")) {
      special_model = &voice_activity_detection_model;
    } else if (td::contains(model->languages_, "tinypar")) {
      special_model = &paragraph_splitting_model;
    }
    if (special_model != nullptr) {
      if (model->languages_.size() != 1u || *special_model != nullptr) {
        LOG(ERROR) << "Receive unexpected speech recognition model for " << model->languages_;
        continue;
      }
    }
    if (model->document_->get_id() != telegram_api::document::ID) {
      LOG(ERROR) << "Receive speech recognition model without document";
      continue;
    }
    auto parsed_document = td_->documents_manager_->on_get_document(
        telegram_api::move_object_as<telegram_api::document>(model->document_), DialogId(), false, false);
    if (parsed_document.type != Document::Type::General) {
      LOG(ERROR) << "Receive invalid speech recognition model " << parsed_document;
      continue;
    }
    append(file_ids, Document(Document::Type::General, parsed_document.file_id).get_file_ids(td_));
    auto document = td_->documents_manager_->get_document_object(parsed_document.file_id, PhotoFormat::Jpeg);
    if (special_model != nullptr) {
      *special_model = std::move(document);
    } else {
      result.push_back(td_api::make_object<td_api::speechRecognitionModel>(
          std::move(document), std::move(model->languages_), model->version_));
    }
  }

  auto &registered_file_ids = speech_recognition_models_registered_file_ids_[version];
  if (registered_file_ids != file_ids) {
    td_->file_manager_->change_files_source(get_speech_recognition_models_file_source_id(version), registered_file_ids,
                                            file_ids, "get_speech_recognition_models_object");
    registered_file_ids = std::move(file_ids);
  }

  return td_api::make_object<td_api::speechRecognitionModels>(std::move(result), std::move(language_detection_model),
                                                              std::move(voice_activity_detection_model),
                                                              std::move(paragraph_splitting_model));
}

void TranscriptionManager::subscribe_to_transcribed_audio_updates(int64 transcription_id,
                                                                  TranscribedAudioHandler on_update) {
  CHECK(transcription_id != 0);
  if (pending_audio_transcriptions_.count(transcription_id) != 0) {
    on_pending_audio_transcription_failed(transcription_id,
                                          Status::Error(500, "Receive duplicate speech recognition identifier"));
  }
  bool is_inserted = pending_audio_transcriptions_.emplace(transcription_id, std::move(on_update)).second;
  CHECK(is_inserted);
  pending_audio_transcription_timeout_.set_timeout_in(transcription_id, AUDIO_TRANSCRIPTION_TIMEOUT);
}

void TranscriptionManager::on_update_transcribed_audio(
    telegram_api::object_ptr<telegram_api::updateTranscribedAudio> &&update) {
  auto it = pending_audio_transcriptions_.find(update->transcription_id_);
  if (it == pending_audio_transcriptions_.end()) {
    return;
  }
  // flags_, peer_ and msg_id_ must not be used
  if (!update->pending_) {
    auto on_update = std::move(it->second);
    pending_audio_transcriptions_.erase(it);
    pending_audio_transcription_timeout_.cancel_timeout(update->transcription_id_);
    on_update(std::move(update));
  } else {
    it->second(std::move(update));
  }
}

void TranscriptionManager::on_update_transcribed_audio_file(
    telegram_api::object_ptr<telegram_api::updateTranscribedAudioFile> &&update) {
  auto audio_update = telegram_api::make_object<telegram_api::updateTranscribedAudio>();
  audio_update->pending_ = update->pending_;
  audio_update->transcription_id_ = update->transcription_id_;
  audio_update->text_ = std::move(update->text_);
  on_update_transcribed_audio(std::move(audio_update));
}

void TranscriptionManager::on_pending_audio_transcription_failed(int64 transcription_id, Status &&error) {
  if (G()->close_flag()) {
    return;
  }
  auto it = pending_audio_transcriptions_.find(transcription_id);
  if (it == pending_audio_transcriptions_.end()) {
    return;
  }
  auto on_update = std::move(it->second);
  pending_audio_transcriptions_.erase(it);
  pending_audio_transcription_timeout_.cancel_timeout(transcription_id);

  on_update(std::move(error));
}

void TranscriptionManager::get_current_state(vector<td_api::object_ptr<td_api::Update>> &updates) const {
  if (!td_->auth_manager_->is_authorized() || td_->auth_manager_->is_bot()) {
    return;
  }

  updates.push_back(get_update_speech_recognition_trial_object());
}

}  // namespace td

//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/telegram/DialogId.h"
#include "td/telegram/Dimensions.h"
#include "td/telegram/Document.h"
#include "td/telegram/EncryptedFile.h"
#include "td/telegram/files/FileId.h"
#include "td/telegram/PhotoFormat.h"
#include "td/telegram/PhotoSize.h"
#include "td/telegram/secret_api.h"
#include "td/telegram/SecretInputMedia.h"
#include "td/telegram/td_api.h"
#include "td/telegram/telegram_api.h"

#include "td/utils/buffer.h"
#include "td/utils/common.h"
#include "td/utils/Slice.h"
#include "td/utils/WaitFreeHashMap.h"

#include <utility>

namespace td {

class MultiPromiseActor;
class Td;

class DocumentsManager {
 public:
  explicit DocumentsManager(Td *td);
  DocumentsManager(const DocumentsManager &) = delete;
  DocumentsManager &operator=(const DocumentsManager &) = delete;
  DocumentsManager(DocumentsManager &&) = delete;
  DocumentsManager &operator=(DocumentsManager &&) = delete;
  ~DocumentsManager();

  class RemoteDocument {
   public:
    telegram_api::object_ptr<telegram_api::document> document_;
    // or
    unique_ptr<EncryptedFile> secret_file_;
    tl_object_ptr<secret_api::decryptedMessageMediaDocument> secret_document_;
    // or
    telegram_api::object_ptr<telegram_api::WebDocument> web_document_;
    PhotoSize thumbnail_;

    vector<telegram_api::object_ptr<telegram_api::DocumentAttribute>> attributes_;

    RemoteDocument(telegram_api::object_ptr<telegram_api::document> &&server_document)
        : document_(std::move(server_document))
        , secret_file_(nullptr)
        , secret_document_(nullptr)
        , web_document_(nullptr)
        , thumbnail_()
        , attributes_(std::move(document_->attributes_)) {
    }

    RemoteDocument(telegram_api::object_ptr<telegram_api::WebDocument> &&web_document, PhotoSize thumbnail,
                   vector<telegram_api::object_ptr<telegram_api::DocumentAttribute>> &&attributes)
        : document_(nullptr)
        , secret_file_(nullptr)
        , secret_document_(nullptr)
        , web_document_(std::move(web_document))
        , thumbnail_(std::move(thumbnail))
        , attributes_(std::move(attributes)) {
    }

    RemoteDocument(telegram_api::object_ptr<telegram_api::WebDocument> &&web_document)
        : document_(nullptr)
        , secret_file_(nullptr)
        , secret_document_(nullptr)
        , web_document_(std::move(web_document))
        , thumbnail_()
        , attributes_(extract_web_document_attributes(web_document_.get())) {
    }

    RemoteDocument(unique_ptr<EncryptedFile> &&secret_file,
                   tl_object_ptr<secret_api::decryptedMessageMediaDocument> &&secret_document,
                   vector<telegram_api::object_ptr<telegram_api::DocumentAttribute>> &&attributes)
        : document_(nullptr)
        , secret_file_(std::move(secret_file))
        , secret_document_(std::move(secret_document))
        , web_document_(nullptr)
        , thumbnail_()
        , attributes_(std::move(attributes)) {
    }
  };

  static vector<telegram_api::object_ptr<telegram_api::DocumentAttribute>> extract_web_document_attributes(
      telegram_api::WebDocument *web_document);

  tl_object_ptr<td_api::document> get_document_object(FileId file_id, PhotoFormat thumbnail_format) const;

  td_api::object_ptr<td_api::videoStoryboard> get_video_storyboard_object(FileId file_id,
                                                                          const vector<FileId> &map_file_ids) const;

  enum class Subtype : int32 { Background, Pattern, Ringtone, Story, TrustedSticker, Other };

  Document on_get_document(RemoteDocument remote_document, DialogId owner_dialog_id, bool is_self_destructing,
                           bool is_live_photo, MultiPromiseActor *load_data_multipromise_ptr = nullptr,
                           Document::Type default_document_type = Document::Type::General,
                           Subtype document_subtype = Subtype::Other);

  void create_document(FileId file_id, string minithumbnail, PhotoSize thumbnail, string file_name, string mime_type,
                       Dimensions dimensions, bool replace);

  SecretInputMedia get_secret_input_media(FileId document_file_id,
                                          telegram_api::object_ptr<telegram_api::InputEncryptedFile> input_file,
                                          const string &caption, BufferSlice thumbnail, int32 layer) const;

  tl_object_ptr<telegram_api::InputMedia> get_input_media(
      FileId file_id, telegram_api::object_ptr<telegram_api::InputFile> input_file,
      telegram_api::object_ptr<telegram_api::InputFile> input_thumbnail) const;

  FileId get_document_thumbnail_file_id(FileId file_id) const;

  void delete_document_thumbnail(FileId file_id);

  Slice get_document_file_name(FileId file_id) const;

  Slice get_document_mime_type(FileId file_id) const;

  FileId dup_document(FileId new_id, FileId old_id);

  void merge_documents(FileId new_id, FileId old_id);

  template <class StorerT>
  void store_document(FileId file_id, StorerT &storer) const;

  template <class ParserT>
  FileId parse_document(ParserT &parser);

  string get_document_search_text(FileId file_id) const;

 private:
  class GeneralDocument {
   public:
    string file_name;
    string mime_type;
    string minithumbnail;
    PhotoSize thumbnail;
    Dimensions dimensions;
    FileId file_id;
  };

  const GeneralDocument *get_document(FileId file_id) const;

  FileId on_get_document(unique_ptr<GeneralDocument> new_document, bool replace);

  Td *td_;
  WaitFreeHashMap<FileId, unique_ptr<GeneralDocument>, FileIdHash> documents_;
};

}  // namespace td

//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/NewsFeedAction.h"

#include "td/telegram/files/FileType.h"

namespace td {

Result<NewsFeedAction> NewsFeedAction::get_news_feed_action(const td_api::object_ptr<td_api::NewsfeedAction> &action) {
  if (action == nullptr) {
    return Status::Error(400, "Action must be non-empty");
  }
  switch (action->get_id()) {
    case td_api::newsfeedActionShareMessage::ID:
      return NewsFeedAction(Type::Share, Slice("external"));
    case td_api::newsfeedActionCopyMessageLink::ID:
      return NewsFeedAction(Type::CopyLink, Slice("copy_link"));
    case td_api::newsfeedActionOpenLink::ID: {
      auto is_in_app = static_cast<const td_api::newsfeedActionOpenLink *>(action.get())->is_in_app_;
      return NewsFeedAction(Type::OpenLink, is_in_app ? Slice("in_app") : Slice("external"));
    }
    case td_api::newsfeedActionOpenMedia::ID: {
      const auto &file_type = static_cast<const td_api::newsfeedActionOpenMedia *>(action.get())->file_type_;
      if (file_type == nullptr) {
        return Status::Error(400, "File type must be non-empty");
      }
      switch (get_file_type(*file_type, true)) {
        case FileType::Animation:
          return NewsFeedAction(Type::OpenMedia, Slice("gif"));
        case FileType::Audio:
        case FileType::Document:
          return NewsFeedAction(Type::OpenMedia, Slice("document"));
        case FileType::Photo:
          return NewsFeedAction(Type::OpenMedia, Slice("photo"));
        case FileType::Video:
          return NewsFeedAction(Type::OpenMedia, Slice("video"));
        case FileType::VideoNote:
          return NewsFeedAction(Type::OpenMedia, Slice("round"));
        case FileType::VoiceNote:
          return NewsFeedAction(Type::OpenMedia, Slice("voice"));
        default:
          return Status::Error(400, "Unsupported file type specified");
      }
    }
    case td_api::newsfeedActionHideChat::ID:
      return NewsFeedAction(Type::HideChat, Slice());
    case td_api::newsfeedActionOpenChat::ID:
      return NewsFeedAction(Type::OpenChat, Slice());
    case td_api::newsfeedActionOpenMessage::ID:
      return NewsFeedAction(Type::OpenMessage, Slice());
    case td_api::newsfeedActionOpenInstantView::ID:
      return NewsFeedAction(Type::OpenInstantView, Slice());
    default:
      UNREACHABLE();
      return Status::Error(500, "Unreachable");
  }
}

Slice NewsFeedAction::get_action() const {
  switch (type_) {
    case Type::Share:
    case Type::CopyLink:
      return Slice("forward");
    case Type::OpenLink:
      return Slice("open_link");
    case Type::OpenMedia:
      return Slice("open_media");
    case Type::HideChat:
      return Slice("hide_channel");
    case Type::OpenChat:
      return Slice("open_channel");
    case Type::OpenMessage:
      return Slice("open_post");
    case Type::OpenInstantView:
      return Slice("open_iv");
    default:
      UNREACHABLE();
      return Slice();
  }
}

StringBuilder &operator<<(StringBuilder &string_builder, const NewsFeedAction &action) {
  string_builder << action.get_action();
  if (!action.kind_.empty()) {
    string_builder << '(' << action.kind_ << ')';
  }
  return string_builder;
}

}  // namespace td

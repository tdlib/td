//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/ExportWriter.h"

#include "td/telegram/ExportFileWriter.h"
#include "td/telegram/ExportJsonWriter.h"

#include "td/utils/logging.h"
#include "td/utils/port/Clocks.h"
#include "td/utils/port/config.h"
#include "td/utils/SliceBuilder.h"
#include "td/utils/utf8.h"

#include <ctime>

namespace td {

static int64 floor_div(int64 a, int64 b) {
  return a >= 0 ? a / b : (a - b + 1) / b;
}

static int32 get_system_utc_time_offset(int64 date) {
  auto time = static_cast<std::time_t>(date);
  std::tm local_time{};
  std::tm utc_time{};
#if TD_PORT_WINDOWS
  auto is_converted = localtime_s(&local_time, &time) == 0 && gmtime_s(&utc_time, &time) == 0;
#else
  auto is_converted = localtime_r(&time, &local_time) != nullptr && gmtime_r(&time, &utc_time) != nullptr;
#endif
  if (!is_converted) {
    // dates before 1970 can't be converted on Windows
    return Clocks::tz_offset();
  }
  int32 offset = ((local_time.tm_hour - utc_time.tm_hour) * 60 + local_time.tm_min - utc_time.tm_min) * 60 +
                 local_time.tm_sec - utc_time.tm_sec;
  // the local date differs from the UTC one by at most a day
  auto day_difference = local_time.tm_year != utc_time.tm_year ? local_time.tm_year - utc_time.tm_year
                                                               : local_time.tm_yday - utc_time.tm_yday;
  if (day_difference > 0) {
    offset += 86400;
  } else if (day_difference < 0) {
    offset -= 86400;
  }
  return offset;
}

int32 get_export_utc_time_offset(int64 date, int32 utc_time_offset) {
  // the option "utc_time_offset" is Clocks::tz_offset(), which is calculated once, unless the application changed it
  if (utc_time_offset == Clocks::tz_offset()) {
    return get_system_utc_time_offset(date);
  }
  // the application keeps the option current, so it is compared with the current offset of the system time zone
  auto now = static_cast<int64>(Clocks::system());
  return utc_time_offset + get_system_utc_time_offset(date) - get_system_utc_time_offset(now);
}

int64 get_export_local_time(int64 date, int32 utc_time_offset) {
  return date + get_export_utc_time_offset(date, utc_time_offset);
}

namespace {
struct ExportDateTime {
  int64 year;
  int64 month;
  int64 day;
  int64 seconds;
};
}  // namespace

static ExportDateTime get_export_date_time(int64 local_time) {
  auto days = floor_div(local_time, 86400);
  auto seconds = local_time - days * 86400;

  days += 719468;
  auto era = floor_div(days, 146097);
  auto day_of_era = days - era * 146097;
  auto year_of_era = (day_of_era - day_of_era / 1460 + day_of_era / 36524 - day_of_era / 146096) / 365;
  auto year = year_of_era + era * 400;
  auto day_of_year = day_of_era - (365 * year_of_era + year_of_era / 4 - year_of_era / 100);
  auto shifted_month = (5 * day_of_year + 2) / 153;
  auto day = day_of_year - (153 * shifted_month + 2) / 5 + 1;
  auto month = shifted_month < 10 ? shifted_month + 3 : shifted_month - 9;
  if (month <= 2) {
    year++;
  }
  return {year, month, day, seconds};
}

static void append_export_year(string &result, int64 year) {
  if (0 <= year && year <= 9999) {
    result += static_cast<char>('0' + year / 1000);
    result += static_cast<char>('0' + year / 100 % 10);
    result += static_cast<char>('0' + year / 10 % 10);
    result += static_cast<char>('0' + year % 10);
  } else {
    result += to_string(year);
  }
}

static void append_export_two_digits(string &result, int64 value) {
  result += static_cast<char>('0' + value / 10);
  result += static_cast<char>('0' + value % 10);
}

string get_export_date_time_string(int64 local_time) {
  auto date_time = get_export_date_time(local_time);
  string result;
  append_export_year(result, date_time.year);
  result += '-';
  append_export_two_digits(result, date_time.month);
  result += '-';
  append_export_two_digits(result, date_time.day);
  result += 'T';
  append_export_two_digits(result, date_time.seconds / 3600);
  result += ':';
  append_export_two_digits(result, date_time.seconds / 60 % 60);
  result += ':';
  append_export_two_digits(result, date_time.seconds % 60);
  return result;
}

string get_export_file_date_time_string(int64 local_time) {
  auto date_time = get_export_date_time(local_time);
  string result;
  append_export_two_digits(result, date_time.day);
  result += '-';
  append_export_two_digits(result, date_time.month);
  result += '-';
  append_export_year(result, date_time.year);
  result += '_';
  append_export_two_digits(result, date_time.seconds / 3600);
  result += '-';
  append_export_two_digits(result, date_time.seconds / 60 % 60);
  result += '-';
  append_export_two_digits(result, date_time.seconds % 60);
  return result;
}

int64 get_export_file_size(const td_api::file *file) {
  if (file == nullptr) {
    return 0;
  }
  return file->size_ != 0 ? file->size_ : file->expected_size_;
}

const td_api::photoSize *get_export_photo_size(const vector<td_api::object_ptr<td_api::photoSize>> &sizes) {
  const td_api::photoSize *result = nullptr;
  int64 max_area = 0;
  for (const auto &size : sizes) {
    if (size == nullptr) {
      continue;
    }
    auto area = static_cast<int64>(size->width_) * size->height_;
    if (area > max_area) {
      result = size.get();
      max_area = area;
    }
  }
  return result;
}

const td_api::formattedText *get_export_message_text(const td_api::MessageContent *content) {
  switch (content->get_id()) {
    case td_api::messageText::ID:
      return static_cast<const td_api::messageText *>(content)->text_.get();
    case td_api::messageAnimation::ID:
      return static_cast<const td_api::messageAnimation *>(content)->caption_.get();
    case td_api::messageAudio::ID:
      return static_cast<const td_api::messageAudio *>(content)->caption_.get();
    case td_api::messageDocument::ID:
      return static_cast<const td_api::messageDocument *>(content)->caption_.get();
    case td_api::messagePaidMedia::ID:
      return static_cast<const td_api::messagePaidMedia *>(content)->caption_.get();
    case td_api::messagePhoto::ID:
      return static_cast<const td_api::messagePhoto *>(content)->caption_.get();
    case td_api::messageVideo::ID:
      return static_cast<const td_api::messageVideo *>(content)->caption_.get();
    case td_api::messageVoiceNote::ID:
      return static_cast<const td_api::messageVoiceNote *>(content)->caption_.get();
    case td_api::messageGame::ID: {
      const auto &game = static_cast<const td_api::messageGame *>(content)->game_;
      return game == nullptr ? nullptr : game->text_.get();
    }
    case td_api::messagePoll::ID:
      return static_cast<const td_api::messagePoll *>(content)->description_.get();
    case td_api::messageWidget::ID:
      return static_cast<const td_api::messageWidget *>(content)->caption_.get();
    default:
      return nullptr;
  }
}

vector<ExportTextPart> get_export_text_parts(Slice text,
                                             const vector<td_api::object_ptr<td_api::textEntity>> *entities) {
  vector<ExportTextPart> result;
  Slice rest = text;
  int32 position = 0;
  if (entities != nullptr) {
    for (const auto &entity : *entities) {
      if (entity == nullptr || entity->type_ == nullptr || entity->offset_ < position || entity->length_ <= 0) {
        continue;
      }
      // the entities are found by TDLib in the text of the message and aren't a part of the message
      if (entity->type_->get_id() == td_api::textEntityTypeMediaTimestamp::ID) {
        continue;
      }
      auto plain_text = utf8_utf16_substr(rest, 0, static_cast<size_t>(entity->offset_ - position));
      if (!plain_text.empty()) {
        result.push_back({plain_text, nullptr});
      }
      rest.remove_prefix(plain_text.size());
      auto entity_text = utf8_utf16_substr(rest, 0, static_cast<size_t>(entity->length_));
      rest.remove_prefix(entity_text.size());
      result.push_back({entity_text, entity->type_.get()});
      position = entity->offset_ + entity->length_;
    }
  }
  if (!rest.empty()) {
    result.push_back({rest, nullptr});
  }
  return result;
}

ExportOutputFile::ExportOutputFile(string path, ExportOutput *output) : path_(std::move(path)), output_(output) {
}

ExportOutputFile::~ExportOutputFile() {
  if (is_open_) {
    send_closure(output_->file_writer, &ExportFileWriter::close_file, std::move(path_));
  }
}

void ExportOutputFile::open() {
  if (!is_open_) {
    is_open_ = true;
    output_->file_count++;
    send_closure(output_->file_writer, &ExportFileWriter::open_file, path_);
  }
}

void ExportOutputFile::write(Slice data) {
  open();
  if (!data.empty()) {
    write(BufferSlice(data), Promise<Unit>());
  }
}

void ExportOutputFile::write(BufferSlice data, Promise<Unit> &&promise) {
  open();
  output_->total_size += static_cast<int64>(data.size());
  send_closure(output_->file_writer, &ExportFileWriter::write_file, path_, std::move(data), std::move(promise));
}

unique_ptr<ExportWriter> create_export_writer(Td *td, ExportFormat format) {
  switch (format) {
    case ExportFormat::Json:
      return make_unique<ExportJsonWriter>(td);
    case ExportFormat::Html:
    case ExportFormat::HtmlAndJson:
      return nullptr;
    default:
      UNREACHABLE();
      return nullptr;
  }
}

}  // namespace td

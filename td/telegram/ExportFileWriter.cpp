//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/ExportFileWriter.h"

#include "td/utils/logging.h"
#include "td/utils/port/path.h"
#include "td/utils/port/Stat.h"
#include "td/utils/SliceBuilder.h"

namespace td {

ExportFileWriter::ExportFileWriter(Promise<Unit> &&error_promise) : error_promise_(std::move(error_promise)) {
}

void ExportFileWriter::check_directory(string directory, Promise<Unit> &&promise) {
  auto r_stat = stat(directory);
  if (r_stat.is_error() || !r_stat.ok().is_dir_) {
    return promise.set_error(400, "Export directory not found");
  }
  promise.set_value(Unit());
}

void ExportFileWriter::create_directory(string base, int32 max_attempts, Promise<string> &&promise) {
  for (int32 attempt = 0; attempt < max_attempts; attempt++) {
    auto path = attempt == 0 ? base : PSTRING() << base << " (" << attempt << ')';
    if (stat(path).is_ok()) {
      continue;
    }
    auto status = mkdir(path);
    if (status.is_error()) {
      LOG(WARNING) << "Failed to create export directory " << path << ": " << status;
      return promise.set_error(400, "Failed to create export directory");
    }
    return promise.set_value(path + TD_DIR_SLASH);
  }
  promise.set_error(400, "Failed to create export directory");
}

static string get_full_path(Slice directory, Slice relative_path) {
  auto result = directory.str();
  for (auto c : relative_path) {
    result += c == '/' ? TD_DIR_SLASH : c;
  }
  return result;
}

void ExportFileWriter::get_free_relative_path(string directory, string relative_path, Promise<string> &&promise) {
  if (stat(get_full_path(directory, relative_path)).is_error()) {
    return promise.set_value(std::move(relative_path));
  }
  // the first dot is used, so that "file.tar.gz" keeps its extension
  auto dot_pos = relative_path.find('.');
  auto base = relative_path.substr(0, dot_pos);
  auto extension = dot_pos == string::npos ? string() : relative_path.substr(dot_pos);
  for (int32 attempt = 1;; attempt++) {
    string path = PSTRING() << base << " (" << attempt << ')' << extension;
    if (stat(get_full_path(directory, path)).is_error()) {
      return promise.set_value(std::move(path));
    }
  }
}

void ExportFileWriter::open_file(string path) {
  if (error_.is_error()) {
    return;
  }
  auto status = mkpath(path);
  if (status.is_error()) {
    return on_error(Status::Error(PSLICE() << "Failed to create file \"" << path << "\": " << status.message()));
  }
  auto r_fd = FileFd::open(path, FileFd::Write | FileFd::Create | FileFd::Truncate);
  if (r_fd.is_error()) {
    return on_error(Status::Error(PSLICE() << "Failed to create file \"" << path << "\": " << r_fd.error().message()));
  }
  CHECK(files_.count(path) == 0);
  files_.emplace(std::move(path), r_fd.move_as_ok());
}

void ExportFileWriter::write_file(string path, BufferSlice data, Promise<Unit> &&promise) {
  if (error_.is_error()) {
    return promise.set_error(error_.clone());
  }
  auto it = files_.find(path);
  CHECK(it != files_.end());
  auto r_size = it->second.write(data.as_slice());
  if (r_size.is_error() || r_size.ok() != data.size()) {
    files_.erase(it);
    on_error(Status::Error(PSLICE() << "Failed to write to file \"" << path << '"'));
    return promise.set_error(error_.clone());
  }
  promise.set_value(Unit());
}

void ExportFileWriter::close_file(string path) {
  files_.erase(path);
}

void ExportFileWriter::sync(Promise<Unit> &&promise) {
  if (error_.is_error()) {
    return promise.set_error(error_.clone());
  }
  promise.set_value(Unit());
}

void ExportFileWriter::on_error(Status status) {
  CHECK(error_.is_ok());
  CHECK(status.is_error());
  error_ = status.clone();
  error_promise_.set_error(std::move(status));
}

}  // namespace td

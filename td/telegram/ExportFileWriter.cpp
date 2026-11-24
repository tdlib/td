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

}  // namespace td

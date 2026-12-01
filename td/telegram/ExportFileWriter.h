//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/actor/actor.h"

#include "td/utils/buffer.h"
#include "td/utils/common.h"
#include "td/utils/FlatHashMap.h"
#include "td/utils/port/FileFd.h"
#include "td/utils/Promise.h"
#include "td/utils/Status.h"

namespace td {

// does all disk work of an export outside of Td's scheduler, in the order of the calls
class ExportFileWriter final : public Actor {
 public:
  // the promise receives the first failed operation; nothing is written after it
  explicit ExportFileWriter(Promise<Unit> &&error_promise);

  void check_directory(string directory, Promise<Unit> &&promise);

  // creates the first free directory from "base", "base (1)", ..., and returns its path ending with a slash
  void create_directory(string base, int32 max_attempts, Promise<string> &&promise);

  // returns the relative path or the first free one of "name (1).ext", "name (2).ext", ...; the path uses '/'
  void get_free_relative_path(string directory, string relative_path, Promise<string> &&promise);

  // creates the file and the missing directories in its path; the file must not be open
  void open_file(string path);

  void write_file(string path, BufferSlice data, Promise<Unit> &&promise);

  void close_file(string path);

  // the promise is set after all preceding operations are done
  void sync(Promise<Unit> &&promise);

 private:
  void on_error(Status status);

  Promise<Unit> error_promise_;
  Status error_;
  FlatHashMap<string, FileFd> files_;
};

}  // namespace td

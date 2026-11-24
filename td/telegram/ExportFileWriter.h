//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/actor/actor.h"

#include "td/utils/common.h"
#include "td/utils/Promise.h"

namespace td {

// does all disk work of an export outside of Td's scheduler, in the order of the calls
class ExportFileWriter final : public Actor {
 public:
  void check_directory(string directory, Promise<Unit> &&promise);

  // creates the first free directory from "base", "base (1)", ..., and returns its path ending with a slash
  void create_directory(string base, int32 max_attempts, Promise<string> &&promise);
};

}  // namespace td

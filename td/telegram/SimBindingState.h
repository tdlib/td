//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/telegram/td_api.h"
#include "td/telegram/telegram_api.h"

#include "td/utils/common.h"
#include "td/utils/StringBuilder.h"

namespace td {

class SimBindingState {
  int32 expiration_date_ = 0;
  bool is_required_ = false;
  bool is_bound_ = false;
  bool is_primary_ = false;
  bool is_weak_ = false;
  bool is_restricted_ = false;

  friend bool operator==(const SimBindingState &lhs, const SimBindingState &rhs);

  friend StringBuilder &operator<<(StringBuilder &string_builder, const SimBindingState &state);

 public:
  SimBindingState() = default;

  explicit SimBindingState(telegram_api::object_ptr<telegram_api::account_simBindState> &&state);

  td_api::object_ptr<td_api::simBindingState> get_sim_binding_state_object() const;

  bool is_restricted() const {
    return is_restricted_;
  }

  template <class StorerT>
  void store(StorerT &storer) const;

  template <class ParserT>
  void parse(ParserT &parser);
};

bool operator==(const SimBindingState &lhs, const SimBindingState &rhs);

bool operator!=(const SimBindingState &lhs, const SimBindingState &rhs);

StringBuilder &operator<<(StringBuilder &string_builder, const SimBindingState &state);

}  // namespace td

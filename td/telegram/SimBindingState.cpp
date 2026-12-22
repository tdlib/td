//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/SimBindingState.h"

#include "td/utils/logging.h"

namespace td {

SimBindingState::SimBindingState(telegram_api::object_ptr<telegram_api::account_simBindState> &&state) {
  CHECK(state != nullptr);
  expiration_date_ = state->until_date_;
  if (expiration_date_ < 0) {
    LOG(ERROR) << "Receive " << to_string(state);
    expiration_date_ = 0;
  }
  is_required_ = state->required_;
  is_bound_ = state->bound_;
  is_primary_ = state->primary_;
  is_weak_ = state->weak_;
  is_restricted_ = false;  // state->restricted_ must be ignored yet
}

td_api::object_ptr<td_api::simBindingState> SimBindingState::get_sim_binding_state_object() const {
  return td_api::make_object<td_api::simBindingState>(is_required_, is_bound_, is_primary_, is_weak_, expiration_date_,
                                                      is_restricted_);
}

bool operator==(const SimBindingState &lhs, const SimBindingState &rhs) {
  return lhs.expiration_date_ == rhs.expiration_date_ && lhs.is_required_ == rhs.is_required_ &&
         lhs.is_bound_ == rhs.is_bound_ && lhs.is_primary_ == rhs.is_primary_ && lhs.is_weak_ == rhs.is_weak_ &&
         lhs.is_restricted_ == rhs.is_restricted_;
}

bool operator!=(const SimBindingState &lhs, const SimBindingState &rhs) {
  return !(lhs == rhs);
}

StringBuilder &operator<<(StringBuilder &string_builder, const SimBindingState &state) {
  return string_builder << "SimBindingState[required = " << state.is_required_ << ", bound = " << state.is_bound_
                        << ", primary = " << state.is_primary_ << ", weak = " << state.is_weak_
                        << ", restricted = " << state.is_restricted_ << ", expires at " << state.expiration_date_
                        << ']';
}

}  // namespace td

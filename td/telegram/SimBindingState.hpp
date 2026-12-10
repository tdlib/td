//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/telegram/SimBindingState.h"

#include "td/utils/tl_helpers.h"

namespace td {

template <class StorerT>
void SimBindingState::store(StorerT &storer) const {
  bool has_expiration_date = expiration_date_ != 0;
  BEGIN_STORE_FLAGS();
  STORE_FLAG(is_required_);
  STORE_FLAG(is_bound_);
  STORE_FLAG(is_primary_);
  STORE_FLAG(is_weak_);
  STORE_FLAG(is_restricted_);
  STORE_FLAG(has_expiration_date);
  END_STORE_FLAGS();
  if (has_expiration_date) {
    td::store(expiration_date_, storer);
  }
}

template <class ParserT>
void SimBindingState::parse(ParserT &parser) {
  bool has_expiration_date;
  BEGIN_PARSE_FLAGS();
  PARSE_FLAG(is_required_);
  PARSE_FLAG(is_bound_);
  PARSE_FLAG(is_primary_);
  PARSE_FLAG(is_weak_);
  PARSE_FLAG(is_restricted_);
  PARSE_FLAG(has_expiration_date);
  END_PARSE_FLAGS();
  if (has_expiration_date) {
    td::parse(expiration_date_, parser);
  }
}

}  // namespace td

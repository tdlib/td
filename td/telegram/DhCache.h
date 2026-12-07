//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/mtproto/DhCallback.h"

#include "td/utils/Slice.h"

namespace td {

class DhCache final : public mtproto::DhCallback {
  bool can_save_primes_;

 public:
  explicit DhCache(bool can_save_primes) : can_save_primes_(can_save_primes) {
  }

  int is_good_prime(Slice prime_str) const final;
  void add_good_prime(Slice prime_str) const final;
  void add_bad_prime(Slice prime_str) const final;

  static mtproto::DhCallback *instance() {
    static DhCache res(true);
    return &res;
  }

  // checks primes using the cache, but doesn't save new primes
  static mtproto::DhCallback *read_only_instance() {
    static DhCache res(false);
    return &res;
  }
};
}  // namespace td

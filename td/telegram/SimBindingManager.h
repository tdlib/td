//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#pragma once

#include "td/telegram/SimBindingState.h"
#include "td/telegram/td_api.h"
#include "td/telegram/telegram_api.h"

#include "td/actor/actor.h"

#include "td/utils/common.h"

namespace td {

class Td;

class SimBindingManager final : public Actor {
 public:
  SimBindingManager(Td *td, ActorShared<> parent);

  void on_authorization_success();

  void on_update_sim_bind_state(telegram_api::object_ptr<telegram_api::account_simBindState> &&state);

  void get_current_state(vector<td_api::object_ptr<td_api::Update>> &updates) const;

 private:
  void start_up() final;

  void tear_down() final;

  static string get_sim_binding_state_database_key();

  void load_sim_binding_state();

  void save_sim_binding_state() const;

  td_api::object_ptr<td_api::updateSimBindingState> get_update_sim_binding_state_object() const;

  void send_update_sim_binding_state() const;

  Td *td_;
  ActorShared<> parent_;

  SimBindingState state_;
};

}  // namespace td

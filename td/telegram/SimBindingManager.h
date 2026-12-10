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
#include "td/utils/Promise.h"
#include "td/utils/Status.h"

namespace td {

class Td;

class SimBindingManager final : public Actor {
 public:
  SimBindingManager(Td *td, ActorShared<> parent);

  void on_authorization_success();

  void on_sim_bind_required_error();

  void reload_sim_binding_state();

  void on_update_sim_bind_state(telegram_api::object_ptr<telegram_api::account_simBindState> &&state);

  bool is_restricted() const {
    return state_.is_restricted();
  }

  void report_sim_binding_diagnostics(vector<td_api::object_ptr<td_api::simBindingDiagnosticEvent>> &&events,
                                      Promise<Unit> &&promise);

  void get_current_state(vector<td_api::object_ptr<td_api::Update>> &updates) const;

 private:
  static constexpr double RELOAD_DELAY = 10.0;
  static constexpr size_t MAX_DIAGNOSTIC_EVENTS = 20;

  static Result<telegram_api::object_ptr<telegram_api::inputSimInfo>> get_input_sim_info(
      td_api::object_ptr<td_api::simInfo> &&sim_info, bool allow_ios_token);

  static Result<telegram_api::object_ptr<telegram_api::inputSimBindDiagnosticSubscription>>
  get_input_sim_bind_diagnostic_subscription(
      td_api::object_ptr<td_api::simBindingDiagnosticSubscription> &&subscription);

  static Result<telegram_api::object_ptr<telegram_api::inputSimBindDiagnosticEvent>>
  get_input_sim_bind_diagnostic_event(td_api::object_ptr<td_api::simBindingDiagnosticEvent> &&event);

  void start_up() final;

  void timeout_expired() final;

  void tear_down() final;

  void on_online();

  void schedule_sim_binding_state_reload();

  static string get_sim_binding_state_database_key();

  void load_sim_binding_state();

  void save_sim_binding_state() const;

  void on_reload_sim_binding_state(Result<Unit> &&result);

  td_api::object_ptr<td_api::updateSimBindingState> get_update_sim_binding_state_object() const;

  void send_update_sim_binding_state() const;

  Td *td_;
  ActorShared<> parent_;

  SimBindingState state_;
  bool is_reloading_ = false;
  bool need_get_difference_ = false;
  double next_reload_time_ = 0.0;
};

}  // namespace td

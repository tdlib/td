//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/SimBindingManager.h"

#include "td/telegram/AuthManager.h"
#include "td/telegram/Global.h"
#include "td/telegram/logevent/LogEvent.h"
#include "td/telegram/misc.h"
#include "td/telegram/OnlineManager.h"
#include "td/telegram/SimBindingState.hpp"
#include "td/telegram/StateManager.h"
#include "td/telegram/Td.h"
#include "td/telegram/TdDb.h"
#include "td/telegram/UpdatesManager.h"

#include "td/utils/buffer.h"
#include "td/utils/logging.h"
#include "td/utils/Time.h"

#include <utility>

namespace td {

SimBindingManager::SimBindingManager(Td *td, ActorShared<> parent) : td_(td), parent_(std::move(parent)) {
}

Result<telegram_api::object_ptr<telegram_api::inputSimInfo>> SimBindingManager::get_input_sim_info(
    td_api::object_ptr<td_api::simInfo> &&sim_info, bool allow_ios_token) {
  if (sim_info == nullptr) {
    return nullptr;
  }
  if (!clean_input_string(sim_info->carrier_) || !clean_input_string(sim_info->ios_token_)) {
    return Status::Error(400, "Strings must be encoded in UTF-8");
  }
  if (!allow_ios_token && !sim_info->ios_token_.empty()) {
    return Status::Error(400, "iOS token must be empty");
  }
  int32 flags = 0;
  if (sim_info->subscription_id_ > 0) {
    flags |= telegram_api::inputSimInfo::SUBSCRIPTION_ID_MASK;
  }
  return telegram_api::make_object<telegram_api::inputSimInfo>(
      flags, sim_info->is_ambiguous_, sim_info->subscription_id_, sim_info->carrier_, sim_info->ios_token_);
}

Result<telegram_api::object_ptr<telegram_api::inputSimBindDiagnosticSubscription>>
SimBindingManager::get_input_sim_bind_diagnostic_subscription(
    td_api::object_ptr<td_api::simBindingDiagnosticSubscription> &&subscription) {
  if (subscription == nullptr) {
    return Status::Error(400, "Subscription must be non-empty");
  }
  if (!clean_input_string(subscription->home_mobile_network_code_)) {
    return Status::Error(400, "Strings must be encoded in UTF-8");
  }
  int32 flags = 0;
  if (subscription->slot_index_ >= 0) {
    flags |= telegram_api::inputSimBindDiagnosticSubscription::SLOT_INDEX_MASK;
  }
  if (subscription->sim_state_ >= 0) {
    flags |= telegram_api::inputSimBindDiagnosticSubscription::SIM_STATE_MASK;
  }
  return telegram_api::make_object<telegram_api::inputSimBindDiagnosticSubscription>(
      flags, subscription->subscription_id_, subscription->slot_index_, subscription->sim_state_,
      subscription->home_mobile_network_code_);
}

void SimBindingManager::start_up() {
  load_sim_binding_state();

  class StateCallback final : public StateManager::Callback {
   public:
    explicit StateCallback(ActorId<SimBindingManager> parent) : parent_(std::move(parent)) {
    }
    bool on_online(bool is_online) final {
      if (is_online) {
        send_closure(parent_, &SimBindingManager::on_online);
      }
      return parent_.is_alive();
    }

   private:
    ActorId<SimBindingManager> parent_;
  };
  send_closure(G()->state_manager(), &StateManager::add_callback, make_unique<StateCallback>(actor_id(this)));
}

void SimBindingManager::timeout_expired() {
  reload_sim_binding_state();
}

void SimBindingManager::tear_down() {
  parent_.reset();
}

void SimBindingManager::on_authorization_success() {
  if (td_->auth_manager_->is_bot()) {
    return;
  }
  send_update_sim_binding_state();
}

void SimBindingManager::on_online() {
  if (state_.is_restricted()) {
    reload_sim_binding_state();
  }
}

void SimBindingManager::on_sim_bind_required_error() {
  need_get_difference_ = true;
  reload_sim_binding_state();
}

void SimBindingManager::reload_sim_binding_state() {
  if (is_reloading_ || G()->close_flag() || !td_->auth_manager_->is_authorized() || td_->auth_manager_->is_bot()) {
    return;
  }
  auto now = Time::now();
  if (now < next_reload_time_) {
    if (!has_timeout()) {
      set_timeout_at(next_reload_time_);
    }
    return;
  }
  cancel_timeout();
  is_reloading_ = true;
  auto promise = PromiseCreator::lambda([actor_id = actor_id(this)](Result<Unit> result) {
    send_closure(actor_id, &SimBindingManager::on_reload_sim_binding_state, std::move(result));
  });
  promise.set_error(500, "Unsupported");
}

void SimBindingManager::on_reload_sim_binding_state(Result<Unit> &&result) {
  is_reloading_ = false;
  next_reload_time_ = Time::now() + RELOAD_DELAY;
  if (result.is_error()) {
    LOG(INFO) << "Failed to reload SIM binding state: " << result.error();
  }
  schedule_sim_binding_state_reload();
}

void SimBindingManager::schedule_sim_binding_state_reload() {
  if (is_reloading_ || has_timeout() || !state_.is_restricted() || !td_->online_manager_->is_online()) {
    return;
  }
  set_timeout_at(max(next_reload_time_, Time::now() + RELOAD_DELAY));
}

void SimBindingManager::on_update_sim_bind_state(telegram_api::object_ptr<telegram_api::account_simBindState> &&state) {
  if (td_->auth_manager_->is_bot()) {
    return;
  }
  SimBindingState new_state(std::move(state));
  if (new_state != state_) {
    LOG(INFO) << "Receive " << new_state;
    state_ = std::move(new_state);
    save_sim_binding_state();
    send_update_sim_binding_state();
  }
  if (state_.is_restricted()) {
    need_get_difference_ = true;
    schedule_sim_binding_state_reload();
  } else if (need_get_difference_) {
    need_get_difference_ = false;
    td_->updates_manager_->get_difference("on_update_sim_bind_state");
  }
}

string SimBindingManager::get_sim_binding_state_database_key() {
  return "sim_binding_state";
}

void SimBindingManager::load_sim_binding_state() {
  if (!td_->auth_manager_->is_authorized() || td_->auth_manager_->is_bot()) {
    return;
  }

  auto log_event_string = G()->td_db()->get_binlog_pmc()->get(get_sim_binding_state_database_key());
  if (!log_event_string.empty()) {
    auto status = log_event_parse(state_, log_event_string);
    if (status.is_error()) {
      LOG(ERROR) << "Failed to parse SIM binding state from binlog: " << status;
      state_ = SimBindingState();
    }
  }
  need_get_difference_ = state_.is_restricted();
  send_update_sim_binding_state();
}

void SimBindingManager::save_sim_binding_state() const {
  G()->td_db()->get_binlog_pmc()->set(get_sim_binding_state_database_key(),
                                      log_event_store(state_, false).as_slice().str());
}

td_api::object_ptr<td_api::updateSimBindingState> SimBindingManager::get_update_sim_binding_state_object() const {
  return td_api::make_object<td_api::updateSimBindingState>(state_.get_sim_binding_state_object());
}

void SimBindingManager::send_update_sim_binding_state() const {
  send_closure(G()->td(), &Td::send_update, get_update_sim_binding_state_object());
}

void SimBindingManager::get_current_state(vector<td_api::object_ptr<td_api::Update>> &updates) const {
  if (!td_->auth_manager_->is_authorized() || td_->auth_manager_->is_bot()) {
    return;
  }

  updates.push_back(get_update_sim_binding_state_object());
}

}  // namespace td

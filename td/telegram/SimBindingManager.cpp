//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2027
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/SimBindingManager.h"

#include "td/telegram/AuthManager.h"
#include "td/telegram/Global.h"
#include "td/telegram/logevent/LogEvent.h"
#include "td/telegram/misc.h"
#include "td/telegram/net/NetQueryDispatcher.h"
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

class ReportSimBindDiagnosticsQuery final : public Td::ResultHandler {
  Promise<Unit> promise_;

 public:
  explicit ReportSimBindDiagnosticsQuery(Promise<Unit> &&promise) : promise_(std::move(promise)) {
  }

  void send(vector<telegram_api::object_ptr<telegram_api::inputSimBindDiagnosticEvent>> &&events) {
    send_query(G()->net_query_creator().create(telegram_api::account_reportSimBindDiagnostics(std::move(events))));
  }

  void on_result(BufferSlice packet) final {
    auto result_ptr = fetch_result<telegram_api::account_reportSimBindDiagnostics>(packet);
    if (result_ptr.is_error()) {
      return on_error(result_ptr.move_as_error());
    }

    auto ptr = result_ptr.move_as_ok();
    LOG(INFO) << "Receive result for ReportSimBindDiagnosticsQuery: " << to_string(ptr);
    td_->updates_manager_->on_get_updates(std::move(ptr), std::move(promise_));
  }

  void on_error(Status status) final {
    promise_.set_error(std::move(status));
  }
};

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

Result<telegram_api::object_ptr<telegram_api::inputSimBindDiagnosticEvent>>
SimBindingManager::get_input_sim_bind_diagnostic_event(td_api::object_ptr<td_api::simBindingDiagnosticEvent> &&event) {
  if (event == nullptr) {
    return Status::Error(400, "Event must be non-empty");
  }
  if (!clean_input_string(event->id_) || !clean_input_string(event->correlation_id_) ||
      !clean_input_string(event->trigger_) || !clean_input_string(event->network_type_) ||
      !clean_input_string(event->reason_) || !clean_input_string(event->interface_event_) ||
      !clean_input_string(event->code_entry_type_) || !clean_input_string(event->sms_retriever_result_) ||
      !clean_input_string(event->sms_retriever_error_) || !clean_input_string(event->last_server_outcome_)) {
    return Status::Error(400, "Strings must be encoded in UTF-8");
  }
  vector<telegram_api::object_ptr<telegram_api::inputSimBindDiagnosticSubscription>> subscriptions;
  for (auto &subscription : event->subscriptions_) {
    TRY_RESULT(input_subscription, get_input_sim_bind_diagnostic_subscription(std::move(subscription)));
    subscriptions.push_back(std::move(input_subscription));
  }
  TRY_RESULT(sim_info, get_input_sim_info(std::move(event->sim_info_), false));

  int32 flags = 0;
  if (event->active_subscription_count_ >= 0) {
    flags |= telegram_api::inputSimBindDiagnosticEvent::ACTIVE_SUBSCRIPTION_COUNT_MASK;
  }
  if (event->background_duration_ >= 0) {
    flags |= telegram_api::inputSimBindDiagnosticEvent::BACKGROUND_SECONDS_MASK;
  }
  if (event->check_duration_ >= 0) {
    flags |= telegram_api::inputSimBindDiagnosticEvent::CHECK_DURATION_MS_MASK;
  }
  if (event->local_bound_subscription_id_ > 0) {
    flags |= telegram_api::inputSimBindDiagnosticEvent::LOCAL_BOUND_SUBSCRIPTION_ID_MASK;
  }
  if (event->cached_state_age_ >= 0) {
    flags |= telegram_api::inputSimBindDiagnosticEvent::CACHED_STATE_AGE_SECONDS_MASK;
  }
  return telegram_api::make_object<telegram_api::inputSimBindDiagnosticEvent>(
      flags, event->is_sim_present_, event->is_sim_changed_, event->id_, event->correlation_id_, event->trigger_,
      event->network_type_, event->date_, std::move(subscriptions), event->active_subscription_count_,
      event->background_duration_, event->check_duration_, event->reason_, event->interface_event_,
      event->local_bound_subscription_id_, event->code_entry_type_, event->sms_retriever_result_,
      event->sms_retriever_error_, event->cached_state_age_, event->last_server_outcome_, std::move(sim_info));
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
  has_held_queries_ = true;
  reload_sim_binding_state();
}

void SimBindingManager::reload_sim_binding_state() {
  if (G()->close_flag() || is_reloading_ || !td_->auth_manager_->is_authorized() || td_->auth_manager_->is_bot()) {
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
  if (G()->close_flag()) {
    return;
  }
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
  bool is_changed = new_state != state_;
  if (is_changed) {
    LOG(INFO) << "Receive " << new_state;
    state_ = std::move(new_state);
    save_sim_binding_state();
    send_update_sim_binding_state();
  }
  if (state_.is_restricted()) {
    schedule_sim_binding_state_reload();
  } else if (is_changed || has_held_queries_) {
    has_held_queries_ = false;
    G()->net_query_dispatcher().release_held_queries("SIM_BIND_REQUIRED");
    send_closure_later(G()->updates_manager(), &UpdatesManager::get_difference, "on_update_sim_bind_state");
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

void SimBindingManager::report_sim_binding_diagnostics(
    vector<td_api::object_ptr<td_api::simBindingDiagnosticEvent>> &&events, Promise<Unit> &&promise) {
  if (events.empty() || events.size() > MAX_DIAGNOSTIC_EVENTS) {
    return promise.set_error(400, "Invalid number of events specified");
  }
  vector<telegram_api::object_ptr<telegram_api::inputSimBindDiagnosticEvent>> input_events;
  for (auto &event : events) {
    TRY_RESULT_PROMISE(promise, input_event, get_input_sim_bind_diagnostic_event(std::move(event)));
    input_events.push_back(std::move(input_event));
  }
  td_->create_handler<ReportSimBindDiagnosticsQuery>(std::move(promise))->send(std::move(input_events));
}

void SimBindingManager::get_current_state(vector<td_api::object_ptr<td_api::Update>> &updates) const {
  if (!td_->auth_manager_->is_authorized() || td_->auth_manager_->is_bot()) {
    return;
  }

  updates.push_back(get_update_sim_binding_state_object());
}

}  // namespace td

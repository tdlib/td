//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/SimBindingManager.h"

#include "td/telegram/AuthManager.h"
#include "td/telegram/Global.h"
#include "td/telegram/Td.h"

#include "td/utils/logging.h"

#include <utility>

namespace td {

SimBindingManager::SimBindingManager(Td *td, ActorShared<> parent) : td_(td), parent_(std::move(parent)) {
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

void SimBindingManager::on_update_sim_bind_state(telegram_api::object_ptr<telegram_api::account_simBindState> &&state) {
  if (td_->auth_manager_->is_bot()) {
    return;
  }
  SimBindingState new_state(std::move(state));
  if (new_state == state_) {
    return;
  }
  LOG(INFO) << "Receive " << new_state;
  state_ = std::move(new_state);
  send_update_sim_binding_state();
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

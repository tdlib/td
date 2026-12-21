//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/telegram_api.h"
#include "td/telegram/Usernames.h"

#include "td/utils/common.h"
#include "td/utils/logging.h"
#include "td/utils/SliceBuilder.h"
#include "td/utils/StringBuilder.h"
#include "td/utils/tests.h"
#include "td/utils/tl_helpers.h"

#include <initializer_list>
#include <utility>

enum UsernameFlags : int { Disabled = 0, Active = 1, Editable = 2, Deletable = 4, Expired = 8 };

static td::Usernames get_usernames(std::initializer_list<std::pair<td::string, int>> usernames,
                                   td::string first_username = td::string()) {
  td::vector<td::telegram_api::object_ptr<td::telegram_api::username>> server_usernames;
  for (auto &username : usernames) {
    auto flags = username.second;
    server_usernames.push_back(td::telegram_api::make_object<td::telegram_api::username>(
        0, (flags & Editable) != 0, (flags & Active) != 0, (flags & Deletable) != 0, (flags & Expired) != 0,
        username.first));
  }
  return td::Usernames(std::move(first_username), std::move(server_usernames));
}

// the usernames are invalid, so the expected errors must not be logged
static td::Usernames get_invalid_usernames(std::initializer_list<std::pair<td::string, int>> usernames,
                                           td::string first_username = td::string()) {
  auto old_verbosity_level = GET_VERBOSITY_LEVEL();
  SET_VERBOSITY_LEVEL(VERBOSITY_NAME(FATAL));
  auto result = get_usernames(usernames, std::move(first_username));
  SET_VERBOSITY_LEVEL(old_verbosity_level);
  return result;
}

static void check_empty(const td::Usernames &usernames) {
  ASSERT_TRUE(usernames.is_empty());
  ASSERT_TRUE(usernames.get_usernames_object() == nullptr);
  ASSERT_FALSE(usernames.has_editable_username());
  ASSERT_TRUE(usernames.get_editable_username().empty());
  ASSERT_FALSE(usernames.has_first_username());
  ASSERT_TRUE(usernames.get_first_username().empty());
  ASSERT_TRUE(usernames.get_active_usernames().empty());
  ASSERT_EQ(td::Usernames(), usernames);
}

static void check_usernames(const td::Usernames &usernames, const td::vector<td::string> &active,
                            const td::vector<td::string> &disabled, const td::string &editable,
                            const td::vector<td::string> &collectible, const td::string &secondary = td::string()) {
  ASSERT_FALSE(usernames.is_empty());
  auto usernames_object = usernames.get_usernames_object();
  ASSERT_TRUE(usernames_object != nullptr);
  ASSERT_EQ(active, usernames_object->active_usernames_);
  ASSERT_EQ(disabled, usernames_object->disabled_usernames_);
  ASSERT_EQ(editable, usernames_object->editable_username_);
  ASSERT_EQ(collectible, usernames_object->collectible_usernames_);
  ASSERT_EQ(secondary, usernames_object->secondary_username_);

  ASSERT_EQ(active, usernames.get_active_usernames());
  ASSERT_EQ(!editable.empty(), usernames.has_editable_username());
  ASSERT_EQ(editable, usernames.get_editable_username().str());
  ASSERT_EQ(!active.empty(), usernames.has_first_username());
  ASSERT_EQ(active.empty() ? td::string() : active[0], usernames.get_first_username().str());
  if (secondary.empty()) {
    ASSERT_TRUE(usernames.get_deletable_usernames().empty());
  } else {
    ASSERT_EQ(secondary, usernames.get_deletable_usernames()[0]);
  }

  td::Usernames parsed_usernames;
  ASSERT_TRUE(td::unserialize(parsed_usernames, td::serialize(usernames)).is_ok());
  ASSERT_EQ(usernames, parsed_usernames);
}

// active "ed", "c1"; disabled "d1"; the editable username is active
static td::Usernames get_editable_active_usernames() {
  return get_usernames({{"ed", Editable | Active}, {"c1", Active}, {"d1", Disabled}});
}

// active "c1", "ed"; the editable username is active and isn't the first
static td::Usernames get_editable_second_usernames() {
  return get_usernames({{"c1", Active}, {"ed", Editable | Active}});
}

// active "c1"; disabled "ed", "d1"; the editable username is disabled
static td::Usernames get_editable_disabled_usernames() {
  return get_usernames({{"c1", Active}, {"ed", Editable}, {"d1", Disabled}});
}

// active "c1"; disabled "d1"; there is no editable username
static td::Usernames get_no_editable_usernames() {
  return get_usernames({{"c1", Active}, {"d1", Disabled}});
}

TEST(Usernames, Empty) {
  check_empty(td::Usernames());
  check_empty(get_usernames({}));
  check_empty(get_invalid_usernames({{"", Editable | Active}}));
}

TEST(Usernames, FirstUsername) {
  check_usernames(get_usernames({}, "a"), {"a"}, {}, "a", {});

  // the first username must not be received together with the list of usernames
  check_empty(get_invalid_usernames({{"b", Active}}, "a"));
}

TEST(Usernames, Constructor) {
  check_usernames(get_editable_active_usernames(), {"ed", "c1"}, {"d1"}, "ed", {"c1", "d1"});
  check_usernames(get_editable_second_usernames(), {"c1", "ed"}, {}, "ed", {"c1"});
  check_usernames(get_editable_disabled_usernames(), {"c1"}, {"ed", "d1"}, "ed", {"c1", "d1"});
  check_usernames(get_no_editable_usernames(), {"c1"}, {"d1"}, "", {"c1", "d1"});
  check_usernames(get_usernames({{"d1", Disabled}}), {}, {"d1"}, "", {"d1"});

  // only the first editable username is the editable username; the others aren't collectible
  check_usernames(get_usernames({{"e1", Editable | Active}, {"e2", Editable | Active}, {"e3", Editable}}), {"e1", "e2"},
                  {"e3"}, "e1", {});

  // deletable usernames are never editable and aren't collectible
  check_usernames(get_usernames({{"s", Deletable | Editable | Active}, {"ed", Editable | Active}}), {"s", "ed"}, {},
                  "ed", {}, "s");
  check_usernames(get_usernames({{"s", Deletable | Editable | Active}}), {"s"}, {}, "", {}, "s");

  // expired usernames are kept
  auto expired_usernames = get_usernames({{"x", Expired | Active}});
  check_usernames(expired_usernames, {"x"}, {}, "", {"x"});
  ASSERT_NE(get_usernames({{"x", Active}}), expired_usernames);

  // empty and duplicate usernames are ignored
  check_usernames(get_invalid_usernames({{"", Active}, {"a", Active}, {"a", Disabled}, {"b", Disabled}, {"b", Active}}),
                  {"a"}, {"b"}, "", {"a", "b"});
  check_usernames(get_invalid_usernames({{"a", Active}, {"a", Editable | Active}}), {"a"}, {}, "", {"a"});

  // usernames must be encoded in UTF-8
  check_empty(get_invalid_usernames({{"\xff", Active}}));
  check_empty(get_invalid_usernames({{"ed", Editable | Active}, {"\xc0", Disabled}}));
}

TEST(Usernames, Equality) {
  ASSERT_EQ(get_editable_active_usernames(), get_editable_active_usernames());
  ASSERT_NE(get_editable_active_usernames(), get_usernames({{"ed", Editable | Active}, {"c1", Active}}));
  ASSERT_NE(get_editable_active_usernames(),
            get_usernames({{"c1", Active}, {"ed", Editable | Active}, {"d1", Disabled}}));
  ASSERT_NE(get_editable_active_usernames(), get_usernames({{"ed", Active}, {"c1", Active}, {"d1", Disabled}}));
  ASSERT_NE(get_usernames({{"ed", Editable}}), get_usernames({{"ed", Disabled}}));
  ASSERT_NE(get_usernames({{"a", Active}, {"b", Editable | Active}}), get_usernames({{"a", Active}, {"b", Active}}));
  ASSERT_NE(get_usernames({{"a", Deletable | Active}}), get_usernames({{"a", Active}}));
}

TEST(Usernames, StringBuilder) {
  ASSERT_STREQ("Usernames[]", PSLICE() << td::Usernames());
  ASSERT_STREQ("Usernames[ed, active {ed, c1}, disabled {d1}]", PSLICE() << get_editable_active_usernames());
  ASSERT_STREQ("Usernames[ed, active {c1}, disabled {ed, d1}]", PSLICE() << get_editable_disabled_usernames());
  ASSERT_STREQ("Usernames[e1, active {e1, e2, s}, disabled {x}, other editable {e2}, deletable {s, x}, expired {e1}]",
               PSLICE() << get_usernames({{"e1", Editable | Active | Expired},
                                          {"e2", Editable | Active},
                                          {"s", Deletable | Active},
                                          {"x", Deletable | Disabled}}));
}

TEST(Usernames, ChangeEditableUsername) {
  check_usernames(td::Usernames().change_editable_username("new"), {"new"}, {}, "new", {});
  check_empty(td::Usernames().change_editable_username(""));

  // the editable username is replaced in place
  check_usernames(get_editable_active_usernames().change_editable_username("new"), {"new", "c1"}, {"d1"}, "new",
                  {"c1", "d1"});
  check_usernames(get_editable_second_usernames().change_editable_username("new"), {"c1", "new"}, {}, "new", {"c1"});
  check_usernames(get_editable_active_usernames().change_editable_username("ed"), {"ed", "c1"}, {"d1"}, "ed",
                  {"c1", "d1"});

  // the editable username is removed
  check_usernames(get_editable_active_usernames().change_editable_username(""), {"c1"}, {"d1"}, "", {"c1", "d1"});
  check_usernames(get_editable_second_usernames().change_editable_username(""), {"c1"}, {}, "", {"c1"});
  check_empty(get_usernames({}, "a").change_editable_username(""));

  // the new editable username is added to the beginning
  check_usernames(get_no_editable_usernames().change_editable_username("new"), {"new", "c1"}, {"d1"}, "new",
                  {"c1", "d1"});
  check_usernames(get_no_editable_usernames().change_editable_username(""), {"c1"}, {"d1"}, "", {"c1", "d1"});

  // disabled editable username can't be changed
  ASSERT_EQ(get_editable_disabled_usernames(), get_editable_disabled_usernames().change_editable_username("new"));
  ASSERT_EQ(get_editable_disabled_usernames(), get_editable_disabled_usernames().change_editable_username(""));
}

TEST(Usernames, CanToggle) {
  auto usernames = get_editable_active_usernames();
  for (bool for_bot : {false, true}) {
    ASSERT_TRUE(usernames.can_toggle(for_bot, "c1"));
    ASSERT_TRUE(usernames.can_toggle(for_bot, "d1"));
    ASSERT_FALSE(usernames.can_toggle(for_bot, "unknown"));
    ASSERT_FALSE(usernames.can_toggle(for_bot, ""));
  }

  // only bots can disable the editable username and only if there is another active username
  ASSERT_FALSE(usernames.can_toggle(false, "ed"));
  ASSERT_TRUE(usernames.can_toggle(true, "ed"));
  ASSERT_FALSE(get_usernames({}, "a").can_toggle(false, "a"));
  ASSERT_FALSE(get_usernames({}, "a").can_toggle(true, "a"));
  ASSERT_FALSE(get_usernames({{"ed", Editable | Active}, {"d1", Disabled}}).can_toggle(true, "ed"));

  // disabled editable username can be enabled
  for (bool for_bot : {false, true}) {
    ASSERT_TRUE(get_editable_disabled_usernames().can_toggle(for_bot, "ed"));
    ASSERT_TRUE(get_editable_disabled_usernames().can_toggle(for_bot, "c1"));
  }

  // deletable usernames can't be toggled
  auto deletable_usernames = get_usernames({{"s", Deletable | Active}, {"t", Deletable}, {"c1", Active}});
  for (bool for_bot : {false, true}) {
    ASSERT_FALSE(deletable_usernames.can_toggle(for_bot, "s"));
    ASSERT_FALSE(deletable_usernames.can_toggle(for_bot, "t"));
    ASSERT_TRUE(deletable_usernames.can_toggle(for_bot, "c1"));
  }
}

TEST(Usernames, ToggleNoChange) {
  auto usernames = get_editable_active_usernames();
  for (bool for_bot : {false, true}) {
    for (bool is_active : {false, true}) {
      ASSERT_EQ(usernames, usernames.toggle(for_bot, "unknown", is_active));
    }
    // already in the needed state
    ASSERT_EQ(usernames, usernames.toggle(for_bot, "c1", true));
    ASSERT_EQ(usernames, usernames.toggle(for_bot, "d1", false));
    ASSERT_EQ(usernames, usernames.toggle(for_bot, "ed", true));
  }
  ASSERT_EQ(usernames, usernames.toggle(false, "ed", false));

  auto deletable_usernames = get_usernames({{"s", Deletable | Active}, {"t", Deletable}, {"c1", Active}});
  ASSERT_EQ(deletable_usernames, deletable_usernames.toggle(true, "s", false));
  ASSERT_EQ(deletable_usernames, deletable_usernames.toggle(true, "t", true));
}

TEST(Usernames, Disable) {
  for (bool for_bot : {false, true}) {
    // a username after the editable username
    check_usernames(get_editable_active_usernames().toggle(for_bot, "c1", false), {"ed"}, {"c1", "d1"}, "ed",
                    {"c1", "d1"});

    // a username before the editable username
    check_usernames(get_editable_second_usernames().toggle(for_bot, "c1", false), {"ed"}, {"c1"}, "ed", {"c1"});

    // without editable username
    check_usernames(get_no_editable_usernames().toggle(for_bot, "c1", false), {}, {"c1", "d1"}, "", {"c1", "d1"});
  }

  // the editable username is disabled by a bot
  check_usernames(get_editable_active_usernames().toggle(true, "ed", false), {"c1"}, {"ed", "d1"}, "ed", {"c1", "d1"});
  check_usernames(get_editable_second_usernames().toggle(true, "ed", false), {"c1"}, {"ed"}, "ed", {"c1"});

  // a username is disabled when the editable username is already disabled
  check_usernames(get_usernames({{"c1", Active}, {"c2", Active}, {"ed", Editable}}).toggle(true, "c1", false), {"c2"},
                  {"c1", "ed"}, "ed", {"c2", "c1"});
  check_usernames(get_editable_disabled_usernames().toggle(false, "c1", false), {}, {"c1", "ed", "d1"}, "ed",
                  {"c1", "d1"});

  // the last active username of a bot is disabled, so the editable username is enabled
  check_usernames(get_editable_disabled_usernames().toggle(true, "c1", false), {"ed"}, {"c1", "d1"}, "ed",
                  {"c1", "d1"});
}

TEST(Usernames, Enable) {
  for (bool for_bot : {false, true}) {
    // the editable username is active
    check_usernames(get_editable_active_usernames().toggle(for_bot, "d1", true), {"ed", "c1", "d1"}, {}, "ed",
                    {"c1", "d1"});

    // the editable username is enabled
    check_usernames(get_editable_disabled_usernames().toggle(for_bot, "ed", true), {"c1", "ed"}, {"d1"}, "ed",
                    {"c1", "d1"});

    // a username after the disabled editable username is enabled
    check_usernames(get_editable_disabled_usernames().toggle(for_bot, "d1", true), {"c1", "d1"}, {"ed"}, "ed",
                    {"c1", "d1"});

    // a username before the disabled editable username is enabled
    check_usernames(get_usernames({{"c1", Active}, {"d0", Disabled}, {"ed", Editable}}).toggle(for_bot, "d0", true),
                    {"c1", "d0"}, {"ed"}, "ed", {"c1", "d0"});

    // without editable username
    check_usernames(get_no_editable_usernames().toggle(for_bot, "d1", true), {"c1", "d1"}, {}, "", {"c1", "d1"});
  }
}

TEST(Usernames, AddSecondary) {
  auto usernames = get_editable_active_usernames();
  ASSERT_TRUE(usernames.can_add_secondary("new"));
  ASSERT_FALSE(usernames.can_add_secondary(""));
  ASSERT_FALSE(usernames.can_add_secondary("ed"));
  ASSERT_FALSE(usernames.can_add_secondary("c1"));
  ASSERT_FALSE(usernames.can_add_secondary("d1"));
  ASSERT_EQ(usernames, usernames.add_secondary(""));
  ASSERT_EQ(usernames, usernames.add_secondary("c1"));
  ASSERT_EQ(usernames, usernames.add_secondary("d1"));

  // the username is added to the beginning of the list of active usernames
  auto new_usernames = usernames.add_secondary("new");
  check_usernames(new_usernames, {"new", "ed", "c1"}, {"d1"}, "ed", {"c1", "d1"}, "new");

  // there can be only one secondary username
  ASSERT_FALSE(new_usernames.can_add_secondary("other"));
  ASSERT_EQ(new_usernames, new_usernames.add_secondary("other"));
  ASSERT_FALSE(get_usernames({{"s", Deletable}}).can_add_secondary("other"));

  check_usernames(get_editable_disabled_usernames().add_secondary("new"), {"new", "c1"}, {"ed", "d1"}, "ed",
                  {"c1", "d1"}, "new");
  check_usernames(get_no_editable_usernames().add_secondary("new"), {"new", "c1"}, {"d1"}, "", {"c1", "d1"}, "new");
  ASSERT_TRUE(td::Usernames().can_add_secondary("new"));
  check_usernames(td::Usernames().add_secondary("new"), {"new"}, {}, "", {}, "new");
}

TEST(Usernames, DeleteSecondary) {
  auto usernames = get_editable_active_usernames();
  auto new_usernames = usernames.add_secondary("new");
  ASSERT_TRUE(new_usernames.can_delete_secondary("new"));
  for (auto username : {"", "ed", "c1", "d1", "unknown"}) {
    ASSERT_FALSE(new_usernames.can_delete_secondary(username));
    ASSERT_EQ(new_usernames, new_usernames.delete_secondary(username));
  }
  ASSERT_EQ(usernames, new_usernames.delete_secondary("new"));

  auto disabled_usernames = get_editable_disabled_usernames();
  ASSERT_EQ(disabled_usernames, disabled_usernames.add_secondary("new").delete_secondary("new"));
  ASSERT_EQ(get_no_editable_usernames(), get_no_editable_usernames().add_secondary("new").delete_secondary("new"));
  check_empty(td::Usernames().add_secondary("new").delete_secondary("new"));

  // a disabled secondary username before the disabled editable username
  auto deletable_usernames = get_usernames({{"s", Deletable}, {"c1", Active}, {"ed", Editable}});
  check_usernames(deletable_usernames, {"c1"}, {"s", "ed"}, "ed", {"c1"}, "s");
  check_usernames(deletable_usernames.delete_secondary("s"), {"c1"}, {"ed"}, "ed", {"c1"});

  // the last active username is deleted, so the editable username is enabled
  deletable_usernames = get_usernames({{"s", Deletable | Active}, {"ed", Editable}, {"d1", Disabled}});
  check_usernames(deletable_usernames, {"s"}, {"ed", "d1"}, "ed", {"d1"}, "s");
  check_usernames(deletable_usernames.delete_secondary("s"), {"ed"}, {"d1"}, "ed", {"d1"});
}

TEST(Usernames, DeactivateAll) {
  // the active editable username stays active
  check_usernames(get_editable_active_usernames().deactivate_all(), {"ed"}, {"c1", "d1"}, "ed", {"c1", "d1"});
  check_usernames(get_editable_second_usernames().deactivate_all(), {"ed"}, {"c1"}, "ed", {"c1"});
  check_usernames(get_usernames({}, "a").deactivate_all(), {"a"}, {}, "a", {});

  // the disabled editable username stays disabled
  check_usernames(get_editable_disabled_usernames().deactivate_all(), {}, {"c1", "ed", "d1"}, "ed", {"c1", "d1"});
  check_usernames(get_usernames({{"c1", Active}, {"c2", Active}, {"d1", Disabled}, {"ed", Editable}}).deactivate_all(),
                  {}, {"c1", "c2", "d1", "ed"}, "ed", {"c1", "c2", "d1"});

  check_usernames(get_no_editable_usernames().deactivate_all(), {}, {"c1", "d1"}, "", {"c1", "d1"});
  check_usernames(get_editable_active_usernames().add_secondary("new").deactivate_all(), {"ed"}, {"new", "c1", "d1"},
                  "ed", {"c1", "d1"}, "new");
  check_usernames(
      get_usernames({{"e1", Editable | Active}, {"e2", Editable | Active}, {"e3", Editable}}).deactivate_all(), {"e1"},
      {"e2", "e3"}, "e1", {});
  ASSERT_EQ(get_usernames({{"x", Expired}}), get_usernames({{"x", Expired | Active}}).deactivate_all());
}

TEST(Usernames, CanReorderTo) {
  auto usernames = get_editable_active_usernames();
  ASSERT_TRUE(usernames.can_reorder_to({"ed", "c1"}));
  ASSERT_TRUE(usernames.can_reorder_to({"c1", "ed"}));
  ASSERT_FALSE(usernames.can_reorder_to({}));
  ASSERT_FALSE(usernames.can_reorder_to({"ed"}));
  ASSERT_FALSE(usernames.can_reorder_to({"ed", "c1", "d1"}));
  ASSERT_FALSE(usernames.can_reorder_to({"c1", "d1"}));
  ASSERT_FALSE(usernames.can_reorder_to({"c1", "c1"}));
  ASSERT_FALSE(usernames.can_reorder_to({"c1", "unknown"}));
  ASSERT_TRUE(get_usernames({{"d1", Disabled}}).can_reorder_to({}));
  ASSERT_TRUE(td::Usernames().can_reorder_to({}));
}

TEST(Usernames, ReorderTo) {
  // the active editable username is moved
  check_usernames(get_editable_active_usernames().reorder_to({"c1", "ed"}), {"c1", "ed"}, {"d1"}, "ed", {"c1", "d1"});
  check_usernames(get_editable_active_usernames().reorder_to({"ed", "c1"}), {"ed", "c1"}, {"d1"}, "ed", {"c1", "d1"});
  check_usernames(get_editable_second_usernames().reorder_to({"ed", "c1"}), {"ed", "c1"}, {}, "ed", {"c1"});

  // the disabled editable username isn't moved
  check_usernames(get_usernames({{"c1", Active}, {"c2", Active}, {"ed", Editable}}).reorder_to({"c2", "c1"}),
                  {"c2", "c1"}, {"ed"}, "ed", {"c2", "c1"});
  check_usernames(get_usernames({{"d0", Disabled}, {"ed", Editable}}).reorder_to({}), {}, {"d0", "ed"}, "ed", {"d0"});

  check_usernames(get_usernames({{"c1", Active}, {"c2", Active}}).reorder_to({"c2", "c1"}), {"c2", "c1"}, {}, "",
                  {"c2", "c1"});
  check_usernames(get_editable_active_usernames().add_secondary("new").reorder_to({"c1", "new", "ed"}),
                  {"c1", "new", "ed"}, {"d1"}, "ed", {"c1", "d1"}, "new");
  ASSERT_EQ(
      get_usernames({{"e2", Editable | Active}, {"e1", Active | Expired}, {"e3", Editable}}),
      get_usernames({{"e1", Active | Expired}, {"e2", Editable | Active}, {"e3", Editable}}).reorder_to({"e2", "e1"}));
}

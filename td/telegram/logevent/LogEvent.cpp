//
// Copyright Aliaksei Levin (levlam@telegram.org), Arseny Smirnov (arseny30@gmail.com) 2014-2026
//
// Distributed under the Boost Software License, Version 1.0. (See accompanying
// file LICENSE_1_0.txt or copy at http://www.boost.org/LICENSE_1_0.txt)
//
#include "td/telegram/logevent/LogEvent.h"

#include "td/utils/as.h"
#include "td/utils/crypto.h"
#include "td/utils/format.h"
#include "td/utils/logging.h"

namespace td {
namespace log_event {

StringBuilder &LogEvent::print(StringBuilder &sb) const {
  return sb << "[Logevent " << tag("id", log_event_id()) << "]";
}

StringBuilder &operator<<(StringBuilder &sb, const LogEvent &log_event) {
  return log_event.print(sb);
}

bool LogEventParser::has_checksum(Slice data) {
  return data.size() >= sizeof(int32) && (as<int32>(data.begin()) & LOG_EVENT_CHECKSUM_FLAG) != 0;
}

bool LogEventParser::is_checksum_valid(Slice data) {
  if (data.size() < 2 * sizeof(int32)) {
    return false;
  }
  auto size = data.size() - sizeof(uint32);
  return crc32(data.substr(0, size)) == as<uint32>(data.begin() + size);
}

LogEventParser::LogEventParser(Slice data, bool has_checksum)
    : WithVersion<WithContext<TlParser, Global *>>(
          has_checksum && data.size() >= sizeof(uint32) ? data.substr(0, data.size() - sizeof(uint32)) : data) {
  set_context(G());
  auto stored_version = fetch_int();
  if (has_checksum) {
    if (!is_checksum_valid(data)) {
      set_version(static_cast<int32>(Version::Next) - 1);
      set_error("Database value checksum mismatch");
      return;
    }
    stored_version &= ~LOG_EVENT_CHECKSUM_FLAG;
  }
  set_version(stored_version);
  LOG_CHECK(stored_version < static_cast<int32>(Version::Next)) << "Wrong version " << stored_version;
}

LogEventParser::LogEventParser(Slice data) : LogEventParser(data, has_checksum(data)) {
}

LogEventStorerCalcLength::LogEventStorerCalcLength() : WithContext<TlStorerCalcLength, Global *>() {
  store_int(static_cast<int32>(Version::Next) - 1);
  set_context(G());
}

LogEventStorerUnsafe::LogEventStorerUnsafe(unsigned char *buf) : WithContext<TlStorerUnsafe, Global *>(buf) {
  store_int(static_cast<int32>(Version::Next) - 1);
  set_context(G());
}

}  // namespace log_event

int32 log_event_get_version(Slice slice) {
  LogEventParser parser(slice);
  return parser.version();
}

void add_log_event_checksum(MutableSlice data) {
  CHECK(data.size() >= 2 * sizeof(int32));
  int32 version = as<int32>(data.begin());
  CHECK((version & log_event::LOG_EVENT_CHECKSUM_FLAG) == 0);
  as<int32>(data.begin()) = version | log_event::LOG_EVENT_CHECKSUM_FLAG;
  auto size = data.size() - sizeof(uint32);
  as<uint32>(data.begin() + size) = crc32(data.substr(0, size));
}

}  // namespace td

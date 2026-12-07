//                              _       _
//                           __| | ___ | |__   __ _
//                          / _` |/ _ \| '_ \ / _` |
//                         | (_| | (_) | |_) | (_| |
//                          \__,_|\___/|_.__/ \__,_|
//
//                              Apache License
//                        Version 2.0, January 2004
//                     http://www.apache.org/licenses/LICENSE-2.0
//
// Copyright 2025 martianLabs
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or
// implied. See the License for the specific language governing
// permissions and limitations under the License.

#include <cstddef>
#include <string>
#include <string_view>

#include "protocol/http/common/headers/accept.h"
#include "protocol/http/common/headers/accept_charset.h"
#include "protocol/http/common/headers/accept_encoding.h"
#include "protocol/http/common/headers/accept_language.h"
#include "protocol/http/common/headers/accept_ranges.h"
#include "protocol/http/common/headers/access_control_allow_credentials.h"
#include "protocol/http/common/headers/access_control_allow_headers.h"
#include "protocol/http/common/headers/access_control_allow_methods.h"
#include "protocol/http/common/headers/access_control_allow_origin.h"
#include "protocol/http/common/headers/access_control_expose_headers.h"
#include "protocol/http/common/headers/access_control_max_age.h"
#include "protocol/http/common/headers/access_control_request_headers.h"
#include "protocol/http/common/headers/access_control_request_method.h"
#include "protocol/http/common/headers/age.h"
#include "protocol/http/common/headers/allow.h"
#include "protocol/http/common/headers/authentication_info.h"
#include "protocol/http/common/headers/authorization.h"
#include "protocol/http/common/headers/cache_control.h"
#include "protocol/http/common/headers/content_encoding.h"
#include "protocol/http/common/headers/content_language.h"
#include "protocol/http/common/headers/content_location.h"
#include "protocol/http/common/headers/content_range.h"
#include "protocol/http/common/headers/content_type.h"
#include "protocol/http/common/headers/cookie.h"
#include "protocol/http/common/headers/date.h"
#include "protocol/http/common/headers/etag.h"
#include "protocol/http/common/headers/expires.h"
#include "protocol/http/common/headers/from.h"
#include "protocol/http/common/headers/if_match.h"
#include "protocol/http/common/headers/if_modified_since.h"
#include "protocol/http/common/headers/if_none_match.h"
#include "protocol/http/common/headers/if_range.h"
#include "protocol/http/common/headers/if_unmodified_since.h"
#include "protocol/http/common/headers/keep_alive.h"
#include "protocol/http/common/headers/last_modified.h"
#include "protocol/http/common/headers/location.h"
#include "protocol/http/common/headers/origin.h"
#include "protocol/http/common/headers/pragma.h"
#include "protocol/http/common/headers/proxy_connection.h"
#include "protocol/http/common/headers/range.h"
#include "protocol/http/common/headers/referer.h"
#include "protocol/http/common/headers/retry_after.h"
#include "protocol/http/common/headers/sec_websocket_accept.h"
#include "protocol/http/common/headers/sec_websocket_extensions.h"
#include "protocol/http/common/headers/sec_websocket_key.h"
#include "protocol/http/common/headers/sec_websocket_protocol.h"
#include "protocol/http/common/headers/sec_websocket_version.h"
#include "protocol/http/common/headers/server.h"
#include "protocol/http/common/headers/set_cookie.h"
#include "protocol/http/common/headers/user_agent.h"
#include "protocol/http/common/headers/vary.h"
#include "protocol/http/common/headers/www_authenticate.h"
#include "test_helper.h"

namespace {
namespace h = martianlabs::doba::protocol::http::headers;
// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] header_case                                                ( struct ) |
// +---------------------------------------------------------------------------+
// | Pair each checker with a value it accepts.                                |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
struct header_case {
  // +=========================================================================+
  // | [>] ATTRIBUTEs                                               ( public ) |
  // +-------------------------------------------------------------------------+
  std::string_view name;
  bool (*check)(std::string_view);
  std::string_view sample;
};

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] check                                                    ( function ) |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
template <typename Hty>
bool check(std::string_view value) {
  return Hty::check(value);
}

// /////////////////////////////////////////////////////////////////////////////
// +---------------------------------------------------------------------------+
// | [>] constants                                                  ( public ) |
// +---------------------------------------------------------------------------+
// | Give every checker a valid value to start from.                           |
// +---------------------------------------------------------------------------+
// /////////////////////////////////////////////////////////////////////////////
constexpr header_case kCases[] = {
    {"Accept", &check<h::accept>, "text/html, application/json;q=0.9"},
    {"Accept-Charset", &check<h::accept_charset>, "utf-8, iso-8859-1;q=0.5"},
    {"Accept-Encoding", &check<h::accept_encoding>, "gzip, br;q=0.8"},
    {"Accept-Language", &check<h::accept_language>, "en-US, es;q=0.7"},
    {"Accept-Ranges", &check<h::accept_ranges>, "bytes"},
    {"Access-Control-Allow-Headers", &check<h::access_control_allow_headers>,
     "X-A, X-B"},
    {"Access-Control-Allow-Methods", &check<h::access_control_allow_methods>,
     "GET, POST"},
    {"Access-Control-Allow-Origin", &check<h::access_control_allow_origin>,
     "https://example.com"},
    {"Access-Control-Expose-Headers", &check<h::access_control_expose_headers>,
     "X-A, X-B"},
    {"Access-Control-Request-Headers",
     &check<h::access_control_request_headers>, "x-a, x-b"},
    {"Access-Control-Request-Method", &check<h::access_control_request_method>,
     "PUT"},
    {"Age", &check<h::age>, "3600"},
    {"Allow", &check<h::allow>, "GET, HEAD"},
    {"Authorization", &check<h::authorization>, "Bearer abc.def"},
    {"Cache-Control", &check<h::cache_control>, "no-cache, max-age=60"},
    {"Content-Encoding", &check<h::content_encoding>, "gzip"},
    {"Content-Language", &check<h::content_language>, "en, es"},
    {"Content-Type", &check<h::content_type>, "text/plain; charset=utf-8"},
    {"Cookie", &check<h::cookie>, "a=b; c=d"},
    {"Date", &check<h::date>, "Sun, 06 Nov 1994 08:49:37 GMT"},
    {"ETag", &check<h::etag>, "\"abc\""},
    {"If-Match", &check<h::if_match>, "\"a\", \"b\""},
    {"If-None-Match", &check<h::if_none_match>, "W/\"a\", \"b\""},
    {"Location", &check<h::location>, "https://example.com/a?b=c"},
    {"Origin", &check<h::origin>, "https://example.com"},
    {"Range", &check<h::range>, "bytes=0-99"},
    {"Referer", &check<h::referer>, "https://example.com/a"},
    {"Server", &check<h::server>, "doba/1.0 (test)"},
    {"Set-Cookie", &check<h::set_cookie>, "a=b; Path=/; Secure"},
    {"User-Agent", &check<h::user_agent>, "doba/1.0 (test)"},
    {"Vary", &check<h::vary>, "Accept, Origin"},
    {"Access-Control-Allow-Credentials",
     &check<h::access_control_allow_credentials>, "true"},
    {"Access-Control-Max-Age", &check<h::access_control_max_age>, "600"},
    {"Authentication-Info", &check<h::authentication_info>, "note=\"x\""},
    {"Content-Location", &check<h::content_location>, "/index.html"},
    {"Content-Range", &check<h::content_range>, "bytes 0-0/1"},
    {"Expires", &check<h::expires>, "Sun, 06 Nov 1994 08:49:37 GMT"},
    {"From", &check<h::from>, "user@example.com"},
    {"If-Modified-Since", &check<h::if_modified_since>,
     "Sun, 06 Nov 1994 08:49:37 GMT"},
    {"If-Range", &check<h::if_range>, "W/\"tag\""},
    {"If-Unmodified-Since", &check<h::if_unmodified_since>,
     "Sun, 06 Nov 1994 08:49:37 GMT"},
    {"Keep-Alive", &check<h::x_keep_alive>, "timeout=5, max=1000"},
    {"Last-Modified", &check<h::last_modified>,
     "Sun, 06 Nov 1994 08:49:37 GMT"},
    {"Pragma", &check<h::pragma>, "no-cache, foo=bar"},
    {"Proxy-Connection", &check<h::x_proxy_connection>, "close"},
    {"Retry-After", &check<h::retry_after>, "120"},
    {"Sec-WebSocket-Accept", &check<h::sec_websocket_accept>, "AQ=="},
    {"Sec-WebSocket-Extensions", &check<h::sec_websocket_extensions>,
     "x-test; a=\"abc\""},
    {"Sec-WebSocket-Key", &check<h::sec_websocket_key>, "AQ=="},
    {"Sec-WebSocket-Protocol", &check<h::sec_websocket_protocol>, "chat"},
    {"Sec-WebSocket-Version", &check<h::sec_websocket_version>, "13"},
    {"WWW-Authenticate", &check<h::www_authenticate>,
     "Basic realm=\"example\""},
};
}  // namespace

// +===========================================================================+
// | [>] header checkers accept their reference samples          ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("header checkers accept their reference samples") {
  for (const auto& value : kCases) {
    martianlabs::doba::tests::unit::test_helper::set_context(value.name);
    DOBA_EXPECT(value.check(value.sample));
    std::string bounded(value.sample);
    bounded.push_back('\0');
    bounded += "\r\nX-Injected: 1";
    DOBA_EXPECT(
        value.check(std::string_view(bounded.data(), value.sample.size())));
  }
}

// +===========================================================================+
// | [>] header checkers reject injected control bytes           ( test-case ) |
// +---------------------------------------------------------------------------+
DOBA_TEST("header checkers reject injected control bytes") {
  for (const auto& value : kCases) {
    martianlabs::doba::tests::unit::test_helper::set_context(value.name);
    DOBA_EXPECT(value.check(value.sample));
    for (std::size_t position = 0; position <= value.sample.size();
         ++position) {
      for (unsigned int byte = 0; byte <= 0x7f; ++byte) {
        // HTAB is valid in some field grammars; the other C0 bytes and DEL are
        // not.
        if (byte == '\t' || (byte > 0x1f && byte != 0x7f)) continue;
        const char control = static_cast<char>(byte);
        std::string source(value.sample);
        source.insert(source.begin() + static_cast<std::ptrdiff_t>(position),
                      control);
        martianlabs::doba::tests::unit::test_helper::set_context(
            std::string(value.name) + ", position " + std::to_string(position) +
            ", byte " + std::to_string(static_cast<unsigned char>(control)));
        DOBA_EXPECT(!value.check(source));
      }
    }
    for (const auto suffix :
         {"\r\nX-Injected: 1", "\r\n X-Injected: 1", "\r\n\tX-Injected: 1"}) {
      std::string split(value.sample);
      split += suffix;
      martianlabs::doba::tests::unit::test_helper::set_context(value.name);
      DOBA_EXPECT(!value.check(split));
    }
  }
}

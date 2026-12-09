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
// Copyright 2026 martianLabs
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

#ifndef martianlabs_doba_protocol_http_auth_apply_h
#define martianlabs_doba_protocol_http_auth_apply_h
#include <functional>
#include <stdexcept>

#include "protocol/http/common/auth/authentication_result.h"
#include "protocol/http/common/header_names.h"
#include "protocol/http/common/headers/www_authenticate.h"
namespace martianlabs::doba::protocol::http::auth {
// +===========================================================================+
// | [>] apply                                                    ( function ) |
// +---------------------------------------------------------------------------+
template <typename Q, typename S>
bool apply(const std::function<authentication_result(const Q&)>& authenticate,
           const Q& request, S& response) {
  if (!authenticate) return true;
  const auto result = authenticate(request);
  if (result.status == auth::authentication_status::kAccepted) return true;
  if ((!result.challenge.empty() &&
       !headers::www_authenticate::check(result.challenge)) ||
      (result.status == auth::authentication_status::kUnauthenticated &&
       result.challenge.find_first_not_of(" \t,") == std::string::npos)) {
    throw std::invalid_argument("Invalid authentication challenge");
  }
  switch (result.status) {
    case auth::authentication_status::kInvalidRequest:
      response.bad_request_400();
      break;
    case auth::authentication_status::kUnauthenticated:
      response.unauthorized_401();
      break;
    case auth::authentication_status::kForbidden:
      response.forbidden_403();
      break;
    default:
      throw std::invalid_argument("Invalid authentication result");
  }
  if (!result.challenge.empty()) {
    response.set_header(header_names::kWwwAuthenticate, result.challenge);
  }
  return false;
}
}  // namespace martianlabs::doba::protocol::http::auth
#endif

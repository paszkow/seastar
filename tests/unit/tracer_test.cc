/*
 * This file is open source software, licensed to you under the terms
 * of the Apache License, Version 2.0 (the "License").  See the NOTICE file
 * distributed with this work for additional information regarding copyright
 * ownership.  You may not use this file except in compliance with the License.
 *
 * You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing,
 * software distributed under the License is distributed on an
 * "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
 * KIND, either express or implied.  See the License for the
 * specific language governing permissions and limitations
 * under the License.
 */
/*
 * Copyright (C) 2020 Cloudius Systems, Ltd.
 */

#include <seastar/testing/test_case.hh>
#include <seastar/util/tracer.hh>

using namespace seastar;

struct user_type {};

SEASTAR_TEST_CASE(tracer_push) {
    tracer local_tracer;
    const double n = 3.1234;
    local_tracer.write("Testing format: one: {}, two: {:.1f}, three: {}, four: {:custom}", 1, n, "ala ma kota", user_type());

    local_tracer.foreach_pop([this] (auto& msg) {
        BOOST_REQUIRE_EQUAL(msg, "Testing format: one: 1, two: 3.1, three: ala ma kota, four: {}");
    });

    return make_ready_future<>();
}

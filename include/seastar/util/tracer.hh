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
 * Copyright 2025 ScyllaDB
 */

#pragma once

#include <array>
#include <functional>
#include <type_traits>

#include <boost/circular_buffer.hpp>
#include <fmt/core.h>
#include <fmt/format.h>

#include <seastar/core/sstring.hh>
#include <seastar/util/tuple_utils.hh>

namespace seastar {
namespace internal {

template <typename T>
struct is_string
    : public std::disjunction<
        std::is_same<           char *, std::decay_t<T> >,
        std::is_same<     const char *, std::decay_t<T> >,
        std::is_same< std::string_view, std::decay_t<T> >,
        std::is_same<          sstring, std::decay_t<T> >
    > {};

template <typename T>
constexpr bool is_string_v = is_string<T>::value;

template <typename T>
constexpr bool is_arithmetic_v = std::is_arithmetic<T>::value;

} // namespace internal

class tracer {
    struct log_msg_buffer {
        std::array<char, 1024> data;
        size_t size;
    };

    struct dummy_type {
        template <typename U>
        dummy_type(U&&) {}
    };
    friend fmt::formatter<dummy_type>;

    template <typename Type>
    struct MapClass {
        using type = std::conditional_t<internal::is_arithmetic_v<Type> || internal::is_string_v<Type> , Type, dummy_type>;
    };

    boost::circular_buffer<log_msg_buffer> _circular_log_buffer { 100 };

public:
    template <typename Fmt, typename... Args>
    void write(Fmt&& fmt, Args&&... args) noexcept {
        using tuple_type = decltype(std::make_tuple(std::declval<Args>()...));
        using transformed_tuple_type = tuple_map_types<MapClass, tuple_type>::type;

        decltype(log_msg_buffer::data) buffer;
        auto formatter = [&buffer, &fmt] <typename... NewArgs> (NewArgs&&... args) {
            return fmt::format_to_n(buffer.data(), buffer.size(), fmt::runtime(std::forward<Fmt>(fmt)), std::forward<NewArgs>(args)...);
        };
        auto result = std::apply(formatter, transformed_tuple_type(std::forward<Args>(args)...));

        _circular_log_buffer.push_back({std::move(buffer), std::min(result.size, buffer.size())});
    }

    void foreach_pop(std::function<void(const std::string_view& msg)>&& fh) {
        while (!_circular_log_buffer.empty()) {
            auto& msg = _circular_log_buffer.back();
            fh(std::string_view(msg.data.data(), msg.size));
            _circular_log_buffer.pop_back();
        }
    }
};

} // namespace seastar

template <> struct fmt::formatter<seastar::tracer::dummy_type> {
    constexpr auto parse(format_parse_context& ctx) {
        auto it = ctx.begin();
        while (it != ctx.end() && *it != '}') {
           ++it;
        }
        return it;
    }

    auto format(seastar::tracer::dummy_type, fmt::format_context& ctx) const {
        return fmt::format_to(ctx.out(), "{}", "{}");
    }
};

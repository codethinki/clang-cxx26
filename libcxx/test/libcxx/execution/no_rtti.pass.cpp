//===----------------------------------------------------------------------===//
//
// Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
// See https://llvm.org/LICENSE.txt for license information.
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
//===----------------------------------------------------------------------===//

// UNSUPPORTED: c++03, c++11, c++14, c++17, c++20, c++23
// UNSUPPORTED: no-threads

// ADDITIONAL_COMPILE_FLAGS: -fno-rtti

// Without RTTI a scheduler that is hidden behind task_scheduler can be compared,
// and the backend of the parallel scheduler still gets the stop token.

#include <atomic>
#include <cassert>
#include <exception>
#include <execution>
#include <stop_token>
#include <utility>

namespace ex = std::execution;

template <class Token>
struct receiver {
  using receiver_concept = ex::receiver_tag;
  Token token;
  std::atomic<int>* result; // 1: value, 2: stopped

  void complete(int value) noexcept {
    result->store(value);
    result->notify_one();
  }
  void set_value() && noexcept { complete(1); }
  void set_stopped() && noexcept { complete(2); }
  void set_error(std::exception_ptr) && noexcept { assert(false); }
  auto get_env() const noexcept { return ex::prop{std::get_stop_token, token}; }
};

template <class Token>
int schedule(Token token) {
  std::atomic<int> result = 0;
  auto operation          = ex::connect(ex::get_parallel_scheduler().schedule(), receiver<Token>{token, &result});
  ex::start(operation);
  result.wait(0);
  return result;
}

template <int>
struct numbered_scheduler : ex::inline_scheduler {
  int number                                                                   = 0;
  friend bool operator==(const numbered_scheduler&, const numbered_scheduler&) = default;
};

int main(int, char**) {
  std::inplace_stop_source source;
  assert(schedule(source.get_token()) == 1);
  assert(schedule(std::never_stop_token()) == 1);
  source.request_stop();
  assert(schedule(source.get_token()) == 2);

  const numbered_scheduler<1> one{{}, 1}, two{{}, 2};
  const numbered_scheduler<2> other{{}, 1};
  assert(ex::task_scheduler(one) == ex::task_scheduler(one));
  assert(ex::task_scheduler(one) != ex::task_scheduler(two));
  assert(ex::task_scheduler(one) != ex::task_scheduler(other));
  assert(ex::task_scheduler(one) == one);
  assert(ex::task_scheduler(one) != two);
  assert(ex::task_scheduler(one) != other);
  return 0;
}

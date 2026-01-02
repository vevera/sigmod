#ifndef SIGMOD_HEADER_
#define SIGMOD_HEADER_

#include <cstdint>
#include <utility>

namespace sigmod {

using ConnId = uint64_t;

namespace connection_flags {
using FlagType = uint32_t;

constexpr uint32_t ConnectionFireOnce = 1;
}  // namespace connection_flags

template <typename... Args>
struct signal final {
  signal() = default;
  ~signal();

  void emit(Args... args);

  template <typename F>
  inline ConnId connect(F&& callback, connection_flags::FlagType flags = 0);

  template <class Object, typename Member>
    requires std::same_as<Member, void (Object::*)(Args...)>
  inline ConnId connect(Object& object, Member callback,
                        connection_flags::FlagType flags = 0);

  inline void disconnect(ConnId id);
};

}  // namespace sigmod

#ifdef SIGMOD_IMPLEMENTATION_

#include <random>
#include <chrono>

#include <functional>
#include <memory>
#include <set>
#include <unordered_map>
#include <vector>

#ifdef SIGMOD_DEBUG_

#include <iostream>

#define SIGMOD_LOG(a) std::cout << "logging: " << a << std::endl

#else

#define SIGMOD_LOG(a)

#endif

namespace sigmod {

using CallbackCollection = std::vector<std::pair<void*, ConnId>>;
using SignalStorage = std::unordered_map<intptr_t, CallbackCollection>;

static SignalStorage global_signals = {};
static std::set<ConnId> connection_ids = {};

ConnId get_unique_id() {
  static std::mt19937 generator(
      std::chrono::system_clock::now().time_since_epoch().count());

  static std::uniform_int_distribution<uint64_t> distribution(0);

  ConnId id = 0;
  do {
    id = distribution(generator);
  } while (connection_ids.contains(id));

  return id;
}

template <typename... Args>
signal<Args...>::~signal() {
  if (auto it = global_signals.find(intptr_t(this));
      it != std::end(global_signals)) {
    for (const auto& [callback_ptr, conn_id] : it->second) {
      SIGMOD_LOG("about to delete callback: " << conn_id);
      auto* callback =
          reinterpret_cast<std::function<void(Args...)>*>(callback_ptr);

      if (callback) {
        delete callback;
      }
    }
    global_signals.erase(it);
  } else {
    SIGMOD_LOG("no callback to delete");
  }

  SIGMOD_LOG("intptr_t: " + std::to_string(intptr_t(this)));
}

template <typename... Args>
inline void signal<Args...>::emit(Args... args) {
  SIGMOD_LOG("emit");
  SIGMOD_LOG("intptr_t: " + std::to_string(intptr_t(this)));

  intptr_t addrs = intptr_t(this);

  auto it = global_signals.find(addrs);

  if (it == std::end(global_signals)) {
    SIGMOD_LOG("could not find signal in global map");
    return;
  }

  for (const auto& [callback_ptr, conn_id] : it->second) {
    auto* callback =
        reinterpret_cast<std::function<void(Args...)>*>(callback_ptr);

    if (callback) {
      SIGMOD_LOG("about to call callback: " << conn_id);
      (*callback)(std::forward<Args>(args)...);
    }
  }
}

template <typename... Args>
template <typename F>
inline ConnId signal<Args...>::connect(F&& callback,
                                       connection_flags::FlagType flags) {
  SIGMOD_LOG("connect");
  SIGMOD_LOG("intptr_t: " + std::to_string(intptr_t(this)));

  intptr_t addrs = intptr_t(this);

  ConnId id = get_unique_id();
  SIGMOD_LOG("conn_id: " + std::to_string(id));

  std::function<void(Args...)>* f = nullptr;

  if (flags & connection_flags::ConnectionFireOnce) {
    f = new std::function<void(Args...)>(
        [this, callback = callback, id](Args... args) -> void {
          callback(std::forward<Args>(args)...);
          disconnect(id);
        });
  } else {
    f = new std::function<void(Args...)>(callback);
  }

  if (auto it = global_signals.find(addrs); it != std::end(global_signals)) {
    it->second.emplace_back(f, id);
  } else {
    global_signals.insert({addrs, {{f, id}}});
  }

  return id;
}

template <typename... Args>
template <class Object, typename Member>
  requires std::same_as<Member, void (Object::*)(Args...)>
inline ConnId signal<Args...>::connect(Object& object, Member callback,
                                       connection_flags::FlagType flags) {
  SIGMOD_LOG("connect object");
  SIGMOD_LOG("intptr_t: " + std::to_string(intptr_t(this)));

  return connect(
      [&object, callback](Args&&... args) {
        (object.*callback)(std::forward<Args>(args)...);
      },
      flags);
}

template <typename... Args>
inline void signal<Args...>::disconnect(ConnId id) {
  SIGMOD_LOG("disconnect");
  SIGMOD_LOG("intptr_t: " + std::to_string(intptr_t(this)));

  intptr_t addrs = intptr_t(this);

  auto signal_it = global_signals.find(addrs);

  if (signal_it == std::end(global_signals)) {
    SIGMOD_LOG("could not find signal in global map");
    return;
  }

  auto end = signal_it->second.end();
  auto erase_it = end;

  for (auto it = signal_it->second.begin(); it != end; it++) {
    const auto& [callback_ptr, conn_id] = *it;

    if (conn_id == id) {
      erase_it = it;
      auto* callback =
          reinterpret_cast<std::function<void(Args...)>*>(callback_ptr);

      if (callback) {
        SIGMOD_LOG("about to disconnect(delete) callback: " << conn_id);
        delete callback;
      }
    }
  }

  if (erase_it != end) {
    signal_it->second.erase(erase_it);
  }
}

}  // namespace sigmod

#endif

#endif  // SIGMOD_HEADER_

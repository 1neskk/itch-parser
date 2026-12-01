#ifndef MESSAGE_STORE_H
#define MESSAGE_STORE_H
#include <tuple>
#include <vector>

#include "itch_protocol.h"

template <typename... Ts>
class MessageStore {
 public:
  template <typename T>
  [[nodiscard]] std::vector<T>& get() noexcept {
    return std::get<std::vector<T>>(storage_);
  }

  template <typename T>
  [[nodiscard]] const std::vector<T>& get() const noexcept {
    return std::get<std::vector<T>>(storage_);
  }

 private:
  std::tuple<std::vector<Ts>...> storage_;
};

#endif  // MESSAGE_STORE_H

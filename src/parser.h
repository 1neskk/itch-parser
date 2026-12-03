#ifndef PARSER_H
#define PARSER_H

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "decoder.h"
#include "itch_protocol.h"
#include "status.h"

using itch_status::Status;

template <typename Handler, typename Message>
concept HandlesMessage = requires(Handler& handler, const Message& message) {
  handler.OnMessage(message);
};

class Parser {
 public:
  template <typename Handler>
  Status ParseFile(const std::string& filename, Handler& handler);

  template <typename Handler>
  Status Parse(std::span<const std::uint8_t> data,
                            Handler& handler);

 private:
  static Status ReadFile(const std::string& filename,
                                      std::vector<std::uint8_t>& buffer);

  template <typename Message, typename Handler>
  static Status Dispatch(std::span<const std::uint8_t> bytes,
                                      Handler& handler);
};

template <typename Handler>
Status Parser::ParseFile(const std::string& filename,
                                      Handler& handler) {
  std::vector<std::uint8_t> buffer;
  const Status status = ReadFile(filename, buffer);
  if (is_error(status)) {
    return status;
  }
  return Parse(buffer, handler);
}

template <typename Handler>
Status Parser::Parse(std::span<const std::uint8_t> data,
                                  Handler& handler) {
  using itch_protocol::MessageType;

  // NASDAQ binary files frame each message as a 2-byte big-endian length
  constexpr std::size_t kLengthPrefixSize = 2;

  const std::size_t size = data.size();
  std::size_t pos = 0;
  Status result = Status::Success;

  while (pos < size) {
    if (size - pos < kLengthPrefixSize) {
      std::cerr << "Truncated length prefix at position " << pos << "\n";
      return Status::TruncatedLengthPrefix;
    }

    const std::size_t length = (static_cast<std::size_t>(data[pos]) << 8) |
                               static_cast<std::size_t>(data[pos + 1]);

    const std::size_t start = pos + kLengthPrefixSize;

    if (length == 0 || length > size - start) {
      std::cerr << "Invalid message length " << length << " at position " << pos
                << "\n";
      return Status::InvalidMessageLength;
    }

    const auto type = static_cast<MessageType>(data[start]);

    const std::size_t expected_length = itch_protocol::message_size(type);
    if (expected_length != 0 && expected_length != length) {
      std::cerr << "Message '" << data[start] << "' at position " << start
                << " has length " << length << ", expected " << expected_length
                << "\n";
      return Status::MessageLengthMismatch;
    }

    const auto message = data.subspan(start, length);
    Status status = Status::Success;

    switch (type) {
      case MessageType::SystemEvent:
        status = Dispatch<itch_protocol::SystemEventMessage>(message, handler);
        break;
      case MessageType::StockDirectory:
        status =
            Dispatch<itch_protocol::StockDirectoryMessage>(message, handler);
        break;
      default:
        break;  // not decoded yet
    }

    if (is_error(status)) {
      std::cerr << "Failed to decode message '" << data[start]
                << "' at position " << start << ": " << to_string(status)
                << "\n";
      return status;
    }
    if (is_warning(status) && result == Status::Success) {
      result = status;
    }

    pos = start + length;
  }

  return result;
}

template <typename Message, typename Handler>
Status Parser::Dispatch(std::span<const std::uint8_t> bytes,
                                     Handler& handler) {
  if constexpr (HandlesMessage<Handler, Message>) {
    Message message{};
    const Status status = itch_protocol::Decode(bytes, message);
    if (!is_error(status)) {
      handler.OnMessage(std::as_const(message));
    }
    return status;
  } else {
    // No handler wants this message type, so don't spend time decoding it.
    return Status::Success;
  }
}

#endif  // PARSER_H

#include "parser.h"

#include <algorithm>
#include <system_error>

using itch_protocol::MessageType;
using itch_status::Status;

Status Parser::Parse(const std::string& filename) {
  std::ifstream file(filename, std::ios::binary);
  if (!file.is_open()) {
    std::cerr << "Error: Could not open file!\n";
    return Status::FileOpenFailed;
  }

  std::cout << "File with filename " << filename << " found!\n";

  // std::error_code does not throw exception
  std::error_code ec;
  const auto file_size = std::filesystem::file_size(filename, ec);
  if (ec) {
    std::cerr << "Failed to get size of " << filename << ": " << ec.message()
              << "\n";
    return Status::FileSizeFailed;
  }

  const auto size = static_cast<std::size_t>(file_size);
  std::vector<uint8_t> buffer(size);
  if (!file.read(reinterpret_cast<char*>(buffer.data()),
                 static_cast<std::streamsize>(size))) {
    std::cerr << "Failed to read file " << filename << " \n";
    return Status::FileReadFailed;
  }

  // NASDAQ binary files frame each message as a 2-byte big-endian length
  constexpr std::size_t kLengthPrefixSize = 2;

  std::vector<uint8_t> message_buffer;
  std::size_t pos = 0;

  Status result = Status::Success;

  while (pos < size) {
    if (size - pos < kLengthPrefixSize) {
      std::cerr << "Truncated length prefix at position " << pos << "\n";
      return Status::TruncatedLengthPrefix;
    }

    const std::size_t length = (static_cast<std::size_t>(buffer[pos])) << 8 |
                               static_cast<std::size_t>(buffer[pos + 1]);

    const std::size_t start = pos + kLengthPrefixSize;

    if (length == 0 || length > size - start) {
      std::cerr << "Invalid message length " << length << " at position " << pos
                << "\n";
      return Status::InvalidMessageLength;
    }

    const auto type = static_cast<MessageType>(buffer[start]);

    const std::size_t expected_length = itch_protocol::message_size(type);
    if (expected_length != 0 && expected_length != length) {
      std::cerr << "Message '" << buffer[start] << "' at position " << start
                << " has length " << length << ", expected " << expected_length
                << "\n";
      return Status::MessageLengthMismatch;
    }

    const auto first = buffer.begin() + static_cast<std::ptrdiff_t>(start);
    message_buffer.assign(first, first + static_cast<std::ptrdiff_t>(length));

    switch (type) {
      case MessageType::SystemEvent: {
        std::cout << "Found System Event Message at position " << start
                  << " with size " << length << "\n";

        puts_message(message_buffer);
        const Status status = ParseSystemEvent(message_buffer);
        if (is_error(status)) {
          return status;
        }
        if (is_warning(status) && result == Status::Success) {
          result = status;
        }
        break;
      }
      case MessageType::StockDirectory: {
        std::cout << "Found Stock Directory Message at position " << start
                  << " with size " << length << "\n";
        puts_message(message_buffer);
        const Status status = ParseStockDirectory(message_buffer);
        if (is_error(status)) {
          return status;
        }
        if (is_warning(status) && result == Status::Success) {
          result = status;
        }
        break;
      }
      default:
        break;
    }

    pos = start + length;
  }

  return result;
}

Status Parser::ParseSystemEvent(const std::vector<uint8_t>& kMessage) {
  if (kMessage.size() <
      static_cast<std::size_t>(itch_protocol::MessageSize::SystemEvent)) {
    std::cerr << "Message is too small to parse System Event message\n";
    return Status::MessageTooShort;
  }

  if (kMessage.size() >
      static_cast<std::size_t>(itch_protocol::MessageSize::SystemEvent)) {
    std::cerr << "Message is too large to parse System Event message\n";
    return Status::MessageTooLong;
  }

  // TODO: Stock locate and tracking number (maybe).

  uint8_t event_code = kMessage[11];
  Timestamp timestamp{};
  std::copy(kMessage.begin() + 5, kMessage.begin() + 11,
            timestamp.bytes.begin());

  std::cout << "System Event Message:\n";
  std::cout << "Timestamp: " << timestamp.to_ns() << " ns\n";
  std::cout << std::format("Timestamp Duration: {:%T}\n", timestamp.duration());
  std::cout << "Event Code: ";

  switch (event_code) {
    case 'O':
      std::cout << "Start of Messages\n";
      break;
    case 'S':
      std::cout << "Start of System Hours\n";
      break;
    case 'Q':
      std::cout << "Start of Market Hours\n";
      break;
    case 'M':
      std::cout << "End of Market Hours\n";
      break;
    case 'E':
      std::cout << "End of System Hours\n";
      break;
    case 'C':
      std::cout << "End of Messages\n";
      break;
    default:
      std::cout << "Unknown Event Code\n";
      return Status::UnknownEventCode;
  }

  system_event_messages_.emplace_back(static_cast<MessageType>(kMessage[0]), 0,
                                      0, timestamp, event_code);

  return Status::Success;
}

// TODO: Stub, `message` is unused until the body is implemented.
Status Parser::ParseStockDirectory(
    [[maybe_unused]] const std::vector<uint8_t>& kMessage) {
  return Status::Success;
}

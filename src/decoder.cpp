#include "decoder.h"

#include <algorithm>
#include <array>
#include <cstring>

namespace itch_protocol {

using itch_status::Status;

namespace {

// Big-endian load functions for 2-byte and 4-byte integers.
[[nodiscard]] constexpr std::uint16_t LoadBE16(const std::uint8_t* p) noexcept {
  return static_cast<std::uint16_t>((p[0] << 8) | p[1]);
}

[[nodiscard]] constexpr std::uint32_t LoadBE32(const std::uint8_t* p) noexcept {
  return (static_cast<std::uint32_t>(p[0]) << 24) |
         (static_cast<std::uint32_t>(p[1]) << 16) |
         (static_cast<std::uint32_t>(p[2]) << 8) |
         static_cast<std::uint32_t>(p[3]);
}

template <std::size_t N>
[[nodiscard]] std::array<char, N> LoadAlpha(const std::uint8_t* p) noexcept {
  std::array<char, N> out{};
  std::memcpy(out.data(), p, N);
  return out;
}

[[nodiscard]] Status CheckFrame(std::span<const std::uint8_t> bytes,
                                MessageType type, MessageSize size) noexcept {
  const auto expected = static_cast<std::size_t>(size);
  if (bytes.size() < expected) {
    return Status::MessageTooShort;
  }
  if (bytes.size() > expected) {
    return Status::MessageTooLong;
  }
  if (static_cast<MessageType>(bytes[0]) != type) {
    return Status::MessageInvalid;
  }
  return Status::Success;
}

// Every ITCH 5.0 message starts with the same 11 bytes:
//   0 Message Type (1)  1 Stock Locate (2)  3 Tracking Number (2)
//   5 Timestamp (6, nanoseconds since midnight)
template <typename Message>
void DecodeHeader(const std::uint8_t* p, Message& out) noexcept {
  out.type = static_cast<MessageType>(p[0]);
  out.stock_locate = LoadBE16(p + 1);
  out.tracking_number = LoadBE16(p + 3);
  std::copy_n(p + 5, out.timestamp.bytes.size(), out.timestamp.bytes.begin());
}

}  // namespace

Status Decode(std::span<const std::uint8_t> bytes,
              SystemEventMessage& out) noexcept {
  const Status frame =
      CheckFrame(bytes, MessageType::SystemEvent, MessageSize::SystemEvent);
  if (frame != Status::Success) {
    return frame;
  }

  const std::uint8_t* p = bytes.data();
  DecodeHeader(p, out);
  out.event_code = p[11];

  switch (out.event_code) {
    case 'O':  // Start of Messages
    case 'S':  // Start of System Hours
    case 'Q':  // Start of Market Hours
    case 'M':  // End of Market Hours
    case 'E':  // End of System Hours
    case 'C':  // End of Messages
      return Status::Success;
    default:
      return Status::UnknownEventCode;
  }
}

// The single-character fields are kept as the raw codes from the spec;
// They are not validated here, since Nasdaq adds codes over time
// and a new one should not stop the parser.
Status Decode(std::span<const std::uint8_t> bytes,
              StockDirectoryMessage& out) noexcept {
  const Status frame = CheckFrame(bytes, MessageType::StockDirectory,
                                  MessageSize::StockDirectory);
  if (frame != Status::Success) {
    return frame;
  }

  const std::uint8_t* p = bytes.data();
  DecodeHeader(p, out);
  out.stock = LoadAlpha<8>(p + 11);
  out.market_category = p[19];
  out.financial_status = p[20];
  out.round_lot_size = LoadBE32(p + 21);
  out.round_lots_only = p[25];
  out.issue_class = p[26];
  out.issue_subtype = LoadAlpha<2>(p + 27);
  out.authenticity = p[29];
  out.short_threshold = p[30];
  out.ipo_flag = p[31];
  out.luld_price = p[32];
  out.etp_flag = p[33];
  out.etp_leverage = LoadBE32(p + 34);
  out.inverse_indicator = p[38];

  return Status::Success;
}

}  // namespace itch_protocol

#ifndef ITCH_PROTOCOL_H
#define ITCH_PROTOCOL_H

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>

// Define 6-byte timestamp type
struct Timestamp {
  std::array<std::uint8_t, 6> bytes;

  [[nodiscard]] constexpr uint64_t to_ns() const noexcept {
    return (static_cast<uint64_t>(bytes[0]) << 40) |
           (static_cast<uint64_t>(bytes[1]) << 32) |
           (static_cast<uint64_t>(bytes[2]) << 24) |
           (static_cast<uint64_t>(bytes[3]) << 16) |
           (static_cast<uint64_t>(bytes[4]) << 8) |
           static_cast<uint64_t>(bytes[5]);
  }

  [[nodiscard]] constexpr std::chrono::nanoseconds duration() const noexcept {
    return std::chrono::nanoseconds{to_ns()};
  }

  // Pack uint64_t into 6 big-endian bytes
  static constexpr Timestamp from_ns(uint64_t ns) noexcept {
    return Timestamp{{static_cast<uint8_t>((ns >> 40) & 0xFF),
                      static_cast<uint8_t>((ns >> 32) & 0xFF),
                      static_cast<uint8_t>((ns >> 24) & 0xFF),
                      static_cast<uint8_t>((ns >> 16) & 0xFF),
                      static_cast<uint8_t>((ns >> 8) & 0xFF),
                      static_cast<uint8_t>(ns & 0xFF)}};
  }

  auto operator<=>(const Timestamp&) const = default;
};

static_assert(sizeof(Timestamp) == 6);
static_assert(alignof(Timestamp) == 1);

namespace itch_protocol {

enum class MessageType : uint8_t {
  SystemEvent = 'S',
  StockDirectory = 'R',
  StockTradingAction = 'H',
  RegSHORestriction = 'Y',
  MarketParticipantPosition = 'L',
  MWCBDeclineLevel = 'V',
  MWCBStatus = 'W',
  IPOQuotingPeriodUpdate = 'K',
  LULDAuctionCollar = 'J',
  OperationalHalt = 'h',
  AddOrder = 'A',
  AddOrderMPID = 'F',
  OrderExecuted = 'E',
  OrderExecutedWithPrice = 'C',
  OrderCancel = 'X',
  OrderDelete = 'D',
  OrderReplace = 'U',
  Trade = 'P',
  CrossTrade = 'Q',
  BrokenTrade = 'B',
  NOII = 'I',
  RPII = 'N',
  DirectListingCapitalRaise = 'O'
};

typedef struct __attribute__((packed)) {
  MessageType type;
  uint16_t stock_locate;
  uint16_t tracking_number;
  Timestamp timestamp;
  uint8_t event_code;
} SystemEventMessage;

typedef struct __attribute__((packed)) {
  MessageType type;
  uint16_t stock_locate;
  uint16_t tracking_number;
  Timestamp timestamp;
  uint64_t stock;
  uint8_t market_category;
  uint8_t financial_status;
  uint32_t round_lot_size;
  uint8_t round_lots_only;
  uint8_t issue_class;
  uint16_t issue_subtype;
  uint8_t authenticity;
  uint8_t short_threshold;
  uint8_t ipo_flag;
  uint8_t luld_price;  // Limit Up / Limit Down price tier
  uint8_t etp_flag;    // Exchanged Traded Product
  uint32_t etp_leverage;
  uint8_t inverse_indicator;
} StockDirectoryMessage;

enum class MessageSize : std::size_t {
  SystemEvent = 12,
  StockDirectory = 39,
  StockTradingAction = 25,
  RegSHORestriction = 20,
  MarketParticipantPosition = 26,
  MWCBDeclineLevel = 35,
  MWCBStatus = 12,
  IPOQuotingPeriodUpdate = 28,
  LULDAuctionCollar = 35,
  OperationalHalt = 21,
  AddOrder = 36,
  AddOrderMPID = 40,
  OrderExecuted = 31,
  OrderExecutedWithPrice = 36,
  OrderCancel = 23,
  OrderDelete = 19,
  OrderReplace = 35,
  Trade = 44,
  CrossTrade = 40,
  BrokenTrade = 19,
  NOII = 50,
  RPII = 20,
  DirectListingCapitalRaise = 48
};

constexpr std::size_t message_size(MessageType type) noexcept {
  switch (type) {
    case MessageType::SystemEvent:
      return static_cast<std::size_t>(MessageSize::SystemEvent);
    case MessageType::StockDirectory:
      return static_cast<std::size_t>(MessageSize::StockDirectory);
    case MessageType::StockTradingAction:
      return static_cast<std::size_t>(MessageSize::StockTradingAction);
    case MessageType::RegSHORestriction:
      return static_cast<std::size_t>(MessageSize::RegSHORestriction);
    case MessageType::MarketParticipantPosition:
      return static_cast<std::size_t>(MessageSize::MarketParticipantPosition);
    case MessageType::MWCBDeclineLevel:
      return static_cast<std::size_t>(MessageSize::MWCBDeclineLevel);
    case MessageType::MWCBStatus:
      return static_cast<std::size_t>(MessageSize::MWCBStatus);
    case MessageType::IPOQuotingPeriodUpdate:
      return static_cast<std::size_t>(MessageSize::IPOQuotingPeriodUpdate);
    case MessageType::LULDAuctionCollar:
      return static_cast<std::size_t>(MessageSize::LULDAuctionCollar);
    case MessageType::OperationalHalt:
      return static_cast<std::size_t>(MessageSize::OperationalHalt);
    case MessageType::AddOrder:
      return static_cast<std::size_t>(MessageSize::AddOrder);
    case MessageType::AddOrderMPID:
      return static_cast<std::size_t>(MessageSize::AddOrderMPID);
    case MessageType::OrderExecuted:
      return static_cast<std::size_t>(MessageSize::OrderExecuted);
    case MessageType::OrderExecutedWithPrice:
      return static_cast<std::size_t>(MessageSize::OrderExecutedWithPrice);
    case MessageType::OrderCancel:
      return static_cast<std::size_t>(MessageSize::OrderCancel);
    case MessageType::OrderDelete:
      return static_cast<std::size_t>(MessageSize::OrderDelete);
    case MessageType::OrderReplace:
      return static_cast<std::size_t>(MessageSize::OrderReplace);
    case MessageType::Trade:
      return static_cast<std::size_t>(MessageSize::Trade);
    case MessageType::CrossTrade:
      return static_cast<std::size_t>(MessageSize::CrossTrade);
    case MessageType::BrokenTrade:
      return static_cast<std::size_t>(MessageSize::BrokenTrade);
    case MessageType::NOII:
      return static_cast<std::size_t>(MessageSize::NOII);
    case MessageType::RPII:
      return static_cast<std::size_t>(MessageSize::RPII);
    case MessageType::DirectListingCapitalRaise:
      return static_cast<std::size_t>(MessageSize::DirectListingCapitalRaise);
    default:
      return 0;
  }
}

}  // namespace itch_protocol

static_assert(sizeof(itch_protocol::SystemEventMessage) == 12);
static_assert(sizeof(itch_protocol::StockDirectoryMessage) == 39);

#endif  // ITCH_PROTOCOL_H

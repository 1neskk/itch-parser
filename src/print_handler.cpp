#include "print_handler.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <string_view>

using itch_protocol::StockDirectoryMessage;
using itch_protocol::SystemEventMessage;

namespace {

std::string_view EventCodeName(std::uint8_t code) {
  switch (code) {
    case 'O':
      return "Start of Messages";
    case 'S':
      return "Start of System Hours";
    case 'Q':
      return "Start of Market Hours";
    case 'M':
      return "End of Market Hours";
    case 'E':
      return "End of System Hours";
    case 'C':
      return "End of Messages";
    default:
      return "Unknown Event Code";
  }
}

std::string_view MarketCategoryName(std::uint8_t code) {
  switch (code) {
    case 'Q':
      return "Nasdaq Global Select";
    case 'G':
      return "Nasdaq Global Market";
    case 'S':
      return "Nasdaq Capital Market";
    case 'N':
      return "NYSE";
    case 'A':
      return "NYSE American";
    case 'P':
      return "NYSE Arca";
    case 'Z':
      return "BATS";
    case 'V':
      return "Investors' Exchange";
    case ' ':
      return "Not available";
    default:
      return "Unknown Market Category";
  }
}

// Alpha fields are left-justified and padded with spaces. An all-space field
// prints as "-" so the column never disappears.
template <std::size_t N>
std::string_view Alpha(const std::array<char, N>& field) {
  const std::string_view view(field.data(), N);
  const auto last = view.find_last_not_of(' ');
  return last == std::string_view::npos ? "-" : view.substr(0, last + 1);
}

// A single space means "not available" in the spec; print it as '-'.
char Code(std::uint8_t code) {
  return code == ' ' ? '-' : static_cast<char>(code);
}

}  // namespace

void PrintHandler::OnMessage(const SystemEventMessage& message) {
  out_ << std::format("{:%T} S locate={} tracking={} event={} ({})\n",
                      message.timestamp.duration(), message.stock_locate,
                      message.tracking_number, Code(message.event_code),
                      EventCodeName(message.event_code));
}

void PrintHandler::OnMessage(const StockDirectoryMessage& message) {
  out_ << std::format(
      "{:%T} R locate={} tracking={} stock={} market={} ({}) financial={} "
      "round_lot={} round_lots_only={} class={} subtype={} authenticity={} "
      "short_threshold={} ipo={} luld_tier={} etp={} etp_leverage={} "
      "inverse={}\n",
      message.timestamp.duration(), message.stock_locate,
      message.tracking_number, Alpha(message.stock),
      Code(message.market_category),
      MarketCategoryName(message.market_category),
      Code(message.financial_status), message.round_lot_size,
      Code(message.round_lots_only), Code(message.issue_class),
      Alpha(message.issue_subtype), Code(message.authenticity),
      Code(message.short_threshold), Code(message.ipo_flag),
      Code(message.luld_price), Code(message.etp_flag), message.etp_leverage,
      Code(message.inverse_indicator));
}

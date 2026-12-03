#ifndef DECODER_H
#define DECODER_H

#include <cstdint>
#include <span>

#include "itch_protocol.h"
#include "status.h"

namespace itch_protocol {

itch_status::Status Decode(std::span<const std::uint8_t> bytes,
                           SystemEventMessage& out) noexcept;

itch_status::Status Decode(std::span<const std::uint8_t> bytes,
                           StockDirectoryMessage& out) noexcept;

}  // namespace itch_protocol

#endif  // DECODER_H

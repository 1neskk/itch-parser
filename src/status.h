#ifndef STATUS_H
#define STATUS_H

#include <cstdint>
#include <string_view>

namespace itch_status {

// Status codes are 32-bit values laid out like NTSTATUS:
//
//    31 30 | 29 28 | 27 ......... 16 | 15 ......... 0
//   Severity| zero  |    Facility     |     Code
//
// Success is 0, every warning reads as 0x8XXXXXXX and every error as
// 0xCXXXXXXX, so a raw value in a log tells you its severity and facility at a
// glance.

enum class Severity : std::uint32_t {
  Success = 0,
  Informational = 1,
  Warning = 2,
  Error = 3,
};

enum class Facility : std::uint32_t {
  General = 0,
  Io = 1,       // opening and reading the input file
  Framing = 2,  // splitting the stream into length-prefixed messages
  Message = 3,  // decoding the body of one message
};

constexpr std::uint32_t make_status(Severity severity, Facility facility,
                                    std::uint16_t code) noexcept {
  return (static_cast<std::uint32_t>(severity) << 30) |
         (static_cast<std::uint32_t>(facility) << 16) |
         static_cast<std::uint32_t>(code);
}

// [[nodiscard]] on the type makes ignoring any function's returned Status a
// warning.
enum class [[nodiscard]] Status : std::uint32_t {
  Success = make_status(Severity::Success, Facility::General, 0x0000),

  UnknownEventCode = make_status(Severity::Warning, Facility::Message, 0x0001),

  FileOpenFailed = make_status(Severity::Error, Facility::Io, 0x0001),
  FileSizeFailed = make_status(Severity::Error, Facility::Io, 0x0002),
  FileReadFailed = make_status(Severity::Error, Facility::Io, 0x0003),

  TruncatedLengthPrefix =
      make_status(Severity::Error, Facility::Framing, 0x0001),
  InvalidMessageLength =
      make_status(Severity::Error, Facility::Framing, 0x0002),
  MessageLengthMismatch =
      make_status(Severity::Error, Facility::Framing, 0x0003),

  MessageTooShort = make_status(Severity::Error, Facility::Message, 0x0002),
  MessageTooLong = make_status(Severity::Error, Facility::Message, 0x0003),
  MessageInvalid = make_status(Severity::Error, Facility::Message, 0x0004),
};

constexpr std::uint32_t to_raw(Status status) noexcept {
  return static_cast<std::uint32_t>(status);
}

constexpr Severity severity(Status status) noexcept {
  return static_cast<Severity>(to_raw(status) >> 30);
}

constexpr Facility facility(Status status) noexcept {
  return static_cast<Facility>((to_raw(status) >> 16) & 0x0FFFu);
}

constexpr std::uint16_t code(Status status) noexcept {
  return static_cast<std::uint16_t>(to_raw(status) & 0xFFFFu);
}

// NT_SUCCESS: success or informational.
constexpr bool succeeded(Status status) noexcept {
  return severity(status) <= Severity::Informational;
}

// NT_WARNING: the operation completed, but something deserves attention.
constexpr bool is_warning(Status status) noexcept {
  return severity(status) == Severity::Warning;
}

// NT_ERROR / EFI_ERROR: the operation failed.
constexpr bool is_error(Status status) noexcept {
  return severity(status) == Severity::Error;
}

constexpr std::string_view to_string(Status status) noexcept {
  // No default: -Wswitch flags any new code that is missing a name here.
  switch (status) {
    case Status::Success:
      return "Success";
    case Status::UnknownEventCode:
      return "UnknownEventCode";
    case Status::FileOpenFailed:
      return "FileOpenFailed";
    case Status::FileSizeFailed:
      return "FileSizeFailed";
    case Status::FileReadFailed:
      return "FileReadFailed";
    case Status::TruncatedLengthPrefix:
      return "TruncatedLengthPrefix";
    case Status::InvalidMessageLength:
      return "InvalidMessageLength";
    case Status::MessageLengthMismatch:
      return "MessageLengthMismatch";
    case Status::MessageTooShort:
      return "MessageTooShort";
    case Status::MessageTooLong:
      return "MessageTooLong";
    case Status::MessageInvalid:
      return "MessageInvalid";
  }
  return "UnknownStatus";
}

static_assert(to_raw(Status::Success) == 0x00000000u);
static_assert(to_raw(Status::UnknownEventCode) == 0x80030001u);
static_assert(to_raw(Status::FileOpenFailed) == 0xC0010001u);
static_assert(succeeded(Status::Success) && !is_warning(Status::Success) &&
              !is_error(Status::Success));
static_assert(!succeeded(Status::UnknownEventCode) &&
              is_warning(Status::UnknownEventCode));
static_assert(!succeeded(Status::InvalidMessageLength) &&
              is_error(Status::InvalidMessageLength));
static_assert(facility(Status::MessageLengthMismatch) == Facility::Framing);
static_assert(code(Status::MessageLengthMismatch) == 0x0003);

}  // namespace itch_status

#endif  // STATUS_H

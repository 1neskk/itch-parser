#ifndef PARSER_H
#define PARSER_H

#include <filesystem>
#include <format>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "itch_protocol.h"
#include "message_store.h"
#include "status.h"

using ParsedMessages = MessageStore<itch_protocol::SystemEventMessage,
                                    itch_protocol::StockDirectoryMessage>;

class Parser {
 public:
  Parser() = default;
  itch_status::Status Parse(const std::string& filename);

  itch_status::Status ParseSystemEvent(const std::vector<uint8_t>& kMessage);
  itch_status::Status ParseStockDirectory(const std::vector<uint8_t>& kMessage);

 private:
  inline void puts_message(const std::vector<uint8_t>& kMessage) {
    for (const auto& byte : kMessage) {
      std::cout << std::format("{:02X} ", byte);
    }
    std::cout << "\n";
  }

 private:
  ParsedMessages messages_;
};

#endif  // PARSER_H

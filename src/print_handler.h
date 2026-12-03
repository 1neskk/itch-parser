#ifndef PRINT_HANDLER_H
#define PRINT_HANDLER_H

#include <iostream>
#include <ostream>

#include "itch_protocol.h"

// Handler that prints each message it receives as one line.
class PrintHandler {
 public:
  explicit PrintHandler(std::ostream& out = std::cout) : out_(out) {}

  void OnMessage(const itch_protocol::SystemEventMessage& message);
  void OnMessage(const itch_protocol::StockDirectoryMessage& message);

 private:
  std::ostream& out_;
};

#endif  // PRINT_HANDLER_H

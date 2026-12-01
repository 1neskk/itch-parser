#include <cstdlib>

#include "parser.h"

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cout << "Usage: " << argv[0] << " <filename>\n";
    return 1;
  }

  auto filename = static_cast<std::string>(argv[1]);

  Parser parser;
  const auto status = parser.Parse(filename);

  if (!itch_status::succeeded(status)) {
    std::cerr << std::format(
        "Parse {}: {} (0x{:08X})\n",
        itch_status::is_error(status) ? "failed" : "finished with a warning",
        itch_status::to_string(status), itch_status::to_raw(status));
  }

  // Exit codes are truncated to 8 bits on POSIX, so the full status goes to
  // stderr above.
  return itch_status::is_error(status) ? EXIT_FAILURE : EXIT_SUCCESS;
}

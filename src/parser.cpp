#include "parser.h"

#include <filesystem>
#include <fstream>
#include <system_error>

Status Parser::ReadFile(const std::string& filename,
                        std::vector<std::uint8_t>& buffer) {
  std::ifstream file(filename, std::ios::binary);
  if (!file.is_open()) {
    std::cerr << "Error: Could not open file!\n";
    return Status::FileOpenFailed;
  }
#ifndef NDEBUG
  std::cout << "File with filename " << filename << " found!\n";
#endif

  // std::error_code does not throw an exception
  std::error_code ec;
  const auto file_size = std::filesystem::file_size(filename, ec);
  if (ec) {
    std::cerr << "Failed to get size of " << filename << ": " << ec.message()
              << "\n";
    return Status::FileSizeFailed;
  }

  const auto size = static_cast<std::size_t>(file_size);
  buffer.resize(size);
  if (!file.read(reinterpret_cast<char*>(buffer.data()),
                 static_cast<std::streamsize>(size))) {
    std::cerr << "Failed to read file " << filename << " \n";
    return Status::FileReadFailed;
  }

  return Status::Success;
}

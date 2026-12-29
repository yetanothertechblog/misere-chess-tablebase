#include "storage.hpp"

#include "index.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <fstream>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

namespace tb {
namespace {

static_assert(std::endian::native == std::endian::little);

// Increase this whenever the index, the entry layout or the solver's results
// change. Files with another version are ignored and solved again.
constexpr std::uint32_t kVersion = 1;

struct Header {
  std::array<char, 4> magic{'M', 'C', 'T', 'B'};
  std::uint32_t version = kVersion;
  std::array<char, 16> name{};
  std::uint64_t rules = 0;
  std::uint64_t entry_count = 0;
  std::uint64_t checksum = 0;

  bool operator==(const Header &) const = default;
};
static_assert(sizeof(Header) == 48); // no padding

// 3 bits for the value and 13 for the distance.
constexpr int kDistanceBits = 13;
constexpr std::uint16_t kMaxDistance = (1 << kDistanceBits) - 1;

std::uint16_t pack(const Result &result) {
  if (result.distance > kMaxDistance)
    throw std::runtime_error("distance is too long to store");
  return static_cast<std::uint16_t>(
      static_cast<int>(result.value) << kDistanceBits | result.distance);
}

Result unpack(std::uint16_t entry) {
  return {static_cast<Value>(entry >> kDistanceBits),
          static_cast<std::uint16_t>(entry & kMaxDistance)};
}

// FNV-1a, one entry at a time. It catches damage, not deliberate changes.
std::uint64_t checksum(std::span<const std::uint16_t> entries) {
  std::uint64_t hash = 14695981039346656037ULL;
  for (const auto entry : entries)
    hash = (hash ^ entry) * 1099511628211ULL;
  return hash;
}

Header make_header(const Material &material, Rules rules,
                   std::span<const std::uint16_t> entries) {
  Header header;
  std::ranges::copy(material_name(material), header.name.begin());
  header.rules = static_cast<std::uint64_t>(rules);
  header.entry_count = entries.size();
  header.checksum = checksum(entries);
  return header;
}

std::filesystem::path table_path(const std::filesystem::path &directory,
                                 const Material &material, Rules rules) {
  return directory / (rules == Rules::Misere ? "misere" : "normal") /
         (material_name(material) + ".tb");
}

} // namespace

void save_table(const std::filesystem::path &directory,
                const Material &material, Rules rules, const Table &table) {
  std::vector<std::uint16_t> entries(table.size());
  std::ranges::transform(table, entries.begin(), pack);
  const auto header = make_header(material, rules, entries);

  const auto path = table_path(directory, material, rules);
  std::filesystem::create_directories(path.parent_path());
  // Write under another name first, so an interrupted run never leaves a
  // half-written table behind.
  auto temporary = path;
  temporary += ".tmp";
  std::ofstream file(temporary, std::ios::binary);
  file.write(reinterpret_cast<const char *>(&header), sizeof(header));
  file.write(reinterpret_cast<const char *>(entries.data()),
             static_cast<std::streamsize>(std::span(entries).size_bytes()));
  file.close();
  if (!file)
    throw std::runtime_error("could not write " + temporary.string());
  std::filesystem::rename(temporary, path);
}

std::optional<Table> load_table(const std::filesystem::path &directory,
                                const Material &material, Rules rules) {
  std::ifstream file(table_path(directory, material, rules), std::ios::binary);
  Header header;
  std::vector<std::uint16_t> entries(table_size(material));
  file.read(reinterpret_cast<char *>(&header), sizeof(header));
  file.read(reinterpret_cast<char *>(entries.data()),
            static_cast<std::streamsize>(std::span(entries).size_bytes()));
  if (!file || header != make_header(material, rules, entries))
    return std::nullopt;

  Table table(entries.size());
  std::ranges::transform(entries, table.begin(), unpack);
  return table;
}

} // namespace tb

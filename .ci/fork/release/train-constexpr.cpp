// PGO training: loops in a constant expression, with and without std::simd.
#include <array>
#include <cstddef>
#include <simd>
#include <span>
#include <string>
#include <vector>

using Bytes = std::simd::vec<char, 64>;
constexpr std::size_t blocks = 2000;

constexpr auto text = [] {
  std::array<char, blocks * 64> result{};
  for (std::size_t i = 0; i != result.size(); ++i)
    result[i] = i % 9 ? static_cast<char>('a' + i % 26) : ',';
  return result;
}();

consteval std::size_t count_plain() {
  std::size_t count = 0;
  for (char c : text)
    count += c == ',';
  return count;
}

consteval std::size_t count_simd() {
  std::span<char const> const data{text};
  std::size_t count = 0;
  for (std::size_t i = 0; i != blocks; ++i)
    count +=
        std::simd::reduce_count(std::simd::unchecked_load<Bytes>(
                                    data.subspan(i * 64, 64)) == Bytes{','});
  return count;
}

struct Field {
  std::string name;
  int length = 0;
  constexpr bool operator==(Field const &) const = default;
};

consteval std::size_t split() {
  std::vector<Field> fields;
  std::string current;
  for (char c : std::span{text}.first(8000)) {
    if (c != ',') {
      current += c;
      continue;
    }
    fields.push_back({current, static_cast<int>(current.size())});
    current.clear();
  }
  return fields.size();
}

static_assert(count_plain() == count_simd());
static_assert(split() > 800);

// <simd> in a constant expression must not cost more than the plain loop
// (-DPLAIN).
#include <array>
#include <simd>
#include <span>

constexpr int blocks = 2000;
constexpr auto input = [] {
  std::array<char, blocks * 64> a{};
  for (int i = 0; i != blocks * 64; ++i)
    a[i] = i % 9 ? 'x' : ',';
  return a;
}();

constexpr long long find() {
  long long sum = 0;
  std::span<const char> text(input);
#ifdef PLAIN
  for (size_t i = 0; i != text.size(); ++i)
    sum += text[i] == ',';
#else
  using block = std::simd::vec<char, 64>;
  for (size_t i = 0; i != text.size(); i += 64)
    sum += std::simd::reduce_count(
        std::simd::unchecked_load<block>(text.subspan(i, 64)) == block(','));
#endif
  return sum;
}
static_assert(find() == (blocks * 64 + 8) / 9);

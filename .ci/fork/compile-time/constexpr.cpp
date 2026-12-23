// The constant evaluator: loops, calls, arrays, objects and allocations,
// without any header.
using size = decltype(sizeof(0));

struct vector {
  int *data = nullptr;
  size count = 0, capacity = 0;
  constexpr ~vector() { delete[] data; }
  constexpr void push_back(int value) {
    if (count == capacity) {
      capacity = capacity ? capacity * 2 : 4;
      int *grown = new int[capacity]{};
      for (size i = 0; i != count; ++i)
        grown[i] = data[i];
      delete[] data;
      data = grown;
    }
    data[count++] = value;
  }
  constexpr int &operator[](size i) { return data[i]; }
};

struct text {
  char chars[4096];
  constexpr char operator[](size i) const { return chars[i]; }
};
constexpr text make_text() {
  text t{};
  for (int i = 0; i != 4096; ++i)
    t.chars[i] = i % 7 == 3 ? ',' : char('a' + i % 26);
  return t;
}
constexpr text input = make_text();

constexpr long long scan(int rounds) {
  long long sum = 0;
  for (int round = 0; round != rounds; ++round) {
    vector ends;
    for (size i = 0; i != 4096; ++i)
      if (input[i] == ',')
        ends.push_back(int(i));
    for (size i = 1; i < ends.count; ++i)
      sum += ends[i] - ends[i - 1];
  }
  return sum;
}
static_assert(scan(40) == 40 * 4088);

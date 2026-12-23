// An ordinary file: standard headers and a few small functions.
#include <algorithm>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

struct Entry {
  std::string name;
  int count = 0;
};

int total(std::vector<Entry> const &entries) {
  int sum = 0;
  for (auto const &entry : entries)
    sum += entry.count;
  return sum;
}

std::unordered_map<std::string, int> index(std::vector<Entry> const &entries) {
  std::unordered_map<std::string, int> result;
  for (auto const &entry : entries)
    result[entry.name] += entry.count;
  return result;
}

std::unique_ptr<Entry> largest(std::vector<Entry> entries) {
  std::sort(entries.begin(), entries.end(),
            [](auto const &a, auto const &b) { return a.count > b.count; });
  return entries.empty() ? nullptr : std::make_unique<Entry>(entries.front());
}

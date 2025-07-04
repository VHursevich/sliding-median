#include "gate.hpp"
#include <charconv>
#include <iostream>
#include <sstream>
#include <string_view>

template <class T> T integer(std::string_view s) {
  T value{};
  auto result = std::from_chars(s.data(), s.data() + s.size(), value);
  if (result.ec != std::errc{} || result.ptr != s.data() + s.size())
    throw std::invalid_argument("expected integer setting");
  return value;
}

void emit(const std::vector<Decision> &batch) {
  const char *names[] = {"warmup", "stable", "spike", "step", "unresolved"};
  for (auto decision : batch) {
    auto [s, center, mad, limit, label, filtered] = decision;
    std::cout << s.ms << ',' << s.raw << ',';
    if (label == Label::Warmup)
      std::cout << ",,";
    else
      std::cout << center << ',' << mad << ',' << limit;
    std::cout << ',' << names[int(label)] << ',' << filtered << '\n';
  }
}

int main(int argc, char **argv) {
  try {
    Settings options;
    if (argc == 6)
      options = {integer<int>(argv[1]), integer<int>(argv[2]),
                 integer<int>(argv[3]), integer<int>(argv[4]),
                 integer<std::int64_t>(argv[5])};
    else if (argc != 1)
      throw std::invalid_argument(
          "sliding-median [WIDTH FLOOR SCALE CONFIRM GAP_MS] < values.csv");
    Gate gate(options);
    std::string line;
    if (!std::getline(std::cin, line) ||
        (line != "ms,value" && line != "ms,value\r"))
      throw std::invalid_argument("expected ms,value header");
    std::cout << "ms,raw,baseline,mad,limit,event,filtered\n";
    int row = 1;
    while (std::getline(std::cin, line)) {
      std::istringstream input(line);
      Sample s{};
      char sep;
      std::string extra;
      ++row;
      if (!(input >> s.ms >> sep >> s.raw) || sep != ',' || input >> extra)
        throw std::invalid_argument("bad reading on row " +
                                    std::to_string(row));
      emit(gate.push(s));
    }
    if (row == 1 || !std::cin.eof())
      throw std::invalid_argument("empty or incomplete input");
    emit(gate.finish());
    return std::cout ? 0 : 1;
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 2;
  }
}

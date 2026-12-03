// #include "input.hh"
#include <cstdio>
#include <string_view>

int main() {
	// Test:
	std::string_view prog{"obbvb"};

	constexpr auto to_num = [](char c) {
		return c == 'r' ? 0 : c == 'o' ? 1 : c == 'y' ? 2 : c == 'g' ? 3 : c == 'b' ? 4 : 5;
	};

	constexpr auto dist = [](int start, int end) {
		auto d = end - start;
		if (d <= 0)
			d += 6;
		return d;
	};

	char start = 'r';
	int t{};
	for (auto c : prog) {
		t += dist(to_num(start), to_num(c));
		start = c;
	}

	printf("Part 1: %d\n", t);
}

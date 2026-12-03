#include "input.hh"
#include <algorithm>
#include <array>
#include <cstdio>
#include <string_view>

int main() {

	constexpr auto to_num = [](char c) {
		return c == 'r' ? 0 : c == 'o' ? 1 : c == 'y' ? 2 : c == 'g' ? 3 : c == 'b' ? 4 : 5;
	};

	constexpr auto dist = [](int start, int end) {
		auto d = end - start;
		if (d <= 0)
			d += 6;
		return d;
	};

	constexpr auto calc_dist = [=](std::string_view prog) {
		char start = 'r';
		int t{};
		for (auto c : prog) {
			t += dist(to_num(start), to_num(c));
			start = c;
		}
		return t;
	};

	// Test part 1:
	static_assert(calc_dist("obbvb") == 16);

	printf("Part 1: %d\n", calc_dist(prog));

	///// part 2
	constexpr std::string_view to_char{"roygbv"};

	constexpr auto calc_max = [=](std::string_view prog) {
		std::array<int, to_char.size()> cnt;

		for (auto i = 0; auto &cn : cnt) {
			cn = std::ranges::count(prog, to_char[i++]);
		}

		int last{0}; //r
		int sum{};
		for (int i = 0; i < to_char.size(); i++) { // 0 1 2 3 4 5
			int c = (6 - i) % 6;				   // 0 5 4 3 2 1
			if (cnt[c] > 0) {
				auto score = cnt[c] * 6;
				// if we start on an r, don't deduce the cost of switching letters
				if (c > 0)
					score -= dist(c, last);
				sum += score;
				last = c;
			}
		}
		return sum;
	};

	// Test part 2:
	static_assert(calc_max("rybryb") == 32);
	static_assert(calc_max("groovyyoyo") == 55);
	static_assert(calc_max("roygbvroygbvroygbv") == 103);

	printf("Part 2: %d\n", calc_max(prog));
}

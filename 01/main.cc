#include "input.hh"
#include "util/sequential_map.hh"
#include <algorithm>
#include <print>

int main() {

	SequentialMap<int, int, 1024> cnt;

	for (auto x : nums) {
		cnt[x] = cnt[x] + 1;
	}

	std::ranges::partial_sort(
		cnt.begin(), cnt.begin() + 3, cnt.end(), [](const auto &a, const auto &b) { return a.second > b.second; });

	std::println("{}", cnt.data[0].first * cnt.data[1].first * cnt.data[2].first);

	std::ranges::partial_sort(
		cnt.begin(), cnt.begin() + 3, cnt.end(), [](const auto &a, const auto &b) { return a.second < b.second; });

	std::println("{}", cnt.data[0].first * cnt.data[1].first * cnt.data[2].first);
}

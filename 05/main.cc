#include "input.hh"
#include <numeric>
#include <set>

void calc_buttons(std::set<int> &nums, int start);

int main() {

	constexpr auto calc = [](int from, Button btn) -> int {
		return std::visit([=](auto b) { return b(from); }, btn);
	};

	static_assert(calc(1, Value{2}) == 12);
	static_assert(calc(12, Times{3}) == 36);
	static_assert(calc(12, Divide{3}) == 4);
	static_assert(calc(12, Divide{5}) == 2);
	static_assert(calc(89, Backspace{}) == 8);
	static_assert(calc(8, Backspace{}) == 0);
	static_assert(calc(123, Replace{4, 5}) == 123);
	static_assert(calc(123, Replace{2, 5}) == 153);
	static_assert(calc(1, Replace{1, 2}) == 2);
	static_assert(calc(0, Replace{0, 1}) == 1);
	static_assert(calc(0, Octal{}) == 0);
	static_assert(calc(7, Octal{}) == 7);
	static_assert(calc(8, Octal{}) == 10);
	static_assert(calc(63, Octal{}) == 77);
	static_assert(calc(64, Octal{}) == 100);
	static_assert(calc(511, Octal{}) == 777);

	// every number we can reach from pushing 1, 2, or 3 buttons
	std::set<int> nums;

	// 0 buttons
	nums.insert(0);

	// 1 button
	for (auto const &b : buttons) { nums.insert(calc(0, b)); }

	// 2 buttons
	for (auto const &b : buttons) {
		// 1st button
		auto result1 = calc(0, b);
		nums.insert(result1);

		for (auto const &b : buttons) {
			// 2nd button
			auto result2 = calc(result1, b);
			nums.insert(result2);

			for (auto const &b : buttons) {
				// 3rd button
				auto result3 = calc(result2, b);
				nums.insert(result3);
			}
		}
	}

	auto sum = std::accumulate(nums.begin(), nums.end(), 0);
	printf("Part 1: %d\n", sum);

	std::set<int> nums2;
	calc_buttons(nums2, 0);
	auto sum2 = std::accumulate(nums2.begin(), nums2.end(), 0);
	printf("Part 2: %d\n", sum2);
}

void calc_buttons(std::set<int> &nums, int start) {
	for (auto const &btn : buttons) {
		auto result = std::visit([=](auto b) { return b(start); }, btn);
		if (result < 10000) { // 4 digits max
			auto [_, is_unique] = nums.insert(result);
			if (is_unique) { calc_buttons(nums, result); }
		}
	}
};

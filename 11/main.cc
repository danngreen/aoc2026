
/* regex
%s/acc = acc + \([0-9-]\+\)$/\tAdd{\1},\t\/\/ \0/
%s/^acc = acc + \([0-9-]\+\) if acc < \([0-9-]\+\)/\tAddIfLess{\1, \2},\t\/\/ \0/
%s/^acc = acc + \([0-9-]\+\) if acc > \([0-9-]\+\)/\tAddIfGreater{\1, \2},\t\/\/ \0/
%s/^acc = \([0-9-]\+\) - acc$/\tSub{\1},\t\/\/ \0/
%s/^acc = \([0-9-]\+\) - acc if acc < \([0-9-]\+\)/\tSubIfLess{\1, \2},\t\/\/ \0/
%s/^acc = \([0-9-]\+\) - acc if acc > \([0-9-]\+\)/\tSubIfGreater{\1, \2},\t\/\/ \0/
*/

#include "input.hh"
#include "test_data.hh"
#include "util/overloaded.hh"
#include <algorithm>
#include <cassert>
#include <numeric>
#include <ranges>
#include <set>
#include <span>
#include <vector>

int main() {

	constexpr auto solve = [](long init, std::span<const Ops> ops) {
		constexpr auto calc = [](long input, Ops op) -> long {
			return std::visit([=](auto o) { return o(input); }, op);
		};

		long acc = init;
		for (auto &op : ops) {
			acc = calc(acc, op);
		}
		return acc;
	};

	// Test Data
	static_assert(solve(2026, test_ops) == 3545);

	printf("Part 1: %ld\n", solve(2026, ops));

	/// Part 2:

	constexpr auto step_rev = [](std::set<long> const &vals, Ops op) -> std::set<long> {
		constexpr auto calc_rev = [](long input, Ops op) -> PossibleInput {
			return std::visit([=](auto o) { return o.inverse(input); }, op);
		};

		std::set<long> new_vals;
		for (auto &a : vals) {
			auto res = calc_rev(a, op);
			if (res.first)
				new_vals.insert(*res.first);
			if (res.second)
				new_vals.insert(*res.second);
		}

		return new_vals;
	};

	auto solve_rev = [step_rev = step_rev](long init, std::span<const Ops> ops) {
		std::set<long> vals = {init};
		int i = ops.size() - 1;

		for (auto &op : std::views::reverse(ops)) {
			auto new_vals = step_rev(vals, op);
			vals = new_vals;

			printf("[%d]: %zu solutions\n", i--, vals.size());

			// for (auto v : vals) {
			// 	printf("%ld ", v);
			// }
			// printf("\n");

			// STOP!
			// if (i == ops.size() - 60)
			// 	break;
		}
		return vals;
	};
	auto test_vals = solve_rev(2026, test_ops);
	printf("Test part 2: %zu solutions\n", test_vals.size());

	// auto vals = solve_rev(2026, ops);
	// printf("Part 2: %zu solutions\n", vals.size());

	// if integer ranges overlap or have no gap, then return the union, otherwise return original ranges
	constexpr auto merge_ranges = [](Range a, Range b) -> std::vector<Range> {
		std::vector<Range> merged;
		if (a.merge(b)) {
			merged.emplace_back(a);
		} else {
			merged.emplace_back(a);
			merged.emplace_back(b);
		}
		return merged;
	};
	static_assert(merge_ranges({1, 2}, {0, 3}).size() == 1);
	static_assert(merge_ranges({1, 2}, {0, 3})[0] == Range{0, 3});
	static_assert(merge_ranges({0, 3}, {2, 4}).size() == 1);
	static_assert(merge_ranges({0, 3}, {2, 4})[0] == Range{0, 4});
	static_assert(merge_ranges({2, 4}, {0, 3}).size() == 1);
	static_assert(merge_ranges({2, 4}, {0, 3})[0] == Range{0, 4});
	static_assert(merge_ranges({2, 4}, {4, 5}).size() == 1);
	static_assert(merge_ranges({2, 4}, {4, 5})[0] == Range{2, 5});
	static_assert(merge_ranges({2, 4}, {5, 6}).size() == 1);
	static_assert(merge_ranges({2, 4}, {5, 6})[0] == Range{2, 6});
	static_assert(merge_ranges({2, 4}, {6, 7}).size() == 2);
	static_assert(merge_ranges({2, 4}, {6, 7})[0] == Range{2, 4});
	static_assert(merge_ranges({2, 4}, {6, 7})[1] == Range{6, 7});
	static_assert(merge_ranges({5, 5}, {6, 6}).size() == 1);
	static_assert(merge_ranges({5, 5}, {6, 6})[0] == Range{5, 6});

	// merge a into ranges
	constexpr auto merge_into = [](Range a, std::vector<Range> &ranges) -> void {
		if (a.min > a.max)
			std::swap(a.max, a.min);
		long merged_i = 0;

		for (auto &r : ranges) {
			if (r.merge(a)) {
				break;
			}
			merged_i++;
		}
		if (merged_i == ranges.size()) {
			ranges.push_back(a);
		} else {
			// Check if the new range needs merging with existing ranges
			auto i = merged_i + 1;
			while (i < ranges.size()) {
				// Merge the later element into the earlier, then erase the later
				if (ranges[merged_i].merge(ranges[i])) {
					ranges.erase(ranges.begin() + i);
				} else {
					i++;
				}
			}
		}
	};

	//Test:
	{
		std::vector<Range> ranges;
		merge_into({12, 13}, ranges);
		merge_into({5, 6}, ranges);
		merge_into({1, 2}, ranges);
		merge_into({9, 10}, ranges);
		merge_into({3, 8}, ranges);
		assert(ranges.size() == 2);
		assert(ranges[0].min == 12);
		assert(ranges[0].max == 13);
		assert(ranges[1].min == 1);
		assert(ranges[1].max == 10);
	}

	constexpr auto step_range_rev = [merge_into = merge_into](std::span<const Range> ranges,
															  Ops op) -> std::vector<Range> {
		constexpr auto calc_rev = [](long input, Ops op) -> std::pair<std::optional<long>, std::optional<long>> {
			return std::visit([=](auto o) { return o.inverse(input); }, op);
		};

		std::vector<Range> new_ranges;

		for (auto range : ranges) {
			auto low = calc_rev(range.min, op);
			auto high = calc_rev(range.max, op);

			if (ranges.size() <= 2)
				printf("calc_rev: {%ld,%ld} => %ld,%ld and %ld,%ld\n",
					   range.min,
					   range.max,
					   low.first.value_or(-999),
					   low.second.value_or(-999),
					   high.first.value_or(-999),
					   high.second.value_or(-999));

			if (low.first && high.first)
				merge_into({*low.first, *high.first}, new_ranges);
			else if (low.first && !high.first)
				merge_into({*low.first, *low.first}, new_ranges);

			if (low.second && high.second)
				merge_into({*low.second, *high.second}, new_ranges);
			else if (low.second && !high.second)
				merge_into({*low.second, *low.second}, new_ranges);
		}

		return new_ranges;
	};

	constexpr auto count_of_range = [](std::span<const Range> ranges) -> long {
		return std::accumulate(ranges.begin(), ranges.end(), static_cast<long>(0), [](long running, Range const &r) {
			return running + (r.max - r.min + 1);
		});
	};

	auto solve_ranges_rev = [step_range_rev = step_range_rev,
							 count_of_range = count_of_range](long init, std::span<const Ops> ops) {
		std::vector<Range> ranges{{init, init}};

		int i = ops.size() - 1;

		for (auto &op : std::views::reverse(ops)) {
			ranges = step_range_rev(ranges, op);

			auto sum = count_of_range(ranges);
			printf("[%d] makes %zu ranges (%ld numbers): ", i--, ranges.size(), sum);
			if (ranges.size() == 1) {
				for (auto r : ranges)
					printf("{%ld,%ld} ", r.min, r.max);
			}
			printf("\n");

			// if (i == ops.size() - 9)
			// 	break;
		}
		return ranges;
	};
	//acc = 4765 - acc if acc < 2382
	// 2384 <= 2381, 2384
	// 2385 <= 2380, 2385
	// 2386 <= 2379, 2386
	// So {2384,2386} => low:{2381,2384} and high:{2379,2386}

	auto test2_ranges = solve_ranges_rev(2026, test_ops);
	printf("Test Part 2: %ld\n", count_of_range(test2_ranges));

	auto part2_ranges = solve_ranges_rev(2026, ops);
	printf("Part 2: %ld\n", count_of_range(part2_ranges));
	//133152 too low

	// auto vals = solve_rev(2026, ops);
	// printf("Part 2: %zu solutions\n", vals.size());
};

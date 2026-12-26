/* regex to convert input to array data (see test_data.hh)
%s/acc = acc + \([0-9-]\+\)$/\tAdd{\1},\t\/\/ \0/
%s/^acc = acc + \([0-9-]\+\) if acc < \([0-9-]\+\)/\tAddIfLess{\1, \2},\t\/\/ \0/
%s/^acc = acc + \([0-9-]\+\) if acc > \([0-9-]\+\)/\tAddIfGreater{\1, \2},\t\/\/ \0/
%s/^acc = \([0-9-]\+\) - acc$/\tSub{\1},\t\/\/ \0/
%s/^acc = \([0-9-]\+\) - acc if acc < \([0-9-]\+\)/\tSubIfLess{\1, \2},\t\/\/ \0/
%s/^acc = \([0-9-]\+\) - acc if acc > \([0-9-]\+\)/\tSubIfGreater{\1, \2},\t\/\/ \0/
*/

#include "input.hh"
#include "test_data.hh"
#include <cassert>
#include <numeric>
#include <ranges>
#include <span>
#include <vector>

int main() {

	constexpr auto solve_part1 = [](long init, std::span<const Ops> ops) {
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
	static_assert(solve_part1(2026, test_ops) == 3545);

	printf("Part 1: %ld\n", solve_part1(2026, ops));

	//////////////////////////////////////
	//// Part 2:

	// merge `a` into `ranges`
	constexpr auto merge_into = [](Range a, std::vector<Range> &ranges) -> void {
		if (!a.valid())
			return;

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

	// Perform one operation in reverse on all the ranges in `ranges`, and return the resulting ranges
	// That is, given a range of outputs of the operation, return the ranges of inputs that could produce those outputs
	constexpr auto step_range_rev = [merge_into = merge_into](std::span<const Range> ranges,
															  Ops op) -> std::vector<Range> {
		constexpr auto calc_rev = [](Range out, Ops op) -> std::pair<Range, Range> {
			return std::visit([=](auto o) { return o.inverse(out); }, op);
		};

		std::vector<Range> new_ranges;

		for (auto range : ranges) {
			auto [r1, r2] = calc_rev(range, op);
			// merge_into does nothing if the range is invalid
			merge_into(r1, new_ranges);
			merge_into(r2, new_ranges);
		}

		return new_ranges;
	};

	constexpr auto count_of_range = [](std::span<const Range> ranges) -> long {
		return std::accumulate(ranges.begin(), ranges.end(), static_cast<long>(0), [](long total, Range const &r) {
			return total + (r.max - r.min + 1);
		});
	};

	constexpr auto solve_ranges_rev = [step_range_rev = step_range_rev,
									   count_of_range = count_of_range](long init, std::span<const Ops> ops) {
		std::vector<Range> ranges{{init, init}};
		for (auto &op : std::views::reverse(ops)) {
			ranges = step_range_rev(ranges, op);
			auto sum = count_of_range(ranges);
		}
		return ranges;
	};

	static_assert(count_of_range(solve_ranges_rev(2026, test_ops)) == 40);

	auto part2_ranges = solve_ranges_rev(2026, ops);
	printf("Part 2: %ld\n", count_of_range(part2_ranges));

	///////////////////
	//Tests:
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
};

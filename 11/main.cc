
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

			for (auto v : vals) {
				printf("%ld ", v);
			}
			printf("\n");

			if (i == ops.size() - 60)
				break;
		}
		return vals;
	};
	auto test_vals = solve_rev(2026, test_ops);
	printf("Test part 2: %zu solutions\n", test_vals.size());

	auto vals = solve_rev(2026, ops);
	printf("Part 2: %zu solutions\n", vals.size());

	long cnt = 0;
	for (auto const &op : ops) {
		cnt += std::visit(overloaded{
							  [](Add const &o) { return 0; },
							  [](AddIfLess const &o) { return o.x < 0 ? 1 : 0; },
							  [](AddIfGreater const &o) { return o.x > 0 ? 1 : 0; },
							  [](Sub const &o) { return 0; },
							  [](SubIfLess const &o) { return 1; },
							  [](SubIfGreater const &o) { return 1; },
						  },
						  op);
	}
	printf("Part 2 bifurcates %ld times\n", cnt);

	struct Range {
		long min;
		long max;
	};

	constexpr auto step_range_rev = [](std::span<const Range> ranges, Ops op) -> std::vector<Range> {
		constexpr auto calc_rev = [](long input, Ops op) -> PossibleInput {
			return std::visit([=](auto o) { return o.inverse(input); }, op);
		};

		std::vector<Range> new_range;
		for (auto range : ranges) {

			auto low = calc_rev(range.min, op);
			auto high = calc_rev(range.max, op);
		}

		return new_range;
	};

	/*
	auto solve_rev = [step_rev = step_rev](long init, std::span<const Ops> ops) {
		std::vector<Range> ranges{{init, init}};

		int i = ops.size() - 1;

		for (auto &op : std::views::reverse(ops)) {
			auto new_vals = step_rev(ranges, op);
			vals = new_vals;

			printf("[%d]: %zu solutions\n", i--, vals.size());
			for (auto v : vals)
				printf("%ld ", v);
			printf("\n");

			// if (i == ops.size() - 9)
			// 	break;
		}
		return vals;
	};
*/
	// auto solve_verbose = [](long init, std::span<const Ops> ops) {
	// 	constexpr auto calc = [](long input, Ops op) -> long {
	// 		return std::visit([=](auto o) { return o(input); }, op);
	// 	};

	// 	long acc = init;
	// 	int i = 0;
	// 	for (auto &op : ops) {

	// 		printf("[%d]: ", i++);
	// 		printf("%ld ", acc);
	// 		acc = calc(acc, op);

	// 		printf("-> %ld ", acc);
	// 		printf("\n");
	// 	}
	// 	return acc;
	// };
	// solve_verbose(415, test_ops);
};

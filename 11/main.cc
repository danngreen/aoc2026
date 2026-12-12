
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
#include <span>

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
};

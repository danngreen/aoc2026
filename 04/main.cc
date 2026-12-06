#include "input.hh"
#include <numeric>
#include <ranges>

int main() {
	constexpr std::string_view test1 = "o??v???y";

	/*
	for n 1..len
	
	*/

	// Break up barcode into blocks of length `len` and check if the chars at `offset` within each block
	// are all equal or '?' (offset=0 is the first char of a block, offset=1 is the second char of a block, etc.)
	// e.g. (abcb, 2, 1) is true because => ab  cb  => .b  .b => the b's match
	// ?bad, 2, 0 is true beczuse => ?b ad => ?. a. => the ? and a match.
	// abxabz, 3, 0 is true (the a's match), but abxabz, 3, 2 is false because the x and z do not match (abx abz => ..x ..z)
	constexpr auto try_pattern = [](std::string_view barcode, int len, int offset) -> bool {
		char last = '?';
		for (int i = offset; i < barcode.length(); i += len) {
			if (barcode[i] == '?')
				continue;
			if (last != '?' && last != barcode[i])
				return false;

			last = barcode[i];
		}

		return true;
	};

	static_assert(try_pattern("a?", 1, 0) == true);
	static_assert(try_pattern("a?", 1, 1) == true);
	static_assert(try_pattern("a?a", 2, 0) == true);
	static_assert(try_pattern("a?a", 2, 1) == true);
	static_assert(try_pattern("?a", 2, 0) == true);
	static_assert(try_pattern("?a", 2, 1) == true);
	static_assert(try_pattern("a?ab", 2, 0) == true);

	static_assert(try_pattern("acab", 2, 0) == true);
	static_assert(try_pattern("acab", 2, 1) == false);

	static_assert(try_pattern("obab", 2, 0) == false);
	static_assert(try_pattern("obab", 2, 1) == true);

	static_assert(try_pattern("?bab", 2, 0) == true);
	static_assert(try_pattern("?bab", 2, 1) == true);

	// Test all chars in a given length
	constexpr auto try_pattern_length = [=](std::string_view barcode, int len) -> bool {
		for (int offset = 0; offset < len; offset++) {
			if (!try_pattern(barcode, len, offset))
				return false;
		}
		return true;
	};

	static_assert(try_pattern_length("?bab", 2) == true);

	constexpr auto find_least_instr = [=](std::string_view barcode) -> int {
		for (int len = 1; len < barcode.length(); len++) {
			if (try_pattern_length(barcode, len))
				return len;
		}
		return barcode.length();
	};

	static_assert(find_least_instr("rgbrgbrgbr") == 3);
	static_assert(find_least_instr("?rv") == 2);
	static_assert(find_least_instr("o??v???y") == 5);
	static_assert(find_least_instr("??bg?v??") == 4);
	static_assert(find_least_instr("??b?????") == 1);
	static_assert(find_least_instr("???") == 1);

	auto part1 = std::accumulate(barcodes.begin(), barcodes.end(), 0, [=](int tot, std::string_view barcode) {
		return tot + find_least_instr(barcode);
	});

	printf("Part 1: %d\n", part1);

	// onebarcode is just the puzzle input without newlines
	printf("Part 2: %d\n", find_least_instr(onebarcode));
}

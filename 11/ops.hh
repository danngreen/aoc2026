#pragma once
#include <algorithm>
#include <optional>
#include <variant>

using PossibleInput = std::pair<std::optional<long>, std::optional<long>>;

struct Range {
	long min;
	long max;
	constexpr bool operator==(const Range &a) const = default;

	// Merges the given range into our values if it overlaps or touches with no gaps
	// Returns true if merged, false if not
	constexpr bool merge(Range b) {
		// <= 1 means no gap: [1,2] [3,4]  =>  if (3 - 2 <= 1)
		if (std::max(min, b.min) - std::min(max, b.max) <= long(1)) {
			min = std::min(min, b.min);
			max = std::max(max, b.max);
			return true;
		}
		return false;
	}
};

using PossibleRangeInput = std::pair<std::optional<Range>, std::optional<Range>>;

// acc = acc + x
struct Add {
	long x;
	constexpr long operator()(long acc) {
		return acc + x;
	}
	// out = in + x   ==>    in = out - x
	constexpr PossibleInput inverse(long out) {
		return {out - x, {}};
	}
	constexpr PossibleRangeInput inverse(Range out) const {
		return {Range{out.min - x, out.max - x}, {}};
	}
};

//acc = acc + x if acc < y
struct AddIfLess {
	long x;
	long y;
	constexpr long operator()(long acc) {
		return acc < y ? x + acc : acc;
	}

	// [------][y.....]         [-------][y.....]
	// x > 0:                x < 0:
	//    [------]           [------] <x [y.....]
	//         [y.....]
	constexpr PossibleInput inverse(long out) {
		// gap region when x < 0
		if (out < y && out > (y + x))
			return {{}, {}};
		// overlap region when x > 0
		if (out >= y && out <= (y + x))
			return {out, out - x}; // x > 0 so the first one is the higher one
		if (out >= y)
			return {out, {}};
		if (out < y + x)
			return {out - x, {}};
		return {{}, {}}; //error
	}

	constexpr PossibleRangeInput inverse(Range out) const {
		auto in_gap = [this](long m) {
			return m >= x + y && m < y;
		};

		// clamp to outside the gap
		out.max = in_gap(out.max) ? y - 1L : out.max;
		out.min = in_gap(out.min) ? y : out.min;

		if (out.min > out.max)
			return {};

		return {Range{out.min < x + y ? out.min - x : out.min, out.max < x + y ? out.max - x : out.max}, {}};
	}
};
// x > 0
static_assert(AddIfLess{2, 10}(4) == 6);
static_assert(AddIfLess{2, 10}(5) == 7);
static_assert(AddIfLess{2, 10}(9) == 11);
static_assert(AddIfLess{2, 10}(10) == 10);
static_assert(AddIfLess{2, 10}(11) == 11);
static_assert(AddIfLess{2, 10}(14) == 14);
// min < y, max >= y
static_assert(AddIfLess{2, 10}.inverse({6, 14}) == PossibleRangeInput{Range{4, 14}, {}});
// min >= y, max >= y
static_assert(AddIfLess{2, 10}.inverse({12, 14}) == PossibleRangeInput{Range{12, 14}, {}});
// min < y, max < y
static_assert(AddIfLess{2, 10}.inverse({3, 5}) == PossibleRangeInput{Range{1, 3}, {}});

// x < 0
static_assert(AddIfLess{-2, 10}(8) == 6);
static_assert(AddIfLess{-2, 10}(9) == 7);
static_assert(AddIfLess{-2, 10}(10) == 10);
static_assert(AddIfLess{-2, 10}(11) == 11);
static_assert(AddIfLess{-2, 10}(12) == 12);
static_assert(AddIfLess{-2, 10}(13) == 13);
static_assert(AddIfLess{-2, 10}(14) == 14);
// min < y, max >= y
static_assert(AddIfLess{-2, 10}.inverse({6, 14}) == PossibleRangeInput{Range{8, 14}, {}});
// min < y, max is in the gap (x+y < max < y)
static_assert(AddIfLess{-2, 10}.inverse({6, 9}) == PossibleRangeInput{Range{8, 9}, {}});
// min is in the gap, max is >=y
static_assert(AddIfLess{-2, 10}.inverse({8, 14}) == PossibleRangeInput{Range{10, 14}, {}});
// min and max are in the gap
static_assert(AddIfLess{-2, 10}.inverse({8, 9}) == PossibleRangeInput{std::nullopt, std::nullopt});

// acc = acc + -1 if acc < 2384
static_assert(AddIfLess{-1, 2384}.inverse(2384) == PossibleInput{2384, {}});
static_assert(AddIfLess{-1, 2384}.inverse(2383) == PossibleInput{{}, {}});

// static_assert(AddIfLess{-108243733, 1417993798}.inverse({-322435980, 1348909036})->min == -214192247);
// static_assert(AddIfLess{-108243733, 1417993798}.inverse({-322435980, 1348909036})->max == 1417993797);
static_assert(AddIfLess{-108243733, 1417993798}(1417993797) == 1309750064);
// acc = acc + -2 if acc < 2384
// 2384..->2384..
// ..2383->..2381
// nothing can result in 2382 or 2383:
static_assert(AddIfLess{-2, 2384}.inverse(2382) == PossibleInput{{}, {}});
static_assert(AddIfLess{-2, 2384}.inverse(2383) == PossibleInput{{}, {}});

//acc = acc + x if acc > y
struct AddIfGreater {
	long x; // Shift
	long y; // Breakpoint
	constexpr long operator()(long acc) {
		return acc > y ? x + acc : acc;
	}

	// [-----y][......]         [-----y][......]
	// x > 0:                   x < 0:
	// [-----y] x [......]      [-----y]
	//                               [......]
	constexpr PossibleInput inverse(long out) {
		// gap region when x > 0
		if (out > y && out < (x + y))
			return {{}, {}};
		// overlap region when x < 0
		if (out <= y && out >= (x + y))
			return {out, out - x}; // -x > 0 so the second one is the higher one
		if (out <= y)
			return {out, {}};
		if (out >= x + y)
			return {out - x, {}};
		return {{}, {}}; //error
	}
	constexpr PossibleRangeInput inverse(Range out) const {
		auto in_gap = [this](long m) {
			return m > y && m <= x + y;
		};

		// clamp to the gap
		out.max = in_gap(out.max) ? y : out.max;
		out.min = in_gap(out.min) ? y + x + 1L : out.min;

		if (out.min > out.max)
			return {};

		return {Range{out.min > x + y ? out.min - x : out.min, out.max > x + y ? out.max - x : out.max}, {}};
	}
};

// acc = x - acc
struct Sub {
	long x;
	constexpr long operator()(long acc) {
		return x - acc;
	}
	// out = x - in   ==>   in = x - out
	constexpr PossibleInput inverse(long out) {
		return {x - out, {}};
	}
	constexpr PossibleRangeInput inverse(Range out) const {
		return {Range{x - out.min, x - out.max}, {}};
	}
};

// acc = x - acc if acc < y
struct SubIfLess {
	long x;
	long y;
	constexpr long operator()(long acc) {
		return acc < y ? x - acc : acc;
	}
	constexpr PossibleInput inverse(long out) {
		if (out < y)
			return {{}, {}};
		if (out <= x - y) // && out <= y
			return {out, {}};
		if (out > x - y)
			return {out, x - out};

		return {{}, {}};
	}
	//            [y, inf] =>         [y... inf]
	// [-inf, y-1]         => [x-y+1........inf]
	constexpr PossibleRangeInput inverse(Range out) const {
		auto first_range = Range{std::max(y, out.min), out.max};
		auto second_range = Range{std::max(x - y + 1, x - out.max), x - out.min};

		if (first_range.max >= first_range.min && second_range.max >= second_range.min)
			return {first_range, second_range};
		if (first_range.max >= first_range.min)
			return {first_range, {}};
		if (second_range.max >= second_range.min)
			return {second_range, {}};
		return {{}, {}};
	}
};

// acc = x - acc if acc > y
struct SubIfGreater {
	long x; // Invert acc and Shift by x
	long y; // Breakpoint
	constexpr long operator()(long acc) {
		return acc > y ? x - acc : acc;
	}
	constexpr PossibleInput inverse(long out) {
		if (out > y)
			return {{}, {}};
		if (out >= x - y) // && out <= y
			return {out, {}};
		if (out < x - y)
			return {out, x - out};

		return {{}, {}};
	}
	// y > 0:
	// [-inf, y]           => [-inf ............y]
	//          [y+1, inf] => [-inf .. x-y-1]

	// y < 0:
	// [-inf, y]           => [-inf ...y]
	//          [y+1, inf] => [-inf ........x-y-1]
	constexpr PossibleRangeInput inverse(Range out) const {
		// TODO: combine these. Logic can be simplified, surely it doesn't depend on sign of y
		// Likely we need to constrain more ranges
		// auto first_range = Range{std::max(...), std::min(...)}
		// auto second_range = Range{std::max(...), std::min(...)}
		// if (second_range.max < second_range.min) return {first_range, {}};
		// else return {first_range, second_range};
		if (y > 0) {
			auto one_to_one_region = [this](long m) {
				return m <= y && m >= x - y;
			};
			auto min_11 = one_to_one_region(out.min);
			auto max_11 = one_to_one_region(out.max);

			if (min_11)
				return {Range{std::max((x - y), out.min), std::min(y, out.max)}, {}};
			else
				return {Range{out.min, out.max}, Range{max_11 ? (y + 1) : (x - out.max), x - out.min}};
		} else {
			auto one_to_one_region = [this](long m) {
				return m < x - y && m > y;
			};
			auto min_11 = one_to_one_region(out.min);
			auto max_11 = one_to_one_region(out.max);

			if (min_11 & max_11)
				return {Range{x - out.max, x - out.min}, {}};
			else
				return {Range{out.min, std::min(y, out.max)}, Range{std::max(y + 1, x - out.max), x - out.min}};
		}
	}
};

using Ops = std::variant<Add, AddIfLess, AddIfGreater, Sub, SubIfLess, SubIfGreater>;

//////Tests
// y < 0
// overlap region: [-inf, -5] => [-inf, -5] ::: [min, y] => [min, y]
static_assert(SubIfGreater{2, -5}(-7) == -7);
static_assert(SubIfGreater{2, -5}(-6) == -6);
static_assert(SubIfGreater{2, -5}(-5) == -5);
// 1:1 region: [-4, 6] => [6, -4] (flipped) ::: [y+1, x-y-1] => [y+1, x-y-1] (flipped)
static_assert(SubIfGreater{2, -5}(-4) == 6);
static_assert(SubIfGreater{2, -5}(-3) == 5);
static_assert(SubIfGreater{2, -5}(-2) == 4);
static_assert(SubIfGreater{2, -5}(-1) == 3);
static_assert(SubIfGreater{2, -5}(0) == 2);
static_assert(SubIfGreater{2, -5}(1) == 1);
static_assert(SubIfGreater{2, -5}(2) == 0);
static_assert(SubIfGreater{2, -5}(3) == -1);
static_assert(SubIfGreater{2, -5}(4) == -2);
static_assert(SubIfGreater{2, -5}(5) == -3);
static_assert(SubIfGreater{2, -5}(6) == -4);
// overlap region:: [7, +inf] => [-inf, -5]
static_assert(SubIfGreater{2, -5}(7) == -5);
static_assert(SubIfGreater{2, -5}(8) == -6);
static_assert(SubIfGreater{2, -5}(9) == -7);

// out.min and out.max in the overlap region
static_assert(SubIfGreater{2, -5}.inverse({-7, -5}) == PossibleRangeInput{Range{-7, -5}, Range{7, 9}});
static_assert(SubIfGreater{2, -5}.inverse({-7, -6}) == PossibleRangeInput{Range{-7, -6}, Range{8, 9}});
// both in the 1:1 region
static_assert(SubIfGreater{2, -5}.inverse({1, 3}) == PossibleRangeInput{Range{-1, 1}, {}});
static_assert(SubIfGreater{2, -5}.inverse({-4, 6}) == PossibleRangeInput{Range{-4, 6}, {}});
// out.min not in the 1:1, out.max is in
static_assert(SubIfGreater{2, -5}.inverse({-6, -2}) == PossibleRangeInput{Range{-6, -5}, Range{4, 8}});
static_assert(SubIfGreater{2, -5}.inverse({-6, 6}) == PossibleRangeInput{Range{-6, -5}, Range{-4, 8}});
// out.min in the 1:1, out.max not 1:1: can't do because entire 1:1 range is > overlap
//
// out.min not in the 1:1, out.max is impossible
static_assert(SubIfGreater{2, -5}.inverse({-6, 10}) == PossibleRangeInput{Range{-6, -5}, Range{-4, 8}});

// y > 0
// overlap region: [..,-4] => [.., -4]
static_assert(SubIfGreater{2, 5}(-6) == -6); //overlaps here
static_assert(SubIfGreater{2, 5}(-5) == -5); //overlaps here
static_assert(SubIfGreater{2, 5}(-4) == -4); //overlaps here
// 1:1 region: [-3,5] => [-3,5]
static_assert(SubIfGreater{2, 5}(-3) == -3);
static_assert(SubIfGreater{2, 5}(-2) == -2);
static_assert(SubIfGreater{2, 5}(3) == 3);
static_assert(SubIfGreater{2, 5}(4) == 4);
static_assert(SubIfGreater{2, 5}(5) == 5);
// overlap region: [6,...] => [..., -4]
static_assert(SubIfGreater{2, 5}(6) == -4); // 2 - 6
static_assert(SubIfGreater{2, 5}(7) == -5); // 2 - 7
static_assert(SubIfGreater{2, 5}(8) == -6); // 2 - 8

// out.min and out.max in the 1:1 region
static_assert(SubIfGreater{2, 5}.inverse({-3, 5}) == PossibleRangeInput{Range{-3, 5}, {}});
static_assert(SubIfGreater{2, 5}.inverse({-2, 4}) == PossibleRangeInput{Range{-2, 4}, {}});
// neither in the 1:1 region
static_assert(SubIfGreater{2, 5}.inverse({-5, -4}) == PossibleRangeInput{Range{-5, -4}, Range{6, 7}});
static_assert(SubIfGreater{2, 5}.inverse({-6, -4}) == PossibleRangeInput{Range{-6, -4}, Range{6, 8}});
// out.max in the 1:1 region
static_assert(SubIfGreater{2, 5}.inverse({-6, -2}) == PossibleRangeInput{Range{-6, -2}, Range{6, 8}});
static_assert(SubIfGreater{2, 5}.inverse({-6, 0}) == PossibleRangeInput{Range{-6, 0}, Range{6, 8}});
// out.min in the 1:1 region, out.max impossible to reach
static_assert(SubIfGreater{2, 5}.inverse({-2, 7}) == PossibleRangeInput{Range{-2, 5}, {}});
static_assert(SubIfGreater{2, 5}.inverse({0, 7}) == PossibleRangeInput{Range{0, 5}, {}});
static_assert(SubIfGreater{2, 5}.inverse({5, 7}) == PossibleRangeInput{Range{5, 5}, {}});

/////////////////

static_assert(SubIfGreater{2, 5}(6) == -4);
static_assert(SubIfGreater{2, 5}(-4) == -4);
static_assert(SubIfGreater{2, 5}.inverse(-4) == PossibleInput{-4, 6});

static_assert(SubIfGreater{4, 5}(8) == -4);
static_assert(SubIfGreater{4, 5}(-4) == -4);
static_assert(SubIfGreater{4, 5}.inverse(-4) == PossibleInput{-4, 8});

static_assert(SubIfGreater{7, 5}(11) == -4);
static_assert(SubIfGreater{7, 5}(-4) == -4);
static_assert(SubIfGreater{7, 5}.inverse(-4) == PossibleInput{-4, 11});

static_assert(SubIfGreater{12, 5}(16) == -4);
static_assert(SubIfGreater{12, 5}(-4) == -4);
static_assert(SubIfGreater{12, 5}.inverse(-4) == PossibleInput{-4, 16});

static_assert(SubIfGreater{7, 3}(3) == 3);
static_assert(SubIfGreater{7, 3}(4) == 3);
static_assert(SubIfGreater{7, 3}.inverse(3) == PossibleInput{3, 4});

static_assert(SubIfGreater{9, 3}(3) == 3);
static_assert(SubIfGreater{9, 3}(6) == 3);
static_assert(SubIfGreater{9, 3}.inverse(3) == PossibleInput{3, 6});

static_assert(SubIfLess{4769, 2385}(2385) == 2385);
static_assert(SubIfLess{4769, 2385}(2384) == 2385);
static_assert(SubIfLess{4769, 2385}.inverse(2385) == PossibleInput{2385, 2384});

static_assert(Add{333}(10) == 343);
static_assert(AddIfLess{333, 11}(10) == 343);
static_assert(AddIfLess{333, 10}(10) == 10);
static_assert(AddIfGreater{333, 9}(10) == 343);
static_assert(AddIfGreater{333, 10}(10) == 10);
static_assert(Sub{333}(10) == 323);
static_assert(SubIfLess{333, 11}(10) == 323);
static_assert(SubIfLess{333, 10}(10) == 10);
static_assert(SubIfGreater{333, 9}(10) == 323);
static_assert(SubIfGreater{333, 10}(10) == 10);

// AddIfGreater(>=0, y) does not branch in inverse
static_assert(AddIfGreater{10, 25}(15) == 15);
static_assert(AddIfGreater{10, 25}(24) == 24);
static_assert(AddIfGreater{10, 25}(25) == 25);
static_assert(AddIfGreater{10, 25}(26) == 36);
static_assert(AddIfGreater{10, 25}(34) == 44);

// AddIfGreater(x<0, y) branches in inverse
// There can be two solutions if the output is in ranage (x+y, y]
// acc -> acc and acc -> acc - x
// overlap when input acc is [34,37], output acc is (33,35], or [34,35]
// i.e. 34 -> 34 and 34 -> 36
// 35 can come from a 35 or from a 37
static_assert(AddIfGreater{-2, 35}(34) == 34);
static_assert(AddIfGreater{-2, 35}(36) == 34);
static_assert(AddIfGreater{-2, 35}(35) == 35);
static_assert(AddIfGreater{-2, 35}(37) == 35);

// AddIfLess(>0, y) branches in inverse
// When output is in range
static_assert(AddIfLess{3, 25}(22) == 25);
static_assert(AddIfLess{3, 25}(25) == 25);
static_assert(AddIfLess{3, 25}(23) == 26);
static_assert(AddIfLess{3, 25}(26) == 26);
static_assert(AddIfLess{3, 25}(24) == 27);
static_assert(AddIfLess{3, 25}(27) == 27);

// Sub{x} reverses to Sub{x}
// SubIfLess{x, y}   reverses to    SubIfGreater{x, x+y}
// SubIfGreater{x, y}   reverses to    SubIfLess{x, y-x}
static_assert(Sub{10}(26) == -16); // 10 - 26 = -16
static_assert(Sub{10}(-16) == 26); // 10 - -16 = 26
// static_assert(Sub{10}.inverse(-16) == 26); // 10 - -16 = 26
// static_assert(Sub{10}.inverse(26) == -16); // 10 - -16 = 26

static_assert(SubIfGreater{10, 25}(26) == -16); // 10 - 26 = -16
static_assert(SubIfGreater{10, 25}(25) == 25);
static_assert(SubIfGreater{10, 25}(24) == 24);
static_assert(SubIfGreater{10, 25}(34) == -24);

static_assert(SubIfLess{10, 15}(-16) == 26);
static_assert(SubIfLess{10, 15}(25) == 25);
static_assert(SubIfLess{10, 15}(24) == 24);
static_assert(SubIfLess{10, 15}(-24) == 34);

static_assert(SubIfLess{10, 15}(-24) == 34);
// static_assert(SubIfLess{10, 15}.inverse(34) == -24);

static_assert(SubIfGreater{10, 25}(26) == -16);
// static_assert(SubIfGreater{10, 25}.inverse(-16) == 26);

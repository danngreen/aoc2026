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

	constexpr std::pair<Range, Range> inverse(Range out) {
		// TODO: calculate based on how ranges overlap

		auto low = inverse(out.min);
		auto high = inverse(out.max);

		std::pair<Range, Range> in{};

		// if (low.first && high.first)
		// 	in.first = {*low.first, *high.first};
		// else if (low.first)
		// 	in.first = {*low.first, *low.first};
		// else if (high.first)
		// 	in.first = {*high.first, *high.first};

		// TODO:
	}
};

// acc = acc + -1 if acc < 2384
static_assert(AddIfLess{-1, 2384}.inverse(2384) == PossibleInput{2384, {}});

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
};

using Ops = std::variant<Add, AddIfLess, AddIfGreater, Sub, SubIfLess, SubIfGreater>;

//////Tests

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

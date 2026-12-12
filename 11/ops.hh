#pragma once
#include <variant>

// acc = acc + x
struct Add {
	long x;
	constexpr long operator()(long acc) {
		return acc + x;
	}
	constexpr long reverse(long acc) {
		return Add{-x}(acc);
	}
};

//acc = acc + x if acc < y
struct AddIfLess {
	long x;
	long y;
	constexpr long operator()(long acc) {
		return acc < y ? x + acc : acc;
	}
	constexpr long reverse(long acc) {
		return AddIfLess{-x, x + y}(acc);
	}
};

//acc = acc + x if acc > y
struct AddIfGreater {
	long x;
	long y;
	constexpr long operator()(long acc) {
		return acc > y ? x + acc : acc;
	}
	constexpr long reverse(long acc) {
		return AddIfGreater{-x, x + y}(acc);
	}
};

struct Sub {
	long x;
	constexpr long operator()(long acc) {
		return x - acc;
	}
	constexpr long reverse(long acc) {
		return Sub{x}(acc);
	}
};

// acc = x - acc if acc < y
struct SubIfLess {
	long x;
	long y;
	constexpr long operator()(long acc) {
		return acc < y ? x - acc : acc;
	}
	constexpr long reverse(long acc) {
		// return SubIfGreater{x, x + y}(acc);
		return acc > (x + y) ? x - acc : acc;
	}
};

// acc = x - acc if acc > y
struct SubIfGreater {
	long x;
	long y;
	constexpr long operator()(long acc) {
		return acc > y ? x - acc : acc;
	}
	constexpr long reverse(long acc) {
		return SubIfLess{x, y - x}(acc);
	}
};

using Ops = std::variant<Add, AddIfLess, AddIfGreater, Sub, SubIfLess, SubIfGreater>;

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

// AddIfGreater(>=0, y) does not branch in reverse
static_assert(AddIfGreater{10, 25}(15) == 15);
static_assert(AddIfGreater{10, 25}(24) == 24);
static_assert(AddIfGreater{10, 25}(25) == 25);
static_assert(AddIfGreater{10, 25}(26) == 36);
static_assert(AddIfGreater{10, 25}(34) == 44);

// AddIfGreater(x<0, y) branches in reverse
// There can be two solutions if the output is in ranage (x+y, y]
// acc -> acc and acc -> acc - x
// overlap when input acc is [34,37], output acc is (33,35], or [34,35]
// i.e. 34 -> 34 and 34 -> 36
// 35 can come from a 35 or from a 37
static_assert(AddIfGreater{-2, 35}(34) == 34);
static_assert(AddIfGreater{-2, 35}(36) == 34);
static_assert(AddIfGreater{-2, 35}(35) == 35);
static_assert(AddIfGreater{-2, 35}(37) == 35);

// AddIfLess(>0, y) branches in reverse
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
static_assert(Sub{10}(26) == -16);		   // 10 - 26 = -16
static_assert(Sub{10}(-16) == 26);		   // 10 - -16 = 26
static_assert(Sub{10}.reverse(-16) == 26); // 10 - -16 = 26
static_assert(Sub{10}.reverse(26) == -16); // 10 - -16 = 26

static_assert(SubIfGreater{10, 25}(26) == -16); // 10 - 26 = -16
static_assert(SubIfGreater{10, 25}(25) == 25);
static_assert(SubIfGreater{10, 25}(24) == 24);
static_assert(SubIfGreater{10, 25}(34) == -24);

static_assert(SubIfLess{10, 15}(-16) == 26);
static_assert(SubIfLess{10, 15}(25) == 25);
static_assert(SubIfLess{10, 15}(24) == 24);
static_assert(SubIfLess{10, 15}(-24) == 34);

static_assert(SubIfLess{10, 15}(-24) == 34);
static_assert(SubIfLess{10, 15}.reverse(34) == -24);

static_assert(SubIfGreater{10, 25}(26) == -16);
static_assert(SubIfGreater{10, 25}.reverse(-16) == 26);

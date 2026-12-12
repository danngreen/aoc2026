#pragma once
#include <variant>

// acc = acc + x
struct Add {
	long x;
	constexpr long operator()(long acc) {
		return x + acc;
	}
};

//acc = acc + x if acc < y
struct AddIfLess {
	long x;
	long y;
	constexpr long operator()(long acc) {
		return acc < y ? x + acc : acc;
	}
};

//acc = acc + x if acc > y
struct AddIfGreater {
	long x;
	long y;
	constexpr long operator()(long acc) {
		return acc > y ? x + acc : acc;
	}
};

struct Sub {
	long x;
	constexpr long operator()(long acc) {
		return x - acc;
	}
};

// acc = x - acc if acc < y
struct SubIfLess {
	long x;
	long y;
	constexpr long operator()(long acc) {
		return acc < y ? x - acc : acc;
	}
};

// acc = x - acc if acc > y
struct SubIfGreater {
	long x;
	long y;
	constexpr long operator()(long acc) {
		return acc > y ? x - acc : acc;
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

#include <variant>

struct Value {
	int val;
	// 12,3 => 123
	constexpr int operator()(int start) {
		return start * 10 + val;
	}
};
struct Times {
	int val;
	//12,3 => 36
	constexpr int operator()(int start) {
		return start * val;
	}
};
struct Divide {
	int val;
	//12,3 => 4
	constexpr int operator()(int start) {
		return start / val;
	}
};
struct Replace {
	int from;
	int to;
	constexpr int operator()(int start) {
		int result = 0;
		int shift = 1;

		do {
			auto cur_digit = start % 10;
			auto new_digit = (cur_digit == from) ? to : cur_digit;
			result += new_digit * shift;
			start = start / 10;
			shift *= 10;
		} while (start);

		return result;
	}
};
struct Octal {
	constexpr int operator()(int start) {
		int result = 0;
		int shift = 1;

		while (start) {
			result += (start % 8) * shift;
			start = start / 8;
			shift *= 10;
		}
		return result;
	}
};
struct Backspace {
	constexpr int operator()(int start) {
		// remove last digit
		return start / 10;
	}
};

using Button = std::variant<Value, Times, Divide, Replace, Octal, Backspace>;

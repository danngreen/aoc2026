#include <string_view>
#include <variant>

struct IsAt {
	int x;
	int y;
};
struct IsOffset {
	int x;
	int y;
	std::string_view a;
};
struct IsBetween {
	std::string_view a;
	std::string_view b;
};
struct IsSame {
	std::string_view a;
};

struct Colinear12 {};

using Instruction = std::variant<IsAt, IsOffset, IsBetween, IsSame>;

struct Clue {
	std::string_view name;
	Instruction ins;
};

/*
Regex to convert raw puzzle data to array of clues:
%s/\(\a\+\) is between \(\a\+\) and \(\a\+\)/{"\1", IsBetween{"\2", "\3"}},/ 
%s/\(\a\+\) is at \(\d\+\),\(\d\+\)/{"\1", IsAt{\2, \3}},/ 
%s/\(\a\+\) is \([+-\d]\+\),\([+-\d]\+\) from \(\a\+\)/{"\1", IsOffset{\2, \3, "\4"}},/ 
*/
// #include "instr.hh"
// #include <array>

// constexpr std::array clues = std::to_array<Clue>({
// });

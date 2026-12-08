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

using Instruction = std::variant<IsAt, IsOffset, IsBetween>;

struct Clue {
	std::string_view name;
	Instruction ins;
};

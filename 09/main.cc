#include "input.hh"

#include <array>
#include <string_view>

// constexpr std::array<std::string_view, 6> map = {
// 	"...#..",
// 	"......",
// 	"F...F.",
// 	"L..7..",
// 	"......",
// 	"...#..",
// };
// constexpr std::array<std::string_view, 3> map = {
// 	"F-7",
// 	"|#|",
// 	"L-J",
// };

constexpr int Height = map.size();
constexpr int Width = map[0].size();

int main() {
	// Traces each damaged cell could be:
	enum {
		H = (1 << 5), //-
		V = (1 << 4), //|
		F = (1 << 3), //F
		S = (1 << 2), //7
		J = (1 << 1), //J
		L = (1 << 0), //L
	};

	constexpr auto to_char = [](uint8_t p) {
		return p == H ? '-' :
			   p == V ? '|' :
			   p == F ? 'F' :
			   p == L ? 'L' :
			   p == S ? '7' :
			   p == J ? 'J' :
			   p == 0 ? '#' :
						'.';
	};

	constexpr auto score_cell = [](uint8_t p) {
		return p == H ? 3 : p == V ? 2 : p == F ? 5 : p == L ? 11 : p == S ? 7 : p == J ? 13 : p == 0 ? 0 : 0;
	};

	constexpr auto score_map = [score_cell = score_cell, to_char = to_char](auto const &poss) -> long {
		long sum = 0;
		for (auto y = 0; y < Height; y++) {
			for (auto x = 0; x < Width; x++) {
				auto p = poss[y][x];
				auto pos_factor = 1 + y + 1000 * x;
				// printf("row %d col %d %c: base %d * %d = %d\n",
				// 	   y,
				// 	   x,
				// 	   to_char(p),
				// 	   score_cell(p),
				// 	   pos_factor,
				// 	   score_cell(p) * pos_factor);
				sum += score_cell(p) * pos_factor;
			}
		}
		return sum;
	};

	// possible traces of each cell (bitmap)
	std::array<std::array<uint8_t, Width>, Height> poss{};

	auto dump = [&poss, &to_char]() {
		for (auto y = 0; y < Height; y++) {
			for (auto x = 0; x < Width; x++) {
				auto p = poss[y][x];
				printf("%c", to_char(p));
			}
			printf("\n");
		}
	};

	// Fill poss[][] will actual states
	for (auto y = 0; y < Height; y++) {
		for (auto x = 0; x < Width; x++) {
			auto c = map[y][x];
			poss[y][x] = c == '-' ? H :
						 c == '|' ? V :
						 c == 'F' ? F :
						 c == '7' ? S :
						 c == 'J' ? J :
						 c == 'L' ? L :
						 c == '.' ? (H | V | F | S | J | L) :
						 c == '#' ? 0 :
									0;
		}
	}

	constexpr auto might_be_right_facing = [](char c) {
		return (c & F) || (c & L) || (c & H);
	};
	constexpr auto might_be_left_facing = [](char c) {
		return (c & S) || (c & J) || (c & H);
	};
	constexpr auto might_be_down_facing = [](char c) {
		return (c & S) || (c & F) || (c & V);
	};
	constexpr auto might_be_up_facing = [](char c) {
		return (c & L) || (c & J) || (c & V);
	};

	constexpr auto is_right_facing = [](char c) {
		return (c == F) || (c == L) || (c == H);
	};
	constexpr auto is_left_facing = [](char c) {
		return (c == S) || (c == J) || (c == H);
	};
	constexpr auto is_down_facing = [](char c) {
		return (c == S) || (c == F) || (c == V);
	};
	constexpr auto is_up_facing = [](char c) {
		return (c == L) || (c == J) || (c == V);
	};

	// Fill poss with possible states
	int i = 0;
	while (true) {
		bool progress = false;

		for (auto y = 0; y < Height; y++) {
			auto &row = map[y];
			for (auto x = 0; x < Width; x++) {
				auto &c = row[x];
				if (c == '#')
					continue;

				if (to_char(poss[y][x]) == '.') {

					uint8_t possible = poss[y][x];
					printf("\n%d: row %d col %d: poss %x\n", i++, y, x, possible);

					if (x == 0 || !might_be_right_facing(poss[y][x - 1])) {
						possible &= ~(H | S | J);
						// printf("Can't connect left: not - 7 J: poss %x\n", possible);
					}
					if (x >= Width - 1 || !might_be_left_facing(poss[y][x + 1])) {
						// printf("Can't connect right: not - F L\n");
						possible &= ~(H | F | L);
					}
					if (y == 0 || !might_be_down_facing(poss[y - 1][x])) {
						// printf("Can't connect up: not - F L\n");
						possible &= ~(V | J | L);
					}
					if (y >= (Height - 1) || !might_be_up_facing(poss[y + 1][x])) {
						possible &= ~(V | F | S);
						// printf("Can't connect down: not | F 7 poss %x\n", possible);
					}

					// If it could be - and the left and right sides face it, then it's a -
					if (x > 0 && x < Width - 1 && (possible & H) && is_right_facing(poss[y][x - 1]) &&
						is_left_facing(poss[y][x + 1]))
					{
						possible = H;
						// printf("Between [FL-] and [7J-] must be -\n");
					}
					if (y > 0 && y < Height - 1 && (possible & V) && is_down_facing(poss[y - 1][x]) &&
						is_up_facing(poss[y][x + 1]))
					{
						possible = V;
						// printf("Between [7F|] and [LJ|] must be |\n");
					}
					// TODO: corners
					// TODO: maybe just try all 6 shapes and see if there are any failures?

					if (possible != poss[y][x]) {
						poss[y][x] = possible;
						progress = true;
						// dump();
					}
				}
			}
		}
		if (!progress)
			break;
	}
	dump();
	// Not 4449672473
	printf("Score: %ld\n", score_map(poss));
}

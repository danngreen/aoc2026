#include "input.hh"

#include <array>
#include <bit>
#include <deque>
#include <string_view>

// Tests:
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
// constexpr std::array<std::string_view, 6> map = {
// 	"......",
// 	"......",
// 	"...|..",
// 	"..-...",
// 	"......",
// 	"......",
// };
// constexpr std::array<std::string_view, 4> map = {
// 	"....",
// 	"....",
// 	"....",
// 	"....",
// };

constexpr int Height = map.size();
constexpr int Width = map[0].size();
constexpr int Cells = Width * Height;

// Traces each damaged cell could be:
enum {
	H = (1 << 5), //-
	V = (1 << 4), //|
	F = (1 << 3), //F
	S = (1 << 2), //7
	J = (1 << 1), //J
	L = (1 << 0), //L
};

// bits -> printable
constexpr auto to_char(uint8_t p) {
	return p == H ? '-' : p == V ? '|' : p == F ? 'F' : p == L ? 'L' : p == S ? '7' : p == J ? 'J' : p == 0 ? '#' : '.';
}

// printable -> bits
constexpr auto to_bits(char c) {
	return c == '-' ? H :
		   c == '|' ? V :
		   c == 'F' ? F :
		   c == '7' ? S :
		   c == 'J' ? J :
		   c == 'L' ? L :
		   c == '.' ? (H | V | F | S | J | L) :
		   c == '#' ? 0 :
					  0;
}

// Scoring
constexpr auto score_map(auto const &poss) -> long {
	constexpr auto score_cell = [](uint8_t p) {
		return p == H ? 3 : p == V ? 2 : p == F ? 5 : p == L ? 11 : p == S ? 7 : p == J ? 13 : p == 0 ? 0 : 0;
	};

	long sum = 0;
	for (auto y = 0; y < Height; y++) {
		for (auto x = 0; x < Width; x++) {
			auto p = poss[y][x];
			auto pos_factor = 1 + y + 1000 * x;
			sum += score_cell(p) * pos_factor;
		}
	}
	return sum;
}

// Fill poss[][] will actual states
constexpr auto fill_poss(auto const &map, auto &poss) {
	for (auto y = 0; y < Height; y++) {
		for (auto x = 0; x < Width; x++) {
			auto c = map[y][x];
			poss[y][x] = to_bits(c);
		}
	}
}

constexpr auto might_be_right_facing(char c) {
	return (c & F) || (c & L) || (c & H);
}
constexpr auto might_be_left_facing(char c) {
	return (c & S) || (c & J) || (c & H);
}
constexpr auto might_be_down_facing(char c) {
	return (c & S) || (c & F) || (c & V);
}
constexpr auto might_be_up_facing(char c) {
	return (c & L) || (c & J) || (c & V);
}

constexpr auto is_right_facing(auto const &poss, int x, int y) {
	if (x < 0 || x >= Width || y < 0 || y >= Height)
		return false;
	auto c = poss[y][x];
	return (c == F) || (c == L) || (c == H);
}
constexpr auto is_left_facing(auto const &poss, int x, int y) {
	if (x < 0 || x >= Width || y < 0 || y >= Height)
		return false;
	auto c = poss[y][x];
	return (c == S) || (c == J) || (c == H);
}
constexpr auto is_down_facing(auto const &poss, int x, int y) {
	if (x < 0 || x >= Width || y < 0 || y >= Height)
		return false;
	auto c = poss[y][x];
	return (c == S) || (c == F) || (c == V);
}
constexpr auto is_up_facing(auto const &poss, int x, int y) {
	if (x < 0 || x >= Width || y < 0 || y >= Height)
		return false;
	auto c = poss[y][x];
	return (c == L) || (c == J) || (c == V);
}

// Helper:
void dump(const auto &poss) {
	for (auto y = 0; y < Height; y++) {
		for (auto x = 0; x < Width; x++) {
			auto p = poss[y][x];
			printf("%c", to_char(p));
		}
		printf("\n");
	}
}

// possible traces of each cell (bitmap)
using Poss = std::array<std::array<uint8_t, Width>, Height>;
// The map:
Poss poss{};

constexpr auto solve(Poss &poss) -> bool {
	int i = 0;
	while (true) {
		bool progress = false;
		int num_unknown = 0;

		for (auto y = 0; y < Height; y++) {
			for (auto x = 0; x < Width; x++) {
				auto &row = map[y];
				auto &c = row[x];
				if (c == '#')
					continue;

				if (to_char(poss[y][x]) == '.') {
					num_unknown++;
					uint8_t possible = poss[y][x];

					// printf("%d: row %d col %d: poss %x\n", i++, y, x, possible);

					// Rule out certain trace shapes, based on single neighbors
					if (x == 0 || !might_be_right_facing(poss[y][x - 1])) {
						possible &= ~(H | S | J);
					}
					if (x >= Width - 1 || !might_be_left_facing(poss[y][x + 1])) {
						possible &= ~(H | F | L);
					}
					if (y == 0 || !might_be_down_facing(poss[y - 1][x])) {
						possible &= ~(V | J | L);
					}
					if (y >= (Height - 1) || !might_be_up_facing(poss[y + 1][x])) {
						possible &= ~(V | F | S);
					}

					// if cell on the left faces right, then we must face left
					// F.    -.    L.   ->  . must be 7 J -
					if (is_right_facing(poss, x - 1, y)) {
						possible &= ~(V | F | L);
					}

					// if cell on the right faces left, then we must face right
					// .7   .-    .J   ->  . must be F - L
					if (is_left_facing(poss, x + 1, y)) {
						possible &= ~(V | J | S);
					}

					// if cell below faces up , then we must face down
					// .   .   .   ->  . must be F | 7
					// |   J   L
					if (is_up_facing(poss, x, y + 1)) {
						possible &= ~(H | J | L);
					}

					// if cell above faces down , then we must face up
					// |   F   7
					// .   .   .   ->  . must be L | J
					if (is_down_facing(poss, x, y - 1)) {
						possible &= ~(H | F | S);
					}

					// Fill in certain trace shapes if two neighbors force us to be a certain shape
					// - horiz
					if ((possible & H) && is_right_facing(poss, x - 1, y) && is_left_facing(poss, x + 1, y)) {
						possible = H;
					}
					// | vert
					if ((possible & V) && is_down_facing(poss, x, y - 1) && is_up_facing(poss, x, y + 1)) {
						possible = V;
					}
					// L corner
					if ((possible & L) && is_down_facing(poss, x, y - 1) && is_left_facing(poss, x + 1, y)) {
						possible = L;
					}
					// F corner
					if ((possible & F) && is_up_facing(poss, x, y + 1) && is_left_facing(poss, x + 1, y)) {
						possible = F;
					}
					// 7 corner
					if ((possible & S) && is_up_facing(poss, x, y + 1) && is_right_facing(poss, x - 1, y)) {
						possible = S;
					}
					// J corner
					if ((possible & J) && is_down_facing(poss, x, y - 1) && is_right_facing(poss, x - 1, y)) {
						possible = J;
					}

					if (possible != poss[y][x]) {
						if (possible == 0) {
							printf("Found impossible cell row %d col %d. Solve failed\n", y, x);
							// we routed ourselves into a corner: give up
							x = Width;
							y = Height;
							progress = false;
						} else {
							// we made progress, keep going
							poss[y][x] = possible;
							progress = true;
							if (to_char(possible) != '.') {
								// printf("Set [%d][%d] to %c\n", y, x, to_char(possible));
								num_unknown--;
							} else {
								// printf("Set [%d][%d] to poss %x\n", y, x, possible);
							}
							// dump(poss);
						}
					}
				}
			}
		}
		if (!progress) {
			// dump(poss);
			return (num_unknown == 0);
		}
	}
};

/// Part 2:

struct Node {
	int cell; // numbered in order L->R, T->B
	int bit;  // which poss bit to try
};

// 1 2 3
// 4 5 6
// 7 8 9
constexpr auto XY = [](int cell) -> std::pair<int, int> {
	return {cell % Width, cell / Width};
};

constexpr auto cell_num = [](std::pair<int, int> xy) -> int {
	return xy.second * Width + xy.first;
};

static_assert(cell_num(XY(456)) == 456);

/////////////////////////////////////

constexpr uint8_t find_possibilities(Poss const &poss, int cell) {
	auto [x, y] = XY(cell);
	uint8_t possible = poss[y][x];

	// Rule out certain trace shapes, based on single neighbors
	if (x == 0 || !might_be_right_facing(poss[y][x - 1])) {
		possible &= ~(H | S | J);
	}
	if (x >= Width - 1 || !might_be_left_facing(poss[y][x + 1])) {
		possible &= ~(H | F | L);
	}
	if (y == 0 || !might_be_down_facing(poss[y - 1][x])) {
		possible &= ~(V | J | L);
	}
	if (y >= (Height - 1) || !might_be_up_facing(poss[y + 1][x])) {
		possible &= ~(V | F | S);
	}

	// if cell on the left faces right, then we must face left
	// F.    -.    L.   ->  . must be 7 J -
	if (is_right_facing(poss, x - 1, y)) {
		possible &= ~(V | F | L);
	}

	// if cell on the right faces left, then we must face right
	// .7   .-    .J   ->  . must be F - L
	if (is_left_facing(poss, x + 1, y)) {
		possible &= ~(V | J | S);
	}

	// if cell below faces up , then we must face down
	// .   .   .   ->  . must be F | 7
	// |   J   L
	if (is_up_facing(poss, x, y + 1)) {
		possible &= ~(H | J | L);
	}

	// if cell above faces down , then we must face up
	// |   F   7
	// .   .   .   ->  . must be L | J
	if (is_down_facing(poss, x, y - 1)) {
		possible &= ~(H | F | S);
	}

	return possible;
}

/////////////////////////////////////

enum Dir { Right = +1, Left = -1, Up = Width, Down = -Width };

struct Move {
	int cell;
	Dir last_move;
};

// Follows already laid-down traces from start_cell, and returns end_cell and dir
Move follow(Poss poss, int start_cell) {
	//
}

// Check for all solutions starting with the given node
// Has its own stack copy of poss
constexpr auto check(Poss poss, int start_cell, std::deque<Node> &todo, int depth = 0) -> bool {
	printf("check depth: %d\n", depth);

	for (int cell = start_cell; cell < Cells; cell++) {
		auto [x, y] = XY(cell);
		// queue each possible trace type for each cell with multiple possibilities
		if (to_char(poss[y][x]) == '.') {
			for (int bit = 0; bit < 6; bit++) {
				if (poss[y][x] & (1 << bit)) {
					// printf("Queue [%d][%d] bit %d (%c)\n", y, x, bit, to_char(1 << bit));
					todo.emplace_back(cell, bit);
				}
			}
		}
	}

	while (!todo.empty()) {
		auto node = todo.front();
		todo.pop_front();
		auto [x, y] = XY(node.cell);
		printf("Try setting [%d][%d] to %c\n", y, x, to_char(1 << node.bit));
		auto orig_poss = poss;
		poss[y][x] = (1 << node.bit);

		// See if there's one solution that follows from the change we just made to poss
		if (solve(poss)) {
			dump(poss);
			printf("Solved: Score = %ld\n", score_map(poss));
			return true;
		} else {
			// There's not one solution, but we made progress in poss, so
			// run check() on the modified poss, starting with the next cell.
			// TODO: if solve made NO progress, then don't keep trying this path
			return check(orig_poss, start_cell + 1, todo, depth + 1);
		}
	}
	return false;
};

void solve2() {
}

int main() {
	fill_poss(map, poss);

	// Part 1
	auto done = solve(poss);
	auto score = score_map(poss);
	dump(poss);
	printf("Part 1 Score: %ld (%s)\n", score, done ? "done" : "not done");

	// Part 2
	std::deque<Node> todo;
	check(poss, 0, todo);
}

// #include "input.hh"

#include <array>
#include <string_view>

// Tests:
constexpr std::array<std::string_view, 6> map = {
	"...#..",
	"......",
	"F...F.",
	"L..7..",
	"......",
	"...#..",
};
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

constexpr int Height = map.size();
constexpr int Width = map[0].size();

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
constexpr auto score_cell(uint8_t p) {
	return p == H ? 3 : p == V ? 2 : p == F ? 5 : p == L ? 11 : p == S ? 7 : p == J ? 13 : p == 0 ? 0 : 0;
}

constexpr auto score_map(auto const &poss) -> long {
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

// Fill poss[][] will actual states, from the global `map`
constexpr auto fill_poss(auto &poss) {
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

int main() {
	// possible traces of each cell (bitmap)
	std::array<std::array<uint8_t, Width>, Height> poss{};

	fill_poss(poss);

	// Fill poss with possible states
	auto solve = [](auto &poss) {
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

						// printf("\n%d: row %d col %d: poss %x\n", i++, y, x, possible);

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
								// we routed ourselves into a corner: give up
								x = Width;
								y = Height;
								progress = false;
							} else {
								poss[y][x] = possible;
								progress = true;
							}
							// dump(poss);
						}
					}
				}
			}
			if (!progress)
				break;
		}
	};

	solve(poss);
	dump(poss);
	printf("Part 1 Score: %ld\n", score_map(poss));

	/// Part 2:
	// Copy the possiblilities matrix
	// Then try setting one cell to something it could be
	// Then fill in as much as we can
	// If we're not done:
	//   if there are cells left to set: repeat (set one cell to something, then fill in as much as we can)
	//   if there
	auto ps = poss;
}

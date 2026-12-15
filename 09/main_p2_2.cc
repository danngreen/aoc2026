#include "input.hh"

#include <array>
#include <deque>
#include <string_view>

#include "viz/viz_solver.hh"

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

constexpr int NumObstacles = []() {
	int num = 0;
	for (auto y = 0; y < Height; y++) {
		for (auto x = 0; x < Width; x++) {
			if (map[y][x] == '#')
				num++;
		}
	}
	return num;
}();
constexpr int Goal = Width * Height - NumObstacles;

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

constexpr int num_unknown(const auto &poss) {
	int num = 0;
	for (auto y = 0; y < Height; y++) {
		for (auto x = 0; x < Width; x++) {
			if (to_char(poss[y][x]) == '.')
				num++;
		}
	}
	return num;
};

// Fill poss[][] with actual states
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

	// Fill in certain trace shapes if two neighbors force us to be a certain shape
	// - horiz
	if ((possible & H) && is_right_facing(poss, x - 1, y) && is_left_facing(poss, x + 1, y)) {
		return H;
	}
	// | vert
	if ((possible & V) && is_down_facing(poss, x, y - 1) && is_up_facing(poss, x, y + 1)) {
		return V;
	}
	// L corner
	if ((possible & L) && is_down_facing(poss, x, y - 1) && is_left_facing(poss, x + 1, y)) {
		return L;
	}
	// F corner
	if ((possible & F) && is_up_facing(poss, x, y + 1) && is_left_facing(poss, x + 1, y)) {
		return F;
	}
	// 7 corner
	if ((possible & S) && is_up_facing(poss, x, y + 1) && is_right_facing(poss, x - 1, y)) {
		return S;
	}
	// J corner
	if ((possible & J) && is_down_facing(poss, x, y - 1) && is_right_facing(poss, x - 1, y)) {
		return J;
	}

	// Rule out certain trace shapes, based on single neighbors possibilities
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

enum Result { DeadEnd, Partial, Done };

constexpr Result solve(Poss &poss) {
	int i = 0;
	while (true) {
		bool progress = false;
		int num_unknown = 0;

		for (auto y = 0; y < Height; y++) {
			for (auto x = 0; x < Width; x++) {
				auto &row = map[y];
				auto &c = row[x];

				if (to_char(poss[y][x]) == '.')
					num_unknown++;

				if (c == '#')
					continue;

				uint8_t possible = find_possibilities(poss, cell_num({x, y}));

				if (possible == 0) {
					printf("Found impossible cell row %d col %d. Solve failed\n", y, x);
					if (num_unknown == 0)
						return Done;

					return DeadEnd;
				}

				if (possible != poss[y][x]) {
					poss[y][x] = possible;
					progress = true;
				}
			}
		}
		if (num_unknown == 0)
			return Done;
		if (!progress)
			return Partial;
	}
}

/// Part 2:

/////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////

constexpr auto move_one = [](int cell, int last_cell, uint8_t pos) {
	if (pos == H)
		cell += (last_cell < cell) ? 1 : -1;
	if (pos == V)
		cell += (last_cell < cell) ? Width : -Width;
	if (pos == F)
		cell += (last_cell == cell + 1) ? Width : 1;
	if (pos == S)
		cell += (last_cell < cell) ? Width : -1;
	if (pos == L)
		cell += (last_cell < cell) ? 1 : -Width;
	if (pos == J)
		cell += (last_cell == cell - 1) ? -Width : -1;
	return cell;
};

constexpr std::pair<bool, int> is_loop(int start_cell, Poss const &poss, auto &visited) {
	int cell = start_cell;
	int last_cell = start_cell;
	int length = 0;

	while (true) {
		auto [cur_x, cur_y] = XY(cell);
		visited[cur_y][cur_x] = true;
		auto p = find_possibilities(poss, cell);
		auto next_cell = move_one(cell, last_cell, p);
		if (next_cell == cell) {
			// Hit a ., so it's not a loop
			return {false, length};
		}
		length++;
		last_cell = cell;
		cell = next_cell;
		if (cell == start_cell) {
			// found a small loop, abort
			auto [start_x, start_y] = XY(start_cell);
			printf("Found small loop near %d,%d. Len=%d\n", start_x, start_y, length);
			return {true, length};
		}
	}
}

constexpr bool has_small_loops(Poss const &poss) {
	// follow each cell, marking as visited, and reporting failure if it loops
	std::array<std::array<bool, Width>, Height> visited{};
	int num_visited = 0;

	for (auto &row : visited) {
		for (auto &v : row) {
			v = false;
		}
	}

	for (auto y = 0; y < Height; y++) {
		for (auto x = 0; x < Width; x++) {
			if (visited[y][x])
				continue;
			visited[y][x] = true;
			num_visited++;

			if (to_char(poss[y][x]) == '.' || to_char(poss[y][x]) == '#')
				continue;

			auto start_cell = cell_num({x, y});
			// We're on a trace. Follow it. last=cell is fine, doesn't matter which way we move
			auto cell = cell_num({x, y});
			auto last_cell = cell_num({x, y});

			// auto num_unsolved = num_unknown(poss);
			// if (num_unsolved == 0)
			// 	return false;

			if (auto [loop, length] = is_loop(start_cell, poss, visited); loop) {
				if (length >= Width * Height - 1) {
					printf("Solved: %d. Score %ld\n", length, score_map(poss));
				}
				return true;
			}
		}
	}

	return false;
}

void try_each_cell(Poss &poss) {
	viz::init_scan(&poss[0][0], Width, Height, Goal);
	int viz_probe_index = 0;
	// viz: first cell with no possibilities left (where solve() gave up). Only computed when a frame will be shown.
	auto viz_fail_cell = [&poss] {
		for (int c = 0; c < Width * Height; c++) {
			auto [cx, cy] = XY(c);
			if (map[cy][cx] != '#' && find_possibilities(poss, c) == 0)
				return c;
		}
		return -1;
	};

	bool solved = false;
	for (auto y = 0; y < Height && !solved; y++) {
		for (auto x = 0; x < Width && !solved; x++) {
			const auto p = poss[y][x];
			if (to_char(p) == '.') {
				uint8_t win = 0;
				auto win_poss = poss;
				viz::on_probe(cell_num({x, y}), p, ++viz_probe_index);
				for (auto bit = 0; bit < 6 && !solved; bit++) {
					if (p & (1 << bit)) {
						auto try_poss = poss;
						try_poss[y][x] = 1 << bit;
						printf("%d,%d (0x%x): try %c\n", x, y, p, to_char(1 << bit));
						viz::before_trial(&try_poss[0][0]);
						auto res = solve(try_poss);
						solved = res == Done;
						const bool dead_end = res == DeadEnd;
						const bool small_loop = !solved && !dead_end && has_small_loops(try_poss);
						if (solved) {
							win_poss = try_poss;
							printf("Solved! Cost = %ld\n", score_map(try_poss));
							viz::on_solved(&try_poss[0][0], uint8_t(1 << bit), score_map(try_poss));
						} else if (dead_end || small_loop) {
							// didn't work
							// p &= ~(1 << bit);
						} else {
							if (win) {
								printf("%d,%d has multiple possibles\n", y, x);
								win |= (1 << bit);
								// revert
								win_poss = poss;
							} else {
								win_poss = try_poss;
								win |= (1 << bit);
								printf("%d,%d could be %c\n", y, x, to_char(win));
							}
						}
						viz::on_trial(&try_poss[0][0],
									  cell_num({x, y}),
									  uint8_t(1 << bit),
									  solved	 ? viz::TrialSolved :
									  dead_end	 ? viz::TrialDeadEnd :
									  small_loop ? viz::TrialSmallLoop :
												   viz::TrialOk,
									  dead_end && viz::frame_wanted() ? viz_fail_cell() : -1,
									  win);
					}
				}
				if (!solved) {
					if (win) {
						poss = win_poss;
					} else {
						printf("Can't figure out %d,%d,\n", y, x);
					}
				}
				viz::on_verdict(&poss[0][0], cell_num({x, y}), win, poss[y][x]);
			}
		}
	}
	viz::on_finish(viz::Done, &poss[0][0], 0);
	dump(poss);
}

int main() {
	fill_poss(map, poss);

	// Part 1
	auto done = solve(poss);
	auto score = score_map(poss);
	dump(poss);
	printf("Part 1 Score: %ld (%s)\n", score, done ? "done" : "not done");

	// Part 2
	try_each_cell(poss);
	try_each_cell(poss);
	try_each_cell(poss);

	printf("Part 2 Score: %ld\n", score_map(poss));
}

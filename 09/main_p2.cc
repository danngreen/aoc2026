#include "input.hh"

#include <array>
#include <bit>
#include <deque>
#include <string_view>

#ifdef VIZ
#include "viz/viz_solver.hh"
#endif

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

		for (auto y = 0; y < Height; y++) {
			for (auto x = 0; x < Width; x++) {
				auto &row = map[y];
				auto &c = row[x];
				if (c == '#')
					continue;

				// if (to_char(poss[y][x]) == '.') {

				uint8_t possible = find_possibilities(poss, cell_num({x, y}));

				if (possible == 0) {
					printf("Found impossible cell row %d col %d. Solve failed\n", y, x);
					return DeadEnd;
				}

				if (possible != poss[y][x]) {
					poss[y][x] = possible;
					progress = true;
				}
				// }
			}
		}
		if (!progress)
			return Partial;
	}
}

/// Part 2:

/////////////////////////////////////////////////////////////////////
/////////////////////////////////////////////////////////////////////

struct State {
	int cell;
	int last_cell;
	int cells_covered;
	uint8_t trace_to_try;
};

struct SavedState {
	State state;
	Poss poss;
};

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
static_assert(move_one(100, 99, J) == 100 - Width);
static_assert(move_one(100, 100 - Width, J) == 99);

constexpr bool has_small_loops(Poss const &poss) {
	// follow each cell, marking as visited, and reporting failure if it loops
	std::array<std::array<bool, Width>, Height> visited{};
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

			if (to_char(poss[y][x]) == '.' || to_char(poss[y][x]) == '#')
				continue;

			auto start_cell = cell_num({x, y});
			// We're on a trace. Follow it. last=cell is fine, doesn't matter which way we move
			auto cell = cell_num({x, y});
			auto last_cell = cell_num({x, y});
			while (true) {
				auto [cur_x, cur_y] = XY(cell);
				visited[cur_y][cur_x] = true;
				if (x == 3 && y == 3)
					printf(
						"HSL: check %d,%d 0x%x (%c)\n", cur_x, cur_y, poss[cur_y][cur_x], to_char(poss[cur_y][cur_x]));
				auto p = find_possibilities(poss, cell);
				auto next_cell = move_one(cell, last_cell, p);
				if (next_cell == cell) {
					// found a . cell, this is not a loop
					if (x == 3 && y == 3)
						printf("didnt move\n");
					break;
				}
				last_cell = cell;
				cell = next_cell;
				if (cell == start_cell) {
					// found a small loop, abort
					auto [start_x, start_y] = XY(start_cell);
					printf("Found small loop near %d,%d\n", start_x, start_y);
					return true;
				}
			}
		}
	}

	return false;
}

// Follows already laid-down traces from start_cell, and returns end_cell and dir
// follow existing tracks and fill in spots where only one can fit (updates poss)
// stop when we get to a decision
State follow(Poss &poss, State state) {
	const auto orig_state = state;

	while (true) {
		auto [x, y] = XY(state.cell);
		if (to_char(poss[y][x]) == '.') {
			// printf("Decision\n");
			break;
		}
		auto next_cell = move_one(state.cell, state.last_cell, poss[y][x]);
		state.cells_covered++;
		state.last_cell = state.cell;
		state.cell = next_cell;
		if (next_cell == orig_state.cell) { //looped
			// Subtract out the cells counted twice when we looped
			state.cells_covered -= orig_state.cells_covered;
			break;
		}
	}

	// cell now points to an empty cell, with poss telling us what it could be
	// last_cell points to the last filled cell we visited (needed so we don't double back)
	// cells_covered keeps track if we've covered the whole maze yet
	return state;
}

// assume start_cell is a . cell and last_cell is adjacent and filled
bool make_loop(int start_cell, int last_cell, Poss &poss) {
	std::deque<SavedState> todo;
	// push each of the possible directions we could go
	auto push_cell_possibilities = [&todo](Poss &poss, State state) {
		for (auto i = 0u; i < 6; i++) {
			// calc possibilities for this cell and update poss matrix
			uint8_t possible = find_possibilities(poss, state.cell);
			auto [x, y] = XY(state.cell);
			poss[y][x] = possible;
			// push each choice we have
			if (possible & (1 << i)) {
				auto new_state = state;
				new_state.trace_to_try = (1 << i);
				todo.push_front({new_state, poss});
#ifdef VIZ
				viz::on_push(new_state.cells_covered);
#endif
				// printf("Push %d,%d '%c' [%zu]\n", y, x, to_char(new_state.trace_to_try), todo.size());
				if (todo.size() > 60000) {
					printf("Cells covered = %d\n", new_state.cells_covered);
					printf("Too many branches, aborting\n");
#ifdef VIZ
					viz::on_finish(viz::Aborted, &poss[0][0], new_state.cells_covered);
#endif
					abort();
				}
			}
		}
	};

	State state{start_cell, last_cell, 1};

#ifdef VIZ
	viz::init(&poss[0][0], Width, Height, Goal, start_cell, last_cell);
#endif

	push_cell_possibilities(poss, state);

	while (!todo.empty()) {
		auto saved_state = todo.front();
		auto &state = saved_state.state;
		todo.pop_front();
#ifdef VIZ
		viz::on_pop(state.cells_covered);
#endif
		{
			auto [x, y] = XY(state.cell);
			saved_state.poss[y][x] = state.trace_to_try;
			auto [lx, ly] = XY(state.last_cell);
			// printf("Trying %d,%d (from %d,%d), poss %c\n", x, y, lx, ly, to_char(state.trace_to_try));
			// dump(saved_state.poss);
		}

		auto last_state = state;
		state = follow(saved_state.poss, state);
#ifdef VIZ
		viz::on_iter({.grid = &saved_state.poss[0][0],
					  .head = state.cell,
					  .head_from = state.last_cell,
					  .trial = last_state.cell,
					  .trial_from = last_state.last_cell,
					  .depth = state.cells_covered,
					  .trace = last_state.trace_to_try,
					  .todo = (long)todo.size()});
#endif
		// printf("Cells covered = %d\n", saved_state.state.cells_covered);
		if (state.cell == last_state.cell) {
			if (saved_state.state.cells_covered == Goal) {
				printf("Goal\n");
				poss = saved_state.poss;
#ifdef VIZ
				viz::on_finish(viz::Goal, &poss[0][0], saved_state.state.cells_covered);
#endif
				return true;
			} else {
#ifdef VIZ
				viz::on_closed_loop();
#endif
			}
		} else if (solve(saved_state.poss) == DeadEnd || has_small_loops(saved_state.poss)) {
#ifdef VIZ
			viz::on_pruned();
#endif
		} else {
#ifdef VIZ
			auto before = todo.size();
#endif
			push_cell_possibilities(saved_state.poss, state);
#ifdef VIZ
			if (todo.size() == before)
				viz::on_dead_end();
#endif
		}
	}
#ifdef VIZ
	viz::on_finish(viz::Exhausted, &poss[0][0], 0);
#endif
	return false;
}

int main() {
	fill_poss(map, poss);

	// Part 1
	auto done = solve(poss);
	auto score = score_map(poss);
	dump(poss);
	printf("Part 1 Score: %ld (%s)\n", score, done ? "done" : "not done");

	// Part 2
	// make_loop(0, 6, poss);
	make_loop(0, Width, poss);
	// std::deque<Node> todo;
	// check(poss, 0, todo);
}

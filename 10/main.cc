// #include "test_input.hh"
#include "input.hh"
#include <deque>
#include <ranges>

//bit field
enum DIRS : uint8_t { S = 1 << 0, E = 1 << 1, N = 1 << 2, W = 1 << 3, None = 0 };

struct Pos {
	int r;
	int c;
	int moves;
	DIRS dir; // dir we came from

	// auto operator<=>(const Pos &) const = default;
};

constexpr uint8_t valid_dirs(std::span<const std::string_view> reg, int r, int c) {
	uint8_t dirs = 0;
	if (reg[r - 1][c] != '#')
		dirs |= N;
	if (reg[r + 1][c] != '#')
		dirs |= S;
	if (reg[r][c - 1] != '#')
		dirs |= W;
	if (reg[r][c + 1] != '#')
		dirs |= E;
	return dirs;
}

constexpr Pos move_by(Pos pos, DIRS dir) {
	if (dir == N)
		return {pos.r - 1, pos.c, pos.moves + 1, S};
	if (dir == S)
		return {pos.r + 1, pos.c, pos.moves + 1, N};
	if (dir == W)
		return {pos.r, pos.c - 1, pos.moves + 1, E};
	if (dir == E)
		return {pos.r, pos.c + 1, pos.moves + 1, W};
	// didn't move
	pos.dir = None;
	return pos;
}

constexpr auto test_reg = std::to_array<std::string_view>({
	"#####",
	"#...#",
	"#...#",
	"#...#",
	"#####",
});
static_assert(valid_dirs(test_reg, 1, 1) == (E | S));
static_assert(valid_dirs(test_reg, 1, 2) == (W | E | S));
static_assert(valid_dirs(test_reg, 1, 3) == (W | S));
static_assert(valid_dirs(test_reg, 2, 2) == (N | E | W | S));
static_assert(valid_dirs(test_reg, 3, 2) == (N | E | W));
static_assert(valid_dirs(test_reg, 3, 3) == (N | W));

constexpr int solve_bot(std::span<const std::string_view> reg, int bot_i) {
	// doesn't seem to be a lot of branches
	// so we could do BFS or DFS?
	int moves = 0;

	std::deque<Pos> todo;
	//bots always start in row 1, col 1 for their sub-region
	todo.push_front({1, 1 + (GoalCol(reg) + 1) * bot_i, 0, None});

	while (!todo.empty()) {
		auto here = todo.front();
		todo.pop_front();
		// printf("At r%d,c%d with %d moves, came from %x\n", here.r, here.c, here.moves, here.dir);
		if (reg[here.r][here.c] == 'S') {
			printf("At goal with %d moves\n", here.moves);
			moves = std::min(moves == 0 ? here.moves : moves, here.moves);
			continue;
		}

		auto dirs = valid_dirs(reg, here.r, here.c);
		for (auto d = 0; d < 4; d++) {
			// Skip if dir not valid or it's the dir we came from
			auto dir = 1 << d;
			if (!(dirs & dir) || here.dir == dir)
				continue;

			// Make the move
			auto next = move_by(here, DIRS(dir));

			// record this so we can branch back later
			todo.push_front(next);
		}
	}

	return moves;
}

constexpr int solve_region(std::span<const std::string_view> reg) {
	int sum = 0;
	for (int bot_i : std::views::iota(0, NumRobots(reg))) {
		sum += solve_bot(reg, bot_i);
	}
	return sum;
}

int solve_tandem_region(std::span<const std::string_view> reg) {
	int moves = 0;
	// same as solve_bot, but:
	// keep track of all bots pos in the todo stack: int r[max], c[max], moves, Pos(?)
	// there's no "dir we came from" because we might want to go EW in order to line bots up
	// So how do we keep from oscillating? Store prev pos for all bots?
	// if any bot can move in a dir, it's valid:
	// valid_dirs(here.r[bot1], here.c[bot1]) | valid_dirs(here.r[bot2], here.c[bot2]) | ...
	return moves;
}

int main() {
	long product = 1;
	for (auto &reg : regions) {
		printf("Region: \n");
		product *= solve_region(reg);
	}

	printf("Part 1: %ld\n", product);
}

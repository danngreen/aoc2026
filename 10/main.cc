// #include "test_input.hh"
#include "input.hh"
#include "term.hh"
#include <cstdlib>
#include <deque>
#include <ranges>
#include <set>

//bit field because I like bitfields
enum DIRS : uint8_t { S = 1 << 0, E = 1 << 1, N = 1 << 2, W = 1 << 3, None = 0 };

struct BranchPos {
	int r;
	int c;
	int moves;
	DIRS dir; // dir we came from (instead of keeping track of visited cells)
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

constexpr BranchPos move_by(std::span<const std::string_view> reg, BranchPos pos, DIRS dir) {
	if (dir == N)
		return {pos.r - 1, pos.c, pos.moves + 1, S};
	if (dir == S)
		return {pos.r + 1, pos.c, pos.moves + 1, N};
	if (dir == W)
		return {pos.r, pos.c - 1, pos.moves + 1, E};
	if (dir == E)
		return {pos.r, pos.c + 1, pos.moves + 1, W};

	// else it didn't move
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
	int moves = 0;

	std::deque<BranchPos> todo;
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
			auto next = move_by(reg, here, DIRS(dir));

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

///////////////////////////
// Part 2
// This works but is slow 1-2min.
// Improvement: first solve for each robot and make a map
// with a value in each cell saying how far we are from the optimal route.
// Then use a priority queue instead of a deque, giving each entry a
// score (priority) based on the value for the cell in that map.
// Make some threshold, below which we drop the worst entries
// That way we don't waste time exploring known dead-ends.
//////////////////////////

struct Pos {
	int r;
	int c;

	// This give us std::less<Pos> so we can use std::set<std::array<Pos, N>>
	auto operator<=>(const Pos &) const = default;
};

template<size_t NumBots>
struct PosTandem {
	std::array<Pos, NumBots> pos;
	int moves;
};

constexpr Pos move_if_valid(std::span<const std::string_view> reg, Pos pos, DIRS dir) {
	auto valid = valid_dirs(reg, pos.r, pos.c);

	if (dir == N && (valid & N))
		return {pos.r - 1, pos.c};
	if (dir == S && (valid & S))
		return {pos.r + 1, pos.c};
	if (dir == W && (valid & W))
		return {pos.r, pos.c - 1};
	if (dir == E && (valid & E))
		return {pos.r, pos.c + 1};

	return pos;
}

template<int NumBots>
int solve_tandem_region(std::span<const std::string_view> reg) {
	int moves = 0;

	std::deque<PosTandem<NumBots>> todo;

	std::set<std::array<Pos, NumBots>> visited;

	//bots always start in row 1, col 1 for their sub-region
	PosTandem<NumBots> start;
	for (auto i = 0; i < NumBots; i++) {
		start.pos[i] = {1, 1 + (GoalCol(reg) + 1) * i};
	}
	start.moves = 0;
	todo.push_front(start);
	visited.insert(start.pos);

	while (!todo.empty()) {
		auto here = todo.front();
		todo.pop_front();

		// Visualize positions in terminal
		// log_bots(reg, here, todo.size());

		int bots_at_goal = 0;
		for (auto i = 0; i < NumBots; i++) {
			if (reg[here.pos[i].r][here.pos[i].c] == 'S') {
				bots_at_goal++;
			}
		}
		if (bots_at_goal == NumBots) {
			// printf("All bots at goal!\n");
			return here.moves;
		}

		// Queue valid directions
		// If *any* bot can move in a direction, then it's valid
		uint8_t dirs = 0;
		for (auto i = 0; i < NumBots; i++) {
			dirs |= valid_dirs(reg, here.pos[i].r, here.pos[i].c);
		}

		for (auto d = 0; d < 4; d++) {
			auto dir = 1 << d;
			if (!(dirs & dir))
				continue;

			// Calculate each possible move
			PosTandem<NumBots> next;
			next.moves = here.moves + 1;
			for (auto i = 0; i < NumBots; i++) {
				next.pos[i] = move_if_valid(reg, {here.pos[i].r, here.pos[i].c}, DIRS(dir));
			}

			// Queue the move (BFS) if it's not something we aleady tried
			if (!visited.contains(next.pos)) {
				todo.push_back(next);
				visited.insert(next.pos);
			}
		}
	}

	return moves;
}

int main() {
	long product = 1;
	for (auto &reg : regions) {
		printf("Region: \n");
		product *= solve_region(reg);
	}
	printf("Part 1: %ld\n", product);

	product = 1;

	// Need g++-16 to use this:
	template for (constexpr auto i : std::views::iota(0zu, regions.size())) {
		printf("Region %zu:\n", i + 1);
		auto moves = solve_tandem_region<NumRobots(regions[i])>(regions[i]);
		printf("Moves: %d\n", moves);
		product *= moves;
	}

	// Otherwise can do a messy-looking index_sequence thing.
	// but it's more readable just to do this:
	// {
	// 	printf("Region 1: \n");
	// 	auto moves = solve_tandem_region<NumRobots(region1)>(region1);
	// 	printf("Moves: %d\n", moves);
	// 	product *= moves;
	// }
	// {
	// 	printf("Region 2: \n");
	// 	auto moves = solve_tandem_region<NumRobots(region2)>(region2);
	// 	printf("Moves: %d\n", moves);
	// 	product *= moves;
	// }
	// {
	// 	printf("Region 3: \n");
	// 	auto moves = solve_tandem_region<NumRobots(region3)>(region3);
	// 	printf("Moves: %d\n", moves);
	// 	product *= moves;
	// }
	// {
	// 	printf("Region 4: \n");
	// 	auto moves = solve_tandem_region<NumRobots(region4)>(region4);
	// 	printf("Moves: %d\n", moves);
	// 	product *= moves;
	// }
	// {
	// 	printf("Region 5: \n");
	// 	auto moves = solve_tandem_region<NumRobots(region5)>(region5);
	// 	printf("Moves: %d\n", moves);
	// 	product *= moves;
	// }

	printf("Test Part 2: %ld\n", product);
}

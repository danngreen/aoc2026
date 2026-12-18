#include "regions.hh"
#include <array>

constexpr auto region1 = std::to_array<std::string_view>({
	"###################",
	"#@#...#@....#@....#",
	"#.#.#.#.###.#.#####",
	"#...#.#.#.#.#.#...#",
	"#.#####.#.#.#.#.#.#",
	"#....S#...#S#...#S#",
	"###################",
});
static_assert(NumRobots(region1) == 3);
static_assert(region1[GoalRow(region1)][GoalCol(region1)] == 'S');
static_assert(region1[GoalRow(region1)][GoalCol(region1, 0)] == 'S');
static_assert(region1[GoalRow(region1)][GoalCol(region1, 1)] == 'S');
static_assert(region1[GoalRow(region1)][GoalCol(region1, 2)] == 'S');

constexpr auto region2 = std::to_array<std::string_view>({
	"#########################",
	"#@..#.#@....#@..#.#@....#",
	"#.###.#.#####.#.#.#####.#",
	"#.....#.#...#.#.#.#.#...#",
	"#####.#.#.###.###.#.#.###",
	"#....S#....S#....S#....S#",
	"#########################",
});
static_assert(NumRobots(region2) == 4);
static_assert(region2[GoalRow(region2)][GoalCol(region2)] == 'S');

constexpr auto region3 = std::to_array<std::string_view>({
	"#########################",
	"#@..#...#@....#.#@......#",
	"#.#.#.#.#.#####.#.#.#####",
	"#.#...#.#.#.....#.#.....#",
	"#.#######.#.###.#.#####.#",
	"#...#...#.#...#.#.#...#.#",
	"#.#.#.###.###.#.#.###.#.#",
	"#.#....S#.....#S#...#..S#",
	"#########################",
});
static_assert(NumRobots(region3) == 3);
static_assert(region3[GoalRow(region3)][GoalCol(region3)] == 'S');

constexpr auto regions = std::array<std::span<const std::string_view>, 3>{region1, region2, region3};

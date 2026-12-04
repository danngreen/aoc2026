#include "input.hh"
#include <algorithm>
#include <array>
#include <cstdio>
#include <span>
#include <string_view>

int main() {

	constexpr auto count_squares = [](std::span<const std::string_view> map, int sq_sz) {
		const int w = map.size();
		int count{};
		for (auto x = 0; x < (w - sq_sz); x++) {
			for (auto y = 0; y < (w - sq_sz); y++) {
				if (map[y][x] == '#' && map[y + sq_sz][x] == '#' && map[y][x + sq_sz] == '#' &&
					map[y + sq_sz][x + sq_sz] == '#')
					count++;
			}
		}
		return count;
	};

	constexpr auto count_all_squares = [=](std::span<const std::string_view> map) {
		int count{};
		for (auto sq_sz = 1; sq_sz < map.size(); sq_sz++) {
			count += count_squares(map, sq_sz);
		}
		return count;
	};

	constexpr std::array map1 = {
		std::string_view{"#.#.#"},
		std::string_view{"....."},
		std::string_view{"#.#.#"},
		std::string_view{"....."},
		std::string_view{"#.#.#"},
	};

	static_assert(count_squares(map1, 1) == 0);
	static_assert(count_squares(map1, 2) == 4);
	static_assert(count_squares(map1, 3) == 0);
	static_assert(count_squares(map1, 4) == 1);
	static_assert(count_squares(map1, 5) == 0);
	static_assert(count_all_squares(map1) == 5);

	printf("Part 1: %d\n", count_all_squares(map));

	/*
M=1,N=0  (spans 0 to +1,0 to +1)
o#
##

M=1,N=1 (spans -1 to +1, 0 to +2)
.o.
#.#
.#.

M=1,N=2 (spans -2 to +1, 0 to +3)
..o.
#...
...#
.#..

1,3 (spans -3 to +1, 0 to + 4)
...o.
#....
.....
....#
.#...

3,1 (spans -1 to +3, 0 to +4)
.o...
....#
.....
#....
...#.

M,N spans x:-N to +M, y:0 to (M+N)


For a cell at x,y, try M=[1..limitM) N=[0..limitN)
y+M+N < height  N < height - y - M,   M < height - y - N
x - N >= 0      N <= x
x + M < width   M < width - x
limitM = width - x   maxM = width - x -1
limitN = min(x + 1, h - y - M)   maxN = min(x,  h - y - M - 1)

points to try:
x,     y
x+M,   y+N
x+M-N, y+N+M
x-N,   y+M

thus:
M < w - x
N < h - y
N <= x
N+M < h - y
M-N < w - x
N-M >= x
*/

	constexpr auto count_rot_squares = [](std::span<const std::string_view> map) {
		int count = 0;

		int width = map[0].length();
		int height = map.size();

		for (int x = 0; x < width; x++) {
			for (int y = 0; y < height; y++) {
				// min(w - x, ..) limits to tthe right edge
				// min(.., h - y) limits to the bottom
				// Start at 1 because a 0-sized square is just a point
				for (int M = 1; M < std::min(width - x, height - y); M++) {
					// max(1, ..) because we always should try N=0
					// min(x+1,..) limits to the left edge
					// min(.., h - y - M) limits to the bottom edge
					for (int N = 0; N < std::max(1, std::min(x + 1, height - y - M)); N++) {
						if (map[y][x] == '#' && map[y + N][x + M] == '#' && map[y + N + M][x + M - N] == '#' &&
							map[y + M][x - N] == '#')
							count++;
					}
				}
			}
		}
		return count;
	};

	{
		// x=1,y=0,M=1,N=1
		constexpr std::array rmap = {
			std::string_view{".#..."},
			std::string_view{"#.#.."},
			std::string_view{".#..."},
			std::string_view{"....."},
			std::string_view{"....."},
		};
		static_assert(count_rot_squares(rmap) == 1);
	}
	{
		// x=2,y=1,M=2,N=1
		constexpr std::array rmap = {
			std::string_view{"....."},
			std::string_view{"..#.."},
			std::string_view{"....#"},
			std::string_view{".#..."},
			std::string_view{"...#."},
		};
		static_assert(count_rot_squares(rmap) == 1);
	}

	printf("Part 2: %d\n", count_rot_squares(map));
}

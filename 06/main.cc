#include "input.hh"
#include <map>
#include <set>
#include <util/fixed_vector.hh>
#include <vector>

int main() {
	// Corner: has 2 conns
	// Edge: has 3 conns
	// Interior: has 4 conns
	//
	// 0. Create a list of all nodes, and what each is connected to
	// 1. Find the corners (easy, just look for nodes with exactly 2 connections).
	// 2. Get the rop edge:
	//    Start at one corner and scan its connections, always staying on edge nodes and not doubling-back.
	//    When we hit another corner, we now know the entire top edge.
	// 3. Use the top edge to determine the next row
	// 4. Use the last two rows to determine the next row, and repeat until we get to the row we want (middle)

	// Bi-directional map of each node to all its connected nodes
	auto make_graph = [](std::span<const Conn> conns) {
		std::map<int, FixedVector<int, 4>> graph;

		for (auto &p : conns) {
			graph[p.p0].push_back(p.p1);
			graph[p.p1].push_back(p.p0);

			if (p.p2) {
				graph[p.p0].push_back(p.p2);
				graph[p.p2].push_back(p.p0);
			}
			if (p.p3) {
				graph[p.p0].push_back(p.p3);
				graph[p.p3].push_back(p.p0);
			}
			if (p.p4) {
				graph[p.p0].push_back(p.p4);
				graph[p.p4].push_back(p.p0);
			}
			//
		}
		return graph;
	};

	// Determine corners
	auto find_corners = [](auto &graph) {
		FixedVector<int, 5> corners; //5 so we can detect malformed data with > 4 corners
		for (auto &g : graph) {
			if (g.second.size() == 2) {
				corners.push_back(g.first);
				printf("corner: %d -> %d %d\n", g.first, g.second[0], g.second[1]);
			}
		}
		return corners;
	};

	// Returns a row filled with nodes from corner to corner
	auto corner_to_corner = [](auto &graph, int start_corner, int dir) {
		std::vector<int> out;

		// Start at the next node after the corner, in direction `dir`
		int last = start_corner;
		int cur = graph[start_corner][dir];
		out.push_back(start_corner);

		while (true) {
			out.push_back(cur);

			int next = 0;
			if (graph[cur].size() == 2) {
				// Found corner
				break;
			}
			for (auto &n : graph[cur]) {
				if (n == last)
					continue; // don't go back
				if (graph[n].size() == 4)
					continue; // don't go to an interior node
				next = n;
			}

			if (!next) {
				printf("Not rectangular: each edge must connect to at least one other edge or corner\n");
				break;
			}

			last = cur;
			cur = next;
		}

		return out;
	};

	//returns the next row (under `row`)
	//last_row is the row above `row` if that exists. Otherwise it's size() == 0
	auto make_row = [](auto &graph, std::span<const int> row, std::span<const int> last_row) {
		std::vector<int> next_row;
		next_row.resize(row.size(), 0);

		int pos = 0;

		while (pos < row.size()) {
			int cur = row[pos];

			// Find the node below the current node in `row`.
			// Check all the connections and skip the node that's above (last_row),
			// and the node in `row` to the left/right.
			// Then all that remains is the node below
			int next = 0;
			for (auto n : graph[cur]) {
				// Not the node above (if there is a row above)
				if (last_row.size() && n == last_row[pos])
					continue;
				// Not the node to the left (if there is one)
				if (pos > 0 && n == row[pos - 1])
					continue;
				// Not the node to the right (if there is one)
				if ((pos + 1) < row.size() && n == row[pos + 1])
					continue;
				// Remaining node must be below in `next_row`
				next = n;
			}

			if (!next) {
				printf("last_row ended too soon\n");
				return next_row;
			}

			next_row[pos] = next;
			pos++;
		}
		return next_row;
	};

	//////////////

	/*
	Test Data
	1  2  3  4 60
	5  6  7  8 70 
	9  10 11 12 80
	13 14 15 16 90
	20 30 40 50 100
	*/
	{
		std::array conns = std::to_array<Conn>({
			{1, 2, 5},	  {2, 6, 3},	{3, 4, 7},	  {4, 8, 60},	{5, 6, 9},	  {6, 7, 10},
			{7, 8, 11},	  {8, 12, 70},	{9, 10, 13},  {10, 11, 14}, {11, 12, 15}, {12, 16, 80},
			{13, 14, 20}, {14, 15, 30}, {15, 16, 40}, {16, 50, 90}, {20, 30},	  {30, 40},
			{40, 50},	  {50, 100},	{60, 70},	  {70, 80},		{80, 90},	  {90, 100},
		});

		auto graph = make_graph(conns);

		auto corners = find_corners(graph);

		std::vector<int> row;
		std::vector<int> last_row;

		// First row:
		row = corner_to_corner(graph, corners[0], 0);
		auto width = row.size();

		for (auto i = 0; i < width / 2; i++) {
			auto next_row = make_row(graph, row, last_row);

			last_row = row;
			row = next_row;
		}
		printf("Test data center: %d\n", row[width / 2]);
	}
	/////////////

	auto graph = make_graph(conns);
	auto corners = find_corners(graph);

	if (corners.size() != 4) {
		printf("Not 4 corners: data is malformed\n");
		return -1;
	}

	std::vector<int> row;
	std::vector<int> last_row;

	// First row:
	row = corner_to_corner(graph, corners[0], 0);
	auto width = row.size();

	for (auto i = 0; i < width / 2; i++) {
		auto next_row = make_row(graph, row, last_row);

		last_row = row;
		row = next_row;
	}

	printf("Part 1: %d\n", row[width / 2]);
};

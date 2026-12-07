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
	// Start at a corner node.
	// Repeat:
	//   Follow any of the current node's connections that has 2 or 3 conns
	//   If that node is an edge, then move to that node and repeat
	//   If that node is a corner, we're done. The number of iterations is the width/height
	//
	// Repeat for the final corner node's other connection to get the height and the corner opposite to the original.
	// Repeat again using the opposite corner to get the 4th corner (opposite the 2nd)
	//
	// Then we could find the midpoint on each side (w/2 steps along edges)
	// Then we explore from a midpoint, until we find a path that's width wide and ends up at the opposite endpoint.
	/// But that will be computationally expensive... is there some other way? Find points that are farthest from any corner?

	// Or:
	// Given the width/height, the distance from the center to each corner should be (w-1)/2 + (h-1)/2
	// For each node, trace all paths and stop if you reach a corner (win) or the diagonal length (lose) or a node we already tried (lose)
	// The center node is the one that can reach all four corners.

	// Or:
	// Given the w/h and knowledge of top/left/right/bottom edges:
	// For each node, trace all paths and stop if you reach an edge in exactly (w-1)/2 or (h-1)/2 moves (win),
	// or if you go > max((w-1)/2, (h-1)/2), or if you step on a node already travelled
	// The center node is the one that can reach all four edges in the correct number of moves

	// Say diag len = 40
	// Then each point checks 4=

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
		FixedVector<int, 5> corners; //5 so we can detect > 4 corners
		for (auto &g : graph) {
			if (g.second.size() == 2) {
				corners.push_back(g.first);
				printf("corner: %d -> %d %d\n", g.first, g.second[0], g.second[1]);
			}
		}
		return corners;
	};

	// Determine width from start_corner in direction `dir` (0 or 1)
	// to another corner, along edge nodes only
	auto corner_to_corner = [](auto &graph, int start_corner, int dir) {
		// Start at the next node after the corner, in direction `dir`
		int last = start_corner;
		int cur = graph[start_corner][dir];
		int length = 2; //corner + first node = 2

		while (true) {
			int next = 0;
			if (graph[cur].size() == 2) {
				// Found corner
				return length;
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
				return -1;
			}

			last = cur;
			cur = next;
			length++;
		}

		return length;
	};

	auto find_midpoint = [=](auto &graph, int start_corner, int dir, int width) {
		// Start at the next node after the corner, in direction `dir`
		int last = start_corner;
		int cur = graph[start_corner][dir];
		int length = 2; //corner + first node = 2

		while (true) {
			int next = 0;
			for (auto &n : graph[cur]) {
				if (n == last)
					continue; // don't go back
				if (graph[n].size() == 4)
					continue; // don't go to an interior node
				next = n;
			}

			last = cur;
			cur = next;
			if (length == (width - 1) / 2) {
				// Found midpoint
				return cur;
			}
			length++;
		}

		return 0; //no midpoint, error
	};

	// This works, but is very slow
	auto can_reach = [](auto &graph, int start, int end, int target_dist) {
		// See if we can reach end from start, going only target_dist steps
		struct PathNode {
			int node;
			int dist;
		};
		std::vector<PathNode> nodes; //deque is more efficient?
		std::vector<int> path_lengths;

		nodes.push_back({start, 0});

		while (!nodes.empty()) {
			auto [cur, dist] = nodes.back();
			nodes.pop_back();
			// printf("%d (%d) [%zu nodes queued]\n", cur, dist, nodes.size());
			if (cur == end) { //found it!
				return true;
			}

			for (auto next : graph[cur]) {
				if (dist < target_dist)
					nodes.push_back({next, dist + 1});
			}
		}

		return false;
	};
	//////////////

	/*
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
		// for (auto &g: graph)
		// 	printf("%d: %d %d %d %d\n", g.first, g.second[0], g.second[1], g.second[2], g.second[3]);

		auto corners = find_corners(graph);
		auto width = corner_to_corner(graph, corners[0], 0);
		auto height = corner_to_corner(graph, corners[0], 1);
		auto target_dist = (width - 1) / 2 + (height - 1) / 2;
		printf("Target dist: %d\n", target_dist);

		std::set<int> midpoints;
		midpoints.insert(find_midpoint(graph, corners[0], 0, width));
		midpoints.insert(find_midpoint(graph, corners[0], 1, width));
		midpoints.insert(find_midpoint(graph, corners[1], 0, width));
		midpoints.insert(find_midpoint(graph, corners[1], 1, width));
		midpoints.insert(find_midpoint(graph, corners[2], 0, width));
		midpoints.insert(find_midpoint(graph, corners[2], 1, width));

		printf("found %zu mids:\n", midpoints.size());

		// auto corner = 1;
		// auto start = 10;

		// for (auto &g : graph) {
		// 	// Only test interior nodes
		// 	if (g.second.size() != 4)
		// 		continue;

		// 	int correct_dist_from_corner = 0;
		// 	for (auto corner : corners) {
		// 		if (find_min_distance(graph, g.first, corner, target_dist)) {
		// 			printf("%d -> %d = %d\n", g.first, corner, target_dist);
		// 			correct_dist_from_corner++;
		// 		}
		// 	}
		// 	if (correct_dist_from_corner == 4) {
		// 		printf("Part 1: %d\n", g.first);
		// 		break;
		// 	}
		// }
		// return 0;
	}
	/////////////

	auto graph = make_graph(conns);
	auto corners = find_corners(graph);

	if (corners.size() != 4) {
		printf("Not 4 corners: data is malformed\n");
		return -1;
	}

	auto width = corner_to_corner(graph, corners[0], 0);
	auto height = corner_to_corner(graph, corners[0], 1);
	printf("0-1 Width %d\n", width);
	printf("0-2 height %d\n", height);

	if (((width % 2) == 0) || ((height % 2) == 0)) {
		printf("Not an odd number wide or high: no center node\n");
		return -1;
	}

	std::set<int> midpoints;
	midpoints.insert(find_midpoint(graph, corners[0], 0, width));
	midpoints.insert(find_midpoint(graph, corners[0], 1, width));
	midpoints.insert(find_midpoint(graph, corners[1], 0, width));
	midpoints.insert(find_midpoint(graph, corners[1], 1, width));
	midpoints.insert(find_midpoint(graph, corners[2], 0, width));
	midpoints.insert(find_midpoint(graph, corners[2], 1, width));
	midpoints.insert(find_midpoint(graph, corners[3], 0, width)); //not necessary
	midpoints.insert(find_midpoint(graph, corners[3], 1, width)); //not necessary

	printf("found %zu mids:\n", midpoints.size());
	for (auto m : midpoints)
		printf("  mid: %d\n", m);

	// auto target_dist = (width - 1) / 2 + (height - 1) / 2;

	for (auto &g : graph) {
		// Only test interior nodes
		if (g.second.size() != 4)
			continue;

		int correct_dist_from_corner = 0;
		for (auto m : midpoints) {
			if (can_reach(graph, g.first, m, (width - 1) / 2)) {
				printf("%d -> %d = %d\n", g.first, m, (width - 1) / 2);
				correct_dist_from_corner++;
			}
		}
		// 	if (correct_dist_from_corner == 4) {
		// 		printf("Part 1: %d\n", g.first);
		// 		break;
		// 	}

		// RUN ONCE
		break;
	}
};

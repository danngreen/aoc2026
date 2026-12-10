#include "util/overloaded.hh"
#include "util/zip.hh"
#include <cstdio>
#include <iostream>
#include <map>

#include <Eigen/Core>
#include <Eigen/LU>

#include "input.hh"
// #include "instr.hh"
// #include <array>

// constexpr std::array clues = std::to_array<Clue>({
// 	{"A", IsAt{10606, 13707}},
// 	{"B", IsOffset{+17, -161, "A"}},
// 	{"C", IsOffset{-91, +60, "D"}},
// 	{"E", IsAt{10379, 13888}},
// 	{"G", IsOffset{+0, -0, "H"}},
// 	{"SHOVEL", IsBetween{"F", "C"}},
// 	{"F", IsAt{9960, 13817}},
// 	{"D", IsBetween{"E", "B"}},
// });

// constexpr std::array clues = std::to_array<Clue>({
// 	{"FPH", IsAt{-8165.5, -5684.5}},
// 	{"THHPP", IsAt{-8218, -5777.5}},
// 	{"WR", IsAt{-8246.5, -5992.5}},
// 	{"THHPP", IsBetween{"FPH", "QHQV"}},
// 	{"THHPP", IsBetween{"QHQV", "C"}},
// 	{"WR", IsBetween{"C", "X"}},
// });

int main() {
	// [name] -> id
	std::map<std::string_view, int> id;
	for (auto i = 0; auto const &clue : clues) {

		if (!id.contains(clue.name))
			id[clue.name] = i++;

		std::visit(overloaded{
					   [&i, &clue, &id](IsOffset const &p) {
						   if (!id.contains(p.n1))
							   id[p.n1] = i++;
					   },
					   [&clue, &id](IsAt const &p) {
						   // no additional names
					   },
					   [&i, &clue, &id](IsBetween const &p) {
						   if (!id.contains(p.n1))
							   id[p.n1] = i++;
						   if (!id.contains(p.n2))
							   id[p.n2] = i++;
					   },
				   },
				   clue.ins);
	}

	// for (auto const &idi : id) {
	// 	printf("%s: %d\n", idi.first.data(), idi.second);
	// }

	// x = a^-1 * bx
	// y = a^-1 * by
	Eigen::MatrixXd a(id.size(), id.size());
	Eigen::VectorXd bx(id.size());
	Eigen::VectorXd by(id.size());

	printf("Discrete ids: %zu\n", id.size());

	int row = 0;

	for (auto const &clue : clues) {
		std::visit(overloaded{
					   [&a, &bx, &by, &clue, &id, &row](IsOffset const &p) {
						   // n = n1 + {px, py}
						   // n - n1 = {px, py}
						   //        n           n1
						   // 0 0 .. 1 .. 0 0 .. -1 .. 0
						   a(row, id[clue.name]) = 1;
						   a(row, id[p.n1]) = -1;
						   bx(row) = p.x;
						   by(row) = p.y;
						   row++;
					   },
					   [&a, &bx, &by, &clue, &id, &row](IsAt const &p) {
						   // n = {px, py}
						   //         n
						   // 0 0 ... 1 ... 0 0   =  p.x, p.y
						   a(row, id[clue.name]) = 1;
						   bx(row) = p.x;
						   by(row) = p.y;
						   row++;
					   },
					   [&a, &bx, &by, &clue, &id, &row](IsBetween const &p) {
						   // n = (n1 + n2) / 2
						   // n - 0.5*n1 - 0.5*n2 = 0
						   // 2*n - n1 - n2 = 0
						   a(row, id[clue.name]) = 2;
						   a(row, id[p.n1]) = -1;
						   a(row, id[p.n2]) = -1;
						   bx(row) = 0;
						   by(row) = 0;
						   row++;
					   },
				   },
				   clue.ins);
	}
	printf("%d rows\n", row);

	Eigen::FullPivLU<Eigen::MatrixXd> lu(a);
	if (!lu.isInvertible()) {
		printf("not invertble\n");
	}

	Eigen::VectorXd x = lu.solve(bx);
	Eigen::VectorXd y = lu.solve(by);

	// Problem: we have 891 IDs (unknowns)
	// but only 801 clues (matrix rows)
	// libeigen lets us solve for just one row!
	printf("Part 1: SHOVEL is at %g,%g\n", x[id["SHOVEL"]], y[id["SHOVEL"]]);
	printf("Part 2: X is at %g,%g\n", x[id["X"]], y[id["X"]]);

	// int i = 0;
	// for (auto [xi, yi] : zip(x, y)) {
	// 	auto nm = std::ranges::find_if(id, [i](const auto &pair) { return pair.second == i; });
	// 	printf("%s,%g,%g\n", nm->first.data(), xi, yi);
	// 	i++;
	// }
};

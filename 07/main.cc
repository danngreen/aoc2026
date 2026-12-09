#include "util/overloaded.hh"
#include "util/zip.hh"
#include <cstdio>
#include <iostream>
#include <map>

#include <Eigen/Core>
#include <Eigen/LU>

// #include "input.hh"
#include "instr.hh"
#include <array>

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

	{"THHPP", IsBetween{"FPH", "QHQV"}},
	{"THHPP", IsBetween{"QHQV", "C"}},
	{"WR", IsBetween{"C", "X"}},

int main() {
	// [name] -> id
	std::map<std::string_view, int> id;
	for (auto i = 0; auto const &clue : clues) {

		if (!id.contains(clue.name)) { id[clue.name] = i++; }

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

	// id["C"] = id.size();
	// id["X"] = id.size();
	// id["QHQV"] = id.size();

	for (auto const &idi : id) { printf("%s: %d\n", idi.first.data(), idi.second); }

	Eigen::MatrixXd a(id.size(), id.size());
	Eigen::VectorXd bx(id.size());
	Eigen::VectorXd by(id.size());

	printf("Discrete points: %zu\n", id.size());

	// x = a^-1 * bx
	// y = a^-1 * by

	for (auto const &clue : clues) {
		std::visit(overloaded{
					   [&a, &bx, &by, &clue, &id](IsOffset const &p) {
						   // n = n1 + {px, py}
						   // n - n1 = {px, py}
						   //        n           n1
						   // 0 0 .. 1 .. 0 0 .. -1 .. 0
						   a(id[clue.name], id[clue.name]) = 1;
						   a(id[clue.name], id[p.n1]) = -1;
						   // a(id[p.n1], id[clue.name]) = -1;
						   bx(id[clue.name]) = p.x;
						   by(id[clue.name]) = p.y;
					   },
					   [&a, &bx, &by, &clue, &id](IsAt const &p) {
						   // n = {px, py}
						   //         n
						   // 0 0 ... 1 ... 0 0   =  p.x, p.y
						   a(id[clue.name], id[clue.name]) = 1;
						   bx(id[clue.name]) = p.x;
						   by(id[clue.name]) = p.y;
					   },
					   [&a, &bx, &by, &clue, &id](IsBetween const &p) {
						   // n = (n1 + n2) / 2
						   // n - 0.5*n1 - 0.5*n2 = 0
						   // 2*n - n1 - n2 = 0
						   a(id[clue.name], id[clue.name]) = 1;
						   a(id[clue.name], id[p.n1]) = -0.5;
						   a(id[clue.name], id[p.n2]) = -0.5;
						   // a(id[p.n1], id[clue.name]) = -0.5;
						   // a(id[p.n2], id[clue.name]) = -0.5;
						   bx(id[clue.name]) = 0;
						   by(id[clue.name]) = 0;
					   },
				   },
				   clue.ins);
	}

	Eigen::FullPivLU<Eigen::MatrixXd> lu(a);
	if (!lu.isInvertible()) {
		printf("not invertble\n");

		std::cout << a << "\n";
		std::cout << bx << "\n";
		std::cout << by << "\n";
		return -1;
	}
	Eigen::VectorXd x = lu.solve(bx);

	Eigen::FullPivLU<Eigen::MatrixXd> lu2(a);
	Eigen::VectorXd y = lu2.solve(by);

	int i = 0;
	for (auto [xi, yi] : zip(x, y)) {
		auto nm = std::ranges::find_if(id, [i](const auto &pair) { return pair.second == i; });
		printf("%s,%g,%g\n", nm->first.data(), xi, yi);
		i++;
	}
};

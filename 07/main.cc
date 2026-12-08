#include "input.hh"
#include "util/overloaded.hh"
#include <map>
#include <ranges>
#include <vector>

int main() {

	struct Loc {
		int x;
		int y;
	};

	std::map<std::string_view, Loc> locs;

	// Insight:
	// if (A IsBetween B and C) AND (A IsBetween B and D) -> then C IsSame D
	// ... can swap B/C and can swap B/D
	// if (A IsBetween B and C) AND (D IsBetween B and C) -> then A IsSame D
	//
	// if (A IsBetween B and C) AND (B IsBetween C and D) ->
	// If I know D and A, I can get B and C:
	// C = (A-D)/3 + A
	// B = A - (A-D)/3
	//    D---.---B---A---C

	// if (A IsBetween B and C) AND (D IsBetween A and B) ->
	// If I know D and C, I can get A and B:
	//    B-D-A---C

	// if (A IsBetween B and C) AND (B IsBetween A and D) ->
	// If I know D and C, I can deduce B and A, but not directly yet:
	//    D---B---A---C

	std::vector<Clue> isbetween_trans_clues;
	for (auto *clue = clues.begin(); clue < clues.end(); clue++) {
		if (auto *p = std::get_if<IsBetween>(&clue->ins)) {
			// See if there's another IsBetween for this clue (after this one)
			for (auto *clue2 = std::next(clue); clue2 < clues.end(); clue2++) {
				if (auto *p2 = std::get_if<IsBetween>(&clue2->ins)) {

					// if (A IsBetween B and C) AND (A IsBetween B and D) -> then C IsSame D
					if (clue2->name == clue->name) {
						// Check if A or B are the same in both clues
						if (p->a == p2->a && p->b != p2->b)
							isbetween_trans_clues.emplace_back(p->b, IsSame{p2->b});
						if (p->b == p2->b && p->a != p2->a)
							isbetween_trans_clues.emplace_back(p->a, IsSame{p2->a});
						if (p->a == p2->b && p->b != p2->a)
							isbetween_trans_clues.emplace_back(p->b, IsSame{p2->a});
						if (p->b == p2->a && p->a != p2->b)
							isbetween_trans_clues.emplace_back(p->a, IsSame{p2->b});
					}

					// if (A IsBetween B and C) AND (D IsBetween B and C) -> then A IsSame D
					else if (p->a == p2->a && p->b == p2->b)
					{
						isbetween_trans_clues.emplace_back(clue->name, IsSame{clue2->name});
					}
				}
			}
		}
	}

	for (auto c : isbetween_trans_clues) {
		printf("%s is same as %s\n", c.name.data(), std::get_if<IsBetween>(&c.ins)->a.data());
	}

	std::vector<Clue> all_clues;
	all_clues.append_range(clues);
	all_clues.append_range(isbetween_trans_clues);

	bool progress = true;
	while (progress && (locs.size() < clues.size())) {
		progress = false;

		for (auto const &clue : all_clues) {
			std::visit(
				overloaded{
					[&progress, &locs, &clue](IsOffset const &p) {
						if (locs.contains(clue.name) && locs.contains(p.a)) { return; }
						// A + offset = ?
						if (locs.contains(p.a)) {
							locs[clue.name] = {locs[p.a].x + p.x, locs[p.a].y + p.y};
							progress = true;
						}
						// ? + offset = N  => ? = N - offset
						else if (locs.contains(clue.name))
						{
							locs[p.a] = {locs[clue.name].x - p.x, locs[clue.name].y - p.y};
							progress = true;
						}
					},
					[&progress, &locs, &clue](IsBetween const &p) {
						int num_known = (locs.contains(clue.name) + (locs.contains(p.a)) + (locs.contains(p.b)));
						if (num_known != 2) // we need to know exactly 2 of the 3 or else there's no work to do
							return;

						// A--?--B  =>  ? = (A+B)/2
						if (locs.contains(p.a) && locs.contains(p.b)) {
							locs[clue.name] = {(locs[p.a].x + locs[p.b].x) / 2, (locs[p.a].y + locs[p.b].y) / 2};
							progress = true;
						}
						// A--N--?  =>  ? = (N-A)+N = 2*N-A
						if (locs.contains(p.a) && locs.contains(clue.name)) {
							locs[p.b] = {2 * locs[clue.name].x - locs[p.a].x, 2 * locs[clue.name].y - locs[p.a].y};
							progress = true;
						}
						// ?--N--B  =>  ? = N-(B-N) = 2*N-B
						if (locs.contains(p.b) && locs.contains(clue.name)) {
							locs[p.a] = {2 * locs[clue.name].x - locs[p.b].x, 2 * locs[clue.name].y - locs[p.b].y};
							progress = true;
						}
					},
					[&progress, &locs, &clue](IsAt const &p) {
						if (locs.contains(clue.name))
							return;
						locs[clue.name] = {p.x, p.y};
						progress = true;
					},
					[&progress, &locs, &clue](IsSame const &p) {
						if (locs.contains(clue.name) && locs.contains(p.a))
							return;

						if (locs.contains(p.a)) {
							locs[clue.name] = locs[p.a];
							progress = true;
						}

						else if (locs.contains(clue.name))
						{
							locs[p.a] = locs[clue.name];
							progress = true;
						}
					},
				},
				clue.ins);
		}
	}

	printf("Clues: %zu, Locs: %zu\n", clues.size(), locs.size());

	printf("Located SHOVEL %d,%d\n", locs["SHOVEL"].x, locs["SHOVEL"].y);

	// for (auto loc : locs) { printf("%s,%d,%d\n", loc.first.data(), loc.second.x, loc.second.y); }
};

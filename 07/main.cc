#include "input.hh"
#include "util/overloaded.hh"
#include <map>

int main() {

	std::map<std::string_view, std::pair<int, int>> locs;

	for (auto const &clue : clues) {
		if (auto *p = std::get_if<IsAt>(&clue.ins)) {
			// IsAt
			locs[clue.name] = {p->x, p->y};
		}
	}

	bool progress = true;
	while (progress && (locs.size() < clues.size())) {
		progress = false;

		for (auto const &clue : clues) {
			// if (locs.contains(clue.name))
			// 	continue;

			std::visit(overloaded{
						   [&progress, &locs, &clue](IsOffset const &p) {
							   if (locs.contains(clue.name) && locs.contains(p.a))
								   return;
							   // A + offset = ?
							   if (locs.contains(p.a)) {
								   locs[clue.name] = {locs[p.a].first + p.x, locs[p.a].second + p.y};
								   progress = true;
							   }
							   // A + offset = ?
							   if (locs.contains(clue.name)) {
								   locs[clue.name] = {locs[p.a].first + p.x, locs[p.a].second + p.y};
								   progress = true;
							   }
						   },
						   [&progress, &locs, &clue](IsBetween const &p) {
							   int num_known = (locs.contains(clue.name) + (locs.contains(p.a)) + (locs.contains(p.b)));
							   if (num_known != 2) // we need to know exactly 2 of the 3 or else there's no work to do
								   return;

							   // A--?--B  =>  ? = (A+B)/2
							   if (locs.contains(p.a) && locs.contains(p.b)) {
								   locs[clue.name] = {(locs[p.a].first + locs[p.b].first) / 2,
													  (locs[p.a].second + locs[p.b].second) / 2};
								   progress = true;
							   }
							   // A--N--?  =>  ? = (N-A)+N = 2*N-A
							   if (locs.contains(p.a) && locs.contains(clue.name)) {
								   locs[p.b] = {2 * locs[clue.name].first - locs[p.a].first,
												2 * locs[clue.name].second - locs[p.a].second};
							   }
							   // ?--N--B  =>  ? = N-(B-N) = 2*N-B
							   if (locs.contains(p.b) && locs.contains(clue.name)) {
								   locs[p.a] = {2 * locs[clue.name].first - locs[p.b].first,
												2 * locs[clue.name].second - locs[p.b].second};
							   }
						   },
						   [&progress, &locs, &clue](IsAt const &p) {
							   if (locs.contains(clue.name))
								   return;
							   locs[clue.name] = {p.x, p.y};
							   progress = true;
						   },
					   },
					   clue.ins);
		}
		printf("Cycled\n");
	}

	printf("Clues: %zu, Locs: %zu\n", clues.size(), locs.size());

	printf("Located SHOVEL %d,%d\n", locs["SHOVEL"].first, locs["SHOVEL"].second);

	// for (auto loc : locs) { printf("%s,%d,%d\n", loc.first.data(), loc.second.first, loc.second.second); }
};

#include <cstdio>
#include "test_input.hh"
#include "util/seq_map.hh"

int main() {

	SeqMap<int, int, 1024> cnt;

	for (auto x : nums) {
		if (cnt.key_exists(x)) {
			cnt.overwrite(x, *cnt.get(x)+1);
		} else {
			cnt.insert(x, 1);
		}
	}
}

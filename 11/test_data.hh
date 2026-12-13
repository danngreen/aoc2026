// Test data:
#include "ops.hh"
#include <array>

constexpr auto test_ops = std::to_array<Ops>({
	AddIfLess{48, 460},		  // acc = acc + 48 if acc < 460
	Sub{1538},				  // acc = 1538 - acc
	SubIfGreater{2109, 1055}, // acc = 2109 - acc if acc > 1055
	Add{513},				  // acc = acc + 513
	AddIfGreater{-8, 1554},	  // acc = acc + -8 if acc > 1554
	Sub{3937},				  // acc = 3937 - acc
	SubIfGreater{4773, 2385}, // acc = 4773 - acc if acc > 2385
	AddIfGreater{1, 2380},	  // acc = acc + 1 if acc > 2380
	SubIfLess{4765, 2382},	  // acc = 4765 - acc if acc < 2382
	AddIfLess{-1, 2384},	  // acc = acc + -1 if acc < 2384
	SubIfLess{4769, 2385},	  // acc = 4769 - acc if acc < 2385
	Add{-359},				  // acc = acc + -359
});

// [11]: 2385 -> 2026
static_assert(Add{-359}(2385) == 2026);
static_assert(Add{-359}.inverse(2026) == PossibleInput{2385, {}});
// [10]: 2384 -> 2385
static_assert(SubIfLess{4769, 2385}(2384) == 2385);
static_assert(SubIfLess{4769, 2385}.inverse(2385) == PossibleInput{2385, 2384});
// [9]: 2384 -> 2384
static_assert(AddIfLess{-1, 2384}(2384) == 2384);
// static_assert(AddIfLess{-1, 2384}.inverse(2384) == PossibleInput{2384, {}});
// [8]: 2384 -> 2384
static_assert(SubIfLess{4765, 2382}(2384) == 2384);

/*
[0]: 415 -> 463 
[1]: 463 -> 1075 
[2]: 1075 -> 1034 
[3]: 1034 -> 1547 
[4]: 1547 -> 1547 
[5]: 1547 -> 2390 
[6]: 2390 -> 2383 
[7]: 2383 -> 2384 
[8]: 2384 -> 2384 
[9]: 2384 -> 2384 
[10]: 2384 -> 2385 
[11]: 2385 -> 2026 
*/

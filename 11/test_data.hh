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

static_assert(SubIfLess{4769, 2385}.inverse({2385, 2385}).first->min == 2385);	//got 2385
static_assert(SubIfLess{4769, 2385}.inverse({2385, 2385}).first->max == 2385);	//got 2385
static_assert(SubIfLess{4769, 2385}.inverse({2385, 2385}).second->min == 2384); //got 2385
static_assert(SubIfLess{4769, 2385}.inverse({2385, 2385}).second->max == 2384); //got 2384
// static_assert(SubIfLess{4769, 2385}.inverse({2385, 2385}) == PossibleRangeInput{Range{2384, 2385}, {}});

// [9]: 2384 -> 2384
static_assert(AddIfLess{-1, 2384}(2384) == 2384);
// static_assert(AddIfLess{-1, 2384}.inverse(2384) == PossibleInput{2384, {}});
// [8]: 2384 -> 2384
static_assert(SubIfLess{4765, 2382}(2384) == 2384);

// [7]
static_assert(AddIfGreater{1, 2380}.inverse({2380, 2381}).first == Range{2380, 2380});
static_assert(AddIfGreater{1, 2380}.inverse({2380, 2381}).second->valid() == false);
static_assert(AddIfGreater{1, 2380}.inverse({2384, 2385}).first->valid() == false);
static_assert(AddIfGreater{1, 2380}.inverse({2384, 2385}).second == Range{2383, 2384});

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

/*
[11]: 1 solutions
2385 
[10]: 2 solutions
2384 2385 
[9]: 2 solutions
2384 2385 
[8]: 4 solutions
2380 2381 2384 2385 
[7]: 3 solutions
2380 2383 2384 
[6]: 6 solutions
2380 2383 2384 2389 2390 2393 
[5]: 6 solutions
1544 1547 1548 1553 1554 1557 
[4]: 10 solutions
1544 1547 1548 1553 1554 1555 1556 1561 1562 1565 
[3]: 10 solutions
1031 1034 1035 1040 1041 1042 1043 1048 1049 1052 
[2]: 20 solutions
1031 1034 1035 1040 1041 1042 1043 1048 1049 1052 1057 1060 1061 1066 1067 1068 1069 1074 1075 1078 
[1]: 20 solutions
460 463 464 469 470 471 472 477 478 481 486 489 490 495 496 497 498 503 504 507 
[0]: 40 solutions
412 415 416 421 422 423 424 429 430 433 438 441 442 447 448 449 450 455 456 459 460 463 464 469 470 471 472 477 478 481 486 489 490 495 496 497 498 503 504 507 
Test part 2: 40 solutions
*/

#include <cmath>
#include <string>

// #include "input.hh"

#include <string_view>
constexpr std::string_view seed = "12345";
constexpr int pw_start = 60;
constexpr int pw_len = 8;

// add 1'000'000'000'000
int main() {
	int j = 1;

	std::string out{seed};
	int step = 0;

	while (out.length() < pw_start + pw_len) {
		printf("%05d: %s\n", step, out.c_str());
		step++;
		// Take N letters starting from the (N-1)th letter

		int out_i = out.size();
		out.resize(out.size() + step, '\0');
		for (int i = (step - 1) * 2; i >= (step - 1); i--) {
			//
			out[out_i++] = out[i];
		}
	}
	auto pw = out.substr(pw_start - 1, pw_len);
	printf("Part 1: %s\n", pw.c_str());

	//////////////// Part 2
	auto step_that_filled_pos = [](long pos, int seed_len) -> int {
		//N^2 + N - 2*(P-L) = 0
		return std::floor(std::sqrt(1. + 8. * double(pos - seed_len)) / 2. - 0.5);
	};

	printf("%d %d\n", step_that_filled_pos(100000000000060, 5), 14142135);
};
/*
00000: 12345
00001: 12345 1
00002: 12345 1 32
00003: 12345 1 32 543
00004: 12345 1 32 543 3154
00005: 12345 1 32 543 3154 52315
00006: 12345 1 32 543 3154 52315 345231
00007: 12345 1 32 543 3154 52315 345231 1334523
00008: 12345 1 32 543 3154 52315 345231 1334523 45133452
00009: 12345 1 32 543 3154 52315 345231 1334523 45133452 254513345
00010: 12345 1 32 543 3154 52315 345231 1334523 45133452 254513345 1325451334

sum(1..N) = N/2 + N^2/2  = (1+N)N/2

step end  start  dest
0:   0     0     L + 0         L + 0
1:   2     1     L + 1         L + 2
2:   4     2     L + 3         L + 5
3:   6     3     L + 6         L + 9
4:   8     4     L +10         L + 14
N:  2*N    N     L+N(N+1)/2   L+N(N+1)/2+N

Solve: What is N such that
5 + N(N+1)/2 = 100000000000060
100000000000060 - 5 = N^2/2 + N/2
N^2 + N - 200000000000110 = 0

L + N(N+1)/2 = Pos
N(N+1)/2 = P-L
N^2 + N - 2*(P-L) = 0 

N is the step number that filled this position (100000000000060)
N = round_down(-b/2*a + root(b*b - 4*a*c)/2*a)
a = 1, b = 1, c = -2 * (P - L)
N = root(1 + 8*(P-L)) /2 - 1/2
N = 14142135
We should check again that it also filled 100000000000060 + 8

Step 14,142,135:
Write into chars 99,999,998,250,185 to 100,000,012,392,320
so, yes, this is the correct step

Read from chars 28,284,270 to 14,142,135

So, what filled chars 28,284,270 to 14,142,135?
N = root(1 + 8(P-L)) / 2 - 1/2
N = root(1 + 8(28284270-5)) / 2 - 1/2
N = 7,520.7

What filled char 14,142,135?
N = root(1 + 8(14142135-5)) / 2 - 1/2
N = 5,317.7

So steps 5317 to 7521 filled the spots that our final step copied/reversed from



*/

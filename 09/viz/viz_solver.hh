#pragma once
// Solver-side instrumentation, included by main_p2.cc (make_loop) and main_p2_2.cc (try_each_cell).
//
// Cost when no viewer is attached (or the viewer has publishing off): a handful
// of relaxed atomic loads/stores per iteration. When the viewer is publishing,
// the solver copies one grid snapshot per *viewer frame* (~30/s), not per
// iteration, so it stays close to full speed.

#include "viz_shm.hh"
#include <bit>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <sys/mman.h>
#include <thread>
#include <unistd.h>

namespace viz
{

inline Shared *g = nullptr;
inline int g_cells = 0;
inline uint64_t g_iter = 0;
inline int32_t g_best = -1;

inline void init(const uint8_t *poss, int width, int height, int goal, int start_cell, int start_from,
				 Mode mode = MakeLoop) {
	const char *path = getenv("AOC_VIZ_SHM");
	if (!path)
		path = DefaultPath;
	if (width * height > MaxCells) {
		fprintf(stderr, "viz: grid too large\n");
		return;
	}
	// Called again in the same run (try_each_cell() runs several passes): keep the viewer's pause/speed
	// settings so the next pass doesn't race past before the viewer re-attaches.
	uint32_t carry_ctl = 0, carry_delay = 0;
	bool carry = false;
	if (g) {
		carry = true;
		carry_ctl = g->ctl.load(std::memory_order_relaxed);
		carry_delay = g->delay_us.load(std::memory_order_relaxed);
		munmap(g, sizeof(Shared));
		g = nullptr;
	}
	unlink(path); // fresh inode each run, so an attached viewer notices the restart
	int fd = open(path, O_RDWR | O_CREAT | O_TRUNC, 0644);
	if (fd < 0 || ftruncate(fd, sizeof(Shared)) != 0) {
		perror("viz: open shm");
		return;
	}
	void *p = mmap(nullptr, sizeof(Shared), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	close(fd);
	if (p == MAP_FAILED) {
		perror("viz: mmap");
		return;
	}
	g = static_cast<Shared *>(p); // file is zero-filled, which is a valid initial state for all atomics
	g_cells = width * height;
	g->width = width;
	g->height = height;
	g->goal = goal;
	g->start_cell = start_cell;
	g->start_from = start_from;
	g->pid = getpid();
	memcpy(g->initial, poss, g_cells);
	memcpy(g->frame, poss, g_cells);
	memcpy(g->best, poss, g_cells);
	g->f_head = g->f_trial = g->b_head = g->b_trial = start_cell;
	g->f_head_from = g->f_trial_from = start_from;
	g->mode = mode;
	g->f_fail_cell = -1;
	g->probe_cell.store(-1, std::memory_order_relaxed);
	for (int c = 0; c < g_cells; c++)
		if (poss[c] && !std::has_single_bit(poss[c]))
			g->undecided_start++;
	// AOC_VIZ_PAUSE=1: wait at the first iteration until the viewer resumes or steps
	if (carry) {
		g->ctl.store(carry_ctl, std::memory_order_relaxed);
		g->delay_us.store(carry_delay, std::memory_order_relaxed);
	} else if (getenv("AOC_VIZ_PAUSE"))
		g->ctl.store(Pause, std::memory_order_relaxed);
	g->version = Version;
	std::atomic_thread_fence(std::memory_order_release);
	reinterpret_cast<std::atomic<uint32_t> *>(&g->magic)->store(Magic, std::memory_order_release);
	fprintf(stderr, "viz: shared state at %s (run ./build/viz_viewer to watch)\n", path);
}

inline void hist_add(int depth, int delta) {
	if (!g)
		return;
	if (depth < 0)
		depth = 0;
	if (depth > MaxCells)
		depth = MaxCells;
	auto &h = g->hist[depth];
	h.store(h.load(std::memory_order_relaxed) + delta, std::memory_order_relaxed);
}

inline void on_push(int depth) {
	if (!g)
		return;
	hist_add(depth, +1);
	g->pushes.store(g->pushes.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
}

inline void on_pop(int depth) {
	hist_add(depth, -1);
}

inline void bump(std::atomic<uint64_t> &a) {
	a.store(a.load(std::memory_order_relaxed) + 1, std::memory_order_relaxed);
}

struct Frame {
	const uint8_t *grid;
	int head, head_from;
	int trial, trial_from;
	int depth;
	uint8_t trace;
	long todo;
	// scan mode extras (make_loop leaves these at their defaults)
	const uint8_t *before = nullptr; // grid before this trial's solve(), copied to f_before if set
	int32_t kind = KindIter;
	int32_t result = TrialNone;
	int32_t in_mask = 0;
	int32_t fail_cell = -1;
	uint8_t orig = 0, win = 0, left = 0;
};

inline void write_frame(const Frame &f) {
	memcpy(g->frame, f.grid, g_cells);
	g->f_iter = g_iter;
	g->f_head = f.head;
	g->f_head_from = f.head_from;
	g->f_trial = f.trial;
	g->f_trial_from = f.trial_from;
	g->f_depth = f.depth;
	g->f_trace = f.trace;
	g->f_todo = f.todo;
	g->f_kind = f.kind;
	g->f_result = f.result;
	g->f_in_mask = f.in_mask;
	g->f_fail_cell = f.fail_cell;
	g->f_orig = f.orig;
	g->f_win = f.win;
	g->f_left = f.left;
	if (f.before)
		memcpy(g->f_before, f.before, g_cells);
}

inline void service_frame_request(const Frame &f) {
	auto req = g->frame_req.load(std::memory_order_acquire);
	if (req != g->frame_ack.load(std::memory_order_relaxed)) {
		write_frame(f);
		g->frame_ack.store(req, std::memory_order_release);
	}
}

inline void slow_path(const Frame &f, uint32_t ctl) {
	if (ctl & Slow) {
		// sleep in small slices so frame requests and un-slowing stay responsive
		auto until = std::chrono::steady_clock::now() + std::chrono::microseconds(g->delay_us.load());
		while (std::chrono::steady_clock::now() < until && (g->ctl.load(std::memory_order_relaxed) & Slow)) {
			service_frame_request(f);
			std::this_thread::sleep_for(std::chrono::microseconds(500));
		}
	}

	if (ctl & Pause) {
		g->status.store(Paused, std::memory_order_relaxed);
		while (true) {
			service_frame_request(f);
			auto c = g->ctl.load(std::memory_order_relaxed);
			if (!(c & Pause))
				break;
			auto done = g->steps_done.load(std::memory_order_relaxed);
			if (g->step_req.load(std::memory_order_relaxed) > done) {
				g->steps_done.store(done + 1, std::memory_order_relaxed);
				break;
			}
			std::this_thread::sleep_for(std::chrono::milliseconds(2));
		}
		g->status.store(Running, std::memory_order_relaxed);
	}

	service_frame_request(f);
}

// Call once per main-loop iteration, after follow().
inline void on_iter(const Frame &f) {
	if (!g)
		return;
	++g_iter;
	g->iterations.store(g_iter, std::memory_order_relaxed);
	g->depth.store(f.depth, std::memory_order_relaxed);
	g->todo_size.store(f.todo, std::memory_order_relaxed);
	if (f.todo > g->todo_max.load(std::memory_order_relaxed))
		g->todo_max.store(f.todo, std::memory_order_relaxed);

	if (f.depth > g_best) {
		g_best = f.depth;
		auto s = g->best_seq.load(std::memory_order_relaxed);
		g->best_seq.store(s + 1, std::memory_order_relaxed);
		std::atomic_thread_fence(std::memory_order_release);
		memcpy(g->best, f.grid, g_cells);
		g->b_head = f.head;
		g->b_trial = f.trial;
		g->b_depth = f.depth;
		g->b_iter = g_iter;
		g->best_seq.store(s + 2, std::memory_order_release);
		g->best_depth.store(f.depth, std::memory_order_relaxed);
		g->best_iter.store(g_iter, std::memory_order_relaxed);
	}

	if (auto ctl = g->ctl.load(std::memory_order_relaxed)) [[unlikely]]
		slow_path(f, ctl);
}

inline void on_dead_end() {
	if (g)
		bump(g->dead_ends);
}

inline void on_pruned() {
	if (g)
		bump(g->pruned);
}

inline void on_closed_loop() {
	if (g)
		bump(g->closed_loops);
}

// Final state: publish it and keep servicing the viewer for a moment isn't
// needed -- the viewer keeps showing the last frame. Just publish unconditionally.
inline uint8_t g_solved_grid[MaxCells];
inline bool g_solved = false;

// Scan mode: if on_solved() was called (in this pass or an earlier one), this shows the solved grid
// with status MapSolved instead of `grid` / `st`.
inline void on_finish(Status st, const uint8_t *grid, int depth) {
	if (!g)
		return;
	if (g->mode == Scan && g_solved) {
		st = MapSolved;
		grid = g_solved_grid;
	}
	Frame f{grid, -1, -1, -1, -1, depth, 0, 0};
	write_frame(f);
	g->frame_ack.store(g->frame_req.load(std::memory_order_acquire), std::memory_order_release);
	g->status.store(st, std::memory_order_release);
}

// ======================= scan mode: try_each_cell() in main_p2_2.cc =======================
// One steppable frame per shape trial (after solve()/has_small_loops()) and one per cell verdict.

inline uint8_t g_before[MaxCells];
inline uint8_t g_probe_orig = 0;
inline uint32_t g_pass = 0;
inline int64_t g_solved_score = 0;
inline int32_t g_solved_cell = -1;
inline uint8_t g_solved_shape = 0;
inline uint32_t g_solved_pass = 0;
inline uint64_t g_solved_step = 0;

inline void publish_solved() {
	if (!g || !g_solved)
		return;
	memcpy(g->best, g_solved_grid, g_cells);
	g->solved_score = g_solved_score;
	g->solved_cell = g_solved_cell;
	g->solved_shape = g_solved_shape;
	g->solved_pass = g_solved_pass;
	g->solved_step = g_solved_step;
	g->solved.store(1, std::memory_order_release);
}

// Each call is one pass; the shared file is re-created, but the pass number, the viewer's
// pause/speed and any solved map carry over.
inline void init_scan(const uint8_t *poss, int width, int height, int goal) {
	init(poss, width, height, goal, -1, -1, Scan);
	if (!g)
		return;
	g->pass.store(++g_pass, std::memory_order_relaxed);
	publish_solved();
}

// True when the next frame may be shown (paused, slowed, or the viewer is waiting for one).
// Use it to skip viz-only work that would otherwise run on every trial.
inline bool frame_wanted() {
	if (!g)
		return false;
	return (g->ctl.load(std::memory_order_relaxed) & (Pause | Slow)) ||
		   g->frame_req.load(std::memory_order_relaxed) != g->frame_ack.load(std::memory_order_relaxed);
}

inline void tick(const Frame &f) {
	++g_iter;
	g->iterations.store(g_iter, std::memory_order_relaxed);
	if (auto ctl = g->ctl.load(std::memory_order_relaxed)) [[unlikely]]
		slow_path(f, ctl);
}

// Starting the trials of one undecided cell. index = 1-based count of undecided cells probed.
inline void on_probe(int cell, uint8_t orig, int index) {
	if (!g)
		return;
	g_probe_orig = orig;
	g->verdict[cell] = Probing;
	bump(g->cells_probed);
	g->probe_cell.store(cell, std::memory_order_relaxed);
	g->probe_index.store(index, std::memory_order_relaxed);
}

// Call right before solve() with the grid it will change.
inline void before_trial(const uint8_t *grid) {
	if (g)
		memcpy(g_before, grid, g_cells);
}

// One shape tried in one cell. grid = state after solve()/has_small_loops().
inline void on_trial(const uint8_t *grid, int cell, uint8_t shape, TrialResult result, int fail_cell, uint8_t win_so_far) {
	if (!g)
		return;
	bump(g->trials);
	if (result == TrialOk)
		bump(g->trial_ok);
	else if (result == TrialDeadEnd)
		bump(g->trial_dead);
	else if (result == TrialSmallLoop)
		bump(g->trial_loop);
	if (!(g_probe_orig & shape))
		bump(g->trial_outside);
	Frame f{grid, cell, -1, cell, -1, 0, shape, 0};
	f.before = g_before;
	f.kind = KindTrial;
	f.result = result;
	f.in_mask = (g_probe_orig & shape) != 0;
	f.fail_cell = fail_cell;
	f.orig = g_probe_orig;
	f.win = win_so_far;
	tick(f);
}

// A trial's solve() returned Done: the whole map is decided. Call before that trial's on_trial()
// (with TrialSolved). grid = the solved map; shape = the shape tried in the probe cell.
inline void on_solved(const uint8_t *grid, uint8_t shape, int64_t score) {
	if (!g)
		return;
	g_solved = true;
	memcpy(g_solved_grid, grid, g_cells);
	g_solved_score = score;
	g_solved_cell = g->probe_cell.load(std::memory_order_relaxed);
	g_solved_shape = shape;
	g_solved_pass = g_pass;
	g_solved_step = g_iter + 1; // the on_trial() frame that follows
	publish_solved();
}

// All shapes of one cell tried. left = what the solver leaves in the cell.
// If this cell's trial solved the map, the frame shows the solved grid.
inline void on_verdict(const uint8_t *grid, int cell, uint8_t win, uint8_t left) {
	if (!g)
		return;
	if (g_solved && g_solved_pass == g_pass && cell == g_solved_cell) {
		g->verdict[cell] = MapSolvedHere;
		g->win_mask[cell] = g_solved_shape;
		Frame f{g_solved_grid, cell, -1, cell, -1, 0, 0, 0};
		f.kind = KindVerdict;
		f.orig = g_probe_orig;
		f.win = g_solved_shape;
		f.left = g_solved_grid[cell];
		tick(f);
		return;
	}
	int n = std::popcount(win);
	Verdict v = n == 1 ? Solved : n > 1 ? Ambiguous : NoWinner;
	g->verdict[cell] = v;
	g->win_mask[cell] = win;
	bump(v == Solved ? g->cells_solved : v == Ambiguous ? g->cells_ambiguous : g->cells_nowinner);
	if (v == Solved && left != win)
		bump(g->cells_mismatch);
	Frame f{grid, cell, -1, cell, -1, 0, 0, 0};
	f.kind = KindVerdict;
	f.orig = g_probe_orig;
	f.win = win;
	f.left = left;
	tick(f);
}

} // namespace viz

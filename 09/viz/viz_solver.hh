#pragma once
// Solver-side instrumentation. Only included when main_p2.cc is built with -DVIZ.
//
// Cost when no viewer is attached (or the viewer has publishing off): a handful
// of relaxed atomic loads/stores per iteration. When the viewer is publishing,
// the solver copies one grid snapshot per *viewer frame* (~30/s), not per
// iteration, so it stays close to full speed.

#include "viz_shm.hh"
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

inline void init(const uint8_t *poss, int width, int height, int goal, int start_cell, int start_from) {
	const char *path = getenv("AOC_VIZ_SHM");
	if (!path)
		path = DefaultPath;
	if (width * height > MaxCells) {
		fprintf(stderr, "viz: grid too large\n");
		return;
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
	// AOC_VIZ_PAUSE=1: wait at the first iteration until the viewer resumes or steps
	if (getenv("AOC_VIZ_PAUSE"))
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
inline void on_finish(Status st, const uint8_t *grid, int depth) {
	if (!g)
		return;
	Frame f{grid, -1, -1, -1, -1, depth, 0, 0};
	write_frame(f);
	g->frame_ack.store(g->frame_req.load(std::memory_order_acquire), std::memory_order_release);
	g->status.store(st, std::memory_order_release);
}

} // namespace viz

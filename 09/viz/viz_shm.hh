#pragma once
// Shared-memory layout between the solver (main_p2.cc built with -DVIZ) and the
// viewer (viz_viewer). The solver creates the file and mmaps it; the viewer
// mmaps the same file. Both are single-writer per field, so relaxed atomics are
// enough everywhere except the frame handshake (acquire/release).

#include <atomic>
#include <cstdint>

namespace viz
{

constexpr const char *DefaultPath = "/tmp/aoc09_viz.shm";
constexpr uint32_t Magic = 0xA0C0'0902;
constexpr uint32_t Version = 2;
constexpr int MaxCells = 256 * 256;

// Pipe bits, same as main_p2.cc
enum : uint8_t { H = 1 << 5, V = 1 << 4, F = 1 << 3, S = 1 << 2, J = 1 << 1, L = 1 << 0, All = 0x3f };

enum Status : uint32_t { Running = 0, Paused = 1, Goal = 2, Exhausted = 3, Aborted = 4 };

// ctl bits (viewer -> solver). Non-zero ctl sends the solver into the slow path.
enum Ctl : uint32_t { Publish = 1 << 0, Pause = 1 << 1, Slow = 1 << 2 };

struct alignas(64) Shared {
	// --- written once by solver at init ---
	uint32_t magic;
	uint32_t version;
	int32_t width;
	int32_t height;
	int32_t goal;
	int32_t start_cell;
	int32_t start_from;
	int32_t pid;

	// --- viewer -> solver ---
	std::atomic<uint32_t> ctl;		  // Ctl bits
	std::atomic<uint32_t> delay_us;	  // per-iteration delay when Slow is set
	std::atomic<uint64_t> step_req;	  // viewer bumps this to request one step while paused
	std::atomic<uint64_t> frame_req;  // viewer bumps this to request a snapshot
	std::atomic<uint32_t> viewer_alive;

	// --- solver -> viewer: live stats, updated every iteration ---
	std::atomic<uint32_t> status;
	std::atomic<uint64_t> steps_done;
	std::atomic<uint64_t> iterations;
	std::atomic<uint64_t> pushes;
	std::atomic<uint64_t> dead_ends;   // follow() stopped at a cell, but nothing was pushed
	std::atomic<uint64_t> closed_loops; // follow() came back around but cells_covered < goal
	std::atomic<uint64_t> pruned;		// rejected by is_dead_end()
	std::atomic<int64_t> todo_size;
	std::atomic<int64_t> todo_max;
	std::atomic<int32_t> depth;		 // cells_covered of the state just followed
	std::atomic<int32_t> best_depth; // max depth ever seen
	std::atomic<uint64_t> best_iter; // iteration at which best_depth was reached

	// --- solver -> viewer: snapshot of the current state (valid when frame_ack == frame_req) ---
	std::atomic<uint64_t> frame_ack;
	uint64_t f_iter;
	int32_t f_head;		 // state.cell after follow() (the next decision cell)
	int32_t f_head_from; // state.last_cell after follow()
	int32_t f_trial;	 // cell that trace_to_try was placed into this iteration
	int32_t f_trial_from;
	int32_t f_depth;
	uint32_t f_trace; // trace_to_try
	int64_t f_todo;

	// --- best state seen so far (seqlock: odd = being written) ---
	std::atomic<uint64_t> best_seq;
	int32_t b_head;
	int32_t b_trial;
	int32_t b_depth;
	uint64_t b_iter;

	// --- grids (width*height, row-major, same bits as Poss) ---
	uint8_t initial[MaxCells]; // poss as passed into make_loop() (after part 1 solve)
	uint8_t frame[MaxCells];
	uint8_t best[MaxCells];

	// number of entries on the todo stack, by cells_covered
	std::atomic<uint32_t> hist[MaxCells + 1];
};

} // namespace viz

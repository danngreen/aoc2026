#include <csignal>
#include <cstdlib>
#include <poll.h>
#include <string_view>
#include <termios.h>
#include <unistd.h>

// Minimal terminal control for animating log_bots()
namespace term
{
inline termios orig_termios;
inline bool raw_enabled = false;

inline void restore() {
	if (raw_enabled) {
		tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
		raw_enabled = false;
	}
	write(STDOUT_FILENO, "\x1b[?25h", 6); // show cursor
}

// Read keys one at a time without echo or waiting for Enter (Ctrl-C still works)
inline void enable_raw() {
	if (raw_enabled || !isatty(STDIN_FILENO))
		return;
	tcgetattr(STDIN_FILENO, &orig_termios);
	termios t = orig_termios;
	t.c_lflag &= ~(ICANON | ECHO);
	t.c_cc[VMIN] = 1;
	t.c_cc[VTIME] = 0;
	tcsetattr(STDIN_FILENO, TCSAFLUSH, &t);
	raw_enabled = true;

	atexit(restore);
	signal(SIGINT, [](int) {
		restore();
		_exit(130);
	});
}

// Wait up to timeout_ms for a keypress (-1 = forever). Returns 0 if no key.
inline int read_key(int timeout_ms) {
	if (!raw_enabled) {
		if (timeout_ms > 0)
			usleep(timeout_ms * 1000);
		return 0;
	}
	pollfd p{STDIN_FILENO, POLLIN, 0};
	if (poll(&p, 1, timeout_ms) > 0) {
		char ch;
		if (read(STDIN_FILENO, &ch, 1) == 1)
			return ch;
	}
	return 0;
}
} // namespace term

constexpr std::string_view to_char = "o^<.v...>";
// static_assert(to_char[S] == '^'); //etc

constexpr int FrameDelayMs = 30;

static void log_bots(auto const &reg, auto &here, size_t stack_size) {
	static bool first = true;
	static bool paused = false;

	if (first) {
		term::enable_raw();
		printf("\x1b[2J\x1b[?25l"); // clear screen, hide cursor
		first = false;
	}

	auto print_header = [&] {
		printf("\x1b[H"); // cursor to top-left
		printf("Moves: %d [stack size %zu]  %s\x1b[K\n",
			   here.moves,
			   stack_size,
			   paused ? "PAUSED (space: resume, n: step)" : "(space: pause)");
	};

	print_header();

	for (int r = 0; auto &line : reg) {
		for (int c = 0; auto &cell : line) {
			int ch = cell;
			for (auto i = 0; i < here.pos.size(); i++) {
				if (r == here.pos[i].r && c == here.pos[i].c)
					ch = '@'; //to_char[here.dir[i]];
			}
			if (ch == '#')
				printf("%s", "█");
			else
				putchar(ch);
			c++;
		}
		putchar('\n');
		r++;
	}
	putchar('\n');
	fflush(stdout);

	// Running: wait one frame, watching for space to pause
	if (!paused && term::read_key(FrameDelayMs) == ' ')
		paused = true;

	// Paused: wait for space (resume) or n (advance one step)
	while (paused) {
		print_header();
		fflush(stdout);
		int key = term::read_key(-1);
		if (key == 'n')
			break;
		if (key == ' ')
			paused = false;
	}
}

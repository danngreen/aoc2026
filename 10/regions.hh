#pragma once
#include <algorithm>
#include <span>
#include <string_view>

constexpr int NumRobots(std::span<const std::string_view> reg) {
	return std::ranges::count(reg[1], '@'); // always in second row
}

constexpr int GoalCol(std::span<const std::string_view> reg) {
	const auto width = reg[0].length();
	const auto num_bots = NumRobots(reg);
	return ((width - 1) / num_bots) - 1;
}

constexpr int GoalCol(std::span<const std::string_view> reg, int bot_i) {
	return (bot_i + 1) * (GoalCol(reg) + 1) - 1;
}

constexpr int GoalRow(std::span<const std::string_view> reg) {
	const auto height = reg.size();
	return height - 2; // - top wall - bottom wall
}

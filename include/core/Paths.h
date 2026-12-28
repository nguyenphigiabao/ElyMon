#pragma once

#include <string>

// Locates the project root (the folder that contains data/balance.json) by
// searching upward from the executable folder and the working directory.
// No absolute, machine-specific paths are ever hardcoded.
// ELYMON_SINGLE_EXE: Data() and Assets() are names inside the exe (core/GameFiles); a data folder beside it is ignored.
namespace elymon::Paths {

void Init();
std::string Data(const std::string& relative);
std::string Assets(const std::string& relative = "");
std::string Saves(const std::string& relative = "");  // saves/ beside the game: settings up to v0.4.0, test files

}  // namespace elymon::Paths

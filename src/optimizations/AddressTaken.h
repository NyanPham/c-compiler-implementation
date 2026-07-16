#pragma once

#include <set>
#include <string>
#include <vector>
#include "../Tacky.h"

// Returns the set of variable names whose address is taken in the given TACKY instruction list.
std::set<std::string> analyzeAddressTaken(const std::vector<TACKY::Instruction*> &instructions);
std::set<std::string> analyzeProgram(const std::vector<TACKY::TopLevel*> &topLevels);
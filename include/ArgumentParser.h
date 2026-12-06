#pragma once
#include <string>
#include <vector>

struct AddOptions;
struct ListOptions;
struct DoneOptions;
struct RemoveOptions;

bool parseAddCommand(const std::vector<std::string>& strs, AddOptions& options);
bool parseListCommand(const std::vector<std::string>& strs,
                      ListOptions& options);
bool parseDoneCommand(const std::vector<std::string>& strs,
                      DoneOptions& options);
bool parseRemoveCommand(const std::vector<std::string>& strs,
                        RemoveOptions& options);
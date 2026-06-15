#pragma once
#include <string>
#include <nlohmann/json.hpp>

std::pair<nlohmann::json, size_t> decodeBencodedString(const std::string& encoded, const size_t& pos);
std::pair<nlohmann::json, size_t> decodeBencodedInteger(const std::string& encoded, const size_t& pos);
std::pair<nlohmann::json, size_t> decodeBencodedList(const std::string& encoded, const size_t& pos);
std::pair<nlohmann::json, size_t> decodeBencodedDict(const std::string& encoded, const size_t& pos);
std::pair<nlohmann::json, size_t> decodeBencodedText(const std::string& encoded, const size_t& pos = 0);

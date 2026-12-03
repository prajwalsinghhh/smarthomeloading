#pragma once
#include "SmartHome.h"
#include <string>

std::string renderDashboard(const HomeState& state, const std::string& page, const std::string& notice = "");
std::string buildTextReport(const HomeState& state);
std::string buildCsvReport(const HomeState& state);

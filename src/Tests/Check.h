#pragma once
#include <stdexcept>
#include <string>

// Provjere ostaju aktivne i kada je u Release konfiguraciji definisan NDEBUG.
#define Check(condition) do { if (!(condition)) throw std::runtime_error(\
    std::string(__FILE__) + ":" + std::to_string(__LINE__) + " " #condition); } while (false)

void TestTable();

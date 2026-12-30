#pragma once
#include "AddressLibrary.h"

#include <cstdint>
#include <string>
#include <vector>

// What the files of HostTest share.
void Check(bool ok, const char* what);

extern std::vector<std::uint8_t> g_image;    // Starfield.exe as it is mapped
extern std::vector<std::uint8_t> g_libBytes;  // the address library file
extern ls::AddressLibrary        g_library;

extern std::vector<std::string> g_log;  // every log::Line since the last clear()
bool                            Logged(const char* part);

void TestSeatGroups();                                     // HostTestSeats.cpp
void TestReset();                                          // HostTestReset.cpp
void TestSave(const std::string& goldenFolder, bool write);  // HostTestSave.cpp
void TestSites();                                          // HostTestSites.cpp
void TestSpine();                                          // HostTestSpine.cpp
void TestPresence(const char* factsPath);                  // HostTestPresence.cpp
void TestPresenceSeats();                                  // HostTestPresenceSeats.cpp
void TestRules();                                          // HostTestRules.cpp
void TestMap();                                            // HostTestMap.cpp
void TestTravel(const char* tripsPath);                    // HostTestTravel.cpp

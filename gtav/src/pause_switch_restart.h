#pragma once
#include <cstdint>
namespace gtav::pause {
// UI-thread only. expected_program_id must be from a verified dedicated port
// forwarder, not a user guess or the currently running title itself.
bool RequestOwnedApplicationRestart(std::uint64_t expected_program_id);
}

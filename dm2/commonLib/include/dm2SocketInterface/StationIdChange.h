#pragma once

#include <string>

namespace CS {
	// Same-host protocol: exactly one native-endian unsigned 64-bit value.
	static_assert(sizeof(unsigned long long) == 8, "SID requires 8 bytes");

	std::string stationIdSocketPath(const std::string &confDir);

	// 0: queued (no acknowledgement), -1: failed, see errno.
	int requestStationIdChange(const std::string &confDir, unsigned long long stationId);
}

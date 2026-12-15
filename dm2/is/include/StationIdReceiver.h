#pragma once

#include <string>
#include <sys/stat.h>

namespace IS {
	// Owned by the IS main loop. Never remove an existing endpoint on startup.
	class StationIdReceiver {
		int fd = -1;
		std::string path;
		struct stat bound{};
	public:
		explicit StationIdReceiver(const std::string &confDir);
		~StationIdReceiver();
		StationIdReceiver(const StationIdReceiver &) = delete;
		StationIdReceiver &operator=(const StationIdReceiver &) = delete;
		void waitForRequest();
	};
}

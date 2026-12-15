#include "StationIdChange.h"

#include <cerrno>
#include <cstring>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

namespace CS {
	std::string stationIdSocketPath(const std::string &confDir)
	{
		if (confDir.empty() || confDir.find('\0') != std::string::npos) return {};
		return confDir + (confDir.back() == '/' ? "" : "/") + "fd/SEC_IS_FD";
	}

	int requestStationIdChange(const std::string &confDir, unsigned long long stationId)
	{
		const auto path = stationIdSocketPath(confDir);
		sockaddr_un address{};
		if (path.empty() || path.size() >= sizeof(address.sun_path)) {
			errno = path.empty() ? EINVAL : ENAMETOOLONG;
			return -1;
		}
		address.sun_family = AF_UNIX;
		std::memcpy(address.sun_path, path.c_str(), path.size() + 1);
		const int fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
		if (fd < 0) return -1;
		const ssize_t n = sendto(fd, &stationId, sizeof(stationId), 0,
			reinterpret_cast<const sockaddr *>(&address), sizeof(address));
		const int error = errno;
		close(fd);
		if (n == sizeof(stationId)) return 0;
		errno = n < 0 ? error : EIO;
		return -1;
	}
}

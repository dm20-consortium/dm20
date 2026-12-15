#include "StationIdReceiver.h"
#include "StationIdChange.h"
#include "Settings.h"

#include <cerrno>
#include <cstring>
#include <poll.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

namespace IS {
	static const auto sidLog = log4cxx::Logger::getLogger("StationIdReceiver");

	StationIdReceiver::StationIdReceiver(const std::string &confDir)
		: path(CS::stationIdSocketPath(confDir))
	{
		sockaddr_un address{};
		if (path.empty() || path.size() >= sizeof(address.sun_path)) {
			sidLog->error("Invalid SEC_IS_FD path");
			return;
		}
		address.sun_family = AF_UNIX;
		std::memcpy(address.sun_path, path.c_str(), path.size() + 1);
		fd = socket(AF_UNIX, SOCK_DGRAM | SOCK_CLOEXEC | SOCK_NONBLOCK, 0);
		const int enabled = 1;
		// Linux uses the socket inode mode at bind. Do not change process-wide umask.
		if (fd < 0 || fchmod(fd, 0600) < 0 ||
			setsockopt(fd, SOL_SOCKET, SO_PASSCRED, &enabled, sizeof(enabled)) < 0 ||
			bind(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) < 0 ||
			lstat(path.c_str(), &bound) < 0) {
			const int error = errno;
			if (fd >= 0) close(fd);
			fd = -1;
			sidLog->error("SEC_IS_FD disabled: " + path + ": " + std::strerror(error));
		}
	}

	StationIdReceiver::~StationIdReceiver()
	{
		if (fd < 0) return;
		struct stat current{};
		if (lstat(path.c_str(), &current) == 0 && current.st_dev == bound.st_dev &&
			current.st_ino == bound.st_ino && unlink(path.c_str()) < 0)
			sidLog->warn("Cannot unlink SEC_IS_FD");
		close(fd);
	}

	void StationIdReceiver::waitForRequest()
	{
		// A bounded wait also handles shutdown signals delivered to a worker.
		pollfd event{fd, POLLIN, 0};
		if (poll(&event, 1, 250) <= 0) return;

		unsigned long long sid = 0;
		iovec data{&sid, sizeof(sid)};
		alignas(cmsghdr) char control[CMSG_SPACE(sizeof(ucred))]{};
		msghdr message{};
		message.msg_iov = &data;
		message.msg_iovlen = 1;
		message.msg_control = control;
		message.msg_controllen = sizeof(control);
		const ssize_t n = recvmsg(fd, &message, MSG_TRUNC);
		if (n < 0) {
			if (errno != EINTR && errno != EAGAIN) sidLog->error("SEC_IS_FD recvmsg failed");
			return;
		}
		if (n != sizeof(sid) || (message.msg_flags & MSG_TRUNC)) {
			sidLog->error("Invalid SEC_IS_FD length: " + std::to_string(n));
			return;
		}

		const cmsghdr *header = CMSG_FIRSTHDR(&message);
		ucred credentials{};
		if (!(message.msg_flags & MSG_CTRUNC) && header &&
			header->cmsg_level == SOL_SOCKET && header->cmsg_type == SCM_CREDENTIALS &&
			header->cmsg_len == CMSG_LEN(sizeof(credentials))) {
			std::memcpy(&credentials, CMSG_DATA(header), sizeof(credentials));
			if (credentials.uid == geteuid()) {
				// These addresses select nearby and group destinations, not one station.
				if (sid == 0 || sid == 90000000ULL) {
					sidLog->error("Reserved SID rejected");
					return;
				}
				Settings::get_instance().setMyStationID(sid);
				sidLog->info("Station ID request applied: SID=" + std::to_string(sid));
				return;
			}
		}
		sidLog->warn("SEC_IS_FD sender rejected");
	}
}

#include "StationIdChange.h"

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <unistd.h>

int main(int argc, char **argv)
{
	std::string dir, value;
	int option;
	while ((option = getopt(argc, argv, "d:s:")) != -1) {
		if (option == 'd') dir = optarg;
		else if (option == 's') value = optarg;
		else return 2;
	}
	if (optind != argc || dir.empty() || value.empty() ||
		value.find_first_not_of("0123456789") != std::string::npos) {
		std::cerr << "Usage: sid_change_test -d CONF_DIR -s DECIMAL_UINT64\n";
		return 2;
	}
	errno = 0;
	const auto sid = std::strtoull(value.c_str(), nullptr, 10);
	if (errno == ERANGE) {
		std::cerr << "SID out of range\n";
		return 2;
	}
	std::cout << "Destination: " << CS::stationIdSocketPath(dir) << std::endl;
	if (CS::requestStationIdChange(dir, sid) < 0) {
		const int error = errno;
		std::cerr << "Send failed: " << std::strerror(error) << '\n';
		return 1;
	}
	std::cout << "Sent (application by IS not confirmed)\n";
	return 0;
}

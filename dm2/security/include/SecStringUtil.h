#ifndef SECSTRINGUTIL_H
#define SECSTRINGUTIL_H

#include <iostream>
#include <string>
#include <zlib.h>
#include <zstd.h>
#include <cstdint>
#include <cstring>

#define SEND_BUF_SIZE 1280
// COMPRESSED_BUF_SIZE - HEADER_SIZE (長さ<int>:8)
#define COMPRESSED_BUF_SIZE 1272
#define UNCOMPRESSED_BUF_SIZE 65000
#define IPv4_UDP_MAX_BYTE 65000

using namespace std;


struct SecHeaderInfo {
	int length;
	char *payload_p;
	int headerSize;
};

namespace SEC {
    class SecStringUtil
	{
		public:
			bool compressUsingZstd(string inStr, int inSize, void *outBuf, int *outSize);
			bool decompressUsingZstd(char *inBuf, char *outBuf, int inSize, int *outSize);
			void getSecHeader(char *buf, SecHeaderInfo &info);
			int setCompressedBufWithHeader(string inStr, char *outBuf);
	};

}


#endif  // SECSTRINGUTIL_H
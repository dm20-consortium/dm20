#include "SecStringUtil.h"

using namespace std;

namespace SEC{
	/**
	 * ヘッダー付き圧縮バッファー生成処理
	 *
	 * @author	Ryosuke Takeuchi
	 * @date	2024/10/04
	 *
	 * @param	inStr	圧縮前データ
	 * @param	outBuf	圧縮後ヘッダ付きデータ
	 * @param	compressFlg	ヘッダの圧縮フラグ
	 * @param	key	ヘッダのキー情報
	 *
	 * @return	正常にデータ処理を実施できた場合はtrue
	 */
	
	int SecStringUtil::setCompressedBufWithHeader(string inStr, char *outBuf)
	{
		int sendSize = SEND_BUF_SIZE;
		char compbuf[UNCOMPRESSED_BUF_SIZE];
		int length = COMPRESSED_BUF_SIZE;

		if (!compressUsingZstd(inStr, inStr.length(), compbuf, &length)) {
			return -1;
		}

		// 長さ<int>、ペイロードの順番にセットする
		char *bufTemp_p = outBuf;
		memset(bufTemp_p, 0, SEND_BUF_SIZE);
		memcpy(bufTemp_p, &length, sizeof(length));
		bufTemp_p += sizeof(length);
		sendSize = length + sizeof(length);
		memcpy(bufTemp_p, compbuf, length);

		return sendSize;
	}


	/**
	 * ヘッダー設定処理
	 *
	 * @author	Ryosuke Takeuchi
	 * @date		2024/10/04
	 *
	 * @param	buf	展開前データ
	 * @param	headerInfo	ヘッダー情報
	 *
	 */
	
	void SecStringUtil::getSecHeader(char *buf, SecHeaderInfo &info)
	{
		info.payload_p = buf;
		// 長さ<int>、ペイロードの順番に展開する
		memcpy(&info.length, info.payload_p, sizeof(info.length));
		info.payload_p += sizeof(info.length);
		info.headerSize = sizeof(info.length);
		return;
	}


	/**
	 * 圧縮処理 (Zstandard)
	 *
	 * @author	Ryosuke Takeuchi
	 * @date	2024/10/04
	 *
	 * @param	inStr	圧縮前データ
	 * @param	inSize	圧縮前データサイズ
	 * @param	outBuf	圧縮後データ
	 * @param	outSize	圧縮後データサイズ
	 *
	 * @return	正常にデータ処理を実施できた場合はtrue
	 */

	bool SecStringUtil::compressUsingZstd(string inStr, int inSize, void *outBuf, int *outSize)
	{
		bool rtn = true;
		void* const fBuff = (void*)inStr.c_str();
		size_t fSize = (size_t)inSize;
		size_t const cBuffSize = ZSTD_compressBound(fSize);
		const int compressionLevel = 3;		// Level: 1 - 22

		size_t const cSize = ZSTD_compress(outBuf, cBuffSize, fBuff, fSize, compressionLevel);
		if (ZSTD_isError(cSize)) {
			cerr << "[compressUsingZstd] Compress Error." << ZSTD_getErrorName(cSize) << endl;
			rtn = false;
		}
		*outSize = cSize;
		return rtn;
	}


	/**
	 * 展開処理 (Zstandard)
	 *
	 * @author	Ryosuke Takeuchi
	 * @date	2024/10/04
	 *
	 * @param	inStr	展開前データ
	 * @param	outBuf	展開後データ
	 * @param	inSize	展開前データサイズ
	 * @param	outSize	展開後データサイズ
	 *
	 * @return	正常にデータ処理を実施できた場合はtrue
	 */
	bool SecStringUtil::decompressUsingZstd(char *inBuf, char *outBuf, int inSize, int *outSize)
	{
		bool rtn = true;
		unsigned long long const rSize = ZSTD_getDecompressedSize(inBuf, inSize);
		if (rSize == 0) {
			cerr << "[compressUsingZstd] Decompress Error. inSize:" << inSize << ",rSize:" << rSize << endl;
			return false;
		}

		size_t const dSize = ZSTD_decompress(outBuf, rSize, inBuf, inSize);

		if (dSize == rSize) {
			*outSize = dSize;
		} else {
			cerr << "[compressUsingZstd] Decompress Error." << ZSTD_getErrorName(dSize) << endl;
			rtn = false;
		}
		return rtn;
	}
}

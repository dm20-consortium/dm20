#ifndef I2VCRYPTOPROCESSOR_H
#define I2VCRYPTOPROCESSOR_H


#include <array>
#include <climits>
#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/hmac.h>
#include <openssl/aes.h>


namespace SEC{
	/** @brief 通信設定ごとに独立した暗号化鍵と認証鍵を保持する。 */
	struct EtMKeySet {
		std::array<unsigned char, 16> aes_key;
		std::array<unsigned char, 32> hmac_key;
	};

	class I2vCryptoProcessor{
		private:
			static constexpr int IV_LEN      = 16;   // AES block size
			static constexpr int HMAC_LEN    = 32;   // SHA256

		public:
			static std::string generateHMAC(const std::string& data, const std::array<unsigned char, 32>& key);
			static std::string encryptThenMACMessage(const std::string& message, const EtMKeySet& keys);
			static std::string decryptEtMMessage(const std::string& encryptedMessage, const EtMKeySet& keys);
	};
}

#endif
#include "I2vCryptoProcessor.h"
#include <openssl/crypto.h>
#include <memory>
#include <stdexcept>
#include <vector>

namespace SEC{
	// 例外で処理を中断した場合も、暗号コンテキストを解放する。
	using CipherContext = std::unique_ptr<EVP_CIPHER_CTX, decltype(&EVP_CIPHER_CTX_free)>;

	/**
	* @fn	std::string I2vCryptoProcessor::generateHMAC(const std::string& data, const std::string& key)
	*
	* @brief	HMAC生成
	* @param [in]	data	HMACの計算対象（EtMではIVと暗号文の連結）
	* @param [in]	key	HMAC鍵（文字列全体を使用）
	* @return	HMAC-SHA256の計算結果（32バイト）
	* @throws	std::runtime_error 鍵長を表現できない場合、またはHMAC生成失敗時
	* @author	Shinichi Kusayama
	* @date		2026/05/08
	*
	*/
	std::string I2vCryptoProcessor::generateHMAC(const std::string& data, const std::string& key) {
		unsigned char mac[EVP_MAX_MD_SIZE];
		unsigned int length = 0;
		if (key.size() > INT_MAX ||
			!HMAC(EVP_sha256(), key.data(), static_cast<int>(key.size()),
				reinterpret_cast<const unsigned char*>(data.data()), data.size(), mac, &length) ||
			length != HMAC_LEN) {
			throw std::runtime_error("HMAC generation failed");
		}
		return std::string(reinterpret_cast<const char*>(mac), length);
	}

	/**
	* @fn	std::string I2vCryptoProcessor::encryptThenMACMessage(const std::string& message, const std::string& key)
	*
	* @brief	メッセージをAES128で暗号化した後、MACを付与する関数
	* @param [in]	message	平文（バイナリデータを含む）
	* @param [in]	key	AESとHMACの共用鍵
	* @return	IV、暗号文、HMACを連結した電文
	* @throws	std::runtime_error 入力不正、IV生成、暗号化またはHMAC生成の失敗時
	* @author	Shinichi Kusayama
	* @date		2026/05/08
	*
	*/
	std::string I2vCryptoProcessor::encryptThenMACMessage(const std::string& message, const std::string& key) {
		if (!validEtMKey(key) || message.size() > INT_MAX - AES_BLOCK_SIZE) {
			throw std::runtime_error("Invalid encryption parameters");
		}
		// IV生成（電文ごとに乱数を取得）
		unsigned char iv[IV_LEN];
		if (RAND_bytes(iv, IV_LEN) != 1) {
			throw std::runtime_error("RAND_bytes failed");
		}
		//std::cout << "[Encrypt] IV: ";
		//for (int i = 0; i < IV_LEN; i++) printf("%02x ", iv[i]);
		//std::cout << std::endl;

		// AES Encrypt（パディング用に1ブロック分の余裕を確保）
		CipherContext ctx(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
		std::vector<unsigned char> cipher(message.size() + AES_BLOCK_SIZE);
		int written = 0, tail = 0;
		if (!ctx || EVP_EncryptInit_ex(ctx.get(), EVP_aes_128_cbc(), nullptr,
				reinterpret_cast<const unsigned char*>(key.data()), iv) != 1 ||
			EVP_EncryptUpdate(ctx.get(), cipher.data(), &written,
				reinterpret_cast<const unsigned char*>(message.data()), static_cast<int>(message.size())) != 1 ||
			EVP_EncryptFinal_ex(ctx.get(), cipher.data() + written, &tail) != 1) {
			throw std::runtime_error("Encryption failed");
		}
		// IV + CipherText
		std::string packet(reinterpret_cast<const char*>(iv), IV_LEN);
		packet.append(reinterpret_cast<const char*>(cipher.data()), written + tail);
		// HMAC生成（IVも認証対象に含める）
		packet += generateHMAC(packet, key);
		// 最終データ
		// [ IV ][ CipherText ][ HMAC ]
		return packet;
	}

	/**
	* @fn	std::string I2vCryptoProcessor::decryptEtMMessage(const std::string& packet, const std::string& key)
	*
	* @brief	HMACを検証した後、暗号化メッセージをAES128で復号化する関数
	* @param [in]	packet	IV、暗号文、HMACを連結した受信電文
	* @param [in]	key	AESとHMACの共用鍵
	* @return	HMAC検証と復号が成功した平文
	* @throws	std::runtime_error 入力不正、HMAC生成・検証または復号の失敗時
	* @author	Shinichi Kusayama
	* @date		2026/05/08
	*
	*/
	std::string I2vCryptoProcessor::decryptEtMMessage(const std::string& packet, const std::string& key) {
		// サイズチェック（暗号文には最低1ブロック必要）
		if (!validEtMKey(key) || packet.size() < IV_LEN + AES_BLOCK_SIZE + HMAC_LEN) {
			throw std::runtime_error("Invalid decryption parameters");
		}
		// HMAC分離（末尾のタグを除いた認証対象の長さ）
		const size_t authenticated = packet.size() - HMAC_LEN;
		const size_t length = authenticated - IV_LEN;
		if (length % AES_BLOCK_SIZE != 0 || length > INT_MAX - AES_BLOCK_SIZE) {
			throw std::runtime_error("Invalid ciphertext size");
		}
		// HMAC検証：復号前に固定長のタグをCRYPTO_memcmpで定時間比較する。
		const std::string mac = generateHMAC(packet.substr(0, authenticated), key);
		if (CRYPTO_memcmp(mac.data(), packet.data() + authenticated, HMAC_LEN) != 0) {
			throw std::runtime_error("HMAC verification failed");
		}

		//std::cout << "[Decrypt] HMAC OK" << std::endl;
		// IV取り出し
		const auto* iv = reinterpret_cast<const unsigned char*>(packet.data());
		CipherContext ctx(EVP_CIPHER_CTX_new(), EVP_CIPHER_CTX_free);
		//std::cout << "[Decrypt] IV: ";
		//for (int i = 0; i < IV_LEN; i++) printf("%02x ", iv[i]);
		//std::cout << std::endl;

		// CipherText取り出し（IV直後の位置から暗号文長だけを参照）
		// AES Decrypt（パディングの検査に成功した場合のみ平文を返す）
		std::vector<unsigned char> plain(length + AES_BLOCK_SIZE);
		int written = 0, tail = 0;
		if (!ctx || EVP_DecryptInit_ex(ctx.get(), EVP_aes_128_cbc(), nullptr,
				reinterpret_cast<const unsigned char*>(key.data()), iv) != 1 ||
			EVP_DecryptUpdate(ctx.get(), plain.data(), &written, iv + IV_LEN, static_cast<int>(length)) != 1 ||
			EVP_DecryptFinal_ex(ctx.get(), plain.data() + written, &tail) != 1) {
			throw std::runtime_error("Decryption failed");
		}
		return std::string(reinterpret_cast<const char*>(plain.data()), written + tail);
	}
}

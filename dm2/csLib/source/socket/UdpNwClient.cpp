#include "Cs.h"
namespace CS{
	/**
	* @fn	addrinfo UdpNwClient::Init(std::string port_no, std::string dst_ip);
	*
	* @brief	Init 処理
	*
	* @author	Nagoya University
	* @date	2018/03/14
	*
	* @param	port_no	ポート番号
	* @param	dst_ip 	宛先IPアドレス
	*
	* @return	addrinfo構造体
	*/
	addrinfo UdpNwClient::Init(std::string port_no, std::string dst_ip)
	{
		port_no_ = port_no;
		return InitClient(port_no, dst_ip, -1);
	}

	/**
	* @fn	addrinfo UdpNwClient::Init(std::string port_no, std::string dst_ip, const int priority);
	*
	* @brief	Init 処理
	*
	* @author	Shinichi Kusayama
	* @date	2026/07/14
	*
	* @param	port_no	ポート番号
	* @param	dst_ip 	宛先IPアドレス
	* @param	priority 	優先度
	*
	* @return	addrinfo構造体
	*/
	addrinfo UdpNwClient::Init(std::string port_no, std::string dst_ip, const int priority)
	{
		port_no_ = port_no;
		return InitClient(port_no, dst_ip, priority);
	}

	/**
	* @fn	addrinfo UdpNwClient::Init_path(std::string port_no, std::string dst_ip, std::string conf_dir_path);
	*
	* @brief	Init_path 処理（設定ディレクトリパス）
	*
	* @author	Nagoya University
	* @date	2018/03/14
	*
	* @param	port_no	ポート番号
	* @param	dst_ip 	宛先IPアドレス
	* @param	conf_dir_path 	設定ディレクトリ名
	*
	* @return	addrinfo構造体
	*/
	addrinfo UdpNwClient::Init_path(std::string port_no, std::string dst_ip, std::string conf_dir_path)
	{
		port_no_ = port_no;
		conf_dir_path_ = conf_dir_path;
		return InitClient(port_no, dst_ip, -1);
	}
	/**
	* @fn	void UdpNwClient::Init(const std::string& fd_name, const std::string& port, const std::string& ip) 
	*
	* @brief	Init 処理（切り替え用）
	*
	* @author	Shinichi Kusayama
	* @date     2026/6/4
	*
	* @param [in,out]	fd_name FDファイル名
	* @param [in,out]	port	宛先ポート番号
	* @param [in,out]	ip	宛先IPアドレス
	*
	*/
	void UdpNwClient::Init(const std::string& fd_name, const std::string& port, const std::string& ip) 
	{
		Init(port, ip); // 既存呼び出し
	}

	/**
	* @fn	addrinfo UdpNwClient::Init(std::string port_no, std::string dst_ip, std::string conf_dir_path);
	*
	* @brief	Init 処理 (IPv6)
	*
	* @author	Nagoya University
	* @date	2018/03/14
	*
	* @param	port_no	ポート番号
	* @param	dst_ip 	宛先IPアドレス
	* @param	if_name 	インタフェース名
	*
	* @return	addrinfo構造体
	*/
	addrinfo UdpNwClient::Init_v6(std::string port_no, std::string dst_ip, std::string if_name)
	{
		port_no_ = port_no;
		return InitClient_v6(port_no, dst_ip, if_name);
	}

	/**
	* @fn	addrinfo UdpNwClient::InitClient(std::string port_no, std::string dst_ip, const int priority);
	*
	* @brief	UDP接続シーケンス 送信インタフェースが一つの場合
	*
	* @author	Nagoya University
	* @date	2018/03/14
	*
	* @param	port_no	ポート番号
	* @param	dst_ip 	宛先IPアドレス
	* @param	priority 	優先度
	*
	* @return	addrinfo構造体
	*/
	addrinfo UdpNwClient::InitClient(std::string port_no, std::string dst_ip, const int priority){
		addrinfo* address = Resolve(port_no, dst_ip);
		if (!address) exit(EXIT_FAILURE);
		if (res) freeaddrinfo(res);
		res = address;
		InitResolved(*res, priority);
		return *res;
	}

	addrinfo* UdpNwClient::Resolve(const std::string& port_no, const std::string& dst_ip){
		addrinfo hints = {};
		hints.ai_socktype = SOCK_DGRAM;
		addrinfo* address = nullptr;
		int ret = getaddrinfo(dst_ip.c_str(), port_no.c_str(), &hints, &address);
		if (ret != 0) {
			std::cerr << "getaddrinfo failed: " << dst_ip << " " << gai_strerror(ret) << std::endl;
			return nullptr;
		}
		return address;
	}

	void UdpNwClient::InitResolved(const addrinfo& address, int priority){
		sockd = CreateSocket(address.ai_family, address.ai_socktype);
		if (sockd < 0) {
			std::cout << "FILE:" << __FILE__ <<  ", LINE:" << __LINE__ << " " << "CreateSocket fail." << std::endl;
			exit(EXIT_FAILURE);
		}
		if (priority >= 0) {
			if (setsockopt(sockd, SOL_SOCKET, SO_PRIORITY, &priority, sizeof(priority)) < 0) {
				perror("setsockopt");
			}
		}
	}

	/**
	 * @fn addrinfo UdpNwClient::InitClient_v6(std::string port_no, std::string dst_ip, std::string if_name)
	 * @brief UDP接続シーケンス 送信インタフェースを指定して送信する場合
	 * 
 	 * @author	Nagoya University
     * @date	2018/03/14
	 * @param port_no 
	 * @param dst_ip 
	 * @param if_name 
	 * @return addrinfo 
	 */
	addrinfo UdpNwClient::InitClient_v6(std::string port_no, std::string dst_ip, std::string if_name){
		std::string src_ip;
		Socket dm2socket;
		src_ip = dm2socket.GetIPifaddrs_v6(if_name);
		if (src_ip.find(":") != std::string::npos) {
			//std::cout  << "LINE:" << __LINE__ << " in UdpNwClient.cpp " << "送信元IPアドレスを一意に設定完了。" << std::endl;
		} else {
			std::cout  << "LINE:" << __LINE__ << " in UdpNwClient.cpp " << "送信元IPアドレスが不定。dm2.confのインタフェース名の指定を確認してください。" << std::endl;
		}
		int sockopt_res=0;		
		memset(&hints, 0, sizeof(hints));
		hints.ai_family = AF_UNSPEC; //IPv4/IPv6両方対応
		hints.ai_socktype = SOCK_DGRAM; //UDP送信

		struct in6_pktinfo ipi;
		int iface_id = 0;
		iface_id = if_nametoindex(if_name.c_str());
		memset(&ipi, 0, sizeof(ipi));
		ipi.ipi6_ifindex = iface_id;

		int ret = getaddrinfo(dst_ip.c_str(), port_no.c_str(), &hints, &res);
		if (ret != 0) {
			freeaddrinfo(res);
			std::cout << "FILE:" << __FILE__ <<  ", LINE:" << __LINE__ << " " << "getaddrinfo fail." << std::endl;
			perror("getaddrinfo");
			exit(EXIT_FAILURE);
		}

		sockd = CreateSocket(res->ai_family, res->ai_socktype);
		if (sockd < 0) {
			close(sockd);
			freeaddrinfo(res);
			std::cerr << "FILE:" << __FILE__ <<  ", LINE:" << __LINE__ << " getaddrinfo failed: " << ret << " " << gai_strerror(ret) << std::endl;
			exit(EXIT_FAILURE);
		}
		
		// in6_pktinfo構造体へのデータセット
		memcpy(&ipi.ipi6_addr, src_ip.c_str(), sizeof(struct in6_addr));
		
		sockopt_res = setsockopt(sockd, IPPROTO_IPV6, IPV6_PKTINFO, &ipi, sizeof(ipi));
		if (sockopt_res != 0) {
			std::cout << "FILE:" << __FILE__ <<  ", LINE:" << __LINE__ << " " << "setsockopt fail." << std::endl;
			perror("setsockopt");
			exit(EXIT_FAILURE);
		}

		return *res;
	}

	/**
	* @fn	void UdpNwClient::CloseSocketFd()
	*
	* @brief	ソケットクローズ
	*
 	 * @author	Nagoya University
     * @date	2018/03/14
	*
	*/
	void UdpNwClient::CloseSocketFd(){
		CloseSocket();
	}
	/**
	* @fn	int UdpNwClient::Sendto(send_message &buf_, addrinfo &addr_)
	*
	* @brief	sendto送信(バッファ渡し、addrinfo用)
	*
	* @author	Shinichi Kusayama
	* @date	2022/11/22
	*
	* @param [in,out]	buf_ 	送信メッセージバッファ
	* @param [in,out]	addr_	宛先IPアドレス
	*
	* @return	int sendtoの戻り値
	*/
	int UdpNwClient::Sendto(send_message &buf_, addrinfo &addr_, int send_size_){
		return sendto(sockd, &buf_, send_size_, 0, addr_.ai_addr, addr_.ai_addrlen);
	}
	/**
	* @fn	int UdpNwClient::Sendto(send_message &buf_, addrinfo &addr_)
	*
	* @brief	sendto送信(バッファ渡し、addrinfo用)
	*
	* @author	Shinichi Kusayama
	* @date	2022/11/22
	*
	* @param [in,out]	buf_ 	送信メッセージバッファ
	* @param [in,out]	addr_	宛先IPアドレス
	*
	* @return	int sendtoの戻り値
	*/
	int UdpNwClient::Sendto(send_message &buf_, addrinfo &addr_){
		int ret = Sendto(buf_, addr_, sizeof(buf_));
		return ret;
	}
	/**
	* @fn	int UdpNwClient::SendPacket(struct send_message &buf_)
	*
	* @brief	sendto送信(send_message型)
	*
	* @author	Shinichi Kusayama
	* @date	2026/6/4
	*
	* @param [in,out]	buf_ 	送信メッセージバッファ
	*
	* @return	int sendtoの戻り値
	*/
	int UdpNwClient::SendPacket(struct send_message &buf_) {
		int ret = Sendto(buf_, *res, sizeof(buf_));
		return ret;
	}
	/**
	* @fn	int UdpNwClient::SendPacket(struct send_message_vector &buf_)
	*
	* @brief	sendto送信(send_message_vector型)
	*
	* @author	Shinichi Kusayama
	* @date	2026/6/4
	*
	* @param [in,out]	buf_ 	送信メッセージバッファ
	*
	* @return	int sendtoの戻り値
	*/
	int UdpNwClient::SendPacket(struct send_message_vector &buf_) {
		int ret = SendtoDivision(buf_, *res, MSGSIZE);
		return ret;
	}
}

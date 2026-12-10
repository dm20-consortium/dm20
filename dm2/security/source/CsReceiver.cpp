#include "CsReceiver.h"

SecBufferQueue cs_rcv_q(100000);

/**
 * コンストラクタ
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
*/

CsReceiver::CsReceiver()
{
}

/**
 * デストラクタ
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 */

CsReceiver::~CsReceiver()
{
}


/**
 * 受信処理を開始する
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */

send_message_vector CsReceiver::start()
{
	//IS::Settings &settings = IS::Settings::get_instance();
	//int max_worker_thread = std::stoi(settings.getParameter("CS_RECEIVE_WORKER_NUM"));
	//string fd_name_str = settings.getFDDirectory() + FD_CStoIS;
	string fd_name_str = "../../conf/" + CS::FD_CStoSEC;
	
	//thread recvThread(&CsReceiver::run_is, this, fd_name_str, bind(&CsReceiver::notify, this, std::placeholders::_1));
	CsReceiver::run_sec(fd_name_str, bind(&CsReceiver::notify, this, std::placeholders::_1));
	std::cout << "notify_end" << std::endl;
	send_message_vector data;
	cs_rcv_q.Pop(data);
	return data;
}


void CsReceiver::recv_start()
{
	string fd_name_str = "../../conf/" + CS::FD_CStoSEC;
	
	thread recvThread(&CsReceiver::run_sec, this, fd_name_str, bind(&CsReceiver::notify, this, std::placeholders::_1));
	//CsReceiver::run_sec(fd_name_str, bind(&CsReceiver::notify, this, std::placeholders::_1));
	std::cout << "notify_end" << std::endl;
	recvThread.detach();
}


void CsReceiver::recv_output_start()
{
	string fd_name_str = "../../conf/" + CS::FD_CStoSEC;
	
	thread recvThread(&CsReceiver::run_sec, this, fd_name_str, bind(&CsReceiver::notify, this, std::placeholders::_1));
	//CsReceiver::run_sec(fd_name_str, bind(&CsReceiver::notify, this, std::placeholders::_1));
	std::cout << "notify_end" << std::endl;
	recvThread.detach();

	thread outputThread(&CsReceiver::get_thread_data, this);
	outputThread.detach();

}


send_message_vector CsReceiver::get_data()
{
	send_message_vector data;
	cs_rcv_q.Pop(data);
	return data;
}


void CsReceiver::get_thread_data()
{
	send_message_vector data;
	while (true){
		cs_rcv_q.Pop(data);
		cout << "recv_req" << endl;
		const auto now = std::chrono::system_clock::now();
		std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;

		CS::security_crt_message crt_recv_message;
		memcpy(&crt_recv_message, data.dm2_payload.data(), data.dm2_payload.size());
		if (crt_recv_message.crt_size != 0 && crt_recv_message.csr_size == 0){
			string filename = "../crt/pseudonym_" + std::to_string(now.time_since_epoch().count()) + ".crt";
			ofstream writing_file;
			writing_file.open(filename, ios::out);
			string csrMessage(crt_recv_message.message, crt_recv_message.crt_size);
			writing_file << csrMessage << endl;
			writing_file << "\0" << endl;
			cout << "file output!" << endl;
		}
		const auto now_ = std::chrono::system_clock::now();
		std::cout << "get_crt" << std::endl;
		std::cout << std::to_string(now_.time_since_epoch().count()) << std::endl;
	}

	return;
}

/**
 * CS経由でデータを通知された際のコールバック関数
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 * @param	buffer	受信バッファ
 */

void CsReceiver::notify(send_message_vector buffer)
{	
	RecvData data;
	send_message_vector _buffer;
	SEC::SecStringUtil secStringUtil;

	_buffer.header.src_station_id = buffer.header.src_station_id;
	_buffer.dm2_payload = buffer.dm2_payload;
	
	char *payload_p = _buffer.dm2_payload.data();
	struct SecHeaderInfo headerInfo;
	secStringUtil.getSecHeader(payload_p, headerInfo);

	int len = 0;
	char bufTmp[IPv4_UDP_MAX_BYTE * 10];

	memset(bufTmp, 0, sizeof(bufTmp));
	int outSize;
	if (secStringUtil.decompressUsingZstd(headerInfo.payload_p, bufTmp, headerInfo.length, &outSize)) {
		len = outSize;
	}
	memcpy(_buffer.dm2_payload.data(), bufTmp, len);
	if (len > 0) cs_rcv_q.Push(_buffer);
}
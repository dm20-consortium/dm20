#include "CsSender.h"


/**
 * コンストラクタ
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 */

CsSender::CsSender()
{
}


/**
 * デストラクタ
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 */

CsSender::~CsSender()
{
}


/**
 * 送信処理を開始する
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */

void CsSender::start(unsigned long long src_sid, unsigned long long dst_sid, string payload)
{
    UdpSendInterface udpsendinterface;
	UdpProcClient udpprocclient;
	sockaddr_un server_addr = udpprocclient.Init("../../conf/" + CS::FD_SECtoCS);;

	SEC::SecStringUtil secStringUtil;
	char outbuf[IPv4_UDP_MAX_BYTE * 10];

	int length = secStringUtil.setCompressedBufWithHeader(payload, outbuf);

	udpsendinterface.SecSendtoCs(server_addr, src_sid, dst_sid, 0, 0, outbuf, length, "../../conf/");
}


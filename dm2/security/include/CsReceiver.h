#ifndef CSRECEIVER_H
#define CSRECEIVER_H

#include <log4cxx/logger.h>
#include <unordered_map>
#include <thread>

#include "UdpReceiveInterface.h"
#include "SecBufferQueue.h"
#include "SecStringUtil.h"

using namespace std;
using namespace CS;
using namespace log4cxx;

struct RecvData{
	int sock;
	int sock2;
	bool isClose;
	struct sockaddr_in client;
	string payload;
	SSL *ssl = NULL;
	SSL *ssl2 = NULL;
	string schema_name;
	string cs_ip_address;
};


class CsReceiver : public UdpReceiveInterface
{
private:
    LoggerPtr logger = Logger::getLogger("CsReceiver");
    //IS::Settings &settings = IS::Settings::get_instance();
    std::unordered_map<string, vector<string>> recvDataMap;
    //void dataIntegration(string &buf, string &result);
public:
    CsReceiver();
    virtual ~CsReceiver();
    void start(bool fileout_flag);
    send_message_vector start();
    void recv_start();
    void recv_output_start();
    send_message_vector get_data();
    void get_thread_data();
    void notify(send_message_vector buffer);

};

#endif  // CSRECEIVER_H

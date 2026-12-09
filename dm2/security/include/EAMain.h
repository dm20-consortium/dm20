#ifndef EAMAIN_H
#define EAMAIN_H

#include <iostream>
#include <iterator>
#include <string>

#include <sys/stat.h>

#include <fstream>
#include <sstream>

#include <thread>
#include <csignal>
#include <signal.h>

#include <log4cxx/logger.h>
#include <log4cxx/basicconfigurator.h>
#include <log4cxx/ndc.h>
#include <locale.h>
#include <openssl/x509v3.h>

#include "Util.h"
#include "Certificate.h"
#include "CsReceiver.h"
#include "CsSender.h"
#include "I2vCryptoProcessor.h"

using namespace std;

CsReceiver csRecv;
CsSender csSend;
Certificate cert;

int VeryfyResWithCS(unsigned long long src_sid, unsigned long long dst_sid, CS::security_crt_message recv_message);
int realResWithCS(unsigned long long src_sid, unsigned long long dst_sid, CS::security_crt_message recv_message);
int ResWithCS(unsigned long long src_sid, unsigned long long dst_sid, CS::security_crt_message recv_message);
std::string format_asn1_time(const ASN1_TIME* asn1_time);
int crt_insert_to_db(const std::string& cert_path, const std::string& db_conn_info);

int VerifyCrt();

#endif

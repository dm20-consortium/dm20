#ifndef AAMAIN_H
#define AAMAIN_H

#include <iostream>
#include <iterator>
#include <string>
#include <list>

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

#include <openssl/pem.h>
#include <openssl/conf.h>
#include <openssl/x509v3.h>

#include "Util.h"
#include "CsReceiver.h"
#include "CsSender.h"
#include "Certificate.h"

using namespace std;

CsReceiver csRecv;
CsSender csSend;
Certificate cert;
std::list<std::string> idList;

int pseudonymResAndReqWithCS(unsigned long long src_sid, unsigned long long dst_sid, CS::send_message_vector data);
std::string format_asn1_time(const ASN1_TIME* asn1_time);
int crt_insert_to_db(const std::string& cert_path, const std::string& encrypted_file, const std::string& db_conn_info);

#endif

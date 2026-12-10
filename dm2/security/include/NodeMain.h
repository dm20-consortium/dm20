#ifndef NODEMAIN_H
#define NODEMAIN_H

#include <iostream>
#include <iterator>
#include <string>

#include <sys/stat.h>

#include <fstream>
#include <sstream>

#include <thread>
#include <csignal>
#include <signal.h>
#include <random>
#include <iomanip>

#include <log4cxx/logger.h>
#include <log4cxx/basicconfigurator.h>
#include <log4cxx/ndc.h>
#include <locale.h>

#include <openssl/x509v3.h>

#include "DmAccess.h"
#include "Util.h"

#include "CsReceiver.h"
#include "CsSender.h"
#include "I2vCryptoProcessor.h"

using namespace std;
    
DMAccess dmr;

CsSender csSend;
CsReceiver csRecv;
vector<string> manageID;
//is query
//string query = "MASTER object_info SELECT time,latitude,longitude FROM object_info [rows 1]";
string query = "MASTER object_info_0_8_1 SELECT time,latitude,longitude FROM object_info_0_8_1 [rows 1] where information_source_list = [305419896,0,0,0]";

//int RSUSerchWithIS(string _query, string (*point_lists)[6], RecipBufferQueue& q);
int RSUSerchWithIS(string location_list_file);
/* IS関連部 */
//void DisconnectIS();
int RequestSpecifyCrtificate(unsigned long long src_sid, string location_list_file, string specifyRsu);
int RequestCrtificate(unsigned long long src_sid, RecipBufferQueue& q);
int ReqPseudonymWithCS(unsigned long long src_sid, unsigned long long dst_sid, int times);
int ReqRealWithCS(unsigned long long src_sid, unsigned long long dst_sid);
int RecvResponse();
/* IS関連部 */
// bool pseudonymXML(int index);
// int changeidRSU(string location_list_file, string specifyRsu);
int GenerateKey();
int MakeCsr(string subject_number);
string readCertificateFile(string filePath);
X509_NAME *parseName(const char *cp, long chtype, int canmulti);

#endif

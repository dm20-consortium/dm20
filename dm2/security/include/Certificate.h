#ifndef CERTIFICATE_H
#define CERTIFICATE_H

#include <iostream>
#include <iterator>
#include <string>

#include <sys/stat.h>

#include <fstream>
#include <sstream>

#include <thread>
#include <csignal>
#include <cstring>
#include <signal.h>

#include <log4cxx/logger.h>
#include <log4cxx/basicconfigurator.h>
#include <log4cxx/ndc.h>
#include <locale.h>

#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/rand.h>
#include <openssl/bio.h>
#include <openssl/conf.h>
#include <openssl/engine.h>
#include <openssl/pem.h>
#include <openssl/evp.h>
#include <openssl/x509v3.h>

using namespace std;

class Certificate{
    private:
        int do_body(X509 **xret, EVP_PKEY *pkey, X509 *x509, const EVP_MD *dgst,
                   STACK_OF(CONF_VALUE) *policy, BIGNUM *serial,
                   long days,X509_REQ *req, const char *ext_sect, CONF *lconf);	
    public:
        int CheckCsr();
        int SignCsr(string file_name);
};

#endif

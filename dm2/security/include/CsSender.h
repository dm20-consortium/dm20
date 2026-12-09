#ifndef CSSENDER_H
#define CSSENDER_H

#include <thread>

#include "UdpSendInterface.h"
#include "SecStringUtil.h"

using namespace std;
using namespace CS;

class CsSender
{
    private:
        
    public:
        CsSender();
        virtual ~CsSender();
        void start(unsigned long long src_sid, unsigned long long dst_sid, string payload);
};

#endif  // CSSENDER_H
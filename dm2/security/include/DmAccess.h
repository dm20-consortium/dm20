#ifndef _DMA_H_
#define _DMA_H_

#include <string>
#include <is/DmManager.h>
#include "RecipBufferQueue.h"

// デフォルトのユーザ名・パスワード・接続先を変えたい場合は下記を編集して下さい。
#define DEFAULT_DM_USER "dm2developer1"
#define DEFAULT_DM_PASS "dm2developer1"
#define DEFAULT_DM_IP "127.0.0.1"

class DMAccess {
    
private:
	string getValue(string input, int colSize);
    void callbackForStream(ResultSet rs, string (*point_lists)[6], RecipBufferQueue& q);
    void callbackForSelfPosStream(ResultSet rs, RecipBufferQueue& q);
    unsigned int mngId;
	int addTimestamp = 0;
public:
    string _ip = DEFAULT_DM_IP;
    string _userid = DEFAULT_DM_USER;
    string _password = DEFAULT_DM_PASS;
    bool _isTransportMode;
    bool _isSecureMode;

    Connection *_DMcon;

	DMAccess();
	virtual ~DMAccess();

    /* IS関連部 */
	// bool DMConnect(string ip, string userid, string password, bool isTransportMode, bool isSecureMode);
	void DMDisconnect(void);
	void DMReconnect(void);
    /* IS関連部 */
    // bool changeIDExec(string _queryStr);
    bool cancelQuery(unsigned int mngId);
    unsigned int continuousQueryExec(string *queryStr, std::function<void (ResultSet)> fc, string *outMsg);
    bool continuousSelfposQuery(string _query, RecipBufferQueue& q);
    bool continuousQuery(string _query, string (*point_lists)[6], RecipBufferQueue& q);
    bool presetQuery(string master_schema, string schema_name, string query, string window, unsigned long long destSID, string columns);
    bool cancelQueryForStream(void);

};
#endif /* _MAIN_H_ */

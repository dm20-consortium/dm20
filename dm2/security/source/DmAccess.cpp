#include <string>
#include <cmath>
#include "DmAccess.h"

/**
 * コンストラクタ
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
DMAccess::DMAccess() {
}

/**
 * デストラクタ
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
DMAccess::~DMAccess() {
}


/* IS関連部 */
/**
 * ISとの接続処理
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
// bool DMAccess::DMConnect(string ip, string userid, string password, bool isTransportMode, bool isSecureMode) {
// 	if (ip != "") _ip = ip;
// 	if (userid != "") _userid = userid;
// 	if (password != "") _password = password;
// 	_isTransportMode = isTransportMode;
// 	_isSecureMode = isSecureMode;	
//     int _port = 9001;
//     if (isSecureMode) _port = 11001;
// 	try {
// 		_DMcon = DmManager::getDBConnection(_ip, _port, _userid, _password, isTransportMode);
// 	} catch (ConnectionFailedException) {
// 		cerr << "DM2.0 の DBシステム(IS)を起動して下さい" << endl;
// 		cerr << "IP:" << _ip << ",UserID:" << _userid << endl;
// 		return false;
// 	} catch (...) {
// 		cerr << "[DM2.0 接続エラー] ";
// 		cerr << "IP:" << _ip << ",UserID:" << _userid << endl;
// 		return false;
// 	}
// 	return true;
// }


/**
 * ISとの切断処理
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
void DMAccess::DMDisconnect(void) {
	_DMcon->disconnect();

}


/**
 * ISとの再接続処理
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
void DMAccess::DMReconnect(void) {
	_DMcon->reconnect();
}

/* IS連携部 */
// XML実行
// bool DMAccess::changeIDExec(string _queryStr) {
// 	string _query = _queryStr;

// 	ResultSet rs;
// 	try {
// 		rs = _DMcon->changeid(_query);
// 	} catch (ConnectionFailedException const&) {
// 		cerr << "[" << __func__ << "] Connection Failed." << endl;
// 		return false;
// 	} catch (SQLException const&) {
// 		cerr << "[" << __func__ << "] Query is wrong." << endl;
// 		return true;
// 	} catch (...) {
// 		cerr << "[" << __func__ << "] unexpected error." << endl;
// 		return false;
// 	}

// 	return true;
// }


/**
 * ISへの継続クエリ登録
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
unsigned int DMAccess::continuousQueryExec(string *queryStr, std::function<void (ResultSet)> fc, string *outMsg) {
	unsigned int _mngId = 0;
	try {
		_mngId = _DMcon->registerQuery(*queryStr, fc);
		*outMsg = "Continuous Query is accepted successfully. mngId: " + to_string(_mngId);
	} catch (ConnectionFailedException) {
		cerr << "[" << __func__ << "] Connection Failed." << endl;
		*outMsg = "Connection For Continuous Query Failed.";
		return 0;
	} catch (ConnectionTimeoutException) {
		cerr << "[" << __func__ << "] Connection Timeout." << endl;
		*outMsg = "Continuous Query request is Timeout. Sorry. Please Retry.";
		return 0;
	} catch (SQLException e) {
		cerr << "[" << __func__ << "] SQL is wrong." << endl;
		*outMsg = "Continuous Query SQL Error:" + e.getMessage();
		return 0;
	} catch (...) {
		cerr << "[" << __func__ << "] unexpected error." << endl;
		*outMsg = "Continuous Query Unexpected Error.";
		return 0;
	}
	return _mngId;
}

/**
 * ISへのクエリ取り下げ
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
bool DMAccess::cancelQuery(unsigned int mngId) {
	try {
		_DMcon->cancelQuery(mngId);
	} catch (ConnectionFailedException) {
		cerr << "[" << __func__ << "] Connection Failed." << endl;
		return false;
	} catch (InvalidArgumentException e) {
		cerr << "[" << __func__ << "] Invalid Argument. " + e.getMessage() << endl;
	} catch (...) {
		cerr << "[" << __func__ << "] unexpected error." << endl;
		return false;
	}
	return true;
}


/**
 * 座標情報の取得
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
string DMAccess::getValue(string input, int colSize) {
	if (colSize == 1) return input;
	if (input.find("[") == 0 && input.find("]") == input.size() - 1) return input;
	if (input.find(",") == input.npos) return input;
	return "\"" + input + "\"" ;
}


/**
 * クエリ取得結果への処理（コールバック）
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
void DMAccess::callbackForSelfPosStream(ResultSet rs, RecipBufferQueue& q) {
	ResultSetMetaData rsmd = rs.getResultSetMetaData();
	int colSize = rsmd.getColumnSize();
	Recipient recp;
	std::string s;

	while (rs.next()) {
		s = "";
		for (int i = 0; i < colSize; i++) {
			if (i > 0) s += ",";
			string val = getValue(rs.getString(i), colSize);
			s += val;
			if (i == 1){
				recp.rsu_id = val;
			} else if (i == 2){
				recp.cloud_id = val;
			}
		}
		q.Push(recp);
	}
}


/**
 * クエリ取得結果への処理（コールバック）
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
void DMAccess::callbackForStream(ResultSet rs, string (*point_lists)[6], RecipBufferQueue& q) {
	ResultSetMetaData rsmd = rs.getResultSetMetaData();
	int colSize = rsmd.getColumnSize();

	double point_lat = 0.0;
	double point_lon = 0.0;

	double query_lat = 0.0;
	double query_lon = 0.0;
	
	string s = "";
	Recipient recp;

	// 離心率を求める
	double longRad = 6378137.000;// 長半径（赤道半径）
	double shortRad = 6356752.314245;// 短半径（極半径）
	double E = std::sqrt((std::pow(longRad, 2) - std::pow(shortRad, 2)) / std::pow(longRad, 2));// 離心率

	while (rs.next()) {
		s = "";
		for (int i = 0; i < colSize; i++) {
			if (i > 0) s += ",";
			string val = getValue(rs.getString(i), colSize);
			s += val;
			if (i == 1){
				query_lat = stod(val) / 10000000;
			} else if (i == 2){
				query_lon = stod(val) / 10000000;
			}
			if (i == rsmd.getColumnSize() - 1) {
				s += "," + to_string(rs.getEpochTime(0));
				s += "," + to_string(DmUtil::getTimeMillisec());
			}
		}
		/*
		cout << s << endl;
		const auto start = std::chrono::system_clock::now();
		std::cout << std::to_string(start.time_since_epoch().count()) << std::endl;
		*/

		for (int i = 0; i < 1; i++) {
			point_lat = stod(point_lists[i][1]);
			point_lon = stod(point_lists[i][2]);
			double Rx = (point_lat - query_lat) * M_PI / 180.0;// 2点の緯度の差
			double Ry = (point_lon - query_lon) * M_PI / 180.0;// 2点の経度の差
			double latAve = ((point_lat + query_lat) * M_PI / 180.0) / 2.0;// 2点の緯度の平均

			double W = std::sqrt(1.0 - std::pow(E, 2) * std::pow(sin(latAve), 2));

			double N = longRad / W;// 卯酉線曲率半径
			double M = (longRad * (1 - std::pow(E, 2))) / std::pow(W, 3);// 子午線曲率半径

			// 2点間の距離を求める（単位 m）
			double distance = std::sqrt(std::pow(Rx * M, 2) + std::pow(Ry * N * cos(latAve), 2));
			cout << to_string(distance) << endl;

			if (distance < 350.0 ) {
				cout << "within 350 meter" << endl;
				recp.rsu_id = point_lists[i][0];
				recp.cloud_id = point_lists[i][3];
				q.Push(recp);
			}
		}
		/*
		const auto now = std::chrono::system_clock::now();
		std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;
		*/
	}
}


/**
 * 登録する継続クエリ管理
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
bool DMAccess::continuousQuery(string _query, string (*point_lists)[6], RecipBufferQueue& q) {
	this->addTimestamp = addTimestamp;
    string outMsg = "";
	this->mngId = this->continuousQueryExec(&_query,
				std::bind(&DMAccess::callbackForStream, std::ref(*this), std::placeholders::_1, point_lists, ref(q)), &outMsg);
    std::cout << mngId << std::endl;
	if (mngId == 0) return false;
	return true;
}


/**
 * 登録する継続クエリ管理
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
bool DMAccess::continuousSelfposQuery(string _query, RecipBufferQueue& q) {
	this->addTimestamp = addTimestamp;
    string outMsg = "";
	this->mngId = this->continuousQueryExec(&_query,
				std::bind(&DMAccess::callbackForSelfPosStream, std::ref(*this), std::placeholders::_1, ref(q)), &outMsg);
    std::cout << mngId << std::endl;
	if (mngId == 0) return false;
	return true;
}


/**
 * クエリの取り下げ処理
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
bool DMAccess::cancelQueryForStream(void) {
	if (!this->cancelQuery(this->mngId)) {
		return false;
	}
	return true;
}
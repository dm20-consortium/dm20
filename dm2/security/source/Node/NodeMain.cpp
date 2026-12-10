#include "unistd.h"
#include "NodeMain.h"

Util dm2util;
volatile sig_atomic_t eflag = 0;
RecipBufferQueue recip_rcv_q(100000);

// std::vector<std::vector<std::string>> target_rsu_vector;

// /* デバッグ用 */
// print_2d(a, box[][]), print_2d(v, vector(二次元))
// template <typename T2D>
// void print_2d(const T2D& a, const std::string& name = "2d") {
//     std::cerr << name << std::endl;
//     size_t i = 0;
//     for (const auto& row : a) {
//         std::cerr << "  [" << i++ << "] ";
//         bool first = true;
//         for (const auto& x : row) {
//             if (!first) std::cerr << ", ";
//             std::cerr << x;
//             first = false;
//         }
//         std::cerr << std::endl;
//     }
// }

// 前後の空白だけを削除する（途中のスペースは残す）
std::string trim(const std::string& s)
{
    const char* ws = " \t\r\n";
    auto b = s.find_first_not_of(ws);
    if (b == std::string::npos) return "";
    auto e = s.find_last_not_of(ws);
    return s.substr(b, e - b + 1);
}

std::map<std::string, std::string> readConf(const std::string& path)
{
    std::ifstream ifs(path);
    std::map<std::string, std::string> conf;
    std::string line;

    while (std::getline(ifs, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;   // 空行・コメントを飛ばす

        auto pos = line.find('=');                      // 最初の '=' で分ける
        if (pos == std::string::npos) continue;

        std::string key   = trim(line.substr(0, pos));
        std::string value = trim(line.substr(pos + 1));
        conf[key] = value;
    }
    return conf;
}



void handler(int signum) {
  eflag = 1;
}

// vector<vector<string>> ReadParameterLines(string read_file){
//     ifstream ifs(read_file);
//     vector<vector<string>> para_lists = {{""}};
    
//     if(!ifs){
//         cout << "ファイル読込エラー" << endl;
//         return para_lists;
//     }

//     string str;
//     bool isFirst=true;
//     while(getline(ifs, str)){
//         string token;
//         istringstream stream(str);
//         vector<string> lines;
        
//         while(getline(stream, token, ',')){
//             lines.push_back(token);
//         }

//         //最初のループで、0行目の初期化行を削除
//         if(isFirst){
//             para_lists.erase(para_lists.begin()); 
//             isFirst = false;
//         }
        
//         para_lists.push_back(lines);
//     }
    
//     ifs.close();
//     return para_lists;
// }



int main(int argc, char* argv[])
{
    int ch;
    struct stat buffer;
    bool requestSpecify = false;
    bool requestAA = false;
    bool requestEA = false;
    bool changePseudonymID = false;
    string rsuid = "";
    int times = 0;
	while ((ch = getopt(argc, argv, "A:EPR::")) != -1) {
		switch (ch) {
    		case 'A':
                times = stoi(optarg);
                requestAA = true;
                break;
    		case 'E':
                requestEA = true;
                break;
            case 'P':
                changePseudonymID = true;
                break;
            case 'R':
                if (optind < argc) {
                    string opt = argv[optind];
                    if (opt.substr(0,1) != "-") {
                        rsuid = opt;
                    }
                }
                requestSpecify = true;
                break;
        }
    }

    unsigned long long my_sid = stoull(dm2util.ReadConfigPath("MY_STATION_ID", "../../conf/dm2.conf"));
    unsigned long long aa_sid = stoull(dm2util.ReadConfigPath("AA_STATION_ID", "../../conf/sec_conf/security.conf"));
    unsigned long long ea_sid = stoull(dm2util.ReadConfigPath("EA_STATION_ID", "../../conf/sec_conf/security.conf"));

    // recv thread
    thread RecvThread(RecvResponse);
    RecvThread.detach();
    
    //certificate
    if (requestAA){
        thread RPthread(ReqPseudonymWithCS, my_sid, aa_sid, times);
        RPthread.detach();
    }else if(requestEA){
        thread RRthread(ReqRealWithCS, my_sid, ea_sid);
        RRthread.detach();
    }else{
        //I2V PKI
        string location_list_file = "../../conf/sec_location/location_list.csv";
        bool request = (stat(location_list_file.c_str(), &buffer) == 0);
        if (request){
            

            if (signal(SIGINT, handler) == SIG_ERR) {
                cerr << "Signal Error" << endl;
                return -1;
            }
            if (requestSpecify){
                /* IS関連部 */
                // if (!dmr.DMConnect("", "", "", false, false)) return -1;
                // pseudonymXML(0);
                RequestSpecifyCrtificate(my_sid, location_list_file, rsuid);
                /* IS関連部 */
                // changeidRSU(location_list_file, rsuid);
            }else if (RSUSerchWithIS(location_list_file) == 0) {
                thread ReqThread(RequestCrtificate, my_sid, ref(recip_rcv_q));
                ReqThread.detach();
            } else {
                return -1;
            }
        }
    }

    while (true){
        if (eflag != 0) {
            break;
        }
        sleep(1);
    }
    try{
        /* IS関連部 */
        // DisconnectIS();
        quick_exit(0);
        return 0;
    } catch (...) {
        cerr << "DMとの接続に失敗しました" << endl;
        return -1;
    }

}


/**
 * ISとの通信処理
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
int RSUSerchWithIS(string location_list_file){
    string point_lists[4][6];
    //csv read 
    ifstream ifs(location_list_file);
    if(!ifs){
        cout << "ファイル読込エラ" << endl;
    }
    string str;
    int row = 0;
    while(getline(ifs, str)){
        string token;
        istringstream stream(str);
        int clm = 0;
        while(getline(stream, token, ',')){
            if ((clm == 1) || (clm == 2)){
                //point_lists[row][clm] = stod(token);
                point_lists[row][clm] = token;
                cout << token << endl;
            }else{
                point_lists[row][clm] = token;
            }
            clm++;
        }
        row++;
    }
    ifs.close();

    //is query
    //string query = "MASTER object_info SELECT time,latitude,longitude FROM object_info [rows 1]";
    
    string ip = "";
	string userid = "";
	string password = "";
    bool isSecureMode = false;
	bool isTransportMode = false;

    /* IS関連部 */
	// if (!dmr.DMConnect(ip, userid, password, isTransportMode, isSecureMode)) return -1;	
    // if (!dmr.continuousQuery(query, point_lists, ref(recip_rcv_q))) return -1;
    
    return 0;
}


int RSUcalcWithIS(string location_list_file){
    string point_lists[4][6];
    //csv read 
    ifstream ifs(location_list_file);
    if(!ifs){
        cout << "ファイル読み込みエラー。" << endl;
    }
    string str;
    int row = 0;
    while(getline(ifs, str)){
        string token;
        istringstream stream(str);
        int clm = 0;
        while(getline(stream, token, ',')){
            if ((clm == 1) || (clm == 2)){
                //point_lists[row][clm] = stod(token);
                point_lists[row][clm] = token;
                cout << token << endl;
            }else{
                point_lists[row][clm] = token;
            }
            clm++;
        }
        row++;
    }
    ifs.close();

    //is query
    string query = "MASTER object_info_0_8_1 SELECT time,latitude,longitude FROM object_info_0_8_1 [rows 1] where information_source_list = [305419896,0,0,0]";
    
    string ip = "";
	string userid = "";
	string password = "";
    bool isSecureMode = false;
	bool isTransportMode = false;

    /* IS連携部 */
	// if (!dmr.DMConnect(ip, userid, password, isTransportMode, isSecureMode)) return -1;	
    // if (!dmr.continuousQuery(query, point_lists, ref(recip_rcv_q))) return -1;
    
    return 0;
}


/**
 * ISとの処理
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */
/* IS連携部 */
// void DisconnectIS(){
//         dmr.DMReconnect();
//         dmr.cancelQueryForStream();
//         dmr.DMDisconnect();
// }


int RequestCrtificate(unsigned long long src_sid, RecipBufferQueue& q){
    Recipient reci_data;

    while(true){
        recip_rcv_q.Pop(reci_data);
	    cout << reci_data.rsu_id << endl;
        cout << reci_data.cloud_id << endl;
        if (find(manageID.begin(), manageID.end(),  reci_data.rsu_id + "_" + reci_data.cloud_id) == manageID.end()){
            manageID.push_back(reci_data.rsu_id + "_" + reci_data.cloud_id);
            cout << reci_data.rsu_id + "_" + reci_data.cloud_id << endl;

            CS::security_crt_message req_message;
            req_message.csr_size = 0;
            req_message.station_id = stoull(reci_data.rsu_id);
            req_message.ea_res = false;
            req_message.crt_size = 0;

            int bufLength = sizeof(security_crt_message) - (3000 - (req_message.crt_size + req_message.csr_size));
            char *buf_char = reinterpret_cast<char*>(&req_message);
            std::string buf_str(buf_char, bufLength);

            csSend.start(src_sid, stoull(reci_data.cloud_id), buf_str);
        }
    }
}

/* IS関連部 */
// int changeidRSU(string location_list_file, string specifyRsu){
//     string point_lists[4][6];
//     ifstream ifs(location_list_file);
//     if(!ifs){
//         cout << "ファイル読込エラー" << endl;
//     }
//     string str;
//     int row = 0;
//     while(getline(ifs, str)){
//         string token;
//         istringstream stream(str);
//         int clm = 0;
//         while(getline(stream, token, ',')){
//             if ((clm == 1) || (clm == 2)){
//                 //point_lists[row][clm] = stod(token);
//                 point_lists[row][clm] = token;
//                 cout << token << endl;
//             }else{
//                 point_lists[row][clm] = token;
//             }
//             clm++;
//         }
//         row++;
//     }
//     ifs.close();

//     std::vector<std::string> rsulist;
// 	std::stringstream ss(specifyRsu);
// 	std::string part;
// 	while (std::getline(ss, part, ',')) {
// 		rsulist.push_back(part);
// 	}

//     std::vector<std::vector<std::string>> target_rsu_vector;

//     for (size_t i = 0; i < rsulist.size(); ++i){
//         for (int index = 0; index < 4; ++index){
//             if (point_lists[index][0] == rsulist[i]){
//                 std::vector<std::string> target_rsu;
//                 target_rsu.push_back(point_lists[index][0]);
//                 target_rsu.push_back(point_lists[index][1]);
//                 target_rsu.push_back(point_lists[index][2]);
//                 target_rsu_vector.push_back(target_rsu);
//             }
//         }
//     }

//     // ?string query = dm2util.ReadConfigPath("IS_QUERY", "../../conf/sec_conf/security.conf");
//     string query = readConf("../../conf/sec_conf/security.conf")["IS_QUERY"];
//     cerr << "query : " << query << endl;
    
//     string ip = "";
// 	string userid = "";
// 	string password = "";
//     bool isSecureMode = false;
// 	bool isTransportMode = false;


//     if (!dmr.continuousSelfposQuery(query, ref(recip_rcv_q))) return -1;

//     double point_lat = 0.0;
// 	double point_lon = 0.0;
// 	double query_lat = 0.0;
// 	double query_lon = 0.0;
	
// 	string s = "";
// 	Recipient recp;

// 	// 離心率を求める
// 	double longRad = 6378137.000;// 長半径（赤道半径）
// 	double shortRad = 6356752.314245;// 短半径（極半径）
// 	double E = std::sqrt((std::pow(longRad, 2) - std::pow(shortRad, 2)) / std::pow(longRad, 2));// 離心率

//     Recipient reci_data;
//     int i = 0;
//     int pseudonymIndex = 1;
//     bool enterFlag = false;



//     while(true){
//         recip_rcv_q.Pop(reci_data);
// 	    //cout << reci_data.rsu_id << endl;
//         //cout << reci_data.cloud_id << endl;

// 		query_lat = stod(reci_data.rsu_id) / 10000000;
// 		query_lon = stod(reci_data.cloud_id) / 10000000;
        
//         point_lat = stod(target_rsu_vector[i][1]);
// 		point_lon = stod(target_rsu_vector[i][2]);
//         double Rx = (point_lat - query_lat) * M_PI / 180.0;// 2点の緯度の差
//         double Ry = (point_lon - query_lon) * M_PI / 180.0;// 2点の経度の差
//         double latAve = ((point_lat + query_lat) * M_PI / 180.0) / 2.0;// 2点の緯度の平均

//         double W = std::sqrt(1.0 - std::pow(E, 2) * std::pow(sin(latAve), 2));

//         double N = longRad / W;// 卯酉線曲率半径
//         double M = (longRad * (1 - std::pow(E, 2))) / std::pow(W, 3);// 子午線曲率半径

//         // 2点間の距離を求める（単位 m）
//         double distance = std::sqrt(std::pow(Rx * M, 2) + std::pow(Ry * N * cos(latAve), 2));
//         cerr << "location_list ID" << target_rsu_vector[i][0]<< endl;
//         cerr << "distance : " << to_string(distance) << "m" << endl;

//         if (enterFlag){
//             // if (distance > 8.0){
//             if(distance > 40.0){
//                 pseudonymXML(pseudonymIndex);
//                 enterFlag = false;
//                 pseudonymIndex++;
//                 i++;
//                 if (i == target_rsu_vector.size()){
//                     break;
//                 }
//             }
//         } else{
//             // if (distance < 5.0){
//             if(distance < 30.0){
//                 pseudonymXML(pseudonymIndex);
//                 pseudonymIndex++;
//                 enterFlag = true;
//             }
//         }
        
//     }



//     return 0;
// }


int RequestSpecifyCrtificate(unsigned long long src_sid, string location_list_file, string specifyRsu){
    cerr << "start srequest" << endl;
    Recipient reci_data;
    
    string point_lists[4][6];
    //csv read 
    ifstream ifs(location_list_file);
    if(!ifs){
        cout << "ファイル読み込みエラー" << endl;
    }
    string str;
    int row = 0;
    while(getline(ifs, str)){
        string token;
        istringstream stream(str);
        int clm = 0;
        while(getline(stream, token, ',')){
            if ((clm == 1) || (clm == 2)){
                //point_lists[row][clm] = stod(token);
                point_lists[row][clm] = token;
                cout << token << endl;
            }else{
                point_lists[row][clm] = token;
            }
            clm++;
        }
        row++;
    }
    ifs.close();

    std::vector<std::string> rsulist;
	std::stringstream ss(specifyRsu);
	std::string part;
	while (std::getline(ss, part, ',')) {
		rsulist.push_back(part);
	}

    for (size_t i = 0; i < rsulist.size(); ++i){
        for (int index = 0; index < 4; ++index){
            if (point_lists[index][0] == rsulist[i]){
                cout << point_lists[index][0] + "_" + point_lists[index][3] << endl;

                CS::security_crt_message req_message;
                req_message.csr_size = 0;
                req_message.station_id = stoull(point_lists[index][0]);
                req_message.ea_res = false;
                req_message.crt_size = 0;

                int bufLength = sizeof(security_crt_message) - (3000 - (req_message.crt_size + req_message.csr_size));
                char *buf_char = reinterpret_cast<char*>(&req_message);
                std::string buf_str(buf_char, bufLength);

                csSend.start(src_sid, stoull(point_lists[index][3]), buf_str);
            }
        }
    }
    return 0;
}


/**
 * CSとの通信処理(車両→仮名発行要求)
 *
 * @author	Ryosuke Takeuchi
 * @date	2025/3/
 *
 */
 int ReqPseudonymWithCS(unsigned long long src_sid, unsigned long long dst_sid, int times){
	for (int i = 0; i < times; ++i){
        const auto now = std::chrono::system_clock::now();
        std::cout << "start_request" << std::endl;
        std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;
        CS::security_crt_message pseudonym_req_message;

        pseudonym_req_message.station_id = NULL;
        pseudonym_req_message.ea_res = false;

        //自己証明用の証明書
        struct stat buffer;
        string crt_file = "../crt/car.crt";
        string crt_message;
        cout << crt_file << endl;
        if (stat(crt_file.c_str(), &buffer) == 0){
            crt_message = readCertificateFile(crt_file);
        }

        std::ifstream ivFile("../../conf/cs_aes/iv.bin", std::ios::binary);
        std::string iv_((std::istreambuf_iterator<char>(ivFile)), std::istreambuf_iterator<char>());
        std::string encryptedMessage = SEC::I2vCryptoProcessor::encryptThenMACMessage(crt_message, iv_);
        pseudonym_req_message.crt_size = encryptedMessage.length();
        memset(pseudonym_req_message.message, 0, 3000);
        memcpy(pseudonym_req_message.message, encryptedMessage.c_str(), encryptedMessage.length());

        //作成した仮名CSR
        GenerateKey();
        std::random_device seed_gen;
        // メルセンヌ・ツイスター法による乱数エンジン
        std::mt19937 engine(seed_gen());
        // 0から999999までの範囲で乱数を生成するための分布を定義
        std::uniform_int_distribution<> dist(0, 999999);
        // 乱数を1つ生成
        int random_number = dist(engine);
        cout << random_number << endl;
        // 6桁のゼロ埋め形式で出力
        //std::stringstream ss;
        //ss << std::setw(6) << std::setfill('0') << random_number;
        //ss <<  100000000000 + random_number;
        std::string ss;
        ss = to_string(100000000000 + random_number);


        //MakeCsr(ss.str());
        MakeCsr(ss);
        //cout << "subject_" << to_string(i) << endl;

        //struct stat buffer;
        string csr_file = "./csr.csr";
        string csr_message;
        if (stat(csr_file.c_str(), &buffer) == 0){
            csr_message = readCertificateFile(csr_file);
        }
        pseudonym_req_message.csr_size = csr_message.length();
        memcpy(pseudonym_req_message.message + encryptedMessage.length(), csr_message.c_str(), csr_message.length());

        int bufLength = sizeof(security_crt_message) - (3000 - (pseudonym_req_message.crt_size + pseudonym_req_message.csr_size));
        char *buf_char = reinterpret_cast<char*>(&pseudonym_req_message);
        std::string buf_str(buf_char, bufLength);
        
        //CsSender csSend;
        csSend.start(src_sid,dst_sid,buf_str);
    }

	return 0;
}


/**
 * CSとの通信処理(車両→仮名発行要求)
 *
 * @author	Ryosuke Takeuchi
 * @date	2025/3/
 *
 */
 int ReqRealWithCS(unsigned long long src_sid, unsigned long long dst_sid){
	const auto now = std::chrono::system_clock::now();
	std::cout << "start_request" << std::endl;
	std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;
    CS::security_crt_message pseudonym_req_message;

    pseudonym_req_message.station_id = NULL;
    pseudonym_req_message.ea_res = false;
    pseudonym_req_message.crt_size = 0;

    //作成した仮名CSR
    GenerateKey();
    MakeCsr("12345");
    //cout << "subject_" << to_string(i) << endl;

    struct stat buffer;
	string csr_file = "./csr.csr";
	string csr_message;
	if (stat(csr_file.c_str(), &buffer) == 0){
		csr_message = readCertificateFile(csr_file);
	}
    pseudonym_req_message.csr_size = csr_message.length();
    memcpy(pseudonym_req_message.message, csr_message.c_str(), csr_message.length());

    int bufLength = sizeof(security_crt_message) - (3000 - (pseudonym_req_message.crt_size + pseudonym_req_message.csr_size));
    char *buf_char = reinterpret_cast<char*>(&pseudonym_req_message);
	std::string buf_str(buf_char, bufLength);
    
	//CsSender csSend;
	csSend.start(src_sid,dst_sid,buf_str);

	return 0;
}

int RecvResponse(){
    csRecv.recv_start();
    while(1){
        CS::send_message_vector data;
        CS::security_crt_message recv_message;
        
        data = csRecv.get_data();
        memcpy(&recv_message, data.dm2_payload.data(), data.dm2_payload.size());
        if (recv_message.station_id != NULL){
            cout << "recv respose!" << endl;
            string aut_sid_dir = "../crt/" + to_string(data.header.src_station_id);
            if(mkdir(aut_sid_dir.c_str(), 0777) == 0){
                cout << "make_dir" << endl;
            }

            string filename = aut_sid_dir + "/" + to_string(recv_message.station_id) + ".crt";
            ofstream writing_file;
            writing_file.open(filename, ios::out);
            writing_file << recv_message.message << endl;

            cout << "file output!" << endl;

            struct stat buffer;
            if(stat(filename.c_str(), &buffer) == 0){
                FILE* fp_pubkey = fopen(filename.c_str(), "re");//ca crt
                if (!fp_pubkey) {
                    //LOG4CXX_WARN(logger,"Failed fopen");
                    cout << "Failed fopen" << endl;
                    return -1;
                }

                X509_STORE_CTX *xsc;
                X509_STORE *c;

                X509* cert = PEM_read_X509(fp_pubkey, NULL, NULL, NULL);
                xsc = X509_STORE_CTX_new();
                X509_STORE_CTX_init(xsc, c, cert, NULL);
                //LOG4CXX_WARN(logger, X509_verify_cert(xsc));
                //LOG4CXX_WARN(logger, X509_STORE_CTX_get_error(xsc));
                cout << X509_verify_cert(xsc) << endl;
                cout << X509_STORE_CTX_get_error(xsc) << endl;

                EVP_PKEY* pkey = X509_get_pubkey(cert);
                if (!pkey) {
                    //LOG4CXX_WARN(logger, "Failed X509_get_pubkey()");
                    cout << "Failed X509_get_pubkey()" << endl;
                    X509_free(cert);
                    return -1;
                }

                string keyname = "../crt/" + to_string(recv_message.station_id) + ".key";
                FILE* pub_key = fopen(keyname.c_str(),"w");
                PEM_write_PUBKEY(pub_key, pkey);

                X509_STORE_CTX_cleanup(xsc);
                X509_STORE_free(c);
                X509_free(cert);

                fclose(fp_pubkey);
                fclose(pub_key);
            }
            const auto now = std::chrono::system_clock::now();
            std::cout << "output pubric_key" << std::endl;
            std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;
        }else if (true){
            cout << "recv_req" << endl;
            if (recv_message.crt_size != 0 && recv_message.csr_size == 0){
                string filename = "../crt/pseudonym.crt";
                ofstream writing_file;
                ofstream outputFile("./pseudonym_list.txt", std::ios::app);
                writing_file.open(filename, ios::out);
                string csrMessage(recv_message.message, recv_message.crt_size);
                writing_file << csrMessage << endl;
                writing_file << "\0" << endl;
                cout << "file output!" << endl;
            
                FILE *fp = fopen(filename.c_str(), "r");
                if (!fp) {
                    std::cerr << "Error: Failed to open certificate file: " << filename << std::endl;
                    return 1;
                }
                X509 *cert = PEM_read_X509(fp, NULL, NULL, NULL);
                fclose(fp);
                if (!cert) {
                    std::cerr << "Error: Failed to read X.509 certificate from file: " << filename << std::endl;
                    return 1;
                }

                X509_NAME* subject_name = X509_get_subject_name(cert);
                std::string cn_value;
                int index = X509_NAME_get_index_by_NID(subject_name, NID_commonName, -1);
                if (index >= 0) {
                    X509_NAME_ENTRY* entry = X509_NAME_get_entry(subject_name, index);
                    if (entry) {
                        ASN1_STRING* data = X509_NAME_ENTRY_get_data(entry);
                        if (data) {
                            // ASN1_STRINGからUTF-8文字列に変換
                            unsigned char* utf8_cn = nullptr;
                            int utf8_len = ASN1_STRING_to_UTF8(&utf8_cn, data);
                            if (utf8_len > 0) {
                                cn_value = std::string(reinterpret_cast<char*>(utf8_cn), utf8_len);
                                OPENSSL_free(utf8_cn);
                            }
                        }
                    }
                }
                std::rename(filename.c_str(), ("../crt/" + cn_value + ".crt").c_str());
                outputFile << cn_value << "\n";
            }

            const auto now_ = std::chrono::system_clock::now();
            std::cout << "get_crt" << std::endl;
            std::cout << std::to_string(now_.time_since_epoch().count()) << std::endl;
        }else{
            cout << "recv_req" << endl;
            CS::security_crt_message recv_message;
            memcpy(&recv_message, data.dm2_payload.data(), data.dm2_payload.size());
            if (recv_message.crt_size != 0 && recv_message.csr_size == 0){
                string filename = "../crt/real.crt";
                ofstream writing_file;
                writing_file.open(filename, ios::out);
                string csrMessage(recv_message.message, recv_message.crt_size);
                writing_file << csrMessage << endl;
                writing_file << "\0" << endl;
                cout << "file output!" << endl;
            }
            const auto now_ = std::chrono::system_clock::now();
            std::cout << "get_crt" << std::endl;
            std::cout << std::to_string(now_.time_since_epoch().count()) << std::endl;
        }
        std::cout << "recv_out" << std::endl;
    }
}

/* IS連携部 */
// bool pseudonymXML(int index) {
//     struct stat buffer;
// 	string pseudonym_list_file = "./pseudonym_list.txt";
//     bool request = (stat(pseudonym_list_file.c_str(), &buffer) == 0);
//     std::string _query;
//     if (request){
//         // 入力ファイルストリームを作成
//         std::ifstream inputFile(pseudonym_list_file.c_str());
//         // ファイルの内容を格納するvector<string>
//         std::vector<std::string> lines;
//         std::string line;
//         // ファイルから1行ずつ読み込み、vectorに追加
//         // std::getline(ストリーム, 文字列) は、ストリームから改行までを読み込み、文字列に格納する
//         while (std::getline(inputFile, line)) {
//             lines.push_back(line);
//         }
//         // ファイルを閉じる
//         inputFile.close();
//         _query = "insert " + lines[index];
//     }else{
//         _query = "insert 9988776655";
//     }
    
//     try {
// 		if (dmr.changeIDExec(_query) == false) return false;
// 	} catch (...) {
// 		cerr << "DMとの接続に失敗しました" << endl;
// 		return false;
// 	}
//     cerr << "changed ID" << endl;
// 	return true;
// }


int GenerateKey(){
	BIO *out = NULL;
	FILE *fp = NULL;

	fp = fopen("private.key", "wt");
    out = BIO_new_fp(fp, 5);

	int nid = OBJ_sn2nid("prime256v1"); //curve_name = "prime256v1";
	if (nid == 0){
        nid = EC_curve_nist2nid("prime256v1");
	}
    if (nid == 0) {
        cout << "unknown curve name" << endl;
    }

	EC_GROUP *group = NULL;
	group = EC_GROUP_new_by_curve_name(nid);
    if (group == NULL) {
        //BIO_printf(bio_err, "unable to load elliptic curve parameters\n");
		cout << "unable to load elliptic curve parameters\n" << endl;
    }
	
    EC_GROUP_set_asn1_flag(group, OPENSSL_EC_NAMED_CURVE);
    EC_GROUP_set_point_conversion_form(group, POINT_CONVERSION_UNCOMPRESSED);

	EC_KEY *eckey = EC_KEY_new();
	if (eckey == NULL){
		cout << "unable to load elliptic curve parameters\n" << endl;
	}
	if (EC_KEY_set_group(eckey, group) == 0) {
		//BIO_printf(bio_err, "unable to set group when generating key\n");
		cout << "unable to set group when generating key\n" << endl;
		EC_KEY_free(eckey);
        return -1;
	}
	if (!EC_KEY_generate_key(eckey)) {
		//BIO_printf(bio_err, "unable to generate key\n");
		cout << "unable to generate key\n" << endl;
		EC_KEY_free(eckey);
		//ERR_print_errors(bio_err);
		//goto end;
        return -1;
	}
    PEM_write_bio_ECPrivateKey(out, eckey, NULL, NULL, 0, NULL, NULL);

    EC_KEY_free(eckey);
	fclose(fp);
    fp = NULL;
	EC_GROUP_free(group);
	out = NULL;
	auto now = std::chrono::system_clock::now();
	std::cout << "key" << std::endl;
	std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;
    return 0;
}


int MakeCsr(string subject_number){
    CONF *req_conf = NULL;
	CONF *addext_conf = NULL;
	BIO *in_;
    BIO *out = NULL;
	in_ = BIO_new_file("/etc/ssl/openssl.cnf", "rt");
	if (in_ == NULL){
		cout << "in_NULL\n" << endl;
		return -1;
	}

	CONF *conf;
	long errorline = -1;
	conf = NCONF_new(NULL);
    int i = NCONF_load_bio(conf, in_, &errorline);
	if (i <= 0){
		cout << "unable to app_load_config()\n" << endl;
	}
	BIO_free(in_);
	req_conf = conf;

	//const EVP_MD *md_alg = NULL;
	const EVP_MD *digest = NULL;
	digest = EVP_get_digestbyname("sha256");

	char *extensions = NULL;
	extensions = NCONF_get_string(req_conf, "req", "x509_extensions");
	if (extensions != NULL) {
		X509V3_CTX ctx;
		X509V3_set_ctx_test(&ctx);
		X509V3_set_nconf(&ctx, req_conf);
		if (!X509V3_EXT_add_nconf(req_conf, &ctx, extensions, NULL)) {
			cout << "X509V3_EXT_add_nconf()\n" << endl;
		}
	}

	char *req_exts = NULL;
	req_exts = NCONF_get_string(req_conf, "req", "req_extensions");
	if (req_exts != NULL) {
		X509V3_CTX ctx;
		X509V3_set_ctx_test(&ctx);
		X509V3_set_nconf(&ctx, req_conf);
		if (!X509V3_EXT_add_nconf(req_conf, &ctx, req_exts, NULL)) {
			cout << "X509V3_EXT_add_nconf()\n" << endl;
		}
	}

	BIO* pkey_bio = BIO_new_file("private.key", "r");
	EVP_PKEY* pkey = PEM_read_bio_PrivateKey(pkey_bio, NULL, NULL, NULL);
    
	X509_REQ *req = NULL;
    req = X509_REQ_new();
    if (req == NULL) {
        cout << "req()\n" << endl;
    }
   
	X509_NAME *n;
    std::string sub ="CN=" + subject_number;
    if ((n = parseName(sub.c_str(), MBSTRING_ASC, 0)) == NULL){
		return -1;
	}
        
	if (!X509_REQ_set_subject_name(req, n)) {
        X509_NAME_free(n);
        return -1;
    }
    X509_NAME_free(n);

	if (!X509_REQ_set_pubkey(req, pkey)){
		cout << "X509_REQ_set_pubkey()\n" << endl;
	}

	X509V3_CTX ext_ctx;
	/* Set up V3 context struct */
	X509V3_set_ctx(&ext_ctx, NULL, NULL, req, NULL, 0);
	X509V3_set_nconf(&ext_ctx, req_conf);
	/* Add extensions */
	if (req_exts != NULL && !X509V3_EXT_REQ_add_nconf(req_conf, &ext_ctx,req_exts, req)) {
		cout << "Error Loading extension section" << endl;
	}
	if (addext_conf != NULL && !X509V3_EXT_REQ_add_nconf(addext_conf, &ext_ctx, "default", req)) {
		cout << "Error Loading command line extensions\n" << endl;
	}
	
    EVP_MD_CTX *mctx = EVP_MD_CTX_new();
	EVP_PKEY_CTX *pkctx = NULL;
	EVP_DigestSignInit(mctx, &pkctx, digest, NULL, pkey);
    X509_REQ_sign_ctx(req, mctx);
    EVP_MD_CTX_free(mctx);

	out = BIO_new_file("./csr.csr", "w");
	i = PEM_write_bio_X509_REQ(out, req);
	BIO_free(out);
	auto now = std::chrono::system_clock::now();
	std::cout << "CSR" << std::endl;
	std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;

    return 0;
}


string readCertificateFile(string filePath){
    string retMessage;
    ifstream ifs(filePath);
    if(!ifs){
        cout << "ファイル読み込みエラー。" << endl;
        cout << filePath << endl;
    }
    string str;
    while(getline(ifs, str)){
        retMessage = retMessage + str;
        if (str.find("END CERTIFICATE") == string::npos){
            retMessage = retMessage + "\n";
        }
    }
    return retMessage;
}


X509_NAME *parseName(const char *cp, long chtype, int canmulti){
    int nextismulti = 0;
    char *work;
    X509_NAME *n;

    n = X509_NAME_new();
    if (n == NULL){
		return NULL;
	}
        
    work = OPENSSL_strdup(cp);
    if (work == NULL){
		return NULL;
	}

    while (*cp) {
        char *bp = work;
        char *typestr = bp;
        unsigned char *valstr;
        int nid;
        int ismulti = nextismulti;
        nextismulti = 0;

        /* Collect the type */
        while (*cp && *cp != '=')
            *bp++ = *cp++;
        if (*cp == '\0') {
           return NULL;
        }
        *bp++ = '\0';
        ++cp;

        /* Collect the value. */
        valstr = (unsigned char *)bp;
        for (; *cp && *cp != '/'; *bp++ = *cp++) {
            if (canmulti && *cp == '+') {
                nextismulti = 1;
                break;
            }
            if (*cp == '\\' && *++cp == '\0') {
                cerr << "escape character at end of string" << endl;
                return NULL;
            }
        }
        *bp++ = '\0';

        /* If not at EOS (must be + or /), move forward. */
        if (*cp)
            ++cp;

        /* Parse */
        nid = OBJ_txt2nid(typestr);
        if (nid == NID_undef) {
			cerr << "Skipping unknown attribute " << endl;
            continue;
        }
        if (*valstr == '\0') {
			cerr << "No value provided for Subject Attribute " << endl;
            continue;
        }
        if (!X509_NAME_add_entry_by_NID(n, nid, chtype,
                                        valstr, strlen((char *)valstr),
                                        -1, ismulti ? -1 : 0))
            return NULL;
    }
    OPENSSL_free(work);
    return n;
}
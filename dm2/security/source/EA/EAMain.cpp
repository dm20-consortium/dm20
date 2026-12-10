#include "EAMain.h"

#include <iostream>
#include <pqxx/pqxx>

Util dm2util;

/**
 * メイン処理
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 * @return	なし
 */
int main(int argc, char* argv[])
{
    //Util dm2util;
    unsigned long long my_sid = stoull(dm2util.ReadConfigPath("MY_STATION_ID", "../../conf/dm2.conf"));
    CS::send_message_vector data;
	csRecv.recv_start();

    while(1){
        CS::security_crt_message recv_message;
        data = csRecv.get_data();
        memcpy(&recv_message, data.dm2_payload.data(), data.dm2_payload.size());
        
        if (recv_message.crt_size != 0 && recv_message.csr_size == 0){
            VeryfyResWithCS(my_sid, data.header.src_station_id, recv_message);
        }
        else if (recv_message.crt_size == 0 && recv_message.csr_size != 0){
            realResWithCS(my_sid, data.header.src_station_id, recv_message);
        }
        else if (recv_message.station_id != NULL){
            ResWithCS(my_sid, data.header.src_station_id, recv_message);
        }
    }
}


/**
 * CSとの通信処理(自己証明書検証返答)
 *
 * @author	Ryosuke Takeuchi
 * @date	202/1/
 *
 */
 int VeryfyResWithCS(unsigned long long src_sid, unsigned long long dst_sid, CS::security_crt_message recv_message){
	cout << "recv_req" << endl;
    unsigned long long dst_request = dst_sid;

    if (recv_message.crt_size != 0 && recv_message.csr_size == 0){
        unsigned char encryptedMessage[3000];
        memcpy(encryptedMessage, recv_message.message, recv_message.crt_size);
        std::ifstream ivFile("../../conf/cs_aes/iv.bin", std::ios::binary);
        std::string iv_((std::istreambuf_iterator<char>(ivFile)), std::istreambuf_iterator<char>());
        std::string st_encryptedMessage(reinterpret_cast<const char*>(encryptedMessage), recv_message.crt_size);
        std::string decryptedcrt = SEC::I2vCryptoProcessor::decryptEtMMessage(st_encryptedMessage, iv_);

        string filename = "./output_crt.crt";
		ofstream writing_file;
		writing_file.open(filename, ios::out);
		writing_file << decryptedcrt << endl;
		cout << "file output!" << endl;
    }
    
    //verfy
    VerifyCrt();
    CS::security_crt_message res_message;
    res_message.csr_size = 0;
    res_message.station_id = NULL;
    res_message.ea_res = true;
    res_message.crt_size = 0;

    int bufLength = sizeof(security_crt_message) - (3000 - (res_message.crt_size + res_message.csr_size));
    char *buf_char = reinterpret_cast<char*>(&res_message);
	std::string buf_str(buf_char, bufLength);

	csSend.start(src_sid,dst_request,buf_str);

	return 0;
}

int VerifyCrt(){
    X509_STORE_CTX *xsc;
    X509_STORE *c;
    bool pass = false;
    auto now = std::chrono::system_clock::now();
	std::cout << "verify" << std::endl;
	std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;
    if (!(c = X509_STORE_new())){
        //LOG4CXX_WARN(me->logger, "X509_STORE_new false.");
        cout << "X509_STORE_new false." << endl;        
        return 0;
    }

    if (!X509_STORE_load_locations(c, "./ca_cert.pem", NULL)) { //CA
        //LOG4CXX_WARN(me->logger,"X509_STORE_load_locations_failed");
        cout << "X509_STORE_load_locations_failed" << endl;
        return 0;
    } else{
        pass = true;
    }

    if (!pass) {
        X509_STORE_free(c);
        return 0;
    }

    FILE* fp_pubkey = fopen("output_crt.crt", "re");
    if (!fp_pubkey) {
        //LOG4CXX_WARN(me->logger,"Failed fopen");
        cout << "Failed fopen" << endl;
        return 0;
    }

    X509* cert_verify = PEM_read_X509(fp_pubkey, NULL, NULL, NULL);

    xsc = X509_STORE_CTX_new();
    X509_STORE_CTX_init(xsc, c, cert_verify, NULL);
    cout << X509_verify_cert(xsc) << endl;
    cout << X509_STORE_CTX_get_error(xsc) << endl;

    now = std::chrono::system_clock::now();
	std::cout << "verify" << std::endl;
	std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;
	
    return 0;
}

/**
 * CSとの通信処理(証明書送信)
 *
 * @author	Ryosuke Takeuchi
 * @date	2025/3/
 *
 */
 int realResWithCS(unsigned long long src_sid, unsigned long long dst_sid, CS::security_crt_message recv_message){
        cout << "recv_req" << endl;
        auto now = std::chrono::system_clock::now();
        std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;

        CS::security_crt_message res_message;
        unsigned long long dst_request = dst_sid;
        //std:: size_t index = 0;

        // requst_verify
        std::cout << "req_verify" << std::endl;
        string identify = std::to_string(now.time_since_epoch().count()) + "_" + std::to_string(dst_sid);
        string filename = "./csr" + std::to_string(now.time_since_epoch().count()) + "_" + std::to_string(dst_sid) + ".csr";
        ofstream writing_file;
        writing_file.open(filename, ios::out);
        string csrMessage(recv_message.message + recv_message.crt_size, recv_message.csr_size);
        writing_file << csrMessage << endl;
        cout << "csr_file output!" << endl;

        cert.SignCsr(filename);

        struct stat buffer;
        string crt_file = "./csr" + identify + ".crt";
        string crt_auth_info =  "dbname=" + dm2util.ReadConfigPath("AA_CRT_DB_NAME", "../../conf/sec_conf/security.conf")
                        + " user=" + dm2util.ReadConfigPath("AA_CRT_DB_USER", "../../conf/sec_conf/security.conf")
                        + " password=" + dm2util.ReadConfigPath("AA_CRT_DB_PASSWORD", "../../conf/sec_conf/security.conf")
                        + " host=" + dm2util.ReadConfigPath("AA_CRT_DB_HOST", "../../conf/sec_conf/security.conf")
                        + " port=" + dm2util.ReadConfigPath("AA_CRT_DB_PORT", "../../conf/sec_conf/security.conf");
        
        cerr << "crt認証情報：" << crt_auth_info<<endl;

        // crt_insert_to_db(crt_file, "dbname=enrolment_authority user=dm2 password=dm2 host=localhost port=5432");
        crt_insert_to_db(crt_file, crt_auth_info);
        string crt_message;
        if (stat(crt_file.c_str(), &buffer) == 0){
            ifstream ifs(crt_file);
            if(!ifs){
                cout << "crtファイル読み込みエラー。" << endl;
            }
            string str;
            while(getline(ifs, str)){
                crt_message = crt_message + str;
                if (crt_message.find("END CERTIFICATE") == std::string::npos){
                    crt_message = crt_message + "\n";
                }
            }
        }

        res_message.csr_size = 0;
        res_message.station_id = NULL;
        res_message.ea_res = NULL;
        res_message.crt_size = crt_message.length();
        memset(res_message.message, 0, 3000);
        memcpy(res_message.message, crt_message.c_str(), res_message.crt_size);

        int bufLength = sizeof(security_crt_message) - (3000 - (res_message.crt_size + res_message.csr_size));
        char *buf_char = reinterpret_cast<char*>(&res_message);
        std::string buf_str(buf_char, bufLength);

        cout << dst_request << endl;
        csSend.start(src_sid,dst_request,buf_str);
        now = std::chrono::system_clock::now();
        std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;
        std::cout << "====================" << std::endl;

    return 0;
}


/**
 * CSとの通信処理(証明書送信)
 *
 * @author	Ryosuke Takeuchi
 * @date	2024/10/04
 *
 */

int ResWithCS(unsigned long long src_sid, unsigned long long dst_sid, CS::security_crt_message recv_message){
	cout << "recv_req" << endl;
	cout << recv_message.station_id << endl;

    struct stat buffer;
    string crt_file = "../crt/" + to_string(recv_message.station_id) + "/" + to_string(recv_message.station_id) + ".crt";    
    string crt_message;
    cout << crt_file << endl;
    if (stat(crt_file.c_str(), &buffer) == 0){
        ifstream ifs(crt_file);
        if(!ifs){
            cout << "crtファイル読み込みエラー。" << endl;
        }
        string str;
        while(getline(ifs, str)){
            crt_message = crt_message + str + "\n";
        }
    }

    CS::security_crt_message res_message;
    res_message.csr_size = 0;
    res_message.station_id = recv_message.station_id;
    res_message.ea_res = true;
    res_message.crt_size = crt_message.length();
    memset(res_message.message, 0, 3000);
    memcpy(res_message.message, crt_message.c_str(), res_message.crt_size);

    int bufLength = sizeof(security_crt_message) - (3000 - (res_message.crt_size + res_message.csr_size));
    char *buf_char = reinterpret_cast<char*>(&res_message);
    std::string buf_str(buf_char, bufLength);

    csSend.start(src_sid, dst_sid, buf_str);
	
	return 0;
}

std::string format_asn1_time(const ASN1_TIME* asn1_time) {
    if (!asn1_time) {
        return "";
    }

    BIO* bio = BIO_new(BIO_s_mem());
    if (!bio) {
        return "";
    }

    ASN1_TIME_print(bio, asn1_time);

    char* data = NULL;
    long len = BIO_get_mem_data(bio, &data);
    std::string time_str(data, len);
    BIO_free(bio);

    // time_strのフォーマット例: Jul 12 01:35:31 2021 GMT
    // PostgreSQLのtimestamp with time zoneに変換
    // "YYYY-MM-DD HH:MM:SS GMT" にフォーマットし直す
    std::stringstream ss;
    ss << time_str;

    return time_str;
}


int crt_insert_to_db(const std::string& cert_path, const std::string& db_conn_info) {
    FILE *fp = fopen(cert_path.c_str(), "r");
    if (!fp) {
        std::cerr << "Error: Failed to open certificate file: " << cert_path << std::endl;
        return 1;
    }
    
    X509 *cert = PEM_read_X509(fp, NULL, NULL, NULL);
    fclose(fp);
    if (!cert) {
        std::cerr << "Error: Failed to read X.509 certificate from file: " << cert_path << std::endl;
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

    const ASN1_TIME *notBefore_time = X509_get0_notBefore(cert);
    const ASN1_TIME *notAfter_time = X509_get0_notAfter(cert);
    std::string notBefore_str = format_asn1_time(notBefore_time);
    std::string notAfter_str = format_asn1_time(notAfter_time);
    // メモリを解放
    X509_free(cert);
    
    if (notBefore_str.empty() || notAfter_str.empty()) {
        std::cerr << "Error: Could not retrieve certificate dates." << std::endl;
        return 1;
    }

    std::cout << "Certificate dates retrieved:" << std::endl;
    std::cout << "  notBefore: " << notBefore_str << std::endl;
    std::cout << "  notAfter:  " << notAfter_str << std::endl;
    
    // PostgreSQLに接続
    try {
        pqxx::connection C(db_conn_info);
        std::cout << "Connected to database " << C.dbname() << std::endl;

        pqxx::work W(C);
        std::string create_table_sql =
            "CREATE TABLE IF NOT EXISTS uniqueID_management ("
            "enrol_id VARCHAR(20) PRIMARY KEY,"
            "issue_date timestamp with time zone NOT NULL,"
            "expiration_date timestamp with time zone NOT NULL"
            ");";
        W.exec(create_table_sql);

        // SQLインジェクションを防ぐため、pqxx::work::quote()を使用
        std::string sql_query = "INSERT INTO uniqueID_management (enrol_id, issue_date, expiration_date) VALUES ("
                               + W.quote(cn_value) + ", "        
                               + W.quote(notBefore_str) + ", "
                               + W.quote(notAfter_str)  + ");";

        W.exec(sql_query);

        pqxx::result R = W.exec("SELECT enrol_id, issue_date, expiration_date FROM uniqueID_management;");
        std::cout << "\n--- uniqueID_management のデータ ---" << std::endl;
        for (pqxx::row row : R) {
            std::cout << "ID: " << row["enrol_id"].as<std::string>()
                      << ", issue_date: " << row["issue_date"].as<std::string>()
                      << ", expiration_date: " << row["expiration_date"].as<std::string>()<< std::endl;
        }
        std::cout << "----------------------" << std::endl;
        W.commit();
        std::cout << "Successfully inserted data into the database." << std::endl;
        
    } catch (const std::exception &e) {
        std::cerr << "Database error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}
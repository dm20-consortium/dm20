#include "AAMain.h"
#include <iostream>
#include <pqxx/pqxx>

Util dm2util;

int main(int argc, char* argv[]){
    // Util dm2util; 
    unsigned long long my_sid = stoull(dm2util.ReadConfigPath("MY_STATION_ID", "../../conf/dm2.conf"));

    CS::send_message_vector data;
    csRecv.recv_start();
    while(1){
        data = csRecv.get_data();
        pseudonymResAndReqWithCS(my_sid, 11, data);
    }
}


/**
 * CSとの通信処理(証明書送信)
 *
 * @author	Ryosuke Takeuchi
 * @date	2025/3/
 *
 */
 int pseudonymResAndReqWithCS(unsigned long long src_sid, unsigned long long dst_sid, CS::send_message_vector data){
    cout << "recv_req" << endl;
    auto now = std::chrono::system_clock::now();
    std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;

    CS::security_crt_message recv_message;
    CS::security_crt_message req_message;
    memcpy(&recv_message, data.dm2_payload.data(), data.dm2_payload.size());
    unsigned long long dst_request = dst_sid;
    std:: size_t index = 0;

    // requst_verify
    if (recv_message.crt_size != 0 && recv_message.csr_size != 0){
        std::cout << "req_verify" << std::endl;
        string identify = std::to_string(now.time_since_epoch().count()) + "_" + std::to_string(data.header.src_station_id);
        string filename = "./csr" + std::to_string(now.time_since_epoch().count()) + "_" + std::to_string(data.header.src_station_id) + ".csr";
        ofstream writing_file;
        writing_file.open(filename, ios::out);
        string csrMessage(recv_message.message + recv_message.crt_size, recv_message.csr_size);
        writing_file << csrMessage << endl;
        cout << "csr_file output!" << endl;
        writing_file.close();

        ofstream writing_file_;
        filename = "../crt/enc" + std::to_string(now.time_since_epoch().count()) + "_" + std::to_string(data.header.src_station_id) + ".crt";
        writing_file_.open(filename, ios::out);
        string crtMessage(recv_message.message, recv_message.crt_size);
        writing_file_ << crtMessage << endl;
        cout << "crt_file output!" << endl;
        writing_file_.close();

        idList.push_back(identify);
        index = idList.size() - 1;

        req_message.csr_size = 0;
        req_message.station_id = index;
        req_message.ea_res = false;
        req_message.crt_size = recv_message.crt_size;
        memset(req_message.message, 0, 3000);
        memcpy(req_message.message, recv_message.message, recv_message.crt_size);
    }

    else if ((recv_message.crt_size == 0 && recv_message.csr_size == 0) && recv_message.ea_res){
        std::cout << "res_verify" << std::endl;
        index = recv_message.station_id;

        std::list<std::string>::iterator itr;
        itr = idList.begin();
        for (int i = 0; i <= index; i++) {
                itr = itr++;
        }

        string car_identify = *itr;
        idList.erase(itr);

        dst_request = atoll(car_identify.substr(car_identify.find("_")+1).c_str());
        cout <<car_identify << endl;
        cout <<car_identify.substr(car_identify.find("_")) << endl;
        //sign_csr("./csr_" + std::to_string(dst_request) + ".csr");
        cert.SignCsr("./csr" + car_identify + ".csr");

        struct stat buffer;
        string crt_file = "./csr" + car_identify + ".crt";
        string encrypted_file = "enc" + car_identify + ".crt";
        string crt_auth_info =  "dbname=" + dm2util.ReadConfigPath("AA_CRT_DB_NAME", "../../conf/sec_conf/security.conf")
                                + " user=" + dm2util.ReadConfigPath("AA_CRT_DB_USER", "../../conf/sec_conf/security.conf")
                                + " password=" + dm2util.ReadConfigPath("AA_CRT_DB_PASSWORD", "../../conf/sec_conf/security.conf")
                                + " host=" + dm2util.ReadConfigPath("AA_CRT_DB_HOST", "../../conf/sec_conf/security.conf")
                                + " port=" + dm2util.ReadConfigPath("AA_CRT_DB_PORT", "../../conf/sec_conf/security.conf");
        cerr<<"crt認証情報：" << crt_auth_info<<endl;
        crt_insert_to_db(crt_file, encrypted_file, crt_auth_info);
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

        req_message.csr_size = 0;
        req_message.station_id = NULL;
        req_message.ea_res = true;
        req_message.crt_size = crt_message.length();
        memset(req_message.message, 0, 3000);
        memcpy(req_message.message, crt_message.c_str(), req_message.crt_size);
    }

    int bufLength = sizeof(security_crt_message) - (3000 - (req_message.crt_size + req_message.csr_size));
    char *buf_char = reinterpret_cast<char*>(&req_message);
    std::string buf_str(buf_char, bufLength);

    cout << dst_request << endl;
    csSend.start(src_sid,dst_request,buf_str);
    now = std::chrono::system_clock::now();
    std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;
    std::cout << "====================" << std::endl;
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


int crt_insert_to_db(const std::string& cert_path, const std::string& encrypted_file, const std::string& db_conn_info) {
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
            "CREATE TABLE IF NOT EXISTS pseudonym_management ("
            "pseudonym_id VARCHAR(20) PRIMARY KEY,"
            "issue_date timestamp with time zone NOT NULL,"
            "expiration_date timestamp with time zone NOT NULL,"
            "encrypted_crt VARCHAR(100) NOT NULL"
            ");";
        W.exec(create_table_sql);

        // SQLインジェクションを防ぐため、pqxx::work::quote()を使用
        std::string sql_query = "INSERT INTO pseudonym_management (pseudonym_id, issue_date, expiration_date, encrypted_crt) VALUES ("
                               + W.quote(cn_value) + ", "        
                               + W.quote(notBefore_str) + ", "
                               + W.quote(notAfter_str) + ", "
                               + W.quote(encrypted_file) + ");";

        W.exec(sql_query);

        pqxx::result R = W.exec("SELECT pseudonym_id, issue_date, expiration_date, encrypted_crt FROM pseudonym_management;");
        std::cout << "\n--- pseudonym_management のデータ ---" << std::endl;
        for (pqxx::row row : R) {
            std::cout << "ID: " << row["pseudonym_id"].as<std::string>()
                      << ", issue_date: " << row["issue_date"].as<std::string>()
                      << ", expiration_date: " << row["expiration_date"].as<std::string>()
                      << ", encrypted_crt: " << row["encrypted_crt"].as<std::string>() << std::endl;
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
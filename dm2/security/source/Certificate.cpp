#include "Certificate.h"

using namespace log4cxx;


int Certificate::CheckCsr(){
    BIO *out_ = NULL;
    X509_REQ *req = NULL;
	BIO *in__ = NULL;
	
	in__ = BIO_new_file("./csr.csr", "r");
	if (in__ == NULL){
		cout << "in_NULL" << endl;
	}
	req = PEM_read_bio_X509_REQ(in__, NULL, NULL, NULL);
	if (req == NULL) {
        cout << "unable to load X509 request" << endl;
	}
	out_ = BIO_new_file("./cn.csr", "w");
	X509_REQ_print_ex(out_, req, XN_FLAG_ONELINE, 0);
    return 0;
}


int Certificate::SignCsr(string file_name){
	auto now = std::chrono::system_clock::now();
	std::cout << "CRT" << std::endl;
	std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;

	X509_REQ *req = NULL;
	static CONF *req_conf_crt = NULL;
	BIO *in_cnf;

	in_cnf = BIO_new_file("/etc/ssl/openssl.cnf", "rt");
	if (in_cnf == NULL){
		cout << "in_NULL\n" << endl;
		return -1;
	}

	CONF *conf_crt;
	long errorline_crt = -1;
	conf_crt = NCONF_new(NULL);
    int i = NCONF_load_bio(conf_crt, in_cnf, &errorline_crt);
	if (i <= 0){
		cout << "unable to app_load_config()\n" << endl;
	}
	BIO_free(in_cnf);
	req_conf_crt = conf_crt;

	char *section = NULL;
	section = NCONF_get_string(req_conf_crt, "ca", "default_ca");

    const char *p;
	p = NCONF_get_string(req_conf_crt, NULL, "oid_file");
    if (p != NULL) {
        BIO *oid_bio = BIO_new_file(p, "r");

        if (oid_bio == NULL) {
            cout << "unable to oid_bio\n" << endl;
        } else {
            OBJ_create_objects(oid_bio);
            BIO_free(oid_bio);
        }
    }
    
    char *f;
    f = NCONF_get_string(req_conf_crt, section, "string_mask");
    if (f != NULL && !ASN1_STRING_set_default_mask_asc(f)) {
		cout << "unable to Invalid global string mask setting\n" << endl;
    }

    EVP_PKEY* pkey_crt = PEM_read_bio_PrivateKey(BIO_new_file("./ca_private.key", "r"), NULL, NULL, NULL);
    if (pkey_crt == NULL){
		/* load_key() has already printed an appropriate message */
        cout << "unable to load_key() \n" << endl;
	}
    char *certfile = "./ca_cert.pem";
    //X509 *x509 = NULL;
    X509 *x509p = NULL;
	BIO *cert;
	cert = BIO_new_file(certfile, "r");
	x509p = PEM_read_bio_X509_AUX(cert, NULL, 0, NULL);

    if (x509p == NULL){
		cout << "x509p\n" << endl;
	}
	if (!X509_check_private_key(x509p, pkey_crt)) {
        cout << "CA certificate and CA private key do not match\n" << endl;
    }

	int def_nid;
    int def_ret = EVP_PKEY_get_default_digest_nid(pkey_crt, &def_nid);
	/*
     * EVP_PKEY_get_default_digest_nid() returns 2 if the digest is
     * mandatory for this algorithm.
     */
	const EVP_MD *dgst = NULL;
	char *md = NULL;
    if (def_ret == 2 && def_nid == 0) {
        /* The signing algorithm requires there to be no digest */
        dgst = EVP_md_null();
    } else if (md == NULL
               && (md = NCONF_get_string(req_conf_crt, section, "default_md")) == NULL) {
        cout << "default_md== NULL\n" << endl;
    } else {
        if (strcmp(md, "default") == 0) {
            if (def_ret <= 0) {
                cout << "no default digest\n" << endl;
            }
            md = (char *)OBJ_nid2sn(def_nid);
        }
		dgst = EVP_get_digestbyname(md);
		if (dgst == NULL){
			cout << "no default digest\n" << endl;
		} 
    }

	const char *serialfile = NCONF_get_string(req_conf_crt, section, "serial");
	const char *extensions_csr = NCONF_get_string(req_conf_crt, section, "x509_extensions");
	X509V3_CTX ctx;
    X509V3_set_ctx_test(&ctx);
    X509V3_set_nconf(&ctx, req_conf_crt);
	if (!X509V3_EXT_add_nconf(req_conf_crt, &ctx, extensions_csr, NULL)) {
		cout << "Error Loading extension section\n" << endl;
		return 1;
	}
	BIGNUM *serial = NULL;
	BIO *in_serial = NULL;
    char buf[1024];
    ASN1_INTEGER *ai = NULL;
	ai = ASN1_INTEGER_new();
	in_serial = BIO_new_file(serialfile, "r");
	if (!a2i_ASN1_INTEGER(in_serial, ai, buf, 1024)) {
		cout << "unable to load number from\n" << endl;
    }
    serial = ASN1_INTEGER_to_BN(ai, NULL);
    if (serial == NULL) {
            cout << "error converting number from bin to BIGNUM\n" << endl;
    }

	X509 *x = NULL;
	long days = 1;

	BIO *in_csr = NULL;
	EVP_PKEY *pktmp = NULL;

	in_csr = BIO_new_file(file_name.c_str(), "r");
    if ((req = PEM_read_bio_X509_REQ(in_csr, NULL, NULL, NULL)) == NULL) {
        cout << "Error reading certificate request in_csr \n" << endl;
    }

	i = X509_REQ_verify(req, pktmp);
    pktmp = NULL;
    if (i < 0) {
		cout << "Signature verification problems....\n" << endl;
    }
    if (i == 0) {
		cout << "Signature did not match the certificate request\n" << endl;
    } else {
		cout << "Signature ok\n" << endl;
    }

    do_body(&x, pkey_crt, x509p, dgst, NULL, serial, days,
                req, extensions_csr, req_conf_crt);
	
    X509_REQ_free(req);
    
	int ext_i = file_name.find_last_of(".");
	std::string pathname = file_name.substr(0,ext_i);
	BIO *Sout = BIO_new_file((pathname + ".crt").c_str(), "w");

    PEM_write_bio_X509(Sout, x);

	now = std::chrono::system_clock::now();
	std::cout << "CRT_end" << std::endl;
	std::cout << std::to_string(now.time_since_epoch().count()) << std::endl;

    BIO_free(cert);
    BIO_free(Sout);
    return 0;
}


int Certificate::do_body(X509 **xret, EVP_PKEY *pkey, X509 *x509, const EVP_MD *dgst, 
                   STACK_OF(CONF_VALUE) *policy, BIGNUM *serial,
				   long days,X509_REQ *req, const char *ext_sect, CONF *lconf)
{
    X509_NAME *name = NULL;
    ASN1_STRING *str;
    ASN1_OBJECT *obj;
    X509 *ret = NULL;
    X509_NAME_ENTRY *ne;
    EVP_PKEY *pktmp;
    int i, j, nid;

    name = X509_REQ_get_subject_name(req);    
    for (i = 0; i < X509_NAME_entry_count(name); i++) {
        ne = X509_NAME_get_entry(name, i);
        str = X509_NAME_ENTRY_get_data(ne);
        obj = X509_NAME_ENTRY_get_object(ne);
        nid = OBJ_obj2nid(obj);

        if (nid == NID_pkcs9_emailAddress && str->type != V_ASN1_IA5STRING) {
            cout << "\nemailAddress type needs to be of type IA5STRING\n" << endl;
            return -1;
        }
        if (str->type != V_ASN1_BMPSTRING && str->type != V_ASN1_UTF8STRING) {
            j = ASN1_PRINTABLE_type(str->data, str->length);
            if ((j == V_ASN1_T61STRING && str->type != V_ASN1_T61STRING) ||
                (j == V_ASN1_IA5STRING && str->type == V_ASN1_PRINTABLESTRING))
            {
                cout << "\nThe string contains characters that are illegal for the ASN.1 type\n" << endl;
                return -1;
            }
        }
    }

    if ((ret = X509_new()) == NULL){
        return -1;
    }
    if (BN_to_ASN1_INTEGER(serial, X509_get_serialNumber(ret)) == NULL){
        return -1;
    }
    if (!X509_set_issuer_name(ret, X509_get_subject_name(x509))){
        return -1;
    }
    if (X509_gmtime_adj(X509_getm_notBefore(ret), 0) == NULL){
        return -1;
    }
    if (X509_time_adj_ex(X509_getm_notAfter(ret), days, 0, NULL) == NULL){
        return -1;
    }

    if (!X509_set_subject_name(ret, name)){
        return -1;
    }
        
    pktmp = X509_REQ_get0_pubkey(req);
    if (!X509_set_pubkey(ret, pktmp)){
        return -1;
    }

    /* Lets add the extensions, if there are any */

    if (ext_sect) {
        X509V3_CTX ctx;
        X509V3_set_ctx(&ctx, x509, ret, req, NULL, 0);
        X509V3_set_nconf(&ctx, lconf);

        if (!X509V3_EXT_add_nconf(lconf, &ctx, ext_sect, ret)) {
            cout << "ERROR: adding extensions in section\n" << endl;
            return -1;
        }
    }

	const STACK_OF(X509_EXTENSION) *exts = X509_get0_extensions(ret);
	if (exts != NULL && sk_X509_EXTENSION_num(exts) > 0){
		/* Make it an X509 v3 certificate. */
		if (!X509_set_version(ret, 2)){
			return -1;
		}
	}

    pktmp = X509_get0_pubkey(ret);
    if (EVP_PKEY_missing_parameters(pktmp) && !EVP_PKEY_missing_parameters(pkey)){
        EVP_PKEY_copy_parameters(pktmp, pkey);
    }

    EVP_MD_CTX *mctx = EVP_MD_CTX_new();
    
    EVP_PKEY_CTX *pkctx = NULL;
    int def_nid;
    if (mctx == NULL){
        return -1;
    }
    if (EVP_PKEY_get_default_digest_nid(pkey, &def_nid) == 2 && def_nid == NID_undef) {
        dgst = NULL;
    }
    if (!EVP_DigestSignInit(mctx, &pkctx, dgst, NULL, pkey)){
        return -1;
    }
    X509_sign_ctx(ret, mctx);
    EVP_MD_CTX_free(mctx);
    
	*xret = ret;
    return 1;
}

//
// Created by kcunko on 2.4.2020..
//

#include <iostream>
#include <cstdlib>
#include <string>
#include <iomanip>
#include <cryptopp/hex.h>
#include <cryptopp/hmac.h>
#include <cryptopp/sha.h>
#include <cryptopp/gzip.h>
#include <cryptopp/filters.h>
#include <cryptopp/modes.h>
#include <cryptopp/aes.h>
#include <cryptopp/gcm.h>
#include <cryptopp/files.h>
#include <cryptopp/base64.h>
#include <cryptopp/simple.h>
#include <boost/algorithm/hex.hpp>
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/beast/version.hpp>
#include <boost/asio/connect.hpp>
#include <boost/asio/ip/tcp.hpp>
#include <boost/asio/ssl/error.hpp>
#include <boost/asio/ssl/stream.hpp>

//#include <boost/log/core.hpp>
//#include <boost/log/expressions.hpp>
#include <boost/log/trivial.hpp>

#include <boost/json.hpp>
#include <string>

#include "crypttxt.h"
#include "helpers.h"

using tcp = boost::asio::ip::tcp;       // from <boost/asio/ip/tcp.hpp>
namespace ssl = boost::asio::ssl;       // from <boost/asio/ssl.hpp>
namespace http = boost::beast::http;    // from <boost/beast/http.hpp>


std::string crypt_txt (const std::string& ckey, const std::string& plaintext, unsigned int keylength, unsigned int blocksize)
{
    std::string res;
    try {
        CryptoPP::byte key[CryptoPP::AES::DEFAULT_KEYLENGTH], iv[CryptoPP::AES::BLOCKSIZE];
        memset(key, '*', keylength);
        memset(iv, 0x00, blocksize);
        memcpy(key, ckey.c_str(), std::min(int(keylength), int(ckey.size())));

        std::string ciphertext;

        CryptoPP::AES::Encryption aesEncryption(key, keylength);
        CryptoPP::CBC_Mode_ExternalCipher::Encryption cbcEncryption(aesEncryption, iv);

        CryptoPP::StreamTransformationFilter stfEncryptor(cbcEncryption, new CryptoPP::StringSink(ciphertext));
        stfEncryptor.Put(reinterpret_cast<const unsigned char *>( plaintext.c_str()), plaintext.length());
        stfEncryptor.MessageEnd();

        boost::algorithm::hex(ciphertext.begin(), ciphertext.end(), std::back_inserter(res));

        /*
        std::string res;
        for (auto a = ciphertext.begin(); a!= ciphertext.end(); a++) {
            res += strprintf("%02x", (0xFF & static_cast<CryptoPP::byte>(*a)));
        }
        */
    }
    catch (CryptoPP::Exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "crypt_txt CryptoPP::Exception caught: " << e.what();
    }
    catch (std::exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "crypt_txt std::exception caught: " << e.what() ;
    }
    return res;
}

std::string decrypt_txt (const std::string& ckey, const std::string& ciphertxt, unsigned int keylength, unsigned int blocksize) {

    std::string decryptedtext;

    try {
        std::string ciphertext2;
        std::string tmpres;

        for (auto a = ciphertxt.begin(); a != ciphertxt.end(); a++) {
            tmpres += *a;
            if (tmpres.size() == 2) {
                ciphertext2.push_back(std::stoul(tmpres, nullptr, 16));
                tmpres = "";
            }
        }

        CryptoPP::byte key[CryptoPP::AES::DEFAULT_KEYLENGTH], iv[CryptoPP::AES::BLOCKSIZE];
        memset(key, '*', keylength);
        memset(iv, 0x00, blocksize);
        memcpy(key, ckey.c_str(), std::min(int(keylength), int(ckey.size())));

        //
        // Decrypt
        //
        CryptoPP::AES::Decryption aesDecryption(key, keylength);
        CryptoPP::CBC_Mode_ExternalCipher::Decryption cbcDecryption(aesDecryption, iv);

        CryptoPP::StreamTransformationFilter stfDecryptor(cbcDecryption, new CryptoPP::StringSink(decryptedtext));
        stfDecryptor.Put(reinterpret_cast<const unsigned char *>( ciphertext2.c_str()), ciphertext2.size());
        stfDecryptor.MessageEnd();
    }
    catch (CryptoPP::Exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "decrypt_txt CryptoPP::Exception caught: " << e.what();
    }
    catch (std::exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "decrypt_txt std::exception caught: " << e.what() ;
    }
    return decryptedtext;
}


void crypt2_txt (const std::string& ckey, const std::string& plaintext, std::string& ciphertext, unsigned int keylength, unsigned int blocksize )
{
    try {
        if (plaintext.size() == 0) return;
        CryptoPP::byte key[CryptoPP::AES::DEFAULT_KEYLENGTH], iv[CryptoPP::AES::BLOCKSIZE];
        memset(key, '*', keylength);
        memset(iv, 0x00, blocksize);
        memcpy(key, ckey.c_str(), std::min(int(keylength), int(ckey.size())));

        CryptoPP::AES::Encryption aesEncryption(key, keylength);
        CryptoPP::CBC_Mode_ExternalCipher::Encryption cbcEncryption(aesEncryption, iv);

        CryptoPP::StreamTransformationFilter stfEncryptor(cbcEncryption, new CryptoPP::StringSink(ciphertext),
                                                          CryptoPP::BlockPaddingSchemeDef::BlockPaddingScheme::ZEROS_PADDING);
        stfEncryptor.Put(reinterpret_cast<const unsigned char *>( plaintext.c_str()), plaintext.length());
        stfEncryptor.MessageEnd();
    }
    catch (CryptoPP::Exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "crypt2_txt CryptoPP::Exception caught: " << e.what();
    }
    catch (std::exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "crypt2_txt std::exception caught: " << e.what() ;
    }
}

void decrypt2_txt (const std::string& ckey, const std::string& ciphertxt, std::string& decryptedtext, unsigned int keylength, unsigned int blocksize)
{
    try {
        if (ciphertxt.size() == 0) return;
        CryptoPP::byte key[CryptoPP::AES::DEFAULT_KEYLENGTH], iv[CryptoPP::AES::BLOCKSIZE];
        memset(key, '*', keylength);
        memset(iv, 0x00, blocksize);
        memcpy(key, ckey.c_str(), std::min(int(keylength), int(ckey.size())));

        CryptoPP::AES::Decryption aesDecryption(key, keylength);
        CryptoPP::CBC_Mode_ExternalCipher::Decryption cbcDecryption(aesDecryption, iv);

        CryptoPP::StreamTransformationFilter stfDecryptor(cbcDecryption, new CryptoPP::StringSink(decryptedtext),
                                                          CryptoPP::BlockPaddingSchemeDef::BlockPaddingScheme::ZEROS_PADDING);
        stfDecryptor.Put(reinterpret_cast<const unsigned char *>( ciphertxt.c_str()), ciphertxt.size());
        stfDecryptor.MessageEnd();
    }
    catch (CryptoPP::Exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "decrypt2_txt CryptoPP::Exception caught: " << e.what();
    }
    catch (std::exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "decrypt2_txt std::exception caught: " << e.what() ;
    }
}

void zip_txt(const std::string& buff, std::string &result)
{
    try {
        if (buff.size() == 0) return;
        CryptoPP::Gzip zipper(new CryptoPP::StringSink(result));    // 1 is fast, 9 is slow
        zipper.Put((unsigned char *) buff.data(), buff.size());
        zipper.MessageEnd();
    }
    catch (CryptoPP::Exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "zip_txt CryptoPP::Exception caught: " << e.what();
    }
    catch (std::exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "zip_txt std::exception caught: " << e.what() ;
    }
}

void unzip_txt(const std::string& buff, std::string &result)
{
    try {
        if (buff.size() == 0) return;
        CryptoPP::Gunzip unzipper(new CryptoPP::StringSink(result));
        unzipper.Put((unsigned char *) buff.data(), buff.size());
        unzipper.MessageEnd();
    }
    catch (CryptoPP::Exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "unzip_txt CryptoPP::Exception caught: " << e.what();
    }
    catch (std::exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "unzip_txt std::exception caught: " << e.what() ;
    }
}

void base64encode(const std::string& buff, std::string& result)
{
    try {
        if (buff.size() == 0) return;
        CryptoPP::Base64Encoder encoder;
        encoder.Put((unsigned char *) buff.data(), buff.size());
        encoder.MessageEnd();

        auto size = encoder.MaxRetrievable();
        if (size) {
            result.resize(size);
            encoder.Get((unsigned char *) &result[0], result.size());
        }
    }
    catch (CryptoPP::Exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "base64encode CryptoPP::Exception caught: " << e.what();
    }
    catch (std::exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "base64encode std::exception caught: " << e.what() ;
    }
}

void base64decode(const std::string& buff, std::string& result)
{
    try {
        CryptoPP::Base64Decoder decoder;
        decoder.Put((unsigned char *) buff.data(), buff.size());
        decoder.MessageEnd();

        auto size = decoder.MaxRetrievable();
        if (size && size <= SIZE_MAX) {
            result.resize(size);
            decoder.Get((unsigned char *) &result[0], result.size());
        }
    }
    catch (CryptoPP::Exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "base64decode CryptoPP::Exception caught: " << e.what();
    }
    catch (std::exception &e) {
        //BOOST_LOG_TRIVIAL(error) << "base64decode std::exception caught: " << e.what() ;
    }
}

std::string calc_hmac_sha256_hex(const std::string& data, const std::string &key) {

    // HMAC object with SHA256
    CryptoPP::HMAC<CryptoPP::SHA256> hmac(reinterpret_cast<const CryptoPP::byte *>(key.data()), key.size());

    std::string mac;  // HMAC output

    // Generate HMAC
    CryptoPP::StringSource(data, true, new CryptoPP::HashFilter(hmac, new CryptoPP::StringSink(mac)));

    // Convert to hex
    std::string mac_hex;
    // false disables uppercase
    CryptoPP::StringSource(mac, true, new CryptoPP::HexEncoder(new CryptoPP::StringSink(mac_hex), false));

    return mac_hex;
}

void b64URLencode(CryptoPP::byte *pData, int data_size, std::string &result)
{
    using namespace CryptoPP;

    Base64URLEncoder encoder;
    encoder.Put(pData, data_size);
    encoder.MessageEnd();

    word64 size = encoder.MaxRetrievable();
    if(size)
    {
        result.resize(size);
        encoder.Get((byte*)&result[0], result.size());
    } else {
        result = "";
    }
}

void b64URLencode(const std::string& data, std::string &result)
{
    using namespace CryptoPP;
    b64URLencode((byte *) data.data(), data.size(), result);
}

void b64URLdecode(const std::string& data, std::string &result)
{
    using namespace CryptoPP;

    Base64URLDecoder decoder;
    decoder.Put((byte * )data.data(), data.size());
    decoder.MessageEnd();

    word64 size = decoder.MaxRetrievable();
    if(size)
    {
        result.resize(size);
        decoder.Get((byte*)&result[0], result.size());
    } else {
        result = "";
    }
}

bool JWE_encrypt(const std::string& data, const std::string& kid, const std::string & enccek, std::string& result)
{
    using namespace CryptoPP;

    // Protected header
    std::string auth_data = strprintf(R"({"alg":"dir","enc":"A256GCM","kid":"%s"})", kid.c_str());
    std::string protected_header;
    b64URLencode(auth_data, protected_header);

    // Initialization Vector
    std::srand(unsigned(std::time(nullptr)));
    std::vector<byte> iv(12);
    std::generate(iv.begin(), iv.end(), std::rand);

    //std::string ivv = boost::algorithm::unhex(std::string("34b0380e031a33552233b0e6"));
    //iv = std::vector<byte>(ivv.begin(), ivv.end());

    std::string initialization_vector;
    b64URLencode((byte *)iv.data(), iv.size(), initialization_vector);

    std::string cek = boost::algorithm::unhex(enccek);

    // JWE
    std::string temp;
    GCM<AES>::Encryption encryptor;
    encryptor.SetKeyWithIV((byte *) cek.c_str(), cek.size(), iv.data(), iv.size());
    encryptor.SetKeyWithIV((byte *) cek.c_str(), cek.size(), iv.data(), iv.size());
    AuthenticatedEncryptionFilter filter(encryptor, new StringSink(temp));

    filter.ChannelPut(AAD_CHANNEL, (byte *)protected_header.c_str(), protected_header.size());
    filter.ChannelMessageEnd(AAD_CHANNEL);
    filter.ChannelPut(DEFAULT_CHANNEL, (byte *) data.c_str(), data.size()-1); // strip the C-string NULL
    filter.ChannelMessageEnd(DEFAULT_CHANNEL);

    std::string cipher_text_raw = temp.substr(0, temp.length() - 16);
    std::string cipher_text;
    b64URLencode(cipher_text_raw, cipher_text);

    std::string authentication_tag_raw = temp.substr(temp.length() - 16);
    std::string authentication_tag;
    b64URLencode(authentication_tag_raw, authentication_tag);

    result = protected_header + ".." + initialization_vector + "." + cipher_text + "." + authentication_tag;

    return true;
}
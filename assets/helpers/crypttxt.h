#pragma once
//
// Created by kcunko on 30.3.2020..
//

#include <string>
#include <iostream>
#include <iomanip>

#include <cryptopp/aes.h>
#include <cryptopp/base64.h>

std::string crypt_txt (const std::string& ckey, const std::string& plaintext, unsigned int keylength = CryptoPP::AES::DEFAULT_KEYLENGTH, unsigned int blocksize = CryptoPP::AES::BLOCKSIZE );
std::string decrypt_txt (const std::string& ckey, const std::string& ciphertxt, unsigned int keylength = CryptoPP::AES::DEFAULT_KEYLENGTH, unsigned int blocksize = CryptoPP::AES::BLOCKSIZE);

void crypt2_txt (const std::string& ckey, const std::string& plaintext,  std::string& ciphertext, unsigned int keylength = CryptoPP::AES::DEFAULT_KEYLENGTH, unsigned int blocksize = CryptoPP::AES::BLOCKSIZE);
void decrypt2_txt (const std::string& ckey, const std::string& ciphertxt, std::string& decryptedtext, unsigned int keylength = CryptoPP::AES::DEFAULT_KEYLENGTH, unsigned int blocksize = CryptoPP::AES::BLOCKSIZE);

void zip_txt(const std::string& buff, std::string &result);
void unzip_txt(const std::string& buff, std::string &result);

void base64encode(const std::string& buff, std::string& result);
void base64decode(const std::string& buff, std::string& result);

std::string calc_hmac_sha256_hex(const std::string& data, const std::string &key);

void b64URLencode(CryptoPP::byte *pData, int data_size, std::string &result);
void b64URLencode(const std::string& data, std::string &result);
void b64URLdecode(const std::string& data, std::string &result);
bool JWE_encrypt(const std::string& data, const std::string& kid, const std::string & enccek, std::string& result);



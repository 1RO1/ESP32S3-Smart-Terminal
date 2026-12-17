#ifndef _ONENET_TOKEN_H_
#define _ONENET_TOKEN_H_
#include <stdint.h>

enum Escaped {
        WC_STD_ENC = 0,
        WC_ESC_NL_ENC,
        WC_NO_NL_ENC
    };

#ifndef byte
typedef unsigned char  byte;
#endif
typedef unsigned short word16;
typedef unsigned int   word32;
typedef byte           word24[3];

int Base64_Decode(const byte* in, word32 inLen, byte* out,word32* outLen);
int Base64_Encode_NoNl(const byte* in, word32 inLen, byte* out,word32* outLen);

enum sig_method_e
{
    SIG_METHOD_MD5,
    SIG_METHOD_SHA1,
    SIG_METHOD_SHA256
};

int32_t
dev_token_generate(char* token, enum sig_method_e method, uint32_t exp_time, const char* product_id, const char* dev_name, const char* access_key);

#endif

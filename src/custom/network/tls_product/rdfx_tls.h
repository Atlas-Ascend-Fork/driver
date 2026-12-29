/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef RDFX_TLS_H
#define RDFX_TLS_H

#define MAX_SEED_BYTES_LEN 48
#define MAX_CMD_LEN 128
#define MAX_BUF_LEN 128

#ifndef CONFIG_LLT
#define MAX_READ_CNT 1000
#else
#define MAX_READ_CNT 1
#endif
#define TLS_CA_FLAG 2

#define __DLL_EXPORT __attribute__((visibility("default")))

#define TLS_CRL_MAX_SIZE (1024 * 20)
#define TLS_KEY_MAX_SIZE 5120
#define TLS_CERT_MAX_SIZE 3072
#define TLS_CERT_MAX_COUNT 15

enum tls_err_num {
    TLS_CERT_LOAD_ERR = -101,
    TLS_CERT_VERIFY_ERR = -102,
    TLS_CERT_KYMATCH_ERR = -103,
    TLS_CERT_LACK_PUB_ERR = -104,
    TLS_CERT_DISCONSEQ_ERR = -105,
    TLS_CERT_CTX_INIT_ERR = -106,
    TLS_CERT_EXPIRED_ERR = -107,
    TLS_CERT_ILLEGAL_ERR = -108,
};

#define DATA_BLOCK(max_size)            \
    struct {                            \
        unsigned int size;              \
        unsigned char data[(max_size)]; \
    }

typedef struct hccn_tls_key_certs {
    DATA_BLOCK(TLS_CRL_MAX_SIZE) crl;
    DATA_BLOCK(TLS_KEY_MAX_SIZE) key;
    struct {
        unsigned int count; /* 证书个数 */
        DATA_BLOCK(TLS_CERT_MAX_SIZE) chain[TLS_CERT_MAX_COUNT];
    } certs;
} hccn_tls_key_certs_t;

struct cert_status_info;

/* @brief: 读取NPU预配置的tls证书
 * @param [in] chip_id: NPU芯片编号
 * @param [out] tls: 分配来存储TLS证书数据结构体的内存地址
 * @return 0表示成功, 非0表示失败
 */
int rdfx_read_tls_certs(unsigned int chip_id, hccn_tls_key_certs_t *tls);

__DLL_EXPORT int rdfx_set_tls_enable(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf,
                                     unsigned int *size_out);
__DLL_EXPORT int rdfx_set_tls_alarm(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf,
                                    unsigned int *size_out);
__DLL_EXPORT int rdfx_clear_tls_cfg(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf,
                                    unsigned int *size_out);
void rdfx_auto_detect_cert(int chip_id);
void rdfx_detect_cert_time(int chip_id);
void rdfx_copy_cb_to_cb1(int chip_id);
int rdfx_get_digital_envelope_pub(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf,
                                  unsigned int *size_out);
__DLL_EXPORT int rdfx_report_cert_time_out(int chip_id, struct cert_status_info *status_info);
__DLL_EXPORT int rdfx_report_ca_certs_health(int chip_id, struct cert_status_info *status_info);
#endif

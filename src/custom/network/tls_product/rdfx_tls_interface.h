/**
 * Copyright (c) 2026 Huawei Technologies Co., Ltd.
 * This program is free software, you can redistribute it and/or modify it under the terms and conditions of
 * CANN Open Software License Agreement Version 2.0 (the "License").
 * Please refer to the License for details. You may not use this file except in compliance with the License.
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
 * INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
 * See LICENSE in the root of the software repository for the full text of the License.
 */

#ifndef RDFX_TLS_INTERFACE_H
#define RDFX_TLS_INTERFACE_H

#include "tls.h"
#include "rdfx_tls.h"

#define TLS_ATTRI_VISI_DEF __attribute__((visibility("default")))

TLS_ATTRI_VISI_DEF EVP_PKEY *tls_load_ky(const unsigned char *inbuf, unsigned int buf_len, int pri_type, char *pwd);
X509_CRL *tls_load_crl(const unsigned char *inbuf, unsigned int buf_len, int type);
TLS_ATTRI_VISI_DEF X509 *tls_load_cert(const uint8_t *inbuf, uint32_t buf_len, int type);
int tls_check_ky_match(struct tls_ky_match_info *ky_match_info);
TLS_ATTRI_VISI_DEF int rdfx_set_tls_cfg(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf,
                                        unsigned int *size_out);
int rdfx_get_tls_cfg_from_storage(unsigned int save_mode, int chip_id, struct tls_cert_ky_crl_info *saved_cfg);
int rdfx_clear_certs(unsigned int save_mode, unsigned int chip_id, const char *name, uint8_t *cert_info,
                     uint32_t *certs_len);
int rdfx_set_tls_ca_cfg(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf, unsigned int *size_out);
int rdfx_get_tls_ca_cfg(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf, unsigned int *size_out);
int rdfx_clear_tls_ca_cfg(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf, unsigned int *size_out);
int rdfx_check_mng_info(struct tls_cert_mng_info *mng_info, unsigned int check_tag);
int rdfx_gen_block_ky(struct tls_cert_mng_info *mng, unsigned char *block_ky, unsigned int block_ky_len);
int rdfx_get_and_check_mng_info(unsigned int save_mode, int chip_id, struct tls_cert_mng_info *mng_info,
                                unsigned int check_tag);
TLS_ATTRI_VISI_DEF int rdfx_get_tls_cfg(int chip_id, const char *inbuf, unsigned int size_in, char *outbuf,
                                        unsigned int *size_out);
TLS_ATTRI_VISI_DEF int rdfx_get_cert_show_info(unsigned int chip_id, X509 *cert, struct tls_cert_show_info *show_info);
int tls_get_pri_key(unsigned int chip_id, struct tls_cert_ky_crl_info *tls_cfg);
int tls_check_crl_cert_valid(struct tls_cert_ky_crl_info *tls_cfg, struct tls_cert_ky_crl_info *saved_cfg);
int tls_check_cert_chain_all(struct tls_cert_ky_crl_info *tls_cfg);
int rdfx_envelope_dec_data_with_symm_ky(unsigned char *in_buf, unsigned int in_len, const unsigned char *symm_ky,
                                        struct symmetric_enc_info *enc_info);
int rdfx_get_envelope_symm_ky(unsigned int chip_id, unsigned int current_use,
                              struct envelope_symm_enc_ky_info *symm_enc_ky_info, unsigned char *symm_ky,
                              unsigned int symm_ky_len);
#endif

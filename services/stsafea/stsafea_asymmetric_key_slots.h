/**
  ******************************************************************************
  * @file    stsafea_asymmetric_key_slots.h
  * @author  CS Application Team
  * @brief   STSAFE-A services for asymmetric key slots management (header)
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2023 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

#ifndef STSAFEA_ASYMMETRIC_KEY_SLOTS_H
#define STSAFEA_ASYMMETRIC_KEY_SLOTS_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#include "core/stse_device.h"
#include "core/stse_frame.h"
#include "core/stse_platform.h"
#include "core/stse_return_codes.h"
#include "core/stse_util.h"
#include "services/stsafea/stsafea_commands.h"
#include "services/stsafea/stsafea_ecc.h"
#include "services/stsafea/stsafea_hash.h"
#include "services/stsafea/stsafea_put_query.h"
#include "services/stsafea/stsafea_timings.h"

/*!
 *  \defgroup stsafea_asymmetric_key_crypto STSAFE-A Asymmetric key slots management
 *  \ingroup stsafea_services
 *  \brief STSAFEA Asymmetric key cryptography services
 *  \details The STSELib services layer provide set of functions that format all commands supported \n
 *    by the targeted secure element and reports response to higher layers API/Application
 *  @{
 */

#define STSAFEA_PRIVATE_KEY_TABLE_INFO_COMMON_VALUES_LENGTH 4U
#define STSAFEA_EPHEMERAL_KEY_USAGE_LIMIT 1U

/*!
 * \struct stsafea_private_key_operation_mode_t
 * \brief Private-key slot operation mode (two bytes on the STSAFE-A interface)
 * \details The first byte contains the ephemeral EdDSA method (0: alternative
 *          method, 1: RFC 8032), six zero filler bits, and the change right
 *          (0: flags cannot be changed, 1: one update remains). When sending
 *          PUT ATTRIBUTE, change_right must be 0; QUERY returns the current
 *          change-right state.
 *          The second byte contains key establishment and signature
 *          authorizations (0: forbidden, 1: authorized), the Generate Key
 *          access condition (0: free, 1: Host-CMAC, 2: reserved, 3: forbidden),
 *          and the EdDSA variant (0: pure Ed25519, 1: Ed25519ph; 2 and 3 are
 *          forbidden).
 *          Reserved/filler bits must be zero. EdDSA fields must be zero for
 *          keys other than Ed25519. The ephemeral slot (0xFF) only allows
 *          changes to its Generate Key access condition.
 */
typedef struct stsafea_private_key_operation_mode_t
{
  /* 1st byte */
  PLAT_UI8 ephemeral_private_key_gen_method : STSE_1BIT_LEN; /*!< Ed25519 method: 0 alternative, 1 RFC 8032 */
  PLAT_UI8 filler : STSE_6BIT_LEN;                          /*!< Reserved; always 0 */
  PLAT_UI8 change_right : STSE_1BIT_LEN;                    /*!< QUERY state; PUT ATTRIBUTE requires this bit to be 0 */
  /* 2nd byte */
  PLAT_UI8 key_establishment : STSE_1BIT_LEN;                   /*!< ESTABLISH KEY authorization: 0 forbidden, 1 authorized */
  PLAT_UI8 reserved : STSE_1BIT_LEN;                            /*!< Reserved; always 0 */
  PLAT_UI8 sig_gen_over_external_data : STSE_1BIT_LEN;          /*!< GENERATE SIGNATURE authorization */
  PLAT_UI8 sig_gen_over_internal_external_data : STSE_1BIT_LEN; /*!< SIGNATURE SESSION authorization */
  PLAT_UI8 generate_key_ac : STSE_2BIT_LEN;                     /*!< GENERATE KEY access: 0 free, 1 Host-CMAC, 3 forbidden */
  PLAT_UI8 eddsa_variant : STSE_2BIT_LEN;                        /*!< EdDSA variant: 0 pure Ed25519, 1 Ed25519ph */
} stsafea_private_key_operation_mode_t;

/*!
 * \struct stsafea_private_key_slot_information_t
 * \brief stsafea private key slot information type
 */
typedef struct stsafea_private_key_slot_information_t
{
  PLAT_UI8 slot_number;                                   /* !< slot_number*/
  PLAT_UI8 presence_flag;                                 /* !< presence_flag*/
  stsafea_private_key_operation_mode_t mode_of_operation; /* !< mode_of_operation*/
  stsafea_ecc_curve_id_t curve_id;                        /* !< curve_id*/
} stsafea_private_key_slot_information_t;

/*!
 * \brief     Get private key slot count
 * \details   This service format and send the get private key slot count command
 * \param[in]   p_stse                     Pointer to STSE handle
 * \param[out]  p_private_key_slot_count   Target STSAFE-A total Private key slot count
 * \return    \ref STSE_OK on success ; \ref stse_return_code_t error code otherwise
 */
stse_return_code_t stsafea_query_private_key_slots_count(
  stse_handle_t *p_stse,
  PLAT_UI8 *p_private_key_slot_count);

/**
  * \brief     Query private key table information
  * \details   This service formats and sends the query private key table command
  * \param[in]   p_stse                   Pointer to STSE handle
  * \param[in]   private_key_slot_count   Number of private key slots
  * \param[out]  p_global_usage_limit     Pointer to global usage limit value
  * \param[out]  private_key_table_info   Pointer to private key table information structure
  * \return    \ref STSE_OK on success ; \ref stse_return_code_t error code otherwise
  */
stse_return_code_t stsafea_query_private_key_table(
  stse_handle_t *p_stse,
  PLAT_UI8 private_key_slot_count,
  PLAT_UI16 *p_global_usage_limit,
  stsafea_private_key_slot_information_t *private_key_table_info);

/**
  * \brief     Set private key slot configuration
  * \details   This service formats and sends the set private key slot command
  * \param[in]   p_stse                  Pointer to STSE handle
  * \param[in]   private_key_slot        Private key slot to configure
  * \param[in]   private_key_slot_info   Pointer to private key slot configuration structure
  * \return    \ref STSE_OK on success ; \ref stse_return_code_t error code otherwise
  */
stse_return_code_t stsafea_set_private_key_slot(
  stse_handle_t *p_stse,
  PLAT_UI8 private_key_slot,
  stsafea_private_key_operation_mode_t *private_key_slot_info);

/**
  * \brief     Generate ECC key pair in specified slot
  * \details   This service formats and sends the generate ECC key pair command
  * \param[in]   p_stse         Pointer to STSE handle
  * \param[in]   slot_number    Slot number where to generate the key pair
  * \param[in]   key_type       ECC key type to generate
  * \param[in]   usage_limit    Usage limit for the generated key
  * \param[out]  p_public_key   Pointer to buffer for the public key
  * \return    \ref STSE_OK on success ; \ref stse_return_code_t error code otherwise
  */
stse_return_code_t stsafea_generate_ecc_key_pair(
  stse_handle_t *p_stse,
  PLAT_UI8 slot_number,
  stse_ecc_key_type_t key_type,
  PLAT_UI16 usage_limit,
  PLAT_UI8 *p_public_key);

/*!
 * \brief     Generate ECDHE key pair
 * \details   This service format and send the generate ECDHE key pair command
 * \param[in]   p_stse            Pointer to STSE handle
 * \param[in]   key_type          Curve type for the ECDHE key pair
 * \param[out]  p_public_key      Generated ECDHE public key
 * \return    \ref STSE_OK on success ; \ref stse_return_code_t error code otherwise
 */
stse_return_code_t stsafea_generate_ecdhe_key_pair(
  stse_handle_t *p_stse,
  stse_ecc_key_type_t key_type,
  PLAT_UI8 *p_public_key);

/** \}*/

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* STSAFEA_ASYMMETRIC_KEY_SLOTS_H */

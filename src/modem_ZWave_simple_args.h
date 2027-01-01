/*
 * Copyright 2018 Oticon A/S
 * Copyright (c) 2026-2027 Yago Fontoura do Rosario <yago.rosario@hotmail.com.br>
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/**
 * @file
 * @brief Command line arguments of the modem (derived from ext_2G4_modem_BLE_simple).
 */
#ifndef M_ZWAVE_SIMPLE_ARGS_H
#define M_ZWAVE_SIMPLE_ARGS_H

#include "bs_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Command line arguments. */
typedef struct{
  uint32_t Sync_prob; ///< Highest synchronization probability

  double NFigure_ana; ///< Noise figure
  double NFigure_extra; ///< Extra noise figure before the digital demodulation
  double NFloor_dig; ///< Noise floor seen in the digital demodulation

  double RSSI_offsetdB_std; ///< std deviation of the residual offset (for all channels) in this device RSSI measurements
  double RSSI_meas_noisedB_std; ///< std deviation of the RSSI mesaurement error
} mo_zwave_args_t;

/** @brief Fill @p args from the defaults and the command line of the modem of device @p d. */
void modem_zwave_argparse(int argc, char *argv[], uint d, mo_zwave_args_t *args);

#ifdef __cplusplus
}
#endif

#endif

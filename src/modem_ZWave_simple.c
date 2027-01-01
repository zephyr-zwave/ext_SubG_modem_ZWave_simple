/*
 * Copyright 2018 Oticon A/S
 * Copyright (c) 2026-2027 Yago Fontoura do Rosario <yago.rosario@hotmail.com.br>
 *
 * SPDX-License-Identifier: Apache-2.0
 */
/**
 * @file
 * @brief Simple model of a Z-Wave (ITU-T G.9959) and Z-Wave Long Range modem (derived from ext_2G4_modem_BLE_simple).
 *
 * See docs/README.md for the model. The functions are described in the phy's modem_if.h.
 */
#include <math.h>
#include <stdlib.h>
#include "bs_types.h"
#include "bs_tracing.h"
#include "bs_oswrap.h"
#include "bs_utils.h"
#include "bs_rand_main.h"
#include "bs_pc_SubG_types.h"
#include "bs_pc_SubG_utils.h"
#include "modem_if.h"
#include "modem_ZWave_simple_args.h"
#include "pSubG_tx_list.h"

/** Thermal noise density at room temperature, in dBm/Hz. */
#define THERMAL_NOISE -174.0
/** SNR of nothing at all, in dB. */
#define SNR_NONE -200.0
/** SNR without any noise, in dB. */
#define SNR_MAX 200.0
/**
 * How much of an out of band signal gets into the receiver, in dB. This is what a receiver needs
 * to just comply at 1 MHz: a blocker of -44 dBm (G.9959 Table 7-9) next to a signal close to the
 * R1 sensitivity of -95 dBm (G.9959 Table 7-8).
 */
#define OUT_OF_BAND_REJECTION -55.0
/** Bits of preamble which must be right to detect it. */
#define DETECT_BITS 4
/** Symbols of LR1, each of which is 4 bits. */
#define LR_SYMBOLS 16
/** Bits per symbol of LR1. */
#define LR_BITS_PER_SYMBOL 4

/** What the model knows about a modulation. */
typedef struct {
  /** Bandwidth of the signal and of the receive filter, in Hz. */
  double bandwidth;
  /** Bits per second. */
  double bit_rate;
} modulation_t;

/** Status of the modem of a device. */
typedef struct {
  /** Command line arguments. */
  mo_zwave_args_t args;
  /** Number of devices. */
  uint n_devs;
  /** Fixed error of all RSSI measurements, in dB. */
  double RSSI_offsetdB;
} modem_status_t;

/**
 * @brief Properties of a modulation.
 *
 * The bandwidth is that of Carson's rule: separation of the two frequencies (G.9959 Table 7-4)
 * plus symbol rate (Table 7-2; R1 has 2 symbols per bit due to its Manchester coding). That of
 * LR1 is its chip rate (5009 clause 5.2).
 */
static const modulation_t *get_modulation(pSubG_modulation_t modulation) {
  static const modulation_t CW = {1, 1};
  static const modulation_t R1 = {40000 + 2 * 9600, 9600};
  static const modulation_t R2 = {40000 + 40000, 40000};
  static const modulation_t R3 = {58000 + 100000, 100000};
  static const modulation_t LR1 = {800000, 100000};

  switch (modulation) {
    case PSUBG_MOD_CWTONE:
      return &CW;
    case PSUBG_MOD_ZWAVE_R1:
      return &R1;
    case PSUBG_MOD_ZWAVE_R2:
      return &R2;
    case PSUBG_MOD_ZWAVE_R3:
      return &R3;
    case PSUBG_MOD_ZWAVE_LR1:
      return &LR1;
    default:
      bs_trace_error_time_line("modem: (ZWave_simple) unknown modulation 0x%x\n", modulation);
      return NULL;
  }
}

/** @brief Natural units from dB. */
static double from_dB(double dB) {
  return pow(10, dB / 10);
}

/** @brief dB from natural units. */
static double to_dB(double natural) {
  return 10 * log10(natural);
}

/** @brief Part of the power of a transmission which gets through the receive filter. */
static double filter_gain(const pSubG_radioparams_t *rx, const pSubG_radioparams_t *tx) {
  double rx_half = get_modulation(rx->modulation)->bandwidth / 2;
  double tx_bw = get_modulation(tx->modulation)->bandwidth;
  double offset = (double)tx->center_freq - rx->center_freq;
  double overlap = BS_MIN(rx_half, offset + tx_bw / 2) - BS_MAX(-rx_half, offset - tx_bw / 2);

  return BS_MAX(overlap / tx_bw, from_dB(OUT_OF_BAND_REJECTION));
}

void *modem_init(int argc, char *argv[], uint d, uint n_devs) {
  modem_status_t *m = bs_calloc(1, sizeof(modem_status_t));

  m->n_devs = n_devs;
  modem_zwave_argparse(argc, argv, d, &m->args);
  m->RSSI_offsetdB = bs_random_Gaus() * m->args.RSSI_offsetdB_std;
  return m;
}

void modem_analog_rx(void *this, pSubG_radioparams_t *rx_radioparams, double *OutputSNR,
                     double *Output_RSSI_power_level, double *rx_powers, tx_l_c_t *txl_c,
                     uint desired_tx_nbr) {
  const modem_status_t *m = this;
  double noise = get_modulation(rx_radioparams->modulation)->bandwidth
                 * from_dB(THERMAL_NOISE + m->args.NFigure_ana);
  double signal = 0;

  for (uint i = 0; i < m->n_devs; i++) {
    if (i == desired_tx_nbr) {
      signal = from_dB(rx_powers[i]);
    } else if (txl_c->used[i]) {
      noise += from_dB(rx_powers[i])
               * filter_gain(rx_radioparams, &txl_c->tx_list[i].tx_s.radio_params);
    }
  }
  *OutputSNR = (signal > 0) ? to_dB(signal / noise) : SNR_NONE;
  *Output_RSSI_power_level = to_dB(signal + noise);
}

/**
 * @brief Bit error probability of noncoherent detection of orthogonal symbols, for a given Eb/N0.
 *
 * The spreading sequences of DSSS O-QPSK are taken to be orthogonal, as in IEEE 802.15.4 annex E.
 */
static double ber_orthogonal(double EbN0) {
  double EsN0 = EbN0 * LR_BITS_PER_SYMBOL;
  double choose = LR_SYMBOLS;
  double sum = 0;

  for (int k = 2; k <= LR_SYMBOLS; k++) {
    choose = choose * (LR_SYMBOLS - k + 1) / k;
    sum += ((k % 2) ? -choose : choose) * exp(EsN0 * (1.0 / k - 1));
  }
  /* A wrong symbol has half of its bits wrong, but for the one which is right */
  return sum / LR_SYMBOLS * (LR_SYMBOLS / 2) / (LR_SYMBOLS - 1);
}

/** @brief Bit error probability, for a SNR at the output of the analog part, in dB. */
static double get_ber(const modem_status_t *m, pSubG_radioparams_t *params, double SNR) {
  const modulation_t *mod = get_modulation(params->modulation);
  double noise = from_dB(-BS_MIN(SNR, SNR_MAX) + m->args.NFigure_extra)
                 + from_dB(m->args.NFloor_dig);
  double EbN0 = mod->bandwidth / mod->bit_rate / noise;

  if (params->modulation == PSUBG_MOD_ZWAVE_LR1) {
    return ber_orthogonal(EbN0);
  }
  /* Noncoherent detection of orthogonal FSK. */
  return exp(-EbN0 / 2) / 2;
}

uint32_t modem_digital_perf_ber(void *this, pSubG_radioparams_t *rx_modemparams, double SNR) {
  return get_ber(this, rx_modemparams, SNR) * RAND_PROB_1;
}

uint32_t modem_digital_perf_sync(void *this, pSubG_radioparams_t *rx_modemparams, double SNR,
                                 pSubG_tx_t *tx_s) {
  const modem_status_t *m = this;

  /* The better the signal the more likely it is noticed; pure noise (BER 0.5) never is */
  return pow(1 - 2 * get_ber(m, rx_modemparams, SNR), DETECT_BITS) * m->args.Sync_prob;
}

void modem_digital_RSSI(void *this, pSubG_radioparams_t *rx_radioparams, double RSSI_power_level,
                        pSubG_rssi_power_t *RSSI) {
  const modem_status_t *m = this;

  *RSSI = pSubG_RSSI_value_from_dBm(RSSI_power_level + m->RSSI_offsetdB
                                    + bs_random_Gaus() * m->args.RSSI_meas_noisedB_std);
}

void modem_delete(void *this) {
  free(this);
}

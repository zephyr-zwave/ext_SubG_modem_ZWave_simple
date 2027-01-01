# Copyright 2018 Oticon A/S
# Copyright (c) 2026-2027 Yago Fontoura do Rosario <yago.rosario@hotmail.com.br>
# SPDX-License-Identifier: Apache-2.0

BSIM_BASE_PATH?=$(abspath ../ )
include ${BSIM_BASE_PATH}/common/pre.make.inc

SubG_libPhyComv1_COMP_PATH?=$(abspath ${BSIM_COMPONENTS_PATH}/ext_SubG_libPhyComv1)
SubG_phy_v1_COMP_PATH?=$(abspath ${BSIM_COMPONENTS_PATH}/ext_SubG_phy_v1)

SRCS:=src/modem_ZWave_simple.c \
      src/modem_ZWave_simple_args.c

LIB_NAME:=lib_SubGModem_ZWave_simple
A_LIBS:=
#remember to compile whoever uses this with -rdynamic so we can use its libUtil functions
SO_LIBS:=
DEBUG:=-g
OPT:=
ARCH:=

INCLUDES:= \
-I${libUtilv1_COMP_PATH}/src/ \
-I${libPhyComv1_COMP_PATH}/src/ \
-I${SubG_libPhyComv1_COMP_PATH}/src/ \
-I${libRandv2_COMP_PATH}/src/ \
-I${SubG_phy_v1_COMP_PATH}/src/ \

WARNINGS:=-Wall -pedantic
COVERAGE:=
CFLAGS:=${ARCH} ${DEBUG} ${OPT} ${WARNINGS} -MMD -MP -std=c99  -fPIC ${INCLUDES}
LDFLAGS:=${ARCH} ${COVERAGE}
CPPFLAGS:=

include ${BSIM_BASE_PATH}/common/make.lib_so.inc

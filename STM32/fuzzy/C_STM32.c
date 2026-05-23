/*
 * File: C_STM32.c
 *
 * Code generated for Simulink model 'C_STM32'.
 *
 * Model version                  : 1.19
 * Simulink Coder version         : 9.6 (R2021b) 14-May-2021
 * C/C++ source code generated on : Sun May 17 16:23:25 2026
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: Intel->x86-32 (Windows32)
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#include "C_STM32.h"
#include "C_STM32_private.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

/* Block signals (default storage) */
B_C_STM32_T C_STM32_B;

/* Block states (default storage) */
DW_C_STM32_T C_STM32_DW;

/* External inputs (root inport signals with default storage) */
ExtU_C_STM32_T C_STM32_U;

/* External outputs (root outports fed by signals with default storage) */
ExtY_C_STM32_T C_STM32_Y;

/* Real-time model */
static RT_MODEL_C_STM32_T C_STM32_M_;
RT_MODEL_C_STM32_T *const C_STM32_M = &C_STM32_M_;

/* Configurable PID/fuzzy parameters (defaults = rapid-stabilization mode).
 * Switched by FuzzyPID_ApplyMode() in fuzzy_pid.c */
float PID_Se    = 0.5f;
float PID_Sec   = 30.0f;
float PID_Kp0   = 4.5f;
float PID_Ki0   = 0.008f;
float PID_Kd0   = 0.3f;
float PID_Tp    = 0.3f;
float PID_Ti    = 0.0001f;
float PID_Td    = 0.2f;
float PID_Ngain = 2.0f;

/* Debug: last defuzzified fuzzy outputs [0]=dKp, [1]=dKi, [2]=dKd */
float FuzzyDebug_Out[3] = {0};

/* Residual heat feedforward: plate temperature estimator */
float FF_T_plate_est = 20.0f;
float FF_tau_plate   = 500.0f;
float FF_K_heat      = 2.0f;
float FF_K_residual  = 0.10f;
float FF_T_ambient   = 20.0f;
float FF_effective_error = 0.0f;
float C_STM32_T_load = 20.0f;

/* Forward declaration for local functions */
static real_T C_S_evaluateCommonMembershipFcn(real_T x, const real_T params[2]);
static real_T C_STM32_trimf(real_T x, const real_T params[3]);
static real_T C_evaluateCommonMembershipFcn_k(real_T x, const real_T params[2]);
static void C_STM32_trimf_d(const real_T x[101], const real_T params[3], real_T
  y[101]);

/* Function for MATLAB Function: '<S2>/Evaluate Rule Antecedents' */
static real_T C_S_evaluateCommonMembershipFcn(real_T x, const real_T params[2])
{
  real_T y;
  if (params[0] >= params[1]) {
    y = (x >= (params[0] + params[1]) / 2.0f);
  } else {
    real_T value;
    y = 0.0f;
    if ((params[0] < x) && (x <= (params[0] + params[1]) / 2.0f)) {
      value = 1.0f / (params[1] - params[0]) * (x - params[0]);
      y = 2.0f * value * value;
    }

    if (((params[0] + params[1]) / 2.0f < x) && (x <= params[1])) {
      value = 1.0f / (params[1] - params[0]) * (params[1] - x);
      y = 1.0f - 2.0f * value * value;
    }

    if (params[1] <= x) {
      y = 1.0f;
    }
  }

  return y;
}

/* Function for MATLAB Function: '<S2>/Evaluate Rule Antecedents' */
static real_T C_STM32_trimf(real_T x, const real_T params[3])
{
  real_T y;
  y = 0.0f;
  if ((params[0] != params[1]) && (params[0] < x) && (x < params[1])) {
    y = 1.0f / (params[1] - params[0]) * (x - params[0]);
  }

  if ((params[1] != params[2]) && (params[1] < x) && (x < params[2])) {
    y = 1.0f / (params[2] - params[1]) * (params[2] - x);
  }

  if (x == params[1]) {
    y = 1.0f;
  }

  return y;
}

/* Function for MATLAB Function: '<S2>/Evaluate Rule Antecedents' */
static real_T C_evaluateCommonMembershipFcn_k(real_T x, const real_T params[2])
{
  real_T y;
  if (params[0] >= params[1]) {
    y = (x <= (params[0] + params[1]) / 2.0f);
  } else {
    real_T value;
    y = 0.0f;
    if (x <= params[0]) {
      y = 1.0f;
    }

    if ((params[0] < x) && (x <= (params[0] + params[1]) / 2.0f)) {
      value = 1.0f / (params[0] - params[1]) * (x - params[0]);
      y = 1.0f - 2.0f * value * value;
    }

    if (((params[0] + params[1]) / 2.0f < x) && (x <= params[1])) {
      value = 1.0f / (params[0] - params[1]) * (params[1] - x);
      y = 2.0f * value * value;
    }

    if (params[1] <= x) {
      y = 0.0f;
    }
  }

  return y;
}

/* Function for MATLAB Function: '<S2>/Evaluate Rule Consequents' */
static void C_STM32_trimf_d(const real_T x[101], const real_T params[3], real_T
  y[101])
{
  real_T a;
  real_T b;
  real_T c;
  int32_T i;
  a = params[0];
  b = params[1];
  c = params[2];
  for (i = 0; i < 101; i++) {
    real_T x_0;
    x_0 = x[i];
    y[i] = 0.0f;
    if ((a != b) && (a < x_0) && (x_0 < b)) {
      y[i] = 1.0f / (b - a) * (x_0 - a);
    }

    if ((b != c) && (b < x_0) && (x_0 < c)) {
      y[i] = 1.0f / (c - b) * (c - x_0);
    }

    if (x_0 == b) {
      y[i] = 1.0f;
    }
  }
}

/* Model step function */
void C_STM32_step(void)
{
  real_T rtb_aggregatedOutputs[303];
  real_T tmp_1[101];
  real_T tmp_2[101];
  real_T rtb_antecedentOutputs[49];
  real_T inputMFCache[14];
  real_T rtb_defuzzifiedOutputs[3];
  real_T tmp_0[3];
  real_T tmp[2];
  real_T rtb_TmpSignalConversionAtSFun_1;
  real_T rtb_TmpSignalConversionAtSFun_2;
  real_T sumAntecedentOutputs;
  int32_T i;
  int32_T outputID;
  int32_T sampleID;
  static const real_T e[3] = { -6.0f, -4.0f, 0.0f };

  static const real_T c[3] = { -6.0f, -2.0f, 1.0f };

  static const real_T d[3] = { 0.0f, 4.0f, 6.0f };

  static const int8_T b[98] = { 1, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 3, 3,
    3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 5, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 6, 6,
    7, 7, 7, 7, 7, 7, 7, 1, 2, 3, 4, 5, 6, 7, 1, 2, 3, 4, 5, 6, 7, 1, 2, 3, 4, 5,
    6, 7, 1, 2, 3, 4, 5, 6, 7, 1, 2, 3, 4, 5, 6, 7, 1, 2, 3, 4, 5, 6, 7, 1, 2, 3,
    4, 5, 6, 7 };

  static const real_T b_0[3] = { -5.5f, -3.0f, -2.0f };

  static const real_T c_0[3] = { 2.0f, 3.0f, 4.99f };

  static const int8_T d_0[147] = { 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 6, 6, 6,
    6, 6, 5, 3, 2, 2, 5, 5, 4, 4, 3, 2, 2, 3, 3, 2, 2, 2, 1, 1, 2, 2, 1, 1, 1, 1,
    1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 2, 3, 4,
    5, 6, 6, 6, 6, 7, 7, 7, 6, 6, 7, 7, 7, 6, 5, 5, 5, 6, 6, 6, 5, 5, 4, 4, 6, 5,
    4, 4, 3, 2, 1, 5, 5, 5, 5, 6, 6, 6, 5, 5, 5, 5, 6, 6, 6, 5, 5, 5, 6, 7, 7, 7,
    4, 4, 3, 4, 3, 5, 6, 5, 5, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
    4, 4 };

  /* Outputs for Atomic SubSystem: '<Root>/Fuzzy Logic  Controller1' */
  /* SignalConversion generated from: '<S5>/ SFunction ' incorporates:
   *  Gain: '<Root>/Gain'
   *  Gain: '<Root>/Gain1'
   *  Inport: '<Root>/Inport'
   *  MATLAB Function: '<S2>/Evaluate Rule Antecedents'
   *  Sum: '<S1>/Diff'
   *  UnitDelay: '<S1>/UD'
   *
   * Block description for '<S1>/Diff':
   *
   *  Add in CPU
   *
   * Block description for '<S1>/UD':
   *
   *  Store in Global RAM
   */
  rtb_TmpSignalConversionAtSFun_1 = PID_Se * C_STM32_U.STM32_Temp;
  rtb_TmpSignalConversionAtSFun_2 = (C_STM32_U.STM32_Temp - C_STM32_DW.UD_DSTATE)
    * PID_Sec;

  /* MATLAB Function: '<S2>/Evaluate Rule Antecedents' */
  sumAntecedentOutputs = 0.0f;
  tmp[0] = 2.0f;
  tmp[1] = 6.0f;
  inputMFCache[0] = C_S_evaluateCommonMembershipFcn
    (rtb_TmpSignalConversionAtSFun_1, tmp);
  inputMFCache[1] = C_STM32_trimf(rtb_TmpSignalConversionAtSFun_1, e);
  inputMFCache[2] = C_STM32_trimf(rtb_TmpSignalConversionAtSFun_1, c);
  tmp_0[0] = -4.0f;
  tmp_0[1] = 0.0f;
  tmp_0[2] = 4.0f;
  inputMFCache[3] = C_STM32_trimf(rtb_TmpSignalConversionAtSFun_1, tmp_0);
  tmp[0] = -6.0f;
  tmp[1] = -2.0f;
  inputMFCache[4] = C_evaluateCommonMembershipFcn_k
    (rtb_TmpSignalConversionAtSFun_1, tmp);
  tmp_0[0] = -2.0f;
  tmp_0[1] = 2.0f;
  tmp_0[2] = 6.0f;
  inputMFCache[5] = C_STM32_trimf(rtb_TmpSignalConversionAtSFun_1, tmp_0);
  inputMFCache[6] = C_STM32_trimf(rtb_TmpSignalConversionAtSFun_1, d);
  inputMFCache[7] = C_STM32_trimf(rtb_TmpSignalConversionAtSFun_2, e);
  tmp_0[0] = -4.0f;
  tmp_0[1] = 0.0f;
  tmp_0[2] = 4.0f;
  inputMFCache[8] = C_STM32_trimf(rtb_TmpSignalConversionAtSFun_2, tmp_0);
  inputMFCache[9] = C_STM32_trimf(rtb_TmpSignalConversionAtSFun_2, d);
  tmp[0] = -6.0f;
  tmp[1] = -2.0f;
  inputMFCache[10] = C_evaluateCommonMembershipFcn_k
    (rtb_TmpSignalConversionAtSFun_2, tmp);
  inputMFCache[11] = C_STM32_trimf(rtb_TmpSignalConversionAtSFun_2, c);
  tmp_0[0] = -2.0f;
  tmp_0[1] = 2.0f;
  tmp_0[2] = 6.0f;
  inputMFCache[12] = C_STM32_trimf(rtb_TmpSignalConversionAtSFun_2, tmp_0);
  tmp[0] = 2.0f;
  tmp[1] = 6.0f;
  inputMFCache[13] = C_S_evaluateCommonMembershipFcn
    (rtb_TmpSignalConversionAtSFun_2, tmp);
  for (i = 0; i < 49; i++) {
    rtb_TmpSignalConversionAtSFun_2 = inputMFCache[b[i] - 1];
    if (1.0f > rtb_TmpSignalConversionAtSFun_2) {
      rtb_TmpSignalConversionAtSFun_1 = rtb_TmpSignalConversionAtSFun_2;
    } else {
      rtb_TmpSignalConversionAtSFun_1 = 1.0f;
    }

    rtb_TmpSignalConversionAtSFun_2 = inputMFCache[b[i + 49] + 6];
    if (rtb_TmpSignalConversionAtSFun_1 > rtb_TmpSignalConversionAtSFun_2) {
      rtb_TmpSignalConversionAtSFun_1 = rtb_TmpSignalConversionAtSFun_2;
    }

    sumAntecedentOutputs += rtb_TmpSignalConversionAtSFun_1;
    rtb_antecedentOutputs[i] = rtb_TmpSignalConversionAtSFun_1;
  }

  /* MATLAB Function: '<S2>/Evaluate Rule Consequents' incorporates:
   *  Constant: '<S2>/Output Sample Points'
   */
  memset(&rtb_aggregatedOutputs[0], 0, 303U * sizeof(real_T));
  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID];
  }

  C_STM32_trimf_d(tmp_1, b_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID];
  }

  tmp_0[0] = -1.0f;
  tmp_0[1] = 0.0f;
  tmp_0[2] = 1.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 1] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID];
  }

  tmp_0[0] = 1.0f;
  tmp_0[1] = 2.0f;
  tmp_0[2] = 3.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 2] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID];
  }

  tmp_0[0] = -3.0f;
  tmp_0[1] = -2.0f;
  tmp_0[2] = -1.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 3] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID];
  }

  tmp_0[0] = -2.0f;
  tmp_0[1] = -1.0f;
  tmp_0[2] = 0.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 4] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID];
  }

  tmp_0[0] = 0.0f;
  tmp_0[1] = 1.0f;
  tmp_0[2] = 2.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 5] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID];
  }

  C_STM32_trimf_d(tmp_1, c_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 6] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID + 1];
  }

  tmp_0[0] = -3.0f;
  tmp_0[1] = -2.0f;
  tmp_0[2] = -1.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 7] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID + 1];
  }

  tmp_0[0] = -1.0f;
  tmp_0[1] = 0.0f;
  tmp_0[2] = 1.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 8] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID + 1];
  }

  tmp_0[0] = 1.0f;
  tmp_0[1] = 2.0f;
  tmp_0[2] = 3.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 9] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID + 1];
  }

  C_STM32_trimf_d(tmp_1, b_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 10] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID + 1];
  }

  tmp_0[0] = -2.0f;
  tmp_0[1] = -1.0f;
  tmp_0[2] = 0.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 11] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID + 1];
  }

  tmp_0[0] = 0.0f;
  tmp_0[1] = 1.0f;
  tmp_0[2] = 2.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 12] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID + 1];
  }

  C_STM32_trimf_d(tmp_1, c_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 13] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID + 2];
  }

  tmp_0[0] = -2.0f;
  tmp_0[1] = -1.0f;
  tmp_0[2] = 0.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 14] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID + 2];
  }

  tmp_0[0] = -1.0f;
  tmp_0[1] = 0.0f;
  tmp_0[2] = 1.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 15] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID + 2];
  }

  tmp_0[0] = 1.0f;
  tmp_0[1] = 2.0f;
  tmp_0[2] = 3.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 16] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID + 2];
  }

  C_STM32_trimf_d(tmp_1, b_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 17] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID + 2];
  }

  tmp_0[0] = -3.0f;
  tmp_0[1] = -2.0f;
  tmp_0[2] = -1.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 18] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID + 2];
  }

  tmp_0[0] = 0.0f;
  tmp_0[1] = 1.0f;
  tmp_0[2] = 2.0f;
  C_STM32_trimf_d(tmp_1, tmp_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 19] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 101; outputID++) {
    tmp_1[outputID] = C_STM32_ConstP.OutputSamplePoints_Value[3 * outputID + 2];
  }

  C_STM32_trimf_d(tmp_1, c_0, tmp_2);
  for (outputID = 0; outputID < 101; outputID++) {
    C_STM32_B.outputMFCache[21 * outputID + 20] = tmp_2[outputID];
  }

  for (outputID = 0; outputID < 3; outputID++) {
    for (i = 0; i < 49; i++) {
      for (sampleID = 0; sampleID < 101; sampleID++) {
        real_T rtb_TmpSignalConversionAtSFun_0;
        int32_T rtb_TmpSignalConversionAtSFun_3;
        boolean_T tmp_3;
        rtb_TmpSignalConversionAtSFun_1 = C_STM32_B.outputMFCache[((d_0[49 *
          outputID + i] + 7 * outputID) + 21 * sampleID) - 1];
        rtb_TmpSignalConversionAtSFun_2 = rtb_antecedentOutputs[i];
        rtb_TmpSignalConversionAtSFun_0 = rtb_TmpSignalConversionAtSFun_1;
        tmp_3 = rtIsNaN(rtb_TmpSignalConversionAtSFun_1);
        rtb_TmpSignalConversionAtSFun_3 = 101 * outputID + sampleID;
        rtb_TmpSignalConversionAtSFun_1 =
          rtb_aggregatedOutputs[rtb_TmpSignalConversionAtSFun_3];
        if ((!(rtb_TmpSignalConversionAtSFun_0 > rtb_TmpSignalConversionAtSFun_2))
            && (!tmp_3)) {
          rtb_TmpSignalConversionAtSFun_2 = rtb_TmpSignalConversionAtSFun_0;
        }

        if (rtb_TmpSignalConversionAtSFun_1 < rtb_TmpSignalConversionAtSFun_2) {
          rtb_aggregatedOutputs[rtb_TmpSignalConversionAtSFun_3] =
            rtb_TmpSignalConversionAtSFun_2;
        } else {
          rtb_aggregatedOutputs[rtb_TmpSignalConversionAtSFun_3] =
            rtb_TmpSignalConversionAtSFun_1;
        }
      }
    }
  }

  /* End of MATLAB Function: '<S2>/Evaluate Rule Consequents' */

  /* MATLAB Function: '<S2>/Defuzzify Outputs' incorporates:
   *  Constant: '<S2>/Output Sample Points'
   *  MATLAB Function: '<S2>/Evaluate Rule Antecedents'
   */
  if (sumAntecedentOutputs == 0.0f) {
    rtb_defuzzifiedOutputs[0] = 0.0f;
    rtb_defuzzifiedOutputs[1] = 0.0f;
    rtb_defuzzifiedOutputs[2] = 0.0f;
  } else {
    for (outputID = 0; outputID < 3; outputID++) {
      rtb_TmpSignalConversionAtSFun_1 = 0.0f;
      rtb_TmpSignalConversionAtSFun_2 = 0.0f;
      for (i = 0; i < 101; i++) {
        rtb_TmpSignalConversionAtSFun_2 += rtb_aggregatedOutputs[101 * outputID
          + i];
      }

      if (rtb_TmpSignalConversionAtSFun_2 == 0.0f) {
        rtb_defuzzifiedOutputs[outputID] =
          (C_STM32_ConstP.OutputSamplePoints_Value[outputID + 300] +
           C_STM32_ConstP.OutputSamplePoints_Value[outputID]) / 2.0f;
      } else {
        for (i = 0; i < 101; i++) {
          rtb_TmpSignalConversionAtSFun_1 +=
            C_STM32_ConstP.OutputSamplePoints_Value[3 * i + outputID] *
            rtb_aggregatedOutputs[101 * outputID + i];
        }

        rtb_defuzzifiedOutputs[outputID] = 1.0f / rtb_TmpSignalConversionAtSFun_2
          * rtb_TmpSignalConversionAtSFun_1;
      }
    }
  }

  /* End of MATLAB Function: '<S2>/Defuzzify Outputs' */

  /* Save defuzzified outputs for debug printing */
  FuzzyDebug_Out[0] = (float)rtb_defuzzifiedOutputs[0];
  FuzzyDebug_Out[1] = (float)rtb_defuzzifiedOutputs[1];
  FuzzyDebug_Out[2] = (float)rtb_defuzzifiedOutputs[2];

  /* End of Outputs for SubSystem: '<Root>/Fuzzy Logic  Controller1' */

  /* ---- Residual Heat Feedforward (error-dependent K_res) ---- */
  {
    static float last_duty_for_ff = 0.0f;
    float a_p = expf(-1.0f / FF_tau_plate);
    float b_p = FF_K_heat * (1.0f - a_p);
    FF_T_plate_est = a_p * FF_T_plate_est +
                     b_p * last_duty_for_ff +
                     (1.0f - a_p) * FF_T_ambient;

    /* Error-dependent K_res: low when far (more heating),
     * high when near setpoint (strong braking to prevent overshoot) */
    float abs_err = C_STM32_U.STM32_Temp;
    if (abs_err < 0.0f) abs_err = -abs_err;
    float K_res_eff;
    if (abs_err > 8.0f) {
        K_res_eff = FF_K_residual * 0.4f;    /* far: weak FF, heat freely */
    } else if (abs_err > 4.0f) {
        K_res_eff = FF_K_residual * 0.81f;   /* mid: moderate FF */
    } else if (abs_err > 1.5f) {
        K_res_eff = FF_K_residual * 1.01f;   /* near: full FF */
    } else {
        K_res_eff = FF_K_residual * 1.32f;   /* very near: strong FF, brake */
    }

    float residual_rise = 0.0f;
    if (FF_T_plate_est > C_STM32_T_load) {
        residual_rise = K_res_eff * (FF_T_plate_est - C_STM32_T_load);
    }

    FF_effective_error = C_STM32_U.STM32_Temp - residual_rise;
    last_duty_for_ff = C_STM32_Y.Out1;
  }

  /* Product: '<S41>/NProd Out' incorporates:
   *  Constant: '<Root>/Constant2'
   *  Constant: '<Root>/Constant5'
   *  DiscreteIntegrator: '<S33>/Filter'
   *  Gain: '<Root>/Gain4'
   *  Inport: '<Root>/Inport'
   *  Product: '<S32>/DProd Out'
   *  Sum: '<Root>/Sum6'
   *  Sum: '<S33>/SumD'
   */
  /* Clamp Kd_eff to non-negative: fuzzy_D can go negative, flipping D sign */
  {
    float Kd_eff = PID_Td * rtb_defuzzifiedOutputs[2] + PID_Kd0;
    if (Kd_eff < 0.0f) Kd_eff = 0.0f;
    rtb_TmpSignalConversionAtSFun_1 = (Kd_eff * FF_effective_error
      - C_STM32_DW.Filter_DSTATE) * PID_Ngain;
  }

  /* Sum: '<S47>/Sum' incorporates:
   *  Constant: '<Root>/Constant4'
   *  DiscreteIntegrator: '<S38>/Integrator'
   *  Gain: '<Root>/Gain2'
   *  Inport: '<Root>/Inport'
   *  Product: '<S43>/PProd Out'
   *  Sum: '<Root>/Sum4'
   */
  C_STM32_Y.Out1 = ((PID_Tp * rtb_defuzzifiedOutputs[0] + PID_Kp0) *
                    FF_effective_error + C_STM32_DW.Integrator_DSTATE) +
    rtb_TmpSignalConversionAtSFun_1;

  /* Diagnostic: dump state when output is NaN (before saturation) */
  if (C_STM32_Y.Out1 != C_STM32_Y.Out1) {
    char dbg[256];
    snprintf(dbg, sizeof(dbg),
        "[NAN-DIAG] in=%.4f P=%.4f I=%.4f D=%.4f raw=%.4f "
        "IntegSt=%.4f FltSt=%.4f UD=%.4f\r\n",
        (double)C_STM32_U.STM32_Temp,
        (double)rtb_defuzzifiedOutputs[0],
        (double)rtb_defuzzifiedOutputs[1],
        (double)rtb_defuzzifiedOutputs[2],
        (double)C_STM32_Y.Out1,
        (double)C_STM32_DW.Integrator_DSTATE,
        (double)C_STM32_DW.Filter_DSTATE,
        (double)C_STM32_DW.UD_DSTATE);
    HAL_UART_Transmit(&huart1, (uint8_t*)dbg, strlen(dbg), 100);
  }

  /* Saturate: '<S45>/Saturation' */
  if (C_STM32_Y.Out1 != C_STM32_Y.Out1) {
    /* NaN safety net: clamp to 0 if filter overflow still produced NaN */
    C_STM32_Y.Out1 = 0.0f;
  } else if (C_STM32_Y.Out1 > 100.0f) {
    /* Sum: '<S47>/Sum' incorporates:
     *  Outport: '<Root>/Out1'
     */
    C_STM32_Y.Out1 = 100.0f;
  } else if (C_STM32_Y.Out1 < 0.0f) {
    /* Sum: '<S47>/Sum' incorporates:
     *  Outport: '<Root>/Out1'
     */
    C_STM32_Y.Out1 = 0.0f;
  }

  /* End of Saturate: '<S45>/Saturation' */

  /* Update for UnitDelay: '<S1>/UD' incorporates:
   *  Inport: '<Root>/Inport'
   *
   * Block description for '<S1>/UD':
   *
   *  Store in Global RAM
   */
  C_STM32_DW.UD_DSTATE = C_STM32_U.STM32_Temp;

  /* Update for DiscreteIntegrator: '<S38>/Integrator' incorporates:
   *  Constant: '<Root>/Constant3'
   *  Gain: '<Root>/Gain3'
   *  Inport: '<Root>/Inport'
   *  Product: '<S35>/IProd Out'
   *  Sum: '<Root>/Sum5'
   */
  /* Anti-windup: conditional integration — only accumulate if output is
   * within [0,100] or if the integration direction helps exit saturation */
  {
    float Ki_eff = PID_Ti * rtb_defuzzifiedOutputs[1] + PID_Ki0;
    float integrand = Ki_eff * FF_effective_error;
    if (C_STM32_Y.Out1 >= 100.0f) {
      if (integrand < 0.0f) C_STM32_DW.Integrator_DSTATE += integrand;
    } else if (C_STM32_Y.Out1 <= 0.0f) {
      if (integrand > 0.0f) C_STM32_DW.Integrator_DSTATE += integrand;
    } else {
      C_STM32_DW.Integrator_DSTATE += integrand;
    }
  }

  /* Update for DiscreteIntegrator: '<S33>/Filter'
   * Backward Euler discretization (stable): pole = 1/(1+N*Ts) = 0.091
   * Original Forward Euler had pole = 1-N*Ts = -9 (unstable). */
  C_STM32_DW.Filter_DSTATE += rtb_TmpSignalConversionAtSFun_1 / (1.0f + PID_Ngain);
}

/* Model initialize function */
void C_STM32_initialize(void)
{
  /* Registration code */

  /* initialize non-finites */
  rt_InitInfAndNaN(sizeof(real_T));
}

/* Model terminate function */
void C_STM32_terminate(void)
{
  /* (no terminate code required) */
}

/*
 * File trailer for generated code.
 *
 * [EOF]
 */

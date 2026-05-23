/*
 * File: C_STM32_types.h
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

#ifndef RTW_HEADER_C_STM32_types_h_
#define RTW_HEADER_C_STM32_types_h_
#include "rtwtypes.h"

/* Model Code Variants */
#ifndef DEFINED_TYPEDEF_FOR_struct_KtU5LNvQU1hLSP5DDBC5d_
#define DEFINED_TYPEDEF_FOR_struct_KtU5LNvQU1hLSP5DDBC5d_

typedef struct {
  uint8_T SimulinkDiagnostic;
  uint8_T Model[7];
  uint8_T Block[32];
  uint8_T OutOfRangeInputValue;
  uint8_T NoRuleFired;
  uint8_T EmptyOutputFuzzySet;
} struct_KtU5LNvQU1hLSP5DDBC5d;

#endif

#ifndef DEFINED_TYPEDEF_FOR_struct_RCP1oovUDF2zF6C9vcJmtG_
#define DEFINED_TYPEDEF_FOR_struct_RCP1oovUDF2zF6C9vcJmtG_

typedef struct {
  uint8_T type[5];
  int32_T origTypeLength;
  real_T params[3];
  int32_T origParamLength;
} struct_RCP1oovUDF2zF6C9vcJmtG;

#endif

#ifndef DEFINED_TYPEDEF_FOR_struct_xaJpTrGDqNmvd5vaYMDkGD_
#define DEFINED_TYPEDEF_FOR_struct_xaJpTrGDqNmvd5vaYMDkGD_

typedef struct {
  struct_RCP1oovUDF2zF6C9vcJmtG mf[7];
  int32_T origNumMF;
} struct_xaJpTrGDqNmvd5vaYMDkGD;

#endif

#ifndef DEFINED_TYPEDEF_FOR_struct_gR18QYWZ84M9bzJEMwytNH_
#define DEFINED_TYPEDEF_FOR_struct_gR18QYWZ84M9bzJEMwytNH_

typedef struct {
  uint8_T type[7];
  uint8_T andMethod[3];
  uint8_T orMethod[3];
  uint8_T defuzzMethod[8];
  uint8_T impMethod[3];
  uint8_T aggMethod[3];
  real_T inputRange[4];
  real_T outputRange[6];
  struct_xaJpTrGDqNmvd5vaYMDkGD inputMF[2];
  struct_xaJpTrGDqNmvd5vaYMDkGD outputMF[3];
  real_T antecedent[98];
  real_T consequent[147];
  real_T connection[49];
  real_T weight[49];
  int32_T numSamples;
  int32_T numInputs;
  int32_T numOutputs;
  int32_T numRules;
  int32_T numInputMFs[2];
  int32_T numCumInputMFs[2];
  int32_T numOutputMFs[3];
  int32_T numCumOutputMFs[3];
  real_T outputSamplePoints[303];
  int32_T orrSize[2];
  int32_T aggSize[2];
  int32_T irrSize[2];
  int32_T rfsSize[2];
  int32_T sumSize[2];
  int32_T inputFuzzySetType;
} struct_gR18QYWZ84M9bzJEMwytNH;

#endif

/* Forward declaration for rtModel */
typedef struct tag_RTM_C_STM32_T RT_MODEL_C_STM32_T;

#endif                                 /* RTW_HEADER_C_STM32_types_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */

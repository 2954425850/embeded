/*
 * File: C_STM32.h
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

#ifndef RTW_HEADER_C_STM32_h_
#define RTW_HEADER_C_STM32_h_
#include <string.h>
#ifndef C_STM32_COMMON_INCLUDES_
#define C_STM32_COMMON_INCLUDES_
#include "rtwtypes.h"
#endif                                 /* C_STM32_COMMON_INCLUDES_ */

#include "C_STM32_types.h"
#include "rt_nonfinite.h"
#include "rtGetInf.h"

/* Macros for accessing real-time model data structure */
#ifndef rtmGetErrorStatus
#define rtmGetErrorStatus(rtm)         ((rtm)->errorStatus)
#endif

#ifndef rtmSetErrorStatus
#define rtmSetErrorStatus(rtm, val)    ((rtm)->errorStatus = (val))
#endif

/* Block signals (default storage) */
typedef struct {
  real_T outputMFCache[2121];
} B_C_STM32_T;

/* Block states (default storage) for system '<Root>' */
typedef struct {
  real_T UD_DSTATE;                    /* '<S1>/UD' */
  real_T Integrator_DSTATE;            /* '<S38>/Integrator' */
  real_T Filter_DSTATE;                /* '<S33>/Filter' */
} DW_C_STM32_T;

/* Constant parameters (default storage) */
typedef struct {
  /* Expression: fis.outputSamplePoints
   * Referenced by: '<S2>/Output Sample Points'
   */
  real_T OutputSamplePoints_Value[303];
} ConstP_C_STM32_T;

/* External inputs (root inport signals with default storage) */
typedef struct {
  real_T STM32_Temp;                   /* '<Root>/Inport' */
} ExtU_C_STM32_T;

/* External outputs (root outports fed by signals with default storage) */
typedef struct {
  real_T Out1;                         /* '<Root>/Out1' */
} ExtY_C_STM32_T;

/* Real-time Model Data Structure */
struct tag_RTM_C_STM32_T {
  const char_T * volatile errorStatus;
};

/* Block signals (default storage) */
extern B_C_STM32_T C_STM32_B;

/* Block states (default storage) */
extern DW_C_STM32_T C_STM32_DW;

/* External inputs (root inport signals with default storage) */
extern ExtU_C_STM32_T C_STM32_U;

/* External outputs (root outports fed by signals with default storage) */
extern ExtY_C_STM32_T C_STM32_Y;

/* Constant parameters (default storage) */
extern const ConstP_C_STM32_T C_STM32_ConstP;

/* Model entry point functions */
extern void C_STM32_initialize(void);
extern void C_STM32_step(void);
extern void C_STM32_terminate(void);

/* Configurable PID/fuzzy parameters (set by fuzzy_pid mode switching) */
extern float PID_Se, PID_Sec;
extern float PID_Kp0, PID_Ki0, PID_Kd0;
extern float PID_Tp, PID_Ti, PID_Td;
extern float PID_Ngain;

/* Debug: last defuzzified fuzzy outputs [0]=dKp, [1]=dKi, [2]=dKd */
extern float FuzzyDebug_Out[3];

/* Residual heat feedforward */
extern float FF_T_plate_est;
extern float FF_tau_plate;
extern float FF_K_heat;
extern float FF_K_residual;
extern float FF_T_ambient;
extern float FF_effective_error;

/* Current load temperature (set by FuzzyPID_Compute for feedforward) */
extern float C_STM32_T_load;

/* Real-time Model object */
extern RT_MODEL_C_STM32_T *const C_STM32_M;

/*-
 * These blocks were eliminated from the model due to optimizations:
 *
 * Block '<S1>/Data Type Duplicate' : Unused code path elimination
 * Block '<S2>/InputConversion' : Eliminate redundant data type conversion
 */

/*-
 * The generated code includes comments that allow you to trace directly
 * back to the appropriate location in the model.  The basic format
 * is <system>/block_name, where system is the system number (uniquely
 * assigned by Simulink) and block_name is the name of the block.
 *
 * Use the MATLAB hilite_system command to trace the generated code back
 * to the model.  For example,
 *
 * hilite_system('<S3>')    - opens system 3
 * hilite_system('<S3>/Kp') - opens and selects block Kp which resides in S3
 *
 * Here is the system hierarchy for this model
 *
 * '<Root>' : 'C_STM32'
 * '<S1>'   : 'C_STM32/Discrete Derivative'
 * '<S2>'   : 'C_STM32/Fuzzy Logic  Controller1'
 * '<S3>'   : 'C_STM32/PID Controller1'
 * '<S4>'   : 'C_STM32/Fuzzy Logic  Controller1/Defuzzify Outputs'
 * '<S5>'   : 'C_STM32/Fuzzy Logic  Controller1/Evaluate Rule Antecedents'
 * '<S6>'   : 'C_STM32/Fuzzy Logic  Controller1/Evaluate Rule Consequents'
 * '<S7>'   : 'C_STM32/PID Controller1/Anti-windup'
 * '<S8>'   : 'C_STM32/PID Controller1/D Gain'
 * '<S9>'   : 'C_STM32/PID Controller1/Filter'
 * '<S10>'  : 'C_STM32/PID Controller1/Filter ICs'
 * '<S11>'  : 'C_STM32/PID Controller1/I Gain'
 * '<S12>'  : 'C_STM32/PID Controller1/Ideal P Gain'
 * '<S13>'  : 'C_STM32/PID Controller1/Ideal P Gain Fdbk'
 * '<S14>'  : 'C_STM32/PID Controller1/Integrator'
 * '<S15>'  : 'C_STM32/PID Controller1/Integrator ICs'
 * '<S16>'  : 'C_STM32/PID Controller1/N Copy'
 * '<S17>'  : 'C_STM32/PID Controller1/N Gain'
 * '<S18>'  : 'C_STM32/PID Controller1/P Copy'
 * '<S19>'  : 'C_STM32/PID Controller1/Parallel P Gain'
 * '<S20>'  : 'C_STM32/PID Controller1/Reset Signal'
 * '<S21>'  : 'C_STM32/PID Controller1/Saturation'
 * '<S22>'  : 'C_STM32/PID Controller1/Saturation Fdbk'
 * '<S23>'  : 'C_STM32/PID Controller1/Sum'
 * '<S24>'  : 'C_STM32/PID Controller1/Sum Fdbk'
 * '<S25>'  : 'C_STM32/PID Controller1/Tracking Mode'
 * '<S26>'  : 'C_STM32/PID Controller1/Tracking Mode Sum'
 * '<S27>'  : 'C_STM32/PID Controller1/Tsamp - Integral'
 * '<S28>'  : 'C_STM32/PID Controller1/Tsamp - Ngain'
 * '<S29>'  : 'C_STM32/PID Controller1/postSat Signal'
 * '<S30>'  : 'C_STM32/PID Controller1/preSat Signal'
 * '<S31>'  : 'C_STM32/PID Controller1/Anti-windup/Passthrough'
 * '<S32>'  : 'C_STM32/PID Controller1/D Gain/External Parameters'
 * '<S33>'  : 'C_STM32/PID Controller1/Filter/Disc. Forward Euler Filter'
 * '<S34>'  : 'C_STM32/PID Controller1/Filter ICs/Internal IC - Filter'
 * '<S35>'  : 'C_STM32/PID Controller1/I Gain/External Parameters'
 * '<S36>'  : 'C_STM32/PID Controller1/Ideal P Gain/Passthrough'
 * '<S37>'  : 'C_STM32/PID Controller1/Ideal P Gain Fdbk/Disabled'
 * '<S38>'  : 'C_STM32/PID Controller1/Integrator/Discrete'
 * '<S39>'  : 'C_STM32/PID Controller1/Integrator ICs/Internal IC'
 * '<S40>'  : 'C_STM32/PID Controller1/N Copy/Disabled'
 * '<S41>'  : 'C_STM32/PID Controller1/N Gain/External Parameters'
 * '<S42>'  : 'C_STM32/PID Controller1/P Copy/Disabled'
 * '<S43>'  : 'C_STM32/PID Controller1/Parallel P Gain/External Parameters'
 * '<S44>'  : 'C_STM32/PID Controller1/Reset Signal/Disabled'
 * '<S45>'  : 'C_STM32/PID Controller1/Saturation/Enabled'
 * '<S46>'  : 'C_STM32/PID Controller1/Saturation Fdbk/Disabled'
 * '<S47>'  : 'C_STM32/PID Controller1/Sum/Sum_PID'
 * '<S48>'  : 'C_STM32/PID Controller1/Sum Fdbk/Disabled'
 * '<S49>'  : 'C_STM32/PID Controller1/Tracking Mode/Disabled'
 * '<S50>'  : 'C_STM32/PID Controller1/Tracking Mode Sum/Passthrough'
 * '<S51>'  : 'C_STM32/PID Controller1/Tsamp - Integral/Passthrough'
 * '<S52>'  : 'C_STM32/PID Controller1/Tsamp - Ngain/Passthrough'
 * '<S53>'  : 'C_STM32/PID Controller1/postSat Signal/Forward_Path'
 * '<S54>'  : 'C_STM32/PID Controller1/preSat Signal/Forward_Path'
 */
#endif                                 /* RTW_HEADER_C_STM32_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */

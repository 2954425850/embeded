#include "fuzzy_pid.h"
#include "app_config.h"
#include "C_STM32.h"
#include "usart.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* Mode parameters */
static const FuzzyParams_t mode_params[2] = {
    /* Mode 0 - Precision: Kp0=4.5 Ki0=0.008 K_res_base=0.10 Tp=0.3 */
    { 4.5f,    0.008f,     0.3f,   0.3f, 0.0001f,    0.2f,   0.5f,    30.0f,   2.0f },
    /* Mode 1 - Fast: Kp0=6.0 Ki0=0.012 K_res_base=0.065 Tp=0.3 */
    { 6.0f,    0.012f,     0.3f,   0.3f, 0.0001f,    0.2f,   0.5f,    30.0f,   2.0f }
};

static uint8_t current_mode = FPID_MODE_FAST_STABLE;
static uint8_t params_overridden = 0;
static float override_sec;

/* Write current mode's parameters into C_STM32's configurable PID variables */
static void FuzzyPID_ApplyMode(void)
{
    const FuzzyParams_t *p = &mode_params[current_mode];
    PID_Se    = p->Se;
    PID_Sec   = p->Sec;
    PID_Kp0   = p->Kp0;
    PID_Ki0   = p->Ki0;
    PID_Kd0   = p->Kd0;
    PID_Tp    = p->Tp;
    PID_Ti    = p->Ti;
    PID_Td    = p->Td;
    PID_Ngain = p->Ngain;
}

void FuzzyPID_Init(void)
{
    C_STM32_initialize();
    FuzzyPID_ApplyMode();
}

void FuzzyPID_SetMode(uint8_t mode)
{
    if (mode <= FPID_MODE_FAST_HEAT) {
        current_mode = mode;
        /* Reset all internal states on mode change */
        C_STM32_DW.UD_DSTATE = 0.0f;
        C_STM32_DW.Integrator_DSTATE = 0.0f;
        C_STM32_DW.Filter_DSTATE = 0.0f;
        FF_T_plate_est = 20.0f;  /* reset plate estimator */
        FuzzyPID_ApplyMode();

        /* Set residual feedforward coefficient per mode */
        if (mode == FPID_MODE_FAST_STABLE) {
            FF_K_residual = 0.10f;  /* Mode 0 */
        } else {
            FF_K_residual = 0.065f; /* Mode 1 */
        }
    }
}

uint8_t FuzzyPID_GetMode(void)
{
    return current_mode;
}

void FuzzyPID_OverrideParams(float sec, float ki0, float ti)
{
    (void)ki0;
    (void)ti;
    override_sec = sec;
    params_overridden = 1;
}

void FuzzyPID_ResetOverrides(void)
{
    params_overridden = 0;
}

float FuzzyPID_Compute(float error, float load_temp)
{
    const FuzzyParams_t *p = &mode_params[current_mode];

    /* Feed current load temperature for residual heat feedforward */
    C_STM32_T_load = load_temp;

    /* Feed raw error to C_STM32. Internally:
     *   fuzzy inputs use original error (Se*e, Sec*(e-prev_e))
     *   PID terms use FF_effective_error = error - residual_rise
     *   where residual_rise = K_residual * max(0, T_plate_est - T_load)
     */
    C_STM32_U.STM32_Temp = error;
    C_STM32_step();

    float output = (float)C_STM32_Y.Out1;

    /* Diagnostic: dump internal state when NaN appears */
    if (output != output) {
        char dbg[200];
        snprintf(dbg, sizeof(dbg),
            "[NAN] err=%.4f out=%.4f I=%.4f F=%.4f UD=%.4f\r\n",
            error, output,
            (double)C_STM32_DW.Integrator_DSTATE,
            (double)C_STM32_DW.Filter_DSTATE,
            (double)C_STM32_DW.UD_DSTATE);
        HAL_UART_Transmit(&huart1, (uint8_t*)dbg, strlen(dbg), 100);
    }

    /* Debug print: fuzzy control parameters every cycle */
    {
        /* Compute effective PID gains */
        float Kp_eff = PID_Tp * FuzzyDebug_Out[0] + PID_Kp0;
        float Ki_eff = PID_Ti * FuzzyDebug_Out[1] + PID_Ki0;
        float Kd_eff = PID_Td * FuzzyDebug_Out[2] + PID_Kd0;
        if (Kd_eff < 0.0f) Kd_eff = 0.0f;

        char dbg[380];
        int n = snprintf(dbg, sizeof(dbg),
            "[FUZZY] err=%.2f | fuzzy[%.3f,%.3f,%.3f] | "
            "Kp=%.3f Ki=%.6f Kd=%.2f | "
            "Se=%.4f Sec=%.2f | "
            "I=%.4f F=%.4f UD=%.4f | "
            "Tp_est=%.1f res=%.2f err_eff=%.2f | out=%.2f\r\n",
            (double)error,
            (double)FuzzyDebug_Out[0],
            (double)FuzzyDebug_Out[1],
            (double)FuzzyDebug_Out[2],
            (double)Kp_eff,
            (double)Ki_eff,
            (double)Kd_eff,
            (double)PID_Se,
            (double)PID_Sec,
            (double)C_STM32_DW.Integrator_DSTATE,
            (double)C_STM32_DW.Filter_DSTATE,
            (double)C_STM32_DW.UD_DSTATE,
            (double)FF_T_plate_est,
            (double)(FF_T_plate_est > C_STM32_T_load ?
                     FF_K_residual * (FF_T_plate_est - C_STM32_T_load) : 0.0f),
            (double)FF_effective_error,
            (double)output);
        if (n > 0) {
            HAL_UART_Transmit(&huart1, (uint8_t*)dbg, (uint16_t)n, 200);
        }
    }

    /* Apply RL overrides if active */
    if (params_overridden) {
        float rl_ratio = override_sec / p->Se;
        output *= rl_ratio;
    }

    (void)error;

    /* Clamp output to [0, 100] for SSR duty cycle */
    if (output > 100.0f) output = 100.0f;
    if (output < 0.0f) output = 0.0f;

    return output;
}

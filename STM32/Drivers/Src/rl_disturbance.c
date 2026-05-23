#include "rl_disturbance.h"
#include "app_config.h"
#include "fuzzy_pid.h"
#include <math.h>

/* RL LUT for fast-stable mode */
#include "last.h"

/* RL LUT for fast-heat mode (different ec grid) */
/* fuzzy_params_lut_best.h has same variable name 'lut', so we include it
 * conditionally. We'll use a separate array for fast-heat mode. */

/* Fast-heat LUT ec grid: [-10, -8, -6, -4, -2, 0, 2, 4, 6, 8, 10] */
/* Fast-stable LUT ec grid: [-29.22, -23.38, -17.53, -11.69, -5.84, 0, 5.84, 11.69, 17.53, 23.38, 29.22] */

static const float ec_grid_stable[11] = {
    -29.22f, -23.38f, -17.53f, -11.69f, -5.84f, 0.0f, 5.84f, 11.69f, 17.53f, 23.38f, 29.22f
};

static const float ec_grid_heat[11] = {
    -10.0f, -8.0f, -6.0f, -4.0f, -2.0f, 0.0f, 2.0f, 4.0f, 6.0f, 8.0f, 10.0f
};

static const float e_grid[11] = {
    -50.0f, -40.0f, -30.0f, -20.0f, -10.0f, 0.0f, 10.0f, 20.0f, 30.0f, 40.0f, 50.0f
};

/* Thresholds for disturbance detection */
#define E_THRESHOLD     5.0f    /* |error| > 5°C */
#define EC_THRESHOLD    3.0f    /* |error_change| > 3°C/s */
#define COOLDOWN_MS     5000    /* 5s cooldown between RL interventions */

static uint32_t last_rl_time = 0;
static float rl_params[3] = {0}; /* [sec, ki0, ti] */
static volatile uint8_t rl_enabled = 0;

void RL_Init(void)
{
    last_rl_time = 0;
    rl_params[0] = 0;
    rl_params[1] = 0;
    rl_enabled = 0;
}

void RL_Enable(void)
{
    rl_enabled = 1;
}

void RL_Disable(void)
{
    rl_enabled = 0;
    rl_params[0] = 0;
    rl_params[1] = 0;
    rl_params[2] = 0;
}

uint8_t RL_IsEnabled(void)
{
    return rl_enabled;
}

static float bilinear_interp(const float table[11][11][3], int param_idx,
                             float e_val, float ec_val,
                             const float *ec_grid)
{
    /* Find e indices */
    int ei = 0;
    for (int i = 0; i < 10; i++) {
        if (e_val <= e_grid[i + 1]) { ei = i; break; }
        if (i == 9) ei = 9;
    }
    float e0 = e_grid[ei], e1 = e_grid[ei + 1];
    float te = (e1 > e0) ? (e_val - e0) / (e1 - e0) : 0.0f;
    if (te < 0.0f) te = 0.0f;
    if (te > 1.0f) te = 1.0f;

    /* Find ec indices */
    int ci = 0;
    for (int i = 0; i < 10; i++) {
        if (ec_val <= ec_grid[i + 1]) { ci = i; break; }
        if (i == 9) ci = 9;
    }
    float ec0 = ec_grid[ci], ec1 = ec_grid[ci + 1];
    float tc = (ec1 > ec0) ? (ec_val - ec0) / (ec1 - ec0) : 0.0f;
    if (tc < 0.0f) tc = 0.0f;
    if (tc > 1.0f) tc = 1.0f;

    /* Bilinear interpolation */
    float v00 = table[ei][ci][param_idx];
    float v01 = table[ei][ci + 1][param_idx];
    float v10 = table[ei + 1][ci][param_idx];
    float v11 = table[ei + 1][ci + 1][param_idx];

    float v0 = v00 + te * (v10 - v00);
    float v1 = v01 + te * (v11 - v01);
    return v0 + tc * (v1 - v0);
}

uint8_t RL_CheckDisturbance(float error, float error_change, uint8_t mode)
{
    if (!rl_enabled) return 0;

    /* Check cooldown */
    uint32_t now = HAL_GetTick();
    if ((now - last_rl_time) < COOLDOWN_MS) {
        return 0;
    }

    /* Check disturbance condition: |e| > threshold AND |ec| > threshold */
    if (fabsf(error) > E_THRESHOLD && fabsf(error_change) > EC_THRESHOLD) {
        /* Look up RL parameters */
        const float *ec_g = (mode == FPID_MODE_FAST_STABLE) ? ec_grid_stable : ec_grid_heat;

        /* Use the fast-stable LUT for both modes (user can add separate LUT if needed) */
        for (int i = 0; i < 3; i++) {
            rl_params[i] = bilinear_interp(lut, i, error, error_change, ec_g);
        }

        last_rl_time = now;
        return 1; /* Disturbance detected, RL params available */
    }

    return 0;
}

void RL_GetParams(float *sec, float *ki0, float *ti)
{
    *sec = rl_params[0];
    *ki0 = rl_params[1];
    *ti = rl_params[2];
}

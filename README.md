# TM4C123GH based Space Vector PWM (SVPWM) 

This projects showcases a low-level implementation of SVPWM for driving three-phase voltage source inverter using TI TM4C123GH6PM (Tiva C Series) microcontroller and Keil uVision IDE.

---

## Table of Contents

- [SVPWM Theory](#svpwm-theory)
- [Project Architecture](#project-architecture)
- [Hardware Configuration/Code Walkthrough](#hardware-configuration)
---

## SVPWM Theory

SVPWM invovlves transfomration of three-phase sine waves to a voltage vector using Clarke transformation. For a two-level inverter, there are eight possible switching states which corresponds to eight output voltage vectors. Six of those vectors (V1-V6) contribute to the load voltage, and are called active vectors.Two remaining vectors V0 and V7 don't contribute to load voltage and are called zero vectors. The goal of SVPWM is to synthesize any desired reference voltage vector **V_ref** (with arbitrary magnitude and angle) by time-averaging the two nearest active vectors and the zero vectors within each switching period T_s.

### Sector Identification

The hexagon is divided into 6 sectors of 60° each. The reference angle θ determines which sector V_ref falls in:

<img src="images/svpwm_voltage_vector.png" alt="Space Vector Reference" width="450">

### Switching Time Calculation

Once the sector is known, the dwell times for the two adjacent active vectors (T1, T2) and the zero vector (T0) are computed. For a reference vector at angle $\alpha$ (the angle within the current sector, measured from the leading edge):

<img src="images/resultant_vref.png" alt="Space Vector Reference" width="450">

<img src="images/t1t2t0_calc.png" alt="Space Vector Reference" width="450">


### Symmetric (Center-Aligned) Switching Pattern

SVPWM uses a symmetric (center-aligned) switching pattern where the zero-vector time T0 is split equally: T0/2 at the beginning and T0/2 at the end of each switching period. This is implemented using up-down counting PWM mode on the TM4C hardware.

The on-time for each phase is computed per-sector. For example, in Sector 1:

```
Phase A on-time: Ta = (T1 + T2 + T0/2) / Ts     → highest
Phase B on-time: Tb = (T2 + T0/2) / Ts          → middle
Phase C on-time: Tc = (T0/2) / Ts               → lowest
```

These normalized values (0.0 to 1.0) are scaled to compare register values (0 to PWM_LOAD) and written directly to the hardware:

```c
svpwm->duty_a = (uint16_t)(Ta * PWM_LOAD);
pwm0_set_duty_cycle(phase_A, svpwm->duty_a);
```

### Saturation and the Linear Modulation Limit

The maximum reference voltage in the linear region (no over-modulation) is the radius of the largest circle inscribed within the hexagon:

```
|V_ref|_max = V_DC / √3 ≈ 0.577 × V_DC
```

For a 24V DC bus, this is approximately **13.86V**. Beyond this, T0 goes negative and the firmware clamps T1 and T2 proportionally:

```c
if(T0 < 0.0f) {
    float scale = Ts / (T1 + T2);
    T1 *= scale;
    T2 *= scale;
    T0 = 0.0f;
}
```

This over-modulation clamping prevents invalid PWM values but introduces harmonic distortion. In this project, the soft-start target is set to `0.8 × 0.577 × V_DC` (modulation index of 0.8) to stay within the linear region.

---


## Project Architecture

```
├── main.c                  # Application entry, button handling, ISR callbacks
├── SVPWM.c / SVPWM.h      # Core SVPWM algorithm (sector ID, timing, duty calc)
├── PWM.c / PWM.h           # TM4C PWM0 hardware config (center-aligned, dead-band)
├── soft_start_stop.c/.h    # Soft start/stop state machine
├── timer.c / timer.h       # Timer0A ISR setup (20 kHz callback)
├── gpio.c / gpio.h         # Port F init (LEDs, buttons with interrupts)
├── PLL.c / PLL.h           # 80 MHz system clock from 16 MHz crystal
├── SysTick.c / SysTick.h   # Blocking delay utility
├── UART.c / UART.h         # Debug serial output (115200 baud)
```

---

## Hardware Configuration

| Function | Pin | TM4C Peripheral | Notes |
|---|---|---|---|
| Phase A High | PB6 | M0PWM0 (Gen 0) | Complementary pair |
| Phase A Low | PB7 | M0PWM1 (Gen 0) | Dead-band generated |
| Phase B High | PB4 | M0PWM2 (Gen 1) | Complementary pair |
| Phase B Low | PB5 | M0PWM3 (Gen 1) | Dead-band generated |
| Phase C High | PE4 | M0PWM4 (Gen 2) | Complementary pair |
| Phase C Low | PE5 | M0PWM5 (Gen 2) | Dead-band generated |

**Clock Configuration:**
- System clock: **80 MHz** (PLL from 16 MHz crystal, SYSDIV2 = 4)
- PWM clock: **40 MHz** (80 MHz ÷ 2 divider)
- Switching frequency: **20 kHz** (center-aligned, LOAD = 1000)
- Dead-time: **1 µs** per edge (40 PWM clock ticks × 25 ns/tick)

---

## Code Walkthrough

### PWM Initialization and Dead-Band Generation

The `pwm0_init()` function in `PWM.c` configures all three PWM generators for center-aligned (up-down count) operation.  Complementary outputs for high side and low side signals can be produced the TM4C's **hardware dead-band generator** by enabling the dead-band control register. A symmetric delay of 1us has been added to both the rising and falling edge og the high side pulse.

```c
// Phase A: PB6 (high-side), PB7 (low-side)
PWM0->_0_GENA  = (0x02 << 4) | (0x03 << 6);  // High on CMPA-up, Low on CMPA-down
PWM0->_0_GENB  = 0;        
PWM0->_0_DBCTL = 0x01;     // Enable dead-band generation
PWM0->_0_DBRISE = 40;      // Rising-edge delay: 40 ticks × 25ns = 1µs
PWM0->_0_DBFALL = 40;      // Falling-edge delay: 40 ticks × 25ns = 1µs
```

<img src="images/deadtime_1us.png" alt="Dead Time Insertion" width="600">

### SVPWM Implementation

The SVPWM implementation in `SVPWM.c` is done inside `svpwm_update_pwm()`, called at 20 kHz from the Timer0A ISR:

**Step 1 — Advance the reference angle:**
```c
svpwm->v_theta += svpwm->v_omega * Ts;
if(svpwm->v_theta >= 2.0f * PI)
    svpwm->v_theta -= 2.0f * PI;
```
The angle increments by ω × Ts each switching period. At 60 Hz and 20 kHz switching, that's about 0.0189 radians per step; the reference vector completes one full revolution every 16.67 ms.

**Step 2 — Identify the sector and compute local angle:**
```c
svpwm->sector = (int)(svpwm->v_theta / (PI / 3.0f)) + 1;
float theta_prime = svpwm->v_theta - (svpwm->sector - 1) * (PI / 3.0f);
```

**Step 3 — Compute T1, T2, T0 and clamp for over-modulation:**
```c
float k = Ts * svpwm->v_ref / ((2.0f / 3.0f) * VDC_BUS);
float T1 = k * sinf((PI / 3.0f) - theta_prime);
float T2 = k * sinf(theta_prime);
float T0 = Ts - (T1 + T2);
```

**Step 4 — Compute per-phase on-times using the sector-dependent switching table:**
A `switch(sector)` statement maps (T1, T2, T0) to (Ta, Tb, Tc) for each of the 6 sectors. This is the standard SVPWM switching table where each sector rotates which phase gets the maximum, middle, and minimum on-time.

**Step 5 — Convert to compare register values and write to hardware:**
```c
svpwm->duty_a = (uint16_t)(Ta * PWM_LOAD);
pwm0_set_duty_cycle(phase_A, svpwm->duty_a);
```
***Three phases high side pulse stream*** 

<img src="images/svpwm_m_06.png" alt="3 pulses high sides" width="600">

### Timer ISR for SVPWM update and Callback

The Timer0A peripheral generates a periodic interrupt at the switching frequency (20 kHz). 

```c
// timer.c
static void (*svpwm_update_fptr)(void) = 0;

void timer0A_svpwm_update_init(void(*fptr)(void), uint32_t F_SW) {
    // ... timer configuration ...
    svpwm_update_fptr = fptr;
    TIMER0->TAILR = (80000000 / F_SW) - 1;  // 80MHz / 20kHz = 3999
}

void TIMER0A_Handler() {
    TIMER0->ICR = 1;           
    svpwm_update_fptr();       // Call registered callback
}
```

In `main.c`, the callback is registered during initialization:

```c
timer0A_svpwm_update_init(svpwm_isr_callback, 20000);
```

### Soft Start/Stop State Machine

The soft start/stop controller in `soft_start_stop.c` implements a four-state machine that gradually ramps the modulation index to avoid inrush current at startup:

```
                  SW1 press                v_ref reaches target
    ┌──────┐  ──────────────►  ┌────────────┐  ──────────────►  ┌─────────┐
    │ IDLE │                   │ SOFT_START │                   │ RUNNING │
    └──────┘  ◄──────────────  └────────────┘                   └─────────┘
        ▲      v_ref reaches 0                                       │
        │                      ┌────────────┐      SW2 press         │
        └──────────────────────│ SOFT_STOP  │  ◄─────────────────────┘
                               └────────────┘
```

The ISR fires at 20 kHz, but the ramp only needs to update at 1 kHz. A tick counter divides the rate:

```c
void soft_stop_start_ctrl(soft_start_stop_ctrl_t* ctrl) {
    svpwm_update_pwm(ctrl->svpwm);     // Always runs at 20 kHz

    ctrl->tick_counter++;
    if(ctrl->tick_counter < RAMP_TICK_DIVIDER)  // RAMP_TICK_DIVIDER = 20
        return;
    ctrl->tick_counter = 0;

}
```


**Ramp Parameters:**
- Target V_ref: `0.8 × 0.577 × V_DC` = modulation index of 0.8, well within the linear region
- Ramp time: 2000 ms
- Step size: `V_ref_target / 2000` per 1 kHz tick

***Soft Start***

<img src="images/soft_start.png" alt="Soft Start" width="600">

***Soft Stop***

<img src="images/soft_stop.png" alt="Soft Stop" width="600">


## References

1. S.H. Kim, *Electric Motor Controls* — Chapter 7: PWM Techniques
2. Jin-Woo Jung, *Project #2: Space Vector PWM Inverter* — University of Ohio, ECE Dept.
3. Texas Instruments, *TM4C123GH6PM Microcontroller Data Sheet* (SPMS376E)

---

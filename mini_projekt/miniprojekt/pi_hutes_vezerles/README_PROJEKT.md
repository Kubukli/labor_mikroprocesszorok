# PI Hőmérséklet-szabályozott Hűtésvezérlő (STM32F405VGTx)

Ez a projekt a **Kristálytiszta Elektronika 2** fejlesztőpanelhez készült az előző fejezetek forráskódjainak modularizált egyesítésével (07, 11, 13, 14, 15, 17. fejezetek).

## Bekötési útmutató

### 1. Analóg bemenetek (Potméterek a PI paraméterekhez)
A fejlesztőpanel breadboard-oldali bővítőtüskesorán (`PC0`–`PC7` és `PE8`–`PE15`) az **STM32F405VGTx** mikrovezérlőn **kizárólag a `PC0`–`PC5` lábak fogadnak analóg (ADC) bemenetet** (`ADC1_IN10`–`ADC1_IN15`). A `PC6`, `PC7` és a `PE8`–`PE15` lábakon nincs ADC csatorna.

| Jel / Funkció | Láb | ADC csatorna | Bekötés |
|---|---|---|---|
| **Potméter 1 ($K_p$ erősítés)** | **`PC0`** | `ADC1_IN10` | Szélső lábak: `3V3` és `GND`, középső csúszka: **`PC0`** |
| **Potméter 2 ($K_i$ integráló tag)** | **`PC1`** | `ADC1_IN11` | Szélső lábak: `3V3` és `GND`, középső csúszka: **`PC1`** |

### 2. Digitális kimenetek (Külső visszajelző LED-ek)
Mindkét LED-et soros áramkorlátozó ellenállással (pl. `220 Ω – 470 Ω`) kösd a kiválasztott láb és a `GND` közé (aktív magas vezérlés):

| Jel / Funkció | Láb | Működés |
|---|---|---|
| **Zöld LED (Referencia elérve)** | **`PE8`** (`LED_REF`) | Világít, ha $\|T_{\text{mért}} - T_{\text{ref}}\| \le 0{,}5\,^\circ\text{C}$ |
| **Második LED (Motor működik)** | **`PE9`** (`LED_MOTOR`) | Világít, ha a hűtőmotor PWM kitöltése $> 0{,}5\%$ |

*(Támogatásként az alaplapi `HMI_LED_1` (`PD7`) és `HMI_LED_2` (`PD6`) is tükrözi a két állapotot.)*

### 3. Motor (Propelleres hűtés) és I2C eszközök
- **Motor meghajtás (BD6211F H-híd)**: `PA5` (`MOTOR_FIN`, `TIM2_CH1` PWM), `PA6` (`MOTOR_RIN`, alacsony logikai szint előreforgáshoz), `PA4` (`MOTOR_VREF`, DAC teljes kivezérlésen — a panelen a `VREF` és `VREF_M` tüskéket kösd össze jumperrel, ahogy a 17. fejezetben szerepel).
- **Mini OLED kijelző (SSD1306, I2C1)**: `PB6` (`SCL`), `PB7` (`SDA`), táp: `3V3` és `GND` (cím: `0x3C << 1`).
- **Hőmérséklet szenzor**: Alapértelmezetten az alaplapi **LM75A** I2C szenzort használja (`I2C1`, cím: `0x90`). Ha nincs LM75A a buszon, automatikusan átvált a `PA1` (`TEMP_SEN`, `ADC1_IN1`) lábra kötött NTC termisztorra.

## Kezelés és működés
- **Mintavételezési idő**: `TIM10` timer megszakítás `100 ms`-onként ($T_s = 0{,}1\,\text{s}$).
- **PI szabályozás**: $e = T_{\text{mért}} - T_{\text{ref}}$. Ha a hőmérséklet a referencia fölé emelkedik, a motor PWM kitöltési tényezője (`0–100%`) a $K_p \in [0;\,50]$ (`PC0`) és $K_i \in [0;\,10]\,\text{s}^{-1}$ (`PC1`) paraméterek alapján nő. Telítés elleni védelem (anti-windup) beépítve.
- **Referencia hőmérséklet ($T_{\text{ref}}$, alapérték $25{,}0\,^\circ\text{C}$)**:
  - `HMI_BTN_1` (`PD8`): $+0{,}5\,^\circ\text{C}$
  - `HMI_BTN_5` (`PB12`): $-0{,}5\,^\circ\text{C}$
  - `HMI_BTN_3` (`PB14`): visszaállítás $25{,}0\,^\circ\text{C}$-ra és integrátor nullázása
  - Ha `HMI_SW_1` (`PD12`) be van kapcsolva: az alaplapi `HMI_POT` (`PB0`) potméterrel állítható $T_{\text{ref}} \in [15;\,45]\,^\circ\text{C}$.

## Fájlstruktúra
- `Core/Src/main.c` / `Core/Inc/main.h` – Főprogram, gombkezelés, LED és OLED frissítés
- `Core/Src/pi_controller.c` / `Core/Inc/pi_controller.h` – Diszkrét PI szabályozó anti-windup védelemmel
- `Core/Src/motor.c` / `Core/Inc/motor.h` – PWM motorvezérlés (17. fejezet alapján)
- `Core/Src/temperature_sensor.c` / `Core/Inc/temperature_sensor.h` – LM75A I2C hőmérséklet szenzor (13. fejezet alapján)
- `Core/Src/thermistor_misc.c` / `Core/Inc/thermistor_misc.h` – Tartalék NTC termisztor számítás (14. fejezet alapján)
- `Core/Src/adc.c`, `i2c.c`, `tim.c`, `dac.c`, `gpio.c` – Periféria inicializálások (11. és 15. fejezet alapján)
- `Core/Src/OLED.c`, `OLED_fonts.c` – I2C OLED meghajtó

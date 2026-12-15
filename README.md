# Yak Monitoring Collar Firmware

The STM32 collects sensor and GPS data and transmits each report over USART3. The STC8H3K64S4 switches power to the STM32 board and reads the battery level from the LN60A.

## Build and flash

Open each project in Keil µVision 5, select `Target 1`, and run **Rebuild**. Flash each HEX file to its corresponding controller. Output paths start at each project folder.

| Controller | Keil project | Compiler | Output |
| --- | --- | --- | --- |
| STM32 | [USER/LED.uvprojx](32_Code/USER/LED.uvprojx) | Arm Compiler 5 | `OBJ/LED.hex` |
| STC8H | [51_Code/template.uvproj](51_Code/template.uvproj) | Keil C51 | `template.hex` |

The STM32 project selects `STM32F102C8`. Check the chip on your board before flashing. If C51 cannot find `STC8H.H`, add the folder containing that header to **Include Paths**.

## Adjust the timing

The default cycle powers the board for **120 seconds**, then switches it off for **1 minute**. The STM32 schedules a report every **2 seconds**, up to **60 reports** per cycle. The 60th report is due at the power-off boundary and may be cut short. Rebuild and flash the affected controller after each change.

### STM32 reporting

Edit [USER/main.c](32_Code/USER/main.c). One timer tick is 10 ms, so multiply seconds by 100.

| Setting | Default | How to change it |
| --- | --- | --- |
| `SEND_INTERVAL_TICKS` | `200u` | Use `1100u`, `2200u`, or `4400u` for 11, 22, or 44 seconds. |
| `SEND_TOTAL_COUNT` | `60u` | Set the maximum number of reports per cycle. |
| `WORK_TOTAL_TICKS` | `12000u` | Set the reporting window. For 3 minutes, use `18000u`. |
| `next_send_tick` | `SEND_INTERVAL_TICKS` | The first report waits one interval. To start after 5 seconds, initialize it to `500u`. |

To schedule **10 reports in 120 seconds**, set `SEND_INTERVAL_TICKS` to `1100u` and `SEND_TOTAL_COUNT` to `10u`. Keep the default first delay. The first report is due at 11 seconds and the tenth at 110 seconds.

### STC8H power control

Edit [51_Code/main.c](51_Code/main.c). Timing assumes a 24 MHz clock.

| Setting | Default | How to change it |
| --- | --- | --- |
| `MAXTIME_FIXED` | `120` | Board power-on time in seconds. Match the STM32 reporting window and allow extra time for startup and the final report. |
| `tm` | `1` | Board power-off time in minutes. For a 30-minute break, use `30`. |
| Initial `countdown` | `2` | Delay in seconds before the first power-on. |
| `countdown % 5` | `5` | Replace `5` with `10` to send the battery level every 10 seconds during operation. |

The wake-up interval is the power-on time plus the power-off time. For one wake-up every 2 hours, use `MAXTIME_FIXED = 120` and `tm = 118`. The STC8H receives `TIME_SET` over UART but uses `tm` for the power-off countdown.

## Serial data

| STM32 port | Baud rate | Function |
| --- | ---: | --- |
| USART1 | 57600 | GPS input |
| USART2 | 9600 | STC8H communication |
| USART3 | 115200 | Report output |

Report fields include `Temp` (°C), `Humi` (% RH), `jing` (longitude), `wei` (latitude), `step` (pulse count), `battery` (level 0–4), and `heat` (heart-rate output in bpm). Coordinates use the GPS degrees-and-minutes format. The `hear` field repeats the latitude.

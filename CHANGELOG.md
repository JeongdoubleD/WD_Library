# CHANGELOG

형식 : [Added] 추가 / [Changed] 변경 / [Fixed] 버그 수정 / [Removed] 제거 / [Config] 프로젝트 설정 파일 영향

## [4.1.0] - 2026-12-23

이전 제품 펌웨어의 칩 · 센서 드라이버를 라이브러리 규칙으로 다시 썼다. 칩 레지스터 · 프로토콜만 라이브러리에 두고,
버스 · 핀 · 회로 값은 프로젝트가 `WD_xxx_DEFINE` / `wd_i2cbus_t` 로 넘긴다. 제품 계산 (가스 농도, 진단 알고리즘, 보정) 은 넣지 않았다.
**새 드라이버는 모두 보드 미검증** (빌드 · 설정 조합 · 모듈 단독 검사만).
**4.0.0 과 호환된다** : 새 스위치는 없으면 0, 기존 동작은 그대로 (콘솔 뮤텍스를 만들지 않은 프로젝트에 경고 한 줄이 나오는 것만 다름). 프로젝트 할 일 없음, subtree pull 만.

### Added
- `_Driver_I2C_Bus` (`RTE_DRIVERS_I2C_BUS`) : I2C 칩 드라이버의 버스 인터페이스. 어댑터 `WD_I2CBUS_HAL(&hi2cN)` (HAL I2C, repeated START, NACK 오류) /
  `WD_I2CBUS_SOFT(&res)` (`_wd_softi2c` : ACK 를 보지 않고 레지스터 읽기에서 버스를 놓는다)
- `_Component_Sensor` (`RTE_COMPONENT_SENSOR`)
  - SHT7x (SHT71 / SHT75) 온습도 `RTE_COMPONENT_SENSOR_SHT7X` : GPIO 2 선, CRC 확인, d1 (공급 전압) 은 DEFINE 인자
  - MLX90614 IR 온도 `RTE_COMPONENT_SENSOR_MLX90614` : SMBus PEC 확인, EEPROM 쓰기. HAL 어댑터 권장
  - LIS3DH 가속도 `RTE_COMPONENT_SENSOR_LIS3DH` : WHO_AM_I 확인, 3 축 한 번에 읽기 (BDU), 모드별 mg/digit, 레지스터 맵
  - OPC-R1 먼지 `RTE_COMPONENT_SENSOR_OPCR1` : GPIO SPI, 준비 응답 재시도, PM / 히스토그램 CRC 확인
- `_Component_EEPROM` (`RTE_COMPONENT_EEPROM`) : 24xx I2C EEPROM `RTE_COMPONENT_EEPROM_24XX` (24LC256 / 24LC512, 페이지 나눠 쓰기)
- `_Component_RTC` (`RTE_COMPONENT_EXT_RTC`) : DS1302 `RTE_COMPONENT_EXT_RTC_DS1302` (3 선, `struct tm`, RAM 31 바이트)
- `_Component_ADC` : ADC161S626 `RTE_COMPONENT_ADC_ADC161S626` (soft SPI, 2 의 보수, Vref 인자), ADS8361 `RTE_COMPONENT_ADC_ADS8361` (GPIO, 4 입력 원시 프레임)
- toolkit : `wd_toolkit_crc8()` (SMBus PEC 0x07, Sensirion 0x31), `wd_toolkit_reverse8()`, `wd_toolkit_crc16_xmodem()`,
  `wd_toolkit_rtd_temperature()` (PT100 / PT1000, IEC 60751)
- `wd_config_check.h` : I2C 칩 드라이버에 `RTE_DRIVERS_I2C_BUS`, ADC161S626 에 `RTE_DRIVERS_SPI_SOFT` 요구

### Config
- `wd_config.h` 템플릿 · `Boards/` : 위 스위치 (모두 0). 쓰는 프로젝트만 복사해 1 로

### Changed
- 콘솔 출력 뮤텍스 (`wd_os_mutex_printd`, `Mutex_printx`) 잠금이 실패하면 처음 한 번 `[WD] console mutex ... not locked` 를 출력한다 (전에는 표시 없이 잠금 없이 출력).
  만들지 않은 뮤텍스 (`osErrorParameter`) 는 `Service_Initialization()` 을 가리킨다

### Template (subtree 밖, 손으로 옮김)
- `_main.c` `Service_Initialization()` : `wd_os_mutex_printd` 생성 (`RTE_PLATFORM_PRINT_USE_MUTEX_PRINTD` 때 `Mutex_printx` 도). 빠지면 스레드 콘솔 줄이 섞인다.
  4.0.0 공개본 Template 에 먼저 들어갔다. 그 전 Template 으로 만든 RTOS 프로젝트는 같은 코드를 넣는다 (위 Changed 의 경고가 나오면 빠진 것)

## [4.0.0] - 2026-12-16

NOR 데이터 소실 버그 수정과, 3.3 에서 예고한 호환이 깨지는 정리를 함께 낸다. **3.3.x 와 호환되지 않는다** : `[Migration]` M10 ~ M12 (대부분 할 일 없음).

### Fixed
- **NOR 섹터 하나를 다시 쓸 때 이웃 64 KB 블록이 지워지던 것** (2.0.0 부터) : `block_device_nor_flash_erase()` 가 MMU 주소 (`0xC0000000` + ...) 를
  칩 기준 문턱 (`Erase_Block_Addr`) 과 비교해 늘 참이었고 요청 크기를 보지 않아, 64 KB 정렬 섹터 (섹터 번호가 16 의 배수) 에 객체 · CRC 를 쓰면
  그 섹터부터 16 섹터가 지워지고 쓰려던 섹터만 다시 써졌다 (뒤 15 섹터는 0xFF, 다음 부팅에 `Read CRC Error`).
  이제 블록 지우기는 요청 크기가 블록 이상이고 칩 주소가 블록 정렬일 때만 한다. 측정 영역 미리 지우기 (`WD_MMU_COMMAND_INIT_0xFF_BULK`) 의 블록 지우기는 그대로
- Block Device : 블록 지우기 뒤 완료 대기 시간을 섹터 기준 (`Erase_Sector_TimeOut`) 에서 블록 기준 (`Erase_Block_TimeOut`) 으로

### Removed
- `wd_blockdev` `Capabilities.Erase_Block_Addr`, `RTE_BLOCK_DEVICE_NOR_FLASH_ERASE_BLOCK_ADDR` / `_NAND_` / `_I_FLASH_` : 블록 지우기는 장치의 블록이 섹터보다 크고,
  요청이 칩 주소 기준으로 정렬된 블록 하나 이상을 덮을 때 쓴다. 장치별 동작은 같다 (NOR : 블록 지우기 / 내부 Flash · NAND : 섹터 지우기만)
- `wd_time_run_time_clock_ms` (3.3.0 사용 중단 표시) : 라이브러리가 올리지 않는 변수였다

### Changed
- 공개 API 의 `int` → 고정폭 (GEN-M-004 마무리)

  | 이름 | 3.3 | 4.0 |
  |---|---|---|
  | `wd_print_level` | `int` | `int32_t` |
  | `wd_env_t` `Console_Level` / `firmware_update_flag` | `int` | `int32_t` (크기 같음, 저장된 Environment 그대로) |
  | `wd_gpio_st_pin_t` | `unsigned int` | `uint32_t` |
  | `wd_gcd` / `wd_lcm`, `wd_pf_fft_calc`, `wd_ad5235_resistance_int` | `int` | `int32_t` |
  | `wd_toolkit_crc16_modbus` / `_verify` / `_append` 의 시작 · 길이 | `int` | `size_t` |
  | `wd_toolkit_crc16_modbus_verify` / `wd_toolkit_crc16_ccitt_verify` 반환 | `int` | `bool` |
  | `wd_softi2c` `Acnt` | `int` | `uint32_t` |

### Migration (프로젝트가 할 일)
- **M10.** `wd_time_run_time_clock_ms` 를 쓰면 프로젝트 변수로 바꾼다 (예 : `static clock_t s_run_time_ms;`, 올리는 코드도 프로젝트에 있음)
- **M11.** `RTE_BLOCK_DEVICE_*_ERASE_BLOCK_ADDR` 를 정의 · 사용했으면 지운다
- **M12.** 위 표의 이름을 `extern int ...` 로 다시 선언했거나 `int *` 로 가리키면 고정폭으로 바꾼다. `printf` `%d` 로 찍으면 `(int)` 로 형변환한다.
  값을 대입 · 비교만 하면 할 일 없음
- NOR 를 쓰면 보드에서 확인한다 : 64 KB 정렬 섹터에 객체 쓰기 → 재부팅 → 이웃 객체 CRC 정상, 측정 영역 미리 지우기 시간 3.3 과 같음

## [3.3.2] - 2026-12-08

콘솔 표시 수정. **3.3.1 과 호환된다** : 공개 API · 동작 · 저장값은 그대로, 콘솔 출력만 바뀐다 (프로젝트 할 일 없음, subtree pull 만).

### Fixed
- `wd_sys_firmware_build_time` (부팅 배너 · `info` 의 빌드 시각) : `__TIMESTAMP__` (소스 파일 수정 시각, 즉 subtree 를 받은 시각) → `__DATE__ " " __TIME__` (빌드 시각).
  형식이 `Mon Dec 07 15:50:23 2026` 에서 `Dec  8 2026 09:52:11` 로 바뀐다. `_wd_sys.c` 가 다시 컴파일될 때 갱신되므로 증분 빌드에서는 옛 값이 남을 수 있다 (클린 빌드, 또는 pre-build 단계에서 `_wd_sys.c` touch)
- 로그 경과 시간 `[+초]` : DWT us 값이 한 바퀴 (`0xFFFFFFFF` / 코어 MHz, 480 MHz 에서 8.9 s) 돈 간격 (8.9 ~ 50 s) 이나
  다른 코드가 `DWT->CYCCNT` 를 0 으로 만든 뒤에 틀린 값 (예 : 실제 0.6 s 가 `[+8.902581]`) 이 나오던 것.
  OS ms 클럭이 돌기 시작한 뒤에는 us 값이 ms 값과 2 ms 안으로 맞고 4 s 이하일 때만 us 값을 쓰고, 아니면 ms 값을 찍는다

## [3.3.1] - 2026-12-07

코딩 규칙 GEN-M-004 (고정폭 정수) 정리. **3.3.0 과 호환된다** : 공개 API 는 바뀌지 않는다 (프로젝트 할 일 없음, subtree pull 만).

### Changed
- 함수 안의 plain `int` / `long` / `unsigned int` 를 고정폭 정수로 (`uint32_t`, `int32_t`, `size_t`) : 반복문 카운터, 크기·개수 변수.
  `_wd_time.c` (대기, 타이머 인스턴스), `_wd_toolkit.c` (CRC32 계산, hex 변환), `_wd_fft.c`, `_wd_mmu.c` (다중 객체 읽기·쓰기),
  `_wd_fw.c` (헤더 복호), `_wd_sched.c`, `_wd_print.c` (프레임 출력). 계산 결과는 같다 (CRC32 는 같은 8 번 반복, 같은 마스크)
- `_wd_net.c` 프로토콜 찾기 변수 `int` → `bool`, Protocol_Factory CRC-16 표 `unsigned short` → `uint16_t`
- 표준·툴체인이 `int` 를 정한 자리 (printf 계열 반환, `putchar` / `getchar`, `__write` / `__read` / `_sys_write`, `strtoul` 의 `base`,
  printf `%d` / `%u` 인자 형변환, CLI 의 `argc`) 는 편차 DEV-WD-008 로 `int` 유지 (`_Doc/COMPLIANCE.md`)

### Fixed
- `WD_PROTOCOL_Z_MODEM_STATE_ALL` (GCC) : `(int)0xFFFFFFFF` (범위 밖 변환, 결과가 구현 정의) → `0x7FFFFFFF` (32 bit 열거형 고정용, 쓰는 곳 없음)
- `wd_net_can` 통계 로그 : `%u` 에 `unsigned long` 을 넘기던 형식 불일치 → `%lu`

## [3.3.0] - 2026-12-03

L4 (STM32L496) 프로젝트 전환 중 요청 (R11 ~ R13, R16) 반영. **3.2.1 과 호환된다** : hook 을 쓰지 않는 프로젝트는 할 일이 없다.
AD4134 레지스터 버스의 SPI 모드가 바뀐다 (아래 Fixed) : AD4134 를 쓰는 프로젝트 (H7 포함) 는 보드에서 레지스터 접근·측정 시작을 확인한다.

### Added
- `wd_core_status_user_hook(source, status)` (weak, R12) : 부품 상태 보고 (ADC / SDRAM / NVM / 온도 센서 / W6100) 를 프로젝트가 받는다 (예 : 오류 LED).
  `_WD_System` 이 `wd_reg_status` 를 쓴 뒤 부른다. `wd_core_status_hook` 은 라이브러리 것이라 프로젝트가 다시 정의하지 않는다
- `WD_STATUS_SOURCE_ETHERNET` : W6100 칩 확인 (`CIDR` / `VER`) 결과를 상태 hook 으로 알린다 (레지스터 필드는 없음, 주소 변화 없음)
- `wd_eth_indicator_hook(port, tx, rx, error)` (weak, R13) : Ethernet 포트가 송신 / 수신 / 오류가 있었을 때 포트 처리에서 부른다 (예 : 통신 LED).
  네트워크 태스크에서 불리므로 막지 않는다 (LED 를 끄는 시간 처리는 프로젝트)

### Fixed
- `WD_MMU_COMMAND_INIT_0xFF_BULK` 가 늘 실패했다 (R11) : MMU 가 주소에 `MEMORY_ADDRESS_OPTION_MASK` 를 붙여 Block Device 범위 검사에서 오류
  (2.x 이전 코드부터 있던 버그, 측정 raw 영역 미리 지우기가 안 되고 오류 로그). 이제 option 비트를 붙이지 않고, 블록 지우기는 Block Device 가
  `Erase_Block_Addr` / 경계 / 크기로 정한다
- Soft SPI : `wd_softspi_control()` 로 정한 모드 (CPOL / CPHA) 가 전송에 쓰이지 않고 리소스의 처음 모드로 전송했다 (R16, 2.x 이전 코드부터).
  이제 전송이 `Info->Mode` 를 쓴다. AD9837 (모드 2) / AD5235 (모드 3) 는 리소스와 같아 바뀌지 않는다.
  **AD4134 레지스터 버스는 모드 2 → 모드 0** (no-OS `ad713x` 가 요청하는 모드, 리소스 기본값도 0 으로)

### Config
- 설정 템플릿 / L4 예시 보드 `wd_memory_map.h` : RAM1 / RAM2 를 링커 스크립트의 RAM 리전과 같게 두라는 주석
  (다르면 그 RAM 변수에 `wd_mmu_write()` 가 아무것도 하지 않는다. L496 SRAM2 = `0x10000000`, 별칭 `0x20040000`)

### Deprecated
- `wd_time_run_time_clock_ms` : 라이브러리가 올리지 않는 변수 (제품 조건의 시간 누적용). 4.0 에서 지운다. 쓰는 프로젝트는 자기 변수로 옮긴다

## [3.2.1] - 2026-12-03

버그 수정. 3.2.0 과 호환된다 (프로젝트 할 일 없음, subtree pull 만).

### Fixed
- `wd_mmu_read_multi()` : `Object_Size` 보다 큰 번호의 객체 결과(`ret[1]`, `ret[2]`)가 초기화되지 않은 채 비교·복사에 쓰였다 (R10).
  스택에 남은 값이 `WD_CODE_OK` 이고 읽지 않은 버퍼 둘이 같으면 정상으로 읽은 데이터를 읽지 않은 버퍼로 덮어써
  `Environment Resources Digest Error` → 매 부팅 기본값 (Environment, Firmware data 등 `Object_Size = 1` 로 읽는 모든 곳, 2.x 부터 있던 잠재 버그).
  이제 읽은 객체만 비교·복사하고 `Mask` 도 읽은 객체만 표시한다 (없는 객체 때문에 매 부팅 다시 쓰지 않음). `Object_Size` 가 3 보다 크면 3 까지만

## [3.2.0] - 2026-12-02

L4 (STM32L496) 프로젝트 전환 중 요청 (R5 ~ R7) 반영. **3.1.0 과 호환된다** : 설정을 바꾸지 않은 프로젝트 (H7 등) 는 할 일이 없다.

### Added
- W6100 버스 설정 `RTE_COMPONENT_INTERFACE_ETHERNET_BUS` (`wd_board.h`, R5)
  - `WD_ETH_BUS_SPI` (기본) : 지금처럼 HAL SPI (`RTE_COMPONENT_INTERFACE_ETHERNET_DRIVER_HANDLE`). 코드는 3.1.0 과 같다
  - `WD_ETH_BUS_USER` : 라이브러리의 SPI 코드를 빼고 프로젝트가 3 함수를 만든다 (SPI 가 아닌 버스, 예 : USART 동기 마스터)
    `void wd_eth_w6100_bus_init(void)` (W6100 등록 때 한 번), `uint8_t wd_eth_w6100_spi_read_byte(void)`, `void wd_eth_w6100_spi_write_byte(uint8_t)`.
    MSB 먼저, CPOL 0 / CPHA 0. 함수가 없으면 링크 에러. 예 : `_Doc/PORTING.md` 3장
- 타이머 인스턴스 (`wd_drv_timer->Attach` / `Attach_Just`) : Template `_hal_callbacks.c` 에 `HAL_TIM_OC_DelayElapsedCallback` →
  `wd_time_timer_driver_handler()` (R7). 지금까지는 부르는 곳이 없어 Attach 한 타이머가 만료되지 않았다

### Changed
- 코어 RTOS 헤더 : `cmsis_os.h` (CubeMX 파일 이름) 대신 `cmsis_os2.h` (R6). 라이브러리는 CMSIS-RTOS2 API 만 쓴다.
  ARM CMSIS-FreeRTOS 팩 프로젝트도 그대로 빌드된다. 같은 이유로 `freertos.h` (대소문자 구분 없는 파일 시스템에서만 `FreeRTOS.h`) 줄 삭제.
  기준 보드·예시 보드·설정 템플릿 `wd_board.h` 도 `cmsis_os2.h`
- `wd_drv_timer->Attach` : 타이머가 CC1 + 32 bit 카운터 (TIM2 / TIM5) 가 아니면 오류 로그와 `WD_CODE_ERROR_UNSUPPORTED`.
  예시 보드 기본 TIM7 (기본 타이머, CC1 없음, 16 bit) 은 카운터로만 쓰이고 인스턴스는 만료될 수 없었다 (지금까지 쓰는 곳 없음)

### Config
- `RTE_FPU_TYPE` 주석 정정 : 실제 뜻은 `2` = `fpu_t` float (f32), 그 밖 = double (f64) (`wd_def.h`, 2.x 부터 같음).
  예전 주석 "2 : Double + Single precision FPU" 와 반대였다. 단정밀도 FPU (L4, Cortex-M4F) 는 `2` 를 둔다

## [3.1.0] - 2026-12-02

ADC 칩 드라이버 이름을 실제 부품 이름 **AD4134** 로 정리. **3.0.0 과 이름이 호환되지 않는다** (동작은 같음) : 프로젝트는 M9 대로 이름을 바꾼다.

**WD Library 에서 AD713x = AD4134 다.** AD4134 는 AD7134 의 새 이름이다 (기능 100 % 같음, AD7134 는 예전 생산 제품에만 있음).
AD7134 를 쓰는 제품·워크스페이스도 이 드라이버(`_wd_ad4134`)를 그대로 쓴다. 칩 코드는 ADI no-OS `ad713x` 드라이버에서 왔고
(내부 `ad713x_xxx` 이름은 출처 표시로 유지), 그 드라이버의 AD7132 / AD7136 부분은 삭제했다.

### Migration (프로젝트가 할 일)
- **M9. AD713x → AD4134 이름 변경** (별칭 없음). 동작·레지스터 설정은 3.0.0 과 같다
  | 3.0.0 | 3.1.0 |
  |---|---|
  | `_wd_ad713x.h` (`#include`) | `_wd_ad4134.h` |
  | `wd_ad713x_xxx()` (함수, 타입 `wd_ad713x_xxx_t`, HAL 콜백에서 부르는 `wd_ad713x_spi_xxx_handler`) | `wd_ad4134_xxx` |
  | `WD_AD713X_xxx` (매크로, 열거값) | `WD_AD4134_xxx` |
  | `RTE_COMPONENT_ADC_AD713X` 와 `_CHANNELS`, `_SPI_BAUDRATE`, `_CHn_HANDLE`, `_CHn_SCK_PORT`, `_CHn_SCK_PIN` | `RTE_COMPONENT_ADC_AD4134...` |
  | `RTE_COMPONENT_ADC_AD713X_DEV_ID` (`ID_AD7134` / `ID_AD4134` ...) | **삭제** : 그 줄을 지운다 (칩 선택 없음, AD4134 = AD7134) |

  한 번에 바꾸기 (프로젝트 `Core/` 와 설정 파일, `WD_Library/` 는 subtree 로 받는다) :
  `sed -i -e 's/RTE_COMPONENT_ADC_AD713X/RTE_COMPONENT_ADC_AD4134/g' -e 's/WD_AD713X/WD_AD4134/g' -e 's/wd_ad713x/wd_ad4134/g' <파일>`
  뒤 `RTE_COMPONENT_ADC_AD4134_DEV_ID` 줄 삭제. 남은 것 확인 : `git grep -n -i "ad713x" -- Core` (이전 예제를 복사했다면 예제 코드도 포함)
- 2.x 에서 바로 오는 프로젝트 : M1 ~ M8 다음 M9 (또는 처음부터 3.1.0 이름으로). 2.x 의 파일 이름도 `_wd_ad4134.c` 였지만 API 는
  3.0.0 에서 바뀌었다 (M3) : 이름이 같다고 2.x 코드가 그대로 맞지는 않는다
- AD7134 로 만든 워크스페이스 : 칩 이름과 관계없이 M9 이름을 쓴다 (설정의 `ID_AD7134` 줄도 삭제)

### Changed
- `_wd_ad713x.c/.h` → `_wd_ad4134.c/.h`, API / 매크로 / 설정 이름 (M9). 부팅 로그·오류 로그의 칩 이름 `AD713x` → `AD4134`
- 레지스터 영역 (`_wd_reg`, 3.0.0 M6 정정) : 기준 보드 `Boards/STM32H743XI_Ref/wd_board.h` 에서 `RTE_SYSTEM_REGISTER_REGION_SECTION` /
  `_ALIAS_SECTION` 정의 삭제 (일반 RAM). 2.x 이름 `".bss.ARM.__at_0x2400x000"` 은 Keil 방식이라 GCC 에서는 링커 스크립트의 `*(.bss*)` 가
  먼저 가져가 2.x 도 일반 `.bss` 에 있었다 (동작 차이 없음). 고정 주소가 필요하면 `.bss*` 에 걸리지 않는 섹션 이름 + 링커 스크립트의
  전용 RAM 영역 : 예는 `_wd_reg.c` 머리 주석 (코드 변경 없음)

### Removed
- `RTE_COMPONENT_ADC_AD713X_DEV_ID` 와 칩 ID 열거형 (`ID_AD7132 / ID_AD7134 / ID_AD7136 / ID_AD4134`), no-OS 출력 프레임 표의 AD7132 / AD7136 행.
  남은 표는 3.0.0 기준 보드 설정(`ID_AD7134`)과 같은 행이라 레지스터에 쓰는 값은 같다

### Fixed
- 3.0.0 에서 `RTE_COMPONENT_ADC_AD713X_DEV_ID ID_AD4134` 를 고르면 출력 프레임 표(3 행) 범위 밖을 읽던 문제 : 칩 선택을 없애 해당 없음
  (3.0.0 기준 보드는 `ID_AD7134` 라 영향 없었음)

## [3.0.0] - 2026-12-02

라이브러리 원칙(`WD_Library/README.md`)에 맞춘 정리 버전. **2.x 와 호환되지 않는다** : 프로젝트는 `[Migration]` M1 ~ M8 대로 옮긴다.

### Migration (프로젝트가 할 일)
- **M1. HAL 전역 콜백은 프로젝트가 소유** : 라이브러리는 `HAL_xxx_Callback` 을 정의하지 않는다.
  `Template/Core/_System/_hal_callbacks.c` 를 프로젝트 `Core/_System` 으로 복사(쓰는 것만 남김)하고, 프로젝트에 같은 콜백이 이미 있으면 그 안에 아래 호출을 넣는다
  | HAL 콜백 | 부를 함수 |
  |---|---|
  | `HAL_UART_RxCpltCallback` / `HAL_UART_ErrorCallback` | `wd_uart_rx_cplt_handler(huart)` / `wd_uart_error_handler(huart)` |
  | `HAL_CAN_RxFifo0MsgPendingCallback` (bxCAN) | `wd_can_rx_fifo0_handler(hcan)` |
  | `HAL_QSPI_StatusMatchCallback` / `HAL_QSPI_ErrorCallback` (NOR) | `wd_nor_qspi_status_match_handler(hqspi)` / `wd_nor_qspi_error_handler(hqspi)` |
- **M2. UART : `_wd_print_hal` / `_wd_print_serial` → `_wd_uart`**
  - `wd_config.h` : `RTE_PLATFORM_PRINT_HAL`, `RTE_PLATFORM_PRINT_SERIAL`, `RTE_PLATFORM_PRINT_HAL_UARTn`, `dprint` / `mprint` 정의 삭제 → `#define RTE_PLATFORM_UART 1`
  - `wd_board.h` : `RTE_PLATFORM_PRINT_BAUDRATE`, `RTE_PLATFORM_PRINT_SERIAL_DRIVER_xxx` 삭제 →
    `#define RTE_PLATFORM_CONSOLE_UART_HANDLE (&huart1)`, `#define RTE_PLATFORM_CONSOLE_UART_IRQ USART1_IRQn` (콘솔 UART, LPUART 가능)
  - `wd_board.h` : Protocol_Factory 를 쓰면 `RTE_SERVICE_PROTOCOL_FACTORY_UART_HANDLE` (기본값 `&huart8` 없어짐), `_UART_DMA_IRQ` 를 반드시 정의.
    `RTE_SERVICE_PROTOCOL_FACTORY_UART_CHANNEL` 삭제
  - `_main.c` : `wd_print_hal_init_app_uart()` → `wd_uart_console_open()`. 콘솔 속도 출력은 `(RTE_PLATFORM_CONSOLE_UART_HANDLE)->Init.BaudRate`
  - 앱 코드가 `wd_print_hal_uartN_xxx` / `wd_print_hal_commN_buffer` 를 쓰면 : 채널을 직접 연다
    `static wd_uart_t my_uart; static uint8_t my_buf[1024]; wd_uart_open(&my_uart, &huart5, my_buf, sizeof(my_buf));`
    → `wd_uart_getc / read / rx_size / rx_clear / putc / write / puts / write_dma`. 콘솔 채널은 `wd_uart_console`
  - 2.x 에서 기본으로 켜져 있던 UART5 / UART8 수신 채널은 없어졌다 (쓰는 프로젝트는 위처럼 채널을 연다)
- **M3. ADC : AD4134 컴포넌트 → AD713x 칩 드라이버 + 데이터 수집. 측정 방식은 프로젝트로**
  - `wd_config.h` : `RTE_COMPONENT_ADC_AD4134` → `RTE_COMPONENT_ADC_AD713X`, `RTE_COMPONENT_ADC_STM32H743XI` → `RTE_COMPONENT_ADC_INTERNAL`,
    `RTE_COMPONENT_ADC_ADS127` 삭제
  - `wd_board.h` : `RTE_COMPONENT_ADC_AD4134_xxx_DRIVER_HANDLE / _REGISTER` 삭제 →
    `RTE_COMPONENT_ADC_AD713X_DEV_ID` (기본 `ID_AD7134`), `_CHANNELS` (기본 3), 채널마다 `_CHn_HANDLE`, `_CHn_SCK_PORT`, `_CHn_SCK_PIN`
    (동기 시작용 SCK 핀 : 2.x 에 PG11 / PD3 / PC10 으로 고정돼 있던 것. 기준 보드 값은 `Boards/STM32H743XI_Ref/wd_board.h`)
  - **측정 코드** (`wd_drv_adc_ac`, `WD_ADC_SET_SAMPLING_RATE`, `WD_ADC_CONVERSION_CALC / PRINT`, `wd_ad4134_res_adc_ac`, V / I / DC 채널, 측정 버퍼)는
    라이브러리에서 빠졌다. 측정 코드는 프로젝트 `Core/_Application` 에 두고 `wd_ad713x_capture_xxx` 로 데이터를 받는다
  - 초기화 : `_main.c` 의 `wd_drv_adc_ac.Initialize / PowerControl` → 라이브러리는 `wd_ad713x_initialize()`, 측정 코드 초기화는 앱(`App_Initialize`)에서
  - HAL SPI 콜백 : `HAL_SPI_RxHalfCpltCallback / RxCpltCallback / ErrorCallback` → `wd_ad713x_spi_rx_half_handler / _rx_cplt_handler / _error_handler` (M1)
  - ADS127L 을 쓰던 프로젝트 : 드라이버가 없어졌다 (v2.3.0 태그에 남아 있음)
- **M4. DDS : AD9837 칩 드라이버만. 운용(MCLK 공급, 파형)은 프로젝트로**
  - `wd_config.h` : `RTE_COMPONENT_DDS_AD9837_MAIN`, `_SUB`, `RTE_COMPONENT_DDS_STM32H743XI` 삭제 → `RTE_COMPONENT_DDS_AD9837 1`
  - **운용 코드** (`wd_drv_dds_ad9837`, `Set_Config`, `wd_ad9837_all_set_mclk`, `AD9837_xxx` 열거형, "sub DDS 가 main 의 MCLK 를 만든다",
    MCLK = 출력 주파수 x 128) 는 라이브러리에서 빠졌다. 운용 코드는 프로젝트에서 `WD_AD9837_DEFINE` 인스턴스로 칩을 다룬다
  - 초기화 : `_main.c` 의 `wd_drv_dds_ad9837.Initialize / PowerControl` → 앱(`App_Initialize`)에서. Template 은 DDS 를 초기화하지 않는다
  - 구형 보드(AD713x 없는 보드)의 DDS 분기(`_wd_ad9837.c` main / `_wd_ad9837_sub.c` 개별 드라이버, 타이머 PWM MCLK) 를 쓰던 프로젝트 : 없어졌다 (v2.3.0)
- **M5. NOR : 칩을 설정으로 고른다**
  - `wd_config.h` : `RTE_COMPONENT_BLOCK_DEVICE_NOR_FLASH_MX66L2G45G 1` → `RTE_COMPONENT_NVM_NOR_FLASH_CHIP WD_NOR_CHIP_MX66L2G45G`
    (`WD_NOR_CHIP_XT25F16B` 도 있음). 정의하지 않으면 `#error`
  - NOR 크기(`RTE_BLOCK_DEVICE_NOR_FLASH_SIZE`, `RTE_NVM_NOR_FLASH_SIZE`)는 칩 표에서 온다. `wd_memory_map.h` 의 NVM 배치는 칩 크기에 맞춘다
- **M6. 보드 값은 보드 설정으로**
  - NTC (`RTE_COMPONENT_THERMOMETER_NTC`) : `wd_board.h` 에 회로 값 5개를 정의한다 (없으면 `#error`). 기준 보드 값 :
    `RTE_COMPONENT_THERMOMETER_NTC_R25_OHM 10000.0f`, `_BETA 3435.0f`, `_SERIES_OHM 330.0f`, `_EXCITATION_V 3.0f`, `_ADC_VREF_V 3.3f`.
    ADC 분해능은 ADC 핸들 설정(`Init.Resolution`)에서 읽는다 (2.x : 16 bit 고정 → 12 bit ADC 에서 온도가 틀렸음)
  - RTC : RTC 를 다시 초기화할 때(백업 레지스터 무효) 클럭 소스 = `RTE_PLATFORM_TIME_RTC_CLOCK` (`WD_RTC_CLOCK_CUBEMX` 기본 / `_LSE` / `_LSE_BYPASS` / `_LSI`).
    2.x 는 LSE 고정 → 같은 동작이 필요하면 `#define RTE_PLATFORM_TIME_RTC_CLOCK WD_RTC_CLOCK_LSE`
  - 레지스터 영역 (`wd_reg_region`, `wd_reg_alias`) : 기본은 일반 RAM 배치. 2.x 처럼 링커 스크립트의 고정 주소 섹션에 두려면
    `RTE_SYSTEM_REGISTER_REGION_SECTION ".bss.ARM.__at_0x24001000"`, `RTE_SYSTEM_REGISTER_ALIAS_SECTION ".bss.ARM.__at_0x24002000"`.
    `WD_REGISTER_REGION_ADDRESS / _ALIAS_ADDRESS` 매크로 삭제
  - 2.2.x CAN 이름 `wd_fdcan_*` 와 `_wd_fdcan.h` 삭제 → `wd_can_*`, `_wd_can.h`
- **M7. 계열 중립 템플릿 / Template**
  - `_WD_Config_Template/` 은 계열 중립 최소 설정이 되었다 (하드웨어 모듈 꺼짐, 보드 값은 자리표시, H7 / L4 모두 빌드 확인).
    보드 값이 채워진 예는 `Boards/STM32H743XI_Ref` (H7), `Boards/STM32L496ZG_Generic` (L4). 기존 프로젝트의 설정 파일은 영향 없음
  - Template `_main.c` (복사해 쓰는 파일 : 새로 가져갈 때만 해당) : 보드에 묶인 것을 `wd_board.h` 매크로로
    - `WD_BOARD_MX_INIT()` : CubeMX `MX_xxx_Init()` 호출 목록 (필수)
    - `WD_BOARD_VECTOR_TABLE` : 부트로더 뒤 앱의 벡터 테이블 주소 (2.x : `0x08040800` 고정)
    - MPU 는 D-Cache 가 있는 코어에서만, SDRAM 영역은 `RTE_COMPONENT_SDRAM` 일 때만
    - H7 전용 NVIC 우선순위 목록(약 160 줄)과 제품 핀(LDO_5VA, MUX_CAP_SEL, LED) 초기화 삭제 : 우선순위는 CubeMX NVIC 설정, 제품 핀은 앱
  - 검증 도구(`wd_build_check.sh` 등)의 기본 설정 = 계열의 보드 설정 (`-c` 없을 때, `_Tools/wd_family.sh` `WD_BOARD`)
  - L4 예시 보드 : NOR = XT25F16B 2 MB 에 맞춘 `MAP_NVM_FLASH` (크기 검사 `_Static_assert`)
- **M8. 제품 IO 는 프로젝트로 : VIO 삭제, MCP23017 은 칩 핀만**
  - `_Component_Virtual_IO` (`wd_drv_vio`, `WD_VIO_xxx`, `wd_vio_output_hook`) 삭제 : 기준 보드의 제품 IO(SHDN, MUX, LED, FAN, MUX_CAP_SEL, VAC_AMP).
    `wd_config.h` 의 `RTE_COMPONENT_VIO` 삭제. 제품 IO 는 프로젝트에서 `wd_gpio_config / write / read` + `wd_board.h` 핀으로
  - Template hook (weak) : `App_Board_Initialize()` (`_main.c` 부품 초기화 중, 2.x VIO 초기화 자리), `App_Status_Led(rgb)` (`_Thread.c` 상태 LED, 2.x VIO RGB LED).
    Template 은 VIO 를 부르지 않는다. MCP23017 칩 초기화는 `App_Board_Initialize()` 바로 앞으로
  - MCP23017 : `Control(pin, 0 / 1)` 의 pin 은 칩 핀 `WD_MCP23017_PIN_A0 ~ A7`, `_B0 ~ B7` (2.x 의 기준 보드 배선 이름
    `WD_EXPANDER_MCP23017_PIN_LED1 ~ 8 / SW_LOGIC / V_CTL / FET_DDS_CS / ADC_OSR2 / MUX_A / MUX_B`, `_CTRL_DC_PWR`, `WD_EXPANDER_LEDn` 삭제).
    2.x 이름 → 칩 핀 대응 : LEDn = A(8-n), SW_LOGIC = B0, V_CTL = B1, FET_DDS_CS = B2, ADC_OSR2 = B3, MUX_A = B4, MUX_B = B5, CTRL_DC_PWR = B6
  - MCP23017 전원 투입 값을 보드 설정으로 : `RTE_COMPONENT_IO_EXPANDER_MCP23017_IODIRA / _IODIRB` (기본 0xFF 입력), `_GPIOA / _GPIOB` (기본 0x00),
    주소 `_ADDRESS` (기본 0x20). 2.x 와 같게 하려면 IODIR 0x00 / 0x00, GPIOA 0xFF, GPIOB 0x11. 출력 래치를 먼저 쓰고 방향을 바꾼다.
    `wd_mcp23017_pin_control()` → `wd_mcp23017_write_pin(pin, on)`, `wd_mcp23017_read_pin(pin)` 추가

### Added
- `_WD_Platform/_wd_uart` : HAL UART 핸들 기반 채널 (USART / UART / LPUART, 개수 `WD_CONF_UART_MAX` 기본 4).
  인터럽트 수신 링 버퍼, 꽉 차면 가장 오래된 바이트 버림(`Overflow` 계수), 오류 시 플래그 정리 후 수신 재개(`Errors` 계수),
  TXE 폴링 송신(HAL 잠금 없음), DMA 송신, 일시 정지 / 재개(`wd_uart_rx_pause / _resume`)
- 콘솔 : `wd_uart_console_open()` (`RTE_PLATFORM_CONSOLE_UART_HANDLE`, 수신 링 `WD_CONF_CONSOLE_RX_SIZE` 기본 1024)
- 라이브러리 처리 함수 : `wd_uart_rx_cplt_handler`, `wd_uart_error_handler`, `wd_can_rx_fifo0_handler`,
  `wd_nor_qspi_status_match_handler`, `wd_nor_qspi_error_handler`
- Template `_hal_callbacks.c` : HAL 콜백 → 라이브러리 처리 함수 연결 예
- `_Component_ADC/_wd_ad713x` : AD713x (AD7134 / AD4134 ...) 칩 드라이버 (no-OS ad713x) + 데이터 수집
  - 칩 : `wd_ad713x_initialize / _reinitialize / _set_odr / _get_odr / _set_filter / _set_phase_delay / _reg_read / _reg_write / _print_id`.
    부품은 `RTE_COMPONENT_ADC_AD713X_DEV_ID`
  - 수집 : DOUT 채널(1~4)마다 SPI 슬레이브 + 순환 DMA, 버퍼는 앱이 넘김, 반쪽 / 전체 이벤트 콜백, 동기 시작(SCK 차단 + decimation 재시작),
    `wd_ad713x_capture_start / _abort / _stop / _stop_channel / _dma_remaining`, `wd_ad713x_sample()` (24 bit → int32)
  - 다른 계열에서 사용 가능 (L4 빌드 확인. 2.x 는 H7 전용)
- `_Component_DDS/_wd_ad9837` : AD9837 칩 드라이버, 인스턴스 방식 (`WD_AD9837_DEFINE(var, name, cs)` : 칩마다 CS 핀, soft SPI 공용).
  `wd_ad9837_initialize / _reset / _output / _set_wave / _set_mclk / _freq_word / _word_hz / _write_freq / _write_phase / _select`.
  MCLK 는 보드 사실이라 값으로 받는다 (주파수 워드 계산용)
- NOR 칩 표 (`_wd_nor.h`) : JEDEC id, 크기, QSPI FlashSize, 주소 3 / 4 바이트, 읽기·쓰기·지우기 명령, 상태 레지스터 2 읽기 명령,
  QE / 보호 비트 설정 값. MX66L2G45G (기준 보드, 2.x 와 같은 명령·설정), **XT25F16B** (2 MB, 3 바이트 주소, QE = SR2 bit 1, 1-1-4 쓰기).
  전원 투입 때 읽은 JEDEC id 가 칩 표와 다르면 오류. 칩 추가 = 표에 한 묶음
- `_WD_Service/_Net_Serial` : 시리얼 네트워크 포트. UART(`RTE_SERVICE_NET_SERIAL_UART_HANDLE`, LPUART 가능)로 Factory 프로토콜과
  사용자 프로토콜(`wd_net_register_user_protocol`)을 받는다 (Ethernet / CAN 과 같은 구조, 응답은 포트 메시지 큐 → UART).
  프레임 = 바이트 간격 `RTE_SERVICE_NET_RX_INTER_OCTET_TIMEOUT` ms. 수신 프로토콜 `RTE_SERVICE_NET_SERIAL_PROTOCOL` (기본 Factory + 사용자).
  `wd_net_serial_open() / _process() / _close() / _report()`, Template `Thread_CAN` 에서 호출.
  콘솔과 같은 UART 도 된다 (예 : LPUART1) : Net_Serial 이 콘솔 채널의 수신을 모두 받고 콘솔은 출력만 (`wd_uart_console_input(false)`, `wd_net_serial_close()` 에서 복귀).
  CLI 입력은 그동안 받지 않는다 (Telnet 콘솔 입력은 그대로). 콘솔 출력과 응답이 같은 선을 쓰므로 PC 도구 사용 중에는 콘솔 출력을 줄인다

### Changed
- Protocol_Factory : Y-modem 다운로드 동안 같은 UART 의 `wd_uart` 채널(콘솔 등)을 멈췄다가 끝나면 재개 (콘솔과 같은 UART 사용 가능)
- 수신 링 읽기를 인터럽트 마스크 안에서 (2.x : 수신 인터럽트와 길이 갱신이 겹칠 수 있었음)

### Removed
- `_wd_ad4134.c/.h`, `_wd_adc.h` (측정 방식 포함 컴포넌트 → `_wd_ad713x` + 프로젝트 측정 코드), `_wd_ads127l.c/.h` (구형 보드, 빌드 검증 불가),
  기준 보드 `wd_board.h` 의 구형 보드(ADS127) 핀 분기
- `wd_config_check.h` 규칙 : "AD4134 / ADS127 = H7 전용", "AD4134 는 DDS 필요" (기준 보드 배선이지 라이브러리 의존이 아님)
- `_wd_dds.h`, `_wd_ad9837_all.c/.h`, `_wd_ad9837_sub.c/.h`, 2.x `_wd_ad9837.c/.h` (구형 보드 main), `RTE_COMPONENT_DDS_STM32H743XI`
  (드라이버가 없던 옵션), DDS 클럭 타이머 핸들 매크로
- `_wd_print_hal.c/.h` (UART 1~8 고정 채널, 같은 코드 8벌), `_wd_print_serial.c/.h` (`stdout_puts`, `stdout_put_hex`, `wd_itoa`, `wd_print_serial_write_serial`)
- 라이브러리의 HAL 전역 콜백 정의 : `HAL_UART_RxCpltCallback`, `HAL_UART_ErrorCallback`, `HAL_CAN_RxFifo0MsgPendingCallback`,
  `HAL_QSPI_StatusMatchCallback`, `HAL_QSPI_ErrorCallback`
- `_Component_Virtual_IO` (VIO), MCP23017 의 기준 보드 핀 이름과 고정 초기값, L4 예시 보드·설정 템플릿의 제품 핀(LED / CTRL / MUX_CAP_SEL), 설정 조합 `no_vio`

### Fixed
- 2.x `_wd_print_hal` : UART6 채널이 없는 인스턴스 이름 `UART6` 을 써서 켜면 빌드 실패, UART7 / UART8 선언이 UART5 스위치에 묶임,
  콘솔 송신이 핸들과 무관하게 `USART1` 레지스터 고정

### Docs
- `WD_Library/README.md` 추가 : 라이브러리 원칙 3가지, 라이브러리 / 프로젝트 경계 표, 원칙과 아직 다른 곳(정리 예정) 목록.
  `WD_Library/` 안에 있어 subtree 로 받은 프로젝트에서도 보인다. **측정 방식(샘플링 정책, 신호 해석, 채널 의미)은 각 프로젝트 `Core/_Application`**

## [2.3.0] - 2026-12-01

CAN 컴포넌트 bxCAN 지원 (L4 등). 기존 H7 프로젝트는 수정 없이 빌드된다 (FDCAN 이름 `wd_fdcan_*` 그대로 사용 가능).
괄호의 번호는 개선 요청 번호.

### Added
- CAN 컴포넌트 bxCAN 지원 (L4, F4 등) : `_Component_CAN/_wd_can_bxcan.c`
  - 조합 패킷 규격은 FDCAN 과 같다 (ID 18018000h + n, 29-bit, STX 패킷 최대 1024 B). 프레임당 데이터만 8 B (FDCAN 64 B)
  - 수신 : Rx FIFO0 인터럽트가 FIFO 를 소프트웨어 큐(`WD_CONF_CAN_RX_QUEUE_SIZE`, 기본 256 프레임)로 옮김 (FIFO 3단 넘침 방지)
  - 송신 : Tx 메일박스(3개)가 빌 때까지 최대 `WD_CONF_CAN_TX_WAIT_TIMEOUT_MS`(기본 100 ms) 대기
  - 필터 : 조합 ID 대역을 확장 ID + 마스크로
  - CubeMX : CAN 비트 타이밍, CAN1 RX0 인터럽트. `HAL_CAN_RxFifo0MsgPendingCallback()` 은 라이브러리가 정의
- 계열 독립 이름 `wd_can_*` (`wd_can_data`, `wd_can_module`, `wd_can_send_composite()`, `wd_can_info_t` ...), 헤더 `_wd_can.h`
- `wd_mcu.h` : `WD_MCU_HAS_BXCAN`
- `Boards/STM32L496ZG_Generic` : CAN (bxCAN, `hcan1`) + Net_CAN 사용

### Changed
- CAN 컴포넌트 구조 : `_wd_can.c` (공통 : 조합 패킷 송수신, Net_CAN 네트워크 드라이버) + `_wd_can_fdcan.c`
  (기존 FDCAN 코드 그대로 이동) / `_wd_can_bxcan.c`. MCU 에 따라 자동 선택
- 2.2.x 이름 `wd_fdcan_*` 와 헤더 `_wd_fdcan.h` 는 그대로 쓸 수 있다 (`_wd_can.h` 의 별칭, 앞으로 제거 예정)
- `wd_config_check.h` : CAN 은 FDCAN 또는 bxCAN
- `_Tools/wd_module_check.sh` : 모듈 이름 `fdcan` → `can`

### Docs
- README : 빌드 환경을 계열별 표로 (H7 / L4 CPU 옵션·define·검증 상태), 내부 Flash 설명
- `_Doc/COMPLIANCE.md` : 도구 체인에 L4, 알려진 결함에 L4 보드 시험 전·`RTE_COMPONENT_DDS_STM32H743XI` 드라이버 없음

### Template (`Template/Core/_System/`)
- `_Thread.c` : `wd_fdcan_data.Process(...)` → `wd_can_data.Process(...)` (옛 이름도 동작, 옮기지 않아도 됨)

## [2.2.0] - 2026-11-30

다른 STM32 계열로 이식할 수 있는 구조 (MCU 계열 계층, 계열별 포트, 보드 설정). 지원 : H7 (기준 보드), L4 (빌드 검증).
기존 H7 프로젝트는 설정 변경 없이 빌드된다. **동작 변경 1건 : GPIO 포트 I/J/K (Fixed 참고)**.
L4 의 CAN(bxCAN)은 포함하지 않는다 (CAN 모듈은 FDCAN 전용).

### Added
- `_WD_Core/wd_mcu.h` : MCU 계열 계층. CMSIS 계열 매크로(`STM32H7`, `STM32L4` ...)로 계열 헤더를 자동 선택
  (CubeMX `main.h` 를 `wd_board.h` 가 include 하므로 설정 불필요). 지원 : H7, L4
  - 기능 플래그 : `WD_MCU_FAMILY_xx`, `WD_MCU_HAS_DCACHE / ICACHE / DWT / FDCAN / QUADSPI`
  - D-Cache 매크로 `WD_DCACHE_CLEAN / INVALIDATE / CLEAN_INVALIDATE` : 캐시가 있는 코어(M7)에서만 동작, 그 밖에는 아무것도 하지 않음
  - `WD_SECTION_DMA` : DMA 버퍼 배치 (H7 `.RAM_D2`, 그 밖 기본 배치, 보드에서 재정의). 하드코딩된 `.RAM_D2` 8곳 대체
- `_WD_Core/_wd_mcu.c` : 인스턴스 기준 주변장치 도우미 `wd_mcu_spi_clock_hz()`, `wd_mcu_spi_reset()`, `wd_mcu_qspi_clock_hz()`
- 내부 Flash 계열 포트 : `_wd_iflash.c` (공통 : 블록 디바이스, 섹터 병합 쓰기, 섹터 CRC, raw 쓰기) +
  `_wd_iflash_h7.c` (기존 H7 코드 그대로) / `_wd_iflash_l4.c` (L4·L4+ : 페이지 지우기, 더블워드 쓰기, 뱅크 스왑 고려).
  지우기·쓰기 단위는 `_wd_iflash.h` 계열 블록, 드라이버 섹터 크기는 `WD_CONF_IFLASH_SECTOR_SIZE` (기본 = 지우기 단위)
- `Boards/STM32L496ZG_Generic` : L4 예시 설정 (빌드 검증, 실제 보드 없음)
- `wd_config_check.h` : MCU 계열·주변장치 규칙 (DWT, AD4134 / ADS127L / SDRAM = H7, CAN = FDCAN, NOR / NAND = QUADSPI,
  Protocol_Factory = USART v2)
- 검증 도구 : `--family h7|l4`, `--device <define>` (계열 표 `_Tools/wd_family.sh`), `wd_config_matrix.sh --no-template`

### Changed
- `wd_core.h` : `stm32h7xx_*.h` 직접 include → `wd_mcu.h`
- D-Cache 직접 호출(`SCB_xxxDCache_by_Addr`) 16곳 → `WD_DCACHE_xxx` (AD4134, ADS127L, 내부 Flash, NOR, Protocol_Factory)
- `_wd_faultlog.c` : `stm32h7xx.h` 직접 include 제거
- Ethernet (W6100) : SPI 리셋·클럭을 핸들의 SPI 인스턴스 기준으로 (`wd_mcu_spi_xxx`, 기존 SPI6 고정 → 보드가 SPI 를 바꿔도 동작).
  `MasterKeepIOState` 는 그 옵션이 있는 SPI 에서만
- Protocol_Factory : UART 를 보드 설정으로 (UART8 고정 제거)
  - `RTE_SERVICE_PROTOCOL_FACTORY_UART_CHANNEL` (print_hal 채널 1/5/8, 기본 8), `_UART_DMA_IRQ` (H7 기본 `DMA2_Stream7_IRQn`)
  - Y-modem 전송 속도 BRR 을 120 MHz 고정값(130 / 60) 대신 현재 BRR 과 `Init.BaudRate` 로 계산, 끝나면 원래 BRR 복원
    (기준 보드 : 2 Mbaud → 130, 복원 60 으로 이전과 같음)
- NOR : QSPI 클럭 계산을 `wd_mcu_qspi_clock_hz()` 로 (H7 식 그대로), IO2(DQ2) 핀을 보드 설정
  `RTE_COMPONENT_NVM_NOR_FLASH_DQ2_GPIO_PORT / _PIN / _AF` 로 (기본값 = CubeMX 라벨 `QSPI_FLASH_DQ2`, AF9 : 이전과 같음)
- H7 빌드 결과는 같다 : 바이너리 비교에서 다른 곳은 `_main.c` 줄 번호가 바뀐 로그 1곳(`__LINE__`)뿐

### Fixed
- **GPIO 포트 I / J / K 를 쓰지 못하던 문제** (`_wd_gpio.c`, 1.0.0 이전부터). 포트 표가 A~H 만 있어서 I/J/K 핀의
  `wd_gpio_config / write` 가 아무것도 하지 않았다. **동작 변경** : 기준 보드(H7)에서 VIO 의 SHDN(PI8), VAC_AMP(PI11),
  FAN(PK7), MUX_CAP_SEL1~4(PK3~6), Template 의 LDO_5VA(PJ11) 가 이제 실제로 구동된다 → 보드 시험 필요
- `wd.h` : MCP23017 헤더를 `RTE_COMPONENT_DDS` 일 때만 include 하던 문제 (DDS 를 끄면 MCP23017 빌드 실패)
- DS18B20 : GPIO 클럭 기본값이 H7 버스 매크로(`LL_AHB4_GRP1`) → `__HAL_RCC_GPIOA_CLK_ENABLE()` (모든 계열)
- NAND : QSPI 클럭 계산을 `wd_mcu_qspi_clock_hz()` 로 (NOR 와 같음, H7 식 그대로)

### Template (`Template/Core/_System/`, subtree 로 들어오지 않음)
- `_main.c` : `SCB_EnableICache()` / `SCB_EnableDCache()` 를 `WD_MCU_HAS_ICACHE` / `WD_MCU_HAS_DCACHE` 일 때만 (H7 동작 같음)

## [2.1.0] - 2026-11-30

기능 추가 (기존 프로젝트는 수정 없이 빌드된다). 괄호의 번호는 개선 요청 번호.

### Added
- `wd_vio_output_hook(io, arg)` (weak, `_wd_vio.h`) : `wd_drv_vio.Set()` 로 출력(SHDN, MUX, LED, FAN ...)이 바뀐 뒤 호출 (#9).
  기본 구현은 아무것도 하지 않는다. `Set()` 을 부른 문맥(스레드, LED 타이머)에서 실행되므로 짧게 처리
- `RTE_PLATFORM_TIME_RTC` (기본 1) : 0 이면 RTC 를 쓰지 않는다 (#10). CubeMX 에서 RTC 를 뺀 프로젝트(부트로더 등)용
  - `hrtc` / `HAL_RTC_*` / `stm32h7xx_ll_rtc.h` / `rtc.h` 가 필요 없다
  - 시각은 OS tick 으로 세는 소프트웨어 초 카운터. 리셋 후 0 에서 시작 (백업 전원 없는 RTC 와 같음),
    `wd_time_config()` 가 `wd_time_rtc_init_hook()` 을 불러 애플리케이션이 `wd_time_write()` 로 시각을 넣는다
  - 1초 tick(`wd_time_rtc_second_hook()` → `wd_reg_timer->Sec / Min / Hour ...`)은 그대로 동작
- `_Tools/wd_config_matrix.sh` 변형 `no_rtc`

### Fixed
- Ethernet : 부팅 시 `Net Info Error !!!` 출력 (KEEP_CONFIG 의 "이미 설정됨?" 검사가 설정 전 비교를 오류로 찍음).
  검사는 조용히 비교하고, 설정되지 않았으면 `W6100 not configured yet : initialize` 를 정보로 출력. 동작은 같음

### Config
- `wd_config.h` : `#define RTE_PLATFORM_TIME_RTC 1` 추가 (템플릿·`Boards/STM32H743XI_Ref`). 없으면 1 로 동작
- `wd_board.h` : `#include "rtc.h"` 를 `RTE_PLATFORM_TIME_RTC` 일 때만 (템플릿·`Boards/STM32H743XI_Ref`).
  프로젝트의 `wd_board.h` 는 RTC 를 끌 때만 같은 조건을 넣으면 된다

### Template (`Template/Core/_System/`, subtree 로 들어오지 않음 - 각 프로젝트가 직접 옮김)
- `_Thread.c` FOTA ACTIVATE 지연 (2.0.1 #2) 수정 : 시간 비교를 `wd_time_get_us()` 에서 `wd_time_get_ms()` 로.
  us 값은 약 8.9초(480 MHz)마다 0 으로 돌아가서, 그 사이에 걸리면 지연이 짧아질 수 있었다 (약 5% 확률, 2.0.1 이전 동작과 같음)
  - 옮기는 방법 : `s_fw_activate_stamp_us` → `static clock_t s_fw_activate_stamp_ms`, 기록은 `wd_time_get_ms()`,
    비교는 `(clock_t)(wd_time_get_ms() - s_fw_activate_stamp_ms) >= (clock_t)WD_CONF_FW_ACTIVATE_DELAY_MS`
- `_main.c` : `MX_RTC_Init()` 을 `#if (RTE_PLATFORM_TIME_RTC)` 안으로 (RTC 를 끌 때만 필요)

## [2.0.1] - 2026-11-30

버그 수정과 꺼진 모듈의 빌드 정리. 공개 API 는 그대로다. 괄호의 번호는 개선 요청 번호.

### Fixed
- 내부 Flash (`_wd_iflash.c`) : 1비트 ECC 정정 워드를 읽은 뒤 섹터 지우기 / 쓰기가 거부되던 문제 (#1).
  읽기에서 켜진 `SNECCERR` 를 지우기·쓰기 직전에 지운다. 2비트 오류(`DBECCERR`)는 실패로 둔다.
  세 경로 모두 적용 : 섹터 병합 쓰기(`MAP->ROM` 저장, FOTA·롤백 상태), raw 쓰기(Factory 이미지), 채우기 지우기
- `wd_mmu_write_multi()` : 객체 쓰기가 실패해도 `WD_CODE_OK` 를 반환하던 문제. 첫 번째 실패의 오류 코드를 반환한다 (#3).
  선택된 객체는 모두 시도한다. 라이브러리 안의 호출은 반환값을 쓰지 않으므로 동작 변화 없음
- `wd_print_level` 초기값 없음 → Environment 적용 전 레벨이 붙은 출력(부팅 로고, 초기화 로그)이 모두 버려지던 문제 (#5, #6).
  초기값 `WD_CONF_CONSOLE_LEVEL_DEFAULT` (기본 `WD_CONSOLE_LEVEL_MOTORMOUTH`). 부팅 초기 로그가 이전보다 많이 나온다
- 모듈을 끄면 헤더 단독 컴파일 실패 : `_wd_net_eth.h` (`RTE_SERVICE_NET_ETHERNET`) (#4)
- `RTE_COMPONENT_SDRAM 0` 이어도 IS42S 드라이버가 FMC 타입을 사용 → HAL SDRAM 모듈 없이 빌드 실패 (#11)
- AD4134 `WD_ADC_CH4_ENABLE 0` 이어도 CH4 SPI 핸들(`hspi5`)을 참조 (#12)

### Changed
- `wd_core.h` : CMSIS-DSP include 를 `WD_CONF_CMSIS_DSP` 스위치로 감쌈 (기본 1 = 이전과 같음). LL TIM / SPI 헤더는
  사용하는 ADS127L 모듈만 include (#7)
- `_Tools/wd_config_matrix.sh --headers` : 설정 조합마다 모든 헤더 단독 컴파일 (꺼진 모듈의 헤더 검사)

### Config
- `wd_config.h` 새 선택 항목 (모두 기본값이 이전 동작, 템플릿에 주석으로 추가) :
  - `WD_CONF_CMSIS_DSP 0` : `wd.h` 가 `arm_math.h` 를 include 하지 않음 (CMSIS-DSP 없는 프로젝트, 예 : 부트로더) (#7).
    LL TIM / SPI 를 `wd.h` 를 통해 쓰던 애플리케이션 코드는 `stm32h7xx_ll_tim.h` / `stm32h7xx_ll_spi.h` 를 직접 include
  - `WD_REGISTER_USER_EVENT_NUMBER` (기본 8), `WD_REGISTER_USER_STATUS_NUMBER` (기본 4) : 사용자 이벤트·상태 개수.
    이전부터 재정의 가능했던 항목을 문서화 (#8). 배열이 구조체 맨 끝이라 다른 레지스터 위치는 바뀌지 않는다
  - `WD_CONF_FW_ACTIVATE_DELAY_MS` (기본 500) : Template FOTA 실행 지연 (#2)
- `Boards/STM32H743XI_Ref/wd_config.h` 도 같은 내용으로 갱신

### Template (`Template/Core/_System/`, subtree 로 들어오지 않음 - 각 프로젝트가 직접 옮김)
- `_Thread.c` `API_Main_Process()` : FOTA ACTIVATE 처리 (#2)
  - 이벤트를 받으면 바로 저장하지 않고 `WD_CONF_FW_ACTIVATE_DELAY_MS` 뒤에 저장 · 재부팅 (응답이 먼저 나가도록)
  - 저장(`wd_mmu_write_multi`)이 실패하면 재부팅하지 않고 오류 로그 (`FW_Activate` 되돌림)
  - 옮기는 방법 : 2.0.1 템플릿의 `s_fw_activate_pending` / `s_fw_activate_stamp_us` 와 `API_Main_Process()` 를 그대로 복사
- `_main.c` : 변경 없음. 부팅 로고는 #5 수정으로 출력된다 (#6)

## [2.0.0] - 2026-11-27

최초 공개 릴리스.

### Added
- 필수 코어 `_WD_Core` : 콘솔 출력·입력 등록, 로그, 시간(us/ms, RTC), GPIO, 링 버퍼, 순환 버퍼, RTOS 포트, weak hook
- 시스템 `_WD_System` : 레지스터 모델, Environment(1KB 영구 설정), Scheduler, Task Monitor, Fault Log
- 플랫폼 : UART 콘솔 백엔드, 시리얼 출력, FFT
- 드라이버 : Soft SPI, Soft I2C, GPIO, Block Device
- 컴포넌트 : AD4134 / ADS127L ADC, AD9837 DDS, AD5235 DigiPOT, MCP23017 IO Expander, MX66L2G45G NOR / W25N04 NAND,
  IS42S32800G SDRAM, STM32H7 내부 Flash, DS18B20 / NTC, FDCAN, W6100 Ethernet + Telnet 콘솔, Virtual IO
- 서비스 : MMU(메모리 추상화), Firmware(OTA/롤백), Protocol_Factory(펌웨어 다운로드), Net_Ethernet / Net_CAN
- 설정 템플릿 `wd_config.h` / `wd_board.h` / `wd_memory_map.h`, 보드 설정 `Boards/STM32H743XI_Ref`, 프로젝트 골격 `Template/Core/_System`
- 빌드 검증 도구 `_Tools/` : 전체·헤더 단독·모듈 단독 컴파일, RTE 설정 조합, 외부 심볼 검사
- 문서 : README(구조·의존표), `_Doc/PORTING.md`, `_Doc/LIBRARY_UPDATE.md`, `_Doc/NAMING.md`, `_Doc/COMPLIANCE.md`

### 알려진 제한
- 보드 시험이 끝나지 않은 모듈과 구형 보드 분기는 `_Doc/COMPLIANCE.md` 6장 참고

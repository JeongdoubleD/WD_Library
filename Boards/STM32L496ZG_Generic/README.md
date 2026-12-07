# STM32L496ZG_Generic

STM32L4 계열 예시 설정. **실제 기준 보드는 없다** : 이 설정은 빌드로만 검증했다. L4 계열 코드 (내부 Flash L4 포트, bxCAN 등) 는 같은 MCU 의 제품 보드에서 3.3.0 으로 시험했다 (`_Doc/COMPLIANCE.md` 6장).
L4 계열로 이식할 때 출발점으로 쓰고, 핀과 핸들은 실제 보드에 맞게 바꾼다.

| 항목 | 값 |
|---|---|
| MCU | STM32L496ZG (Cortex-M4F, Flash 1 MB / 2 KB 페이지 / 듀얼 뱅크, SRAM1 256 KB + SRAM2 64 KB) |
| 사용 모듈 | 코어, 시스템, UART 콘솔, Soft SPI / I2C, DigiPOT, NOR (QUADSPI), 내부 Flash (L4 포트), NTC, W6100 Ethernet + Telnet, CAN (bxCAN) + Net_CAN, MMU, Firmware, Protocol_Factory, FFT |
| 끈 모듈 | AD4134 ADC (켜려면 `RTE_COMPONENT_ADC_AD4134_CHn_xxx` 를 정의, 빌드 확인됨), DDS (AD9837 : 이 보드에 없음), SDRAM (L496 FMC 에 SDRAM 컨트롤러 없음) |
| 검증 | `--family l4` 빌드 : `--strict --werror` 경고 0, 헤더 단독, 모듈 단독, 설정 조합 |

## CubeMX 에서 만들어야 하는 핸들

| 핸들 | 사용 |
|---|---|
| `hrtc`, `htim7` | core (RTC, us 타이머). RTC 없이 쓰려면 `RTE_PLATFORM_TIME_RTC 0` |
| `huart1` (+ DMA1 Ch4 / Ch5) | 콘솔 |
| `huart5` (+ RX DMA2 Ch2, circular) | Protocol_Factory (Y-modem) |
| `hspi1` | W6100 |
| `hqspi` | NOR Flash XT25F16B 2 MB (`RTE_COMPONENT_NVM_NOR_FLASH_CHIP`, IO2 = PE14 AF10, `RTE_COMPONENT_NVM_NOR_FLASH_DQ2_xxx`) |
| `hadc1` | NTC 온도 |
| `hcan1` (+ CAN1 RX0 인터럽트) | CAN (bxCAN, 8 B 프레임). 비트 타이밍은 CubeMX (예 500 kbps) |

## 메모리 배치 (`wd_memory_map.h`)

| 영역 | 주소 | 크기 |
|---|---|---|
| Bootloader | 0x08000000 | 64 KB |
| Application | 0x08010000 | 480 KB |
| Factory image | 0x08088000 | 464 KB |
| USER_DATA (`MAP_ROM` = 첫 페이지) | 0x080FC000 | 16 KB |

- 외부 NOR = XT25F16B 2 MB : `MAP_NVM_FLASH` = 512 섹터 (환경·펌웨어 정보 8, 사용자 368, 예비 8, 다운로드 126, 시험 1, 끝 1).
  크기가 NOR 와 다르면 `_Static_assert` 로 빌드 실패
- 부트로더 64 KB 는 예시 값 : 라이브러리로 만든 부트로더 크기에 맞춰 늘린다 (H7 부트로더 실측 약 137 KB)
- 내부 Flash 드라이버 섹터 = 2 KB 페이지 (`WD_CONF_IFLASH_SECTOR_SIZE` 로 페이지 여러 개를 묶을 수 있음). 각 섹터의 마지막 4 B 는 CRC
- 링커 스크립트에 같은 `USER_DATA` 리전과 `.noinit` 섹션(Fault Log)이 있어야 한다
- 모든 SRAM 이 DMA 로 접근되므로 `WD_SECTION_DMA` 는 기본 배치 (H7 의 `.RAM_D2` 불필요)

핀은 포트 A~G 의 자리표시 값이다 (`wd_board.h` "Pinout").

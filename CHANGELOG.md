# CHANGELOG

형식 : [Added] 추가 / [Changed] 변경 / [Fixed] 버그 수정 / [Removed] 제거 / [Config] 프로젝트 설정 파일 영향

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

# Hướng dẫn cho Agent: Lab 5 – UART Flow & Error Control (STM32F103C6)

Tài liệu này dành cho agent lập trình (Claude Code, Codex, v.v.) làm việc trong project **STM32CubeIDE**. Mục tiêu: hoàn thiện firmware cho Lab 5 và kiểm tra logic bằng host test. Phần dựng mạch Proteus do **người dùng** tự làm (agent chỉ cung cấp hướng dẫn, mục 8).

---

## 1. Bối cảnh

- Vi điều khiển: **STM32F103C6**, HSI 8 MHz, HAL, project STM32CubeIDE.
- Bài lab: giao thức UART kiểu **stop-and-wait ARQ** giữa STM32 và Virtual Terminal (Proteus).
- Báo cáo đi kèm (`report_lab5.tex`) **trích đúng** code trong tài liệu này. Nếu đổi tên hàm, tên file, hằng số hoặc hành vi, phải báo lại để sửa báo cáo.

## 2. Đặc tả giao thức (bắt buộc đúng từng ký tự)

| Frame | Hướng | Ý nghĩa |
|---|---|---|
| `!RST#` | Terminal → MCU | Yêu cầu giá trị cảm biến |
| `!ADC=1234#` | MCU → Terminal | Gói dữ liệu, `1234` là giá trị ADC thập phân |
| `!OK#` | Terminal → MCU | ACK, kết thúc phiên |

Quy tắc:
1. Nhận `!RST#` → đọc ADC **một lần**, gửi `!ADC=<value>#`, bắt đầu đếm **3 giây**.
2. Nhận `!OK#` trong 3 giây → kết thúc, về trạng thái chờ.
3. Hết 3 giây mà chưa có `!OK#` → gửi lại **đúng gói cũ** (KHÔNG đọc ADC mới), đếm lại 3 giây, lặp đến khi có `!OK#`.
4. Lệnh lạ, khung hỏng, ký tự rác → bỏ qua, không phản hồi.

Quyết định thiết kế đã chốt (đừng đổi nếu không hỏi người dùng):
- `!RST#` nhận được khi đang chờ `!OK#` → **bỏ qua**.
- `!OK#` nhận được khi đang rảnh → **bỏ qua**.
- Gói gửi đi kết thúc bằng `\r\n` sau ký tự `#` để Terminal xuống dòng (không thuộc frame).
- Số lần gửi lại không giới hạn.

## 3. Ràng buộc kỹ thuật (KHÔNG được vi phạm)

1. **Không dùng `HAL_Delay`** trong super loop. Dùng `HAL_GetTick()` và phép trừ `uint32_t` (an toàn khi tick tràn số).
2. ISR (`HAL_UART_RxCpltCallback`) chỉ **lưu byte và bật lại ngắt nhận**. Không parse, không gửi UART trong ISR.
3. Chỉ sửa `main.c` trong các vùng `/* USER CODE BEGIN ... */` … `/* USER CODE END ... */`. Không sửa file HAL/CMSIS sinh sẵn.
4. Hai FSM nằm ở **hai module riêng**: `command_parser.c/.h` và `uart_communication.c/.h`. Biến dùng chung ở `global.c/.h`.
5. Biến chia sẻ giữa ISR và main loop phải `volatile`.
6. Tên `LED_RED` (chân PA5), `huart2` (USART2), `hadc1` (ADC1) phải khớp với code CubeMX sinh ra. Nếu khác tên, sửa **code của mình** cho khớp, không đổi `.ioc` chỉ để hợp code.

## 4. Cấu hình `.ioc` (STM32CubeMX)

| Thành phần | Cấu hình |
|---|---|
| USART2 | Asynchronous, 9600, 8 bit, Parity None, 1 stop bit, Hardware Flow Control **Disable**. NVIC: bật **USART2 global interrupt**. Pin: PA2 = TX, PA3 = RX |
| ADC1 | IN0 (PA0), Independent mode, Right alignment, bật **Continuous Conversion Mode**, 1 regular conversion |
| PA5 | GPIO_Output, User Label **`LED_RED`** |
| Clock | HSI 8 MHz (mặc định), không dùng PLL |

Sau khi sửa `.ioc` → Generate Code, giữ nguyên các vùng USER CODE.

## 5. Các file cần tạo / sửa

```
Core/Inc/global.h              (mới)
Core/Src/global.c              (mới)
Core/Inc/command_parser.h      (mới)
Core/Src/command_parser.c      (mới)
Core/Inc/uart_communication.h  (mới)
Core/Src/uart_communication.c  (mới)
Core/Src/main.c                (sửa trong USER CODE)
```

### 5.1 `global.h`
```c
#ifndef INC_GLOBAL_H_
#define INC_GLOBAL_H_

#include <stdint.h>

#define MAX_BUFFER_SIZE   30
#define TIMEOUT_MS        3000
#define LED_PERIOD_MS     500

#define CMD_NONE          0
#define CMD_RST           1
#define CMD_OK            2

extern uint8_t           temp;                       /* 1-byte RX target of HAL_UART_Receive_IT */
extern uint8_t           buffer[MAX_BUFFER_SIZE];    /* ring buffer filled by the ISR           */
extern volatile uint8_t  index_buffer;               /* write index (ISR)                       */
extern volatile uint8_t  index_read;                 /* read index  (main loop)                 */
extern volatile uint8_t  command_flag;               /* CMD_NONE / CMD_RST / CMD_OK             */

void Buffer_Push(uint8_t ch);                        /* called from the RX-complete ISR         */

#endif /* INC_GLOBAL_H_ */
```

### 5.2 `global.c`
```c
#include "global.h"

uint8_t          temp = 0;
uint8_t          buffer[MAX_BUFFER_SIZE];
volatile uint8_t index_buffer = 0;
volatile uint8_t index_read   = 0;
volatile uint8_t command_flag = CMD_NONE;

void Buffer_Push(uint8_t ch) {
    buffer[index_buffer] = ch;
    index_buffer = (uint8_t)((index_buffer + 1) % MAX_BUFFER_SIZE);
}
```

### 5.3 `command_parser.h`
```c
#ifndef INC_COMMAND_PARSER_H_
#define INC_COMMAND_PARSER_H_

void command_parser_fsm(void);

#endif /* INC_COMMAND_PARSER_H_ */
```

### 5.4 `command_parser.c` (FSM 1)
```c
#include "command_parser.h"
#include "global.h"
#include <string.h>

typedef enum { PARSER_IDLE = 0, PARSER_RECEIVING } ParserState_t;

static ParserState_t state = PARSER_IDLE;
static uint8_t cmd_data[MAX_BUFFER_SIZE];
static uint8_t cmd_len = 0;

static void parser_step(uint8_t ch) {
    switch (state) {
    case PARSER_IDLE:
        if (ch == '!') { cmd_len = 0; state = PARSER_RECEIVING; }
        break;

    case PARSER_RECEIVING:
        if (ch == '!') {                       /* new start marker: restart the frame */
            cmd_len = 0;
        } else if (ch == '#') {                /* end marker: decode the frame        */
            cmd_data[cmd_len] = '\0';
            if (strcmp((char *)cmd_data, "RST") == 0)      command_flag = CMD_RST;
            else if (strcmp((char *)cmd_data, "OK") == 0)  command_flag = CMD_OK;
            state = PARSER_IDLE;
        } else if (cmd_len < MAX_BUFFER_SIZE - 1) {
            cmd_data[cmd_len++] = ch;          /* payload character                   */
        } else {
            state = PARSER_IDLE;               /* frame too long: discard             */
        }
        break;
    }
}

/* Consume pending bytes, but stop right after one complete command so that
 * a second command in the same burst cannot overwrite command_flag. */
void command_parser_fsm(void) {
    while (index_read != index_buffer && command_flag == CMD_NONE) {
        uint8_t ch = buffer[index_read];
        index_read = (uint8_t)((index_read + 1) % MAX_BUFFER_SIZE);
        parser_step(ch);
    }
}
```

Lưu ý: parser **dừng ngay sau khi hoàn tất một lệnh** (`command_flag != CMD_NONE`). Nếu bỏ điều kiện này, chuỗi `!RST#!OK#` gửi liền nhau sẽ làm lệnh thứ hai ghi đè lệnh thứ nhất.

### 5.5 `uart_communication.h`
```c
#ifndef INC_UART_COMMUNICATION_H_
#define INC_UART_COMMUNICATION_H_

void uart_communication_fsm(void);

#endif /* INC_UART_COMMUNICATION_H_ */
```

### 5.6 `uart_communication.c` (FSM 2)
```c
#include "uart_communication.h"
#include "global.h"
#include "main.h"
#include <stdio.h>

typedef enum { COMM_IDLE = 0, COMM_WAIT_OK } CommState_t;

static CommState_t state     = COMM_IDLE;
static uint32_t    adc_value = 0;      /* kept between retransmissions */
static uint32_t    t_sent    = 0;
static char        txbuf[24];

static void send_packet(void) {
    int len = snprintf(txbuf, sizeof(txbuf), "!ADC=%lu#\r\n", (unsigned long)adc_value);
    HAL_UART_Transmit(&huart2, (uint8_t *)txbuf, (uint16_t)len, 1000);
}

void uart_communication_fsm(void) {
    uint8_t cmd = command_flag;            /* consume the command */
    command_flag = CMD_NONE;

    switch (state) {
    case COMM_IDLE:
        if (cmd == CMD_RST) {
            adc_value = HAL_ADC_GetValue(&hadc1);   /* sample only on a NEW request */
            t_sent = HAL_GetTick();
            send_packet();
            state = COMM_WAIT_OK;
        }
        break;

    case COMM_WAIT_OK:
        if (cmd == CMD_OK) {
            state = COMM_IDLE;
        } else if (HAL_GetTick() - t_sent >= TIMEOUT_MS) {
            t_sent = HAL_GetTick();
            send_packet();                          /* same adc_value: no re-sampling */
        }
        break;
    }
}
```

Lưu ý: `adc_value` chỉ được gán trong chuyển trạng thái `COMM_IDLE → COMM_WAIT_OK`. Gửi lại luôn dùng `adc_value` đã lưu.

### 5.7 `main.c` (chỉ trong vùng USER CODE)

```c
/* USER CODE BEGIN Includes */
#include "global.h"
#include "command_parser.h"
#include "uart_communication.h"
/* USER CODE END Includes */

/* USER CODE BEGIN 0 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART2) {
        Buffer_Push(temp);                         /* chỉ lưu, không parse trong ISR */
        HAL_UART_Receive_IT(&huart2, &temp, 1);    /* bật lại ngắt nhận */
    }
}
/* USER CODE END 0 */

/* USER CODE BEGIN 2 */
HAL_ADC_Start(&hadc1);                             /* BẮT BUỘC: bật chuyển đổi liên tục */
HAL_UART_Receive_IT(&huart2, &temp, 1);
uint32_t t_led = HAL_GetTick();
/* USER CODE END 2 */

/* trong while (1) */
/* USER CODE BEGIN WHILE */
command_parser_fsm();
uart_communication_fsm();

if (HAL_GetTick() - t_led >= LED_PERIOD_MS) {
    t_led = HAL_GetTick();
    HAL_GPIO_TogglePin(LED_RED_GPIO_Port, LED_RED_Pin);
}
/* USER CODE END WHILE */
```

Nếu đã có sẵn đoạn loop-back (`HAL_UART_Transmit(&huart2, &temp, 1, 50)` trong callback) từ phần 4 của đề, **xoá nó** vì sẽ làm Terminal nhận lẫn ký tự echo.

## 6. Kiểm tra bằng host test (chạy trên máy, không cần board)

Các file test nằm trong `test/` (đi kèm bộ tham chiếu). Chúng giả lập HAL bằng stub (`test/stub/main.h`) và chạy 17 phép kiểm. Lệnh biên dịch và chạy từ thư mục gốc project:

```bash
gcc -Wall -Wextra -Itest/stub -ICore/Inc -o test/run_tests \
    test/test_lab5.c Core/Src/global.c Core/Src/command_parser.c Core/Src/uart_communication.c
./test/run_tests
```

Kết quả mong đợi: không có cảnh báo biên dịch, và dòng cuối là `ALL TESTS PASSED (0 failures)`.

Các test bao phủ: một gói cho một `!RST#`; không gửi lại trước 3 s; gửi lại sau 3 s với **giá trị cũ** dù ADC đã đổi; lặp lại mỗi 3 s; `!OK#` dừng gửi; `!RST#` mới sau `!OK#` lấy giá trị **mới**; ký tự rác / lệnh lạ / khung chưa kết thúc; `!` giữa khung để đồng bộ lại; hai lệnh gửi liền nhau; `!OK#` khi rảnh; `!RST#` khi đang chờ; khung quá dài; ring buffer quay vòng; ADC biên 0 và 4095; tick 32-bit tràn số.

Host test chỉ chứng minh **logic giao thức**. Phần điện của UART phải kiểm tra trong Proteus.

## 7. Build firmware

1. Build bằng STM32CubeIDE (Debug) → tạo file `.elf` (hoặc `.hex`) trong `Debug/`.
2. Build phải **không có warning** do code của mình. Nếu thiếu `-u _printf_float`: không cần, code chỉ dùng `%lu`.
3. Nếu `LED_RED_GPIO_Port` báo lỗi, kiểm tra User Label của PA5 trong `.ioc`.

## 8. Hướng dẫn Proteus (DO NGƯỜI DÙNG THỰC HIỆN, agent chỉ cung cấp lại khi được hỏi)

**Linh kiện**: STM32F103C6, VIRTUAL TERMINAL, POT-HG (1 kΩ), OPAMP, R1 10 kΩ, DC VOLTMETER, LED-YELLOW.

**Nối dây**
- Terminal **RXD → PA2** (TX của MCU), Terminal **TXD → PA3** (RX của MCU). Nối **chéo** Tx/Rx.
- RV2: hai đầu nối +3.3 V và GND, chân wiper → chân (+) của op-amp. Ngõ ra op-amp nối ngược về chân (−) (voltage follower) rồi ra **PA0**. Voltmeter đo tại ngõ vào ADC.
- LED D2 nối PA5, anode lên +3.3 V (tích cực mức thấp).

**Cấu hình**
- Terminal: 9600 baud, 8 data bits, Parity NONE, 1 stop bit.
- STM32: Program File = file `.elf` đã build, **Clock Frequency = 8 MHz**.

**Kịch bản demo** (gõ trong cửa sổ Terminal, **không bấm Enter**)

| # | Thao tác | Kết quả đúng |
|---|---|---|
| 1 | Chạy mô phỏng | LED PA5 nháy mỗi 0,5 s |
| 2 | `!RST#` | Nhận `!ADC=xxxx#`, khớp voltmeter |
| 3 | `!OK#` ngay sau đó | Không gửi thêm gì |
| 4 | `!RST#`, không gửi OK | Cứ 3 s lặp lại đúng gói cũ |
| 5 | Ở bước 4, xoay POT | Gói lặp vẫn giữ giá trị cũ |
| 6 | `!OK#`, xoay POT, `!RST#` | Nhận giá trị mới |
| 7 | `abc`, `!XYZ#`, `!OK#` khi rảnh | Không phản hồi |

Công thức đối chiếu: `ADC ≈ Vin / 3.3 × 4095` (ADC của STM32F103 là **12 bit**, tham chiếu **3.3 V**; đề ghi 13 bit / 5 V là chưa chính xác).

## 9. Lỗi thường gặp

| Triệu chứng | Nguyên nhân thường gặp |
|---|---|
| Terminal không nhận gì | Chưa nối chéo Tx/Rx, sai baud, chưa bật NVIC USART2, quên `HAL_UART_Receive_IT` lần đầu |
| ADC luôn bằng 0 | Quên `HAL_ADC_Start(&hadc1)` (code mẫu Program 1.3 của đề bị thiếu dòng này) hoặc chưa bật Continuous Conversion |
| Ký tự hiện lặp hai lần | Còn sót đoạn loop-back echo trong callback |
| Chữ lệch / ký tự lạ | Chưa đặt Clock 8 MHz trong Proteus |
| Gửi lại bằng giá trị mới | Đang đọc ADC trong nhánh timeout thay vì chỉ trong nhánh `RST` |

## 10. Tiêu chí hoàn thành

- [ ] Biên dịch host test sạch cảnh báo, `ALL TESTS PASSED`.
- [ ] Build CubeIDE thành công, không dùng `HAL_Delay` trong vòng lặp chính.
- [ ] Code nằm đúng 3 cặp module, chỉ sửa `main.c` trong vùng USER CODE.
- [ ] Giao thức đúng ký tự: `!RST#`, `!ADC=1234#`, `!OK#`, timeout 3 s, giữ giá trị cũ khi gửi lại.
- [ ] Báo lại người dùng: tên file `.elf`, mọi chỗ lệch so với tài liệu này.

## 11. Việc agent KHÔNG làm thay người dùng

- Không tự bịa kết quả Proteus, ảnh chụp màn hình hay số đo ADC. Báo cáo có các chỗ `[TODO: ...]` (màu đỏ) để người dùng điền sau khi chạy mô phỏng thật.
- Không tự thêm link video / GitHub vào báo cáo.
- Không tự sửa cấu trúc báo cáo (`report_lab5.tex`) trừ khi người dùng yêu cầu hoặc khi đổi tên hàm/hằng số ở code.

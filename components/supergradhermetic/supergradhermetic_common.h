#pragma once

#define XSTR(x) STR(x)
#define STR(x) #x

namespace esphome::supergradhermetic {

typedef uint32_t t_time;
#define timeGet(T) (static_cast<t_time>(millis_64(T)))
#define TIME_MILLIS 1

// Common
#define STATIC_VAR_REINIT(TYPE, VAR, REINIT) \
    static TYPE VAR; \
    VAR = REINIT;


// VRO
#define BROKER_DEFAULT_SLATE_ORIENTATION    50U
#define BROKER_VRO_POSITION_CLOSE           0U
#define BROKER_VRO_POSITION_OPEN            100U
#define BROKER_VRO_POSITION_FACTOR          (VRO_STATE_POSITION_SCALE/BROKER_VRO_POSITION_OPEN)

#define BROKER_VRO_MOTOR_POSITION_SCALE     100U
#define BROKER_VRO_MOTOR_POSITION_FACTOR    (VRO_STATE_POSITION_SCALE/BROKER_VRO_MOTOR_POSITION_SCALE)

#define BROKER_VRO_TARGET_POSITION_SCALE     100U
#define BROKER_VRO_TARGET_POSITION_FACTOR    (VRO_STATE_POSITION_SCALE/BROKER_VRO_TARGET_POSITION_SCALE)
#define BROKER_VRO_TARGET_POSITION_INVALID   (VRO_STATE_POSITION_INVALID/BROKER_VRO_TARGET_POSITION_FACTOR)

#define BROKER_VRO_POSITION_STEP            10U
#define BROKER_VRO_POSITION_HALF_STEP  (BROKER_VRO_POSITION_STEP/2)

#define BROKER_VRO_POSITION_FORMAT_SCALE  100
#define BROKER_VRO_POSITION_FORMAT "{:d}/" XSTR(BROKER_VRO_POSITION_FORMAT_SCALE)

#define BROKER_VRO_MOTOR_POSITION_FORMAT_SCALE  100
#define BROKER_VRO_MOTOR_POSITION_FORMAT "{:d}/" XSTR(BROKER_VRO_MOTOR_POSITION_FORMAT_SCALE)

#define BROKER_VRO_TARGET_POSITION_FORMAT_SCALE  100
#define BROKER_VRO_TARGET_POSITION_FORMAT "{:d}/" XSTR(BROKER_VRO_TARGET_POSITION_FORMAT_SCALE)


// Buttons
#define BTN_EVENT_QUEUE_SIZE            (10U)
#define BTN_ISR_THRESHOLD               (50U * TIME_MILLIS)
#define BTN_TIMER_READ_WAIT             (2U * TIME_MILLIS)
#define BTN_STATUS_PUSHED               (0xFF)
#define BTN_STATUS_RELEASED             (0x00)
#define BTN_LONG_PRESS_THRESHOLD        (1000U * TIME_MILLIS)
#define BTN_VERY_LONG_PRESS_THRESHOLD   (5000U * TIME_MILLIS)
#define BTN_AUTORESET                   (15000U * TIME_MILLIS)

#define BTN_STATE_NONE              (0x00)
#define BTN_STATE_DOWN              (0x01)
#define BTN_STATE_UP                (0x02)
#define BTN_STATE_STOP              (BTN_STATE_DOWN|BTN_STATE_UP)
#define BTN_STATE_MASK              (BTN_STATE_DOWN|BTN_STATE_UP)
#define BTN_STATE_LONGPRESS         (0x04)
#define BTN_STATE_VERY_LONGPRESS    (0x08)
#define BTN_STATE_PROCESSED         (0x10)


// Door sensor
#define DW_SENSOR_EVENT_QUEUE_SIZE                  (100U)
#define DW_SENSOR_EVENT_QUEUE_RCV_COUNT_PER_LOOP    (10U)
#define DW_SENSOR_ISR_THRESHOLD                     (10U * TIME_MILLIS)
#define DW_SENSOR_TIMER_READ_WAIT                   (2U * TIME_MILLIS)
#define DW_SENSOR_STATUS_TRIGGERED                  (0xFF)
#define DW_SENSOR_STATUS_RELEASED                   (0x00)


// VRO
#define VRO_CMD_QUEUE_SIZE                  (10U)
#define VRO_EVENT_QUEUE_SIZE                (100U)
#define VRO_EVENT_QUEUE_RCV_COUNT_PER_LOOP  (10U)

// VRO Commands
#define VRO_CMD_NONE                    0U
#define VRO_CMD_RESET               19999U
#define VRO_CMD_STATUS              10000U
#define VRO_CMD_CLOSE               10001U
#define VRO_CMD_OPEN                10002U
#define VRO_CMD_STOP                10003U
#define VRO_CMD_SLAT                10010U
#define VRO_CMD_SLAT_CLOSE          10011U
#define VRO_CMD_SLAT_OPEN           10012U
#define VRO_CMD_BLIND_VAL           10020U
#define VRO_CMD_SLAT_VAL            10030U

#define VRO_CMD_VAL_NONE            0xFFFFFFFF

// VRO State
#define VRO_STATE_MODE_NONE                       0x00
#define VRO_STATE_MODE_BLIND                      0x01
#define VRO_STATE_MODE_SLAT                       0x02
#define VRO_STATE_MODE_BLIND_TO_SLAT              0x04
#define VRO_STATE_MODE_SLAT_TO_BLIND              0x08
#define VRO_STATE_MODE_RESET                      0x10
#define VRO_STATE_MODE_MASK                       (VRO_STATE_MODE_BLIND|VRO_STATE_MODE_SLAT|VRO_STATE_MODE_BLIND_TO_SLAT|VRO_STATE_MODE_SLAT_TO_BLIND|VRO_STATE_MODE_RESET)

#define VRO_STATE_MODE_GET(_STATE)                ((_STATE))
#define VRO_STATE_MODE_IS_BLIND(_STATE)           (VRO_STATE_MODE_GET(_STATE)==VRO_STATE_MODE_BLIND)
#define VRO_STATE_MODE_IS_SLAT(_STATE)            (VRO_STATE_MODE_GET(_STATE)==VRO_STATE_MODE_SLAT)
#define VRO_STATE_MODE_IS_BLIND_TO_SLAT(_STATE)   (VRO_STATE_MODE_GET(_STATE)==VRO_STATE_MODE_BLIND_TO_SLAT)
#define VRO_STATE_MODE_IS_SLAT_TO_BLIND(_STATE)   (VRO_STATE_MODE_GET(_STATE)==VRO_STATE_MODE_SLAT_TO_BLIND)


#define VRO_STATE_OPERATION_IDLE                  0x00
#define VRO_STATE_OPERATION_CLOSE                 0x01
#define VRO_STATE_OPERATION_OPEN                  0x02
#define VRO_STATE_OPERATION_STOP                  0x04
#define VRO_STATE_OPERATION_WAIT                  0x08
#define VRO_STATE_OPERATION_SLAT_INIT             0x10
#define VRO_STATE_OPERATION_SLAT_ENTER            0x20
#define VRO_STATE_OPERATION_SLAT_EXIT             0x40
#define VRO_STATE_OPERATION_INVALID               0x80
#define VRO_STATE_OPERATION_MASK                  (VRO_STATE_OPERATION_CLOSE|VRO_STATE_OPERATION_OPEN|VRO_STATE_OPERATION_STOP|VRO_STATE_OPERATION_WAIT|VRO_STATE_OPERATION_SLAT_INIT|VRO_STATE_OPERATION_SLAT_ENTER|VRO_STATE_OPERATION_SLAT_EXIT)

#define VRO_STATE_OPERATION_GET(_STATE)                ((_STATE))


#define VRO_STATE_POSITION_SCALE                                  1000U
#define VRO_STATE_POSITION_CLOSE                                     0U
#define VRO_STATE_POSITION_OPEN                VRO_STATE_POSITION_SCALE
#define VRO_STATE_POSITION_INVALID                          (INT32_MIN)

#define VRO_STATE_POSITION_SLAT_STEP_NB                             10U
#define VRO_STATE_POSITION_SLAT_STEP_NB_HALF                        (VRO_STATE_POSITION_SLAT_STEP_NB / 2U)
#define VRO_STATE_POSITION_SLAT_STEP        (VRO_STATE_POSITION_SCALE / VRO_STATE_POSITION_SLAT_STEP_NB)

#define VRO_STATE_POSITION_PUSH_PC                                  10U
#define VRO_STATE_POSITION_PUSH_STEP        (VRO_STATE_POSITION_SCALE / VRO_STATE_POSITION_PUSH_PC)

#define VRO_STATE_POSITION_BLIND_ZERO       ((325U * VRO_STATE_POSITION_OPEN) / 1000U)
#define VRO_STATE_POSITION_BLIND_RANGE      (VRO_STATE_POSITION_OPEN-VRO_STATE_POSITION_BLIND_ZERO)
#define VRO_STATE_POSITION_BLIND_10_PC      (VRO_STATE_POSITION_BLIND_ZERO+((VRO_STATE_POSITION_BLIND_RANGE*10U)/100U))

#define VRO_STATE_POSITION_1_PC             ((1U * VRO_STATE_POSITION_OPEN) / 100U)
#define VRO_STATE_POSITION_10_PC            ((10U * VRO_STATE_POSITION_OPEN) / 100U)
#define VRO_STATE_POSITION_99_PC            ((99U * VRO_STATE_POSITION_OPEN) / 100U)

#define VRO_STATE_PUSH_INTERVAL             (30000UL * TIME_MILLIS)


#define VRO_CMD_TIMEOUT                     (2000UL * TIME_MILLIS)


#define VRO_CMD_BLIND_CLOSE_DURATION            (200U * TIME_MILLIS)    // A:   > 0,1" < 1"
#define VRO_CMD_BLIND_OPEN_DURATION             (200U * TIME_MILLIS)    // B:   > 0,1" < 1"
#define VRO_CMD_BLIND_STOP_DURATION             (200U * TIME_MILLIS)    // A+B: > 0,1" < 1"
#define VRO_CMD_BLIND_TO_SLAT_DURATION          (2100U * TIME_MILLIS)   // A+B: > 3" < 5"

#define VRO_CMD_SLAT_ANGLE_CLOSE_DURATION       (100U * TIME_MILLIS)    // A:   > 0,1" < 1"
#define VRO_CMD_SLAT_ANGLE_OPEN_DURATION        (100U * TIME_MILLIS)    // B:   > 0,1" < 1"
#define VRO_CMD_SLAT_TO_BLIND_CLOSE_DURATION    (3100U * TIME_MILLIS)   // A:   > 3" < 5"
#define VRO_CMD_SLAT_TO_BLIND_OPEN_DURATION     (3100U * TIME_MILLIS)   // B:   > 3" < 5"

#define VRO_CMD_RESET_DURATION                  (5100U * TIME_MILLIS)   // A:   > 0,1" < 1"


// VRO Command Process States
#define VRO_CMD_PROCESS_STATE_IDLE       0x00
#define VRO_CMD_PROCESS_STATE_START      0x01
#define VRO_CMD_PROCESS_STATE_RELAY_A    0x02
#define VRO_CMD_PROCESS_STATE_RELAY_B    0x04
#define VRO_CMD_PROCESS_STATE_WAIT       0x08
#define VRO_CMD_PROCESS_STATE_ENDING     0x10
#define VRO_CMD_PROCESS_STATE_END        0x20

#define VRO_CMD_TIMER_START_DELAY_MS    (50)
#define VRO_CMD_TIMER_END_DELAY_MS      (50)
#define VRO_CMD_TIMER_DELAY_MS          (10)
#define VRO_CMD_TIMER_RELAY_DELAY_MS    (20)

#define VRO_CMD_PROCESS_PORT_CMD_A_MASK 0x01
#define VRO_CMD_PROCESS_PORT_CMD_B_MASK 0x02


// Messages
enum class BtnMsgType : uint8_t
{
    NONE = 0x00,
    BUTTON_STATE = 0x01
};

typedef struct s_BtnStateMessage
{
    BtnMsgType type = BtnMsgType::NONE;

    uint8_t state = BTN_STATE_NONE;


    void
    reset()
    {
        this->type = BtnMsgType::NONE;
        this->state = BTN_STATE_NONE;
    }
} t_BtnStateMessage;


enum class DwsMsgType : uint8_t
{
    NONE = 0x00,
    DETECT_STATE = 0x01,
    TAMPER_STATE = 0x02,
};

typedef struct s_DwsStateMessage
{
    DwsMsgType type = DwsMsgType::NONE;

    bool state = false;


    void
    reset()
    {
        this->type = DwsMsgType::NONE;
        this->state = false;
    }
} t_DwsStateMessage;


enum class VroCommandMsgType : uint8_t
{
    NONE = 0x00,
    COMMAND = 0x01,
};

typedef struct s_VroCommandMessage
{
    VroCommandMsgType type = VroCommandMsgType::NONE;

    uint32_t cmd = VRO_CMD_NONE;
    uint32_t val = VRO_CMD_VAL_NONE;


    void
    reset()
    {
        this->type = VroCommandMsgType::NONE;
        this->cmd = VRO_CMD_NONE;
        this->val = VRO_CMD_VAL_NONE;
    }
} t_VroCommandMessage;


enum class VroStateMsgType : uint8_t
{
    NONE = 0x00,
    SAVE_STATE = 0x01,
    COVER_STATE_UPDATE = 0x02,
    MODE_UPDATE = 0x04,
    OPERATION_UPDATE = 0x08,
    POSITION_UPDATE = 0x10,
    MOTOR_POSITION_UPDATE = 0x20,
    TARGET_POSITION_UPDATE = 0x40
};

typedef struct s_VroStateMessage
{
    VroStateMsgType type = VroStateMsgType::NONE;

    union {
        struct
        {
            cover::CoverOperation operation;
            float position;
            float tilt;
        } cover;
        struct
        {
            uint8_t mode;
            uint8_t operation;
            int32_t position;
            int32_t motor_position;
            int32_t target_position;
            bool sync;
        } save;
        uint8_t mode;
        uint8_t operation;
        int32_t position;
    } state;

    void
    reset()
    {
        this->type = VroStateMsgType::NONE;
    }
} t_VroStateMessage;


// Debug
// #define DEBUG_ESPHOME_SGH
// #define DEBUG_ESPHOME_BINARY_SENSOR_DWS_DETECT
// #define DEBUG_ESPHOME_BINARY_SENSOR_DWS_TAMPER
// #define DEBUG_ESPHOME_BUTTON_COVER_RESET
// #define DEBUG_ESPHOME_COVER
// #define DEBUG_ESPHOME_TEXT_SENSOR_MODE
// #define DEBUG_ESPHOME_TEXT_SENSOR_OPERATION
// #define DEBUG_ESPHOME_TEXT_SENSOR_POSITION
// #define DEBUG_ESPHOME_TEXT_SENSOR_MOTOR_POSITION

// #define DEBUG_BTN_READ
// #define DEBUG_BTN_CMD

// #define DEBUG_DWS_READ

// #define DEBUG_VRO_CMD
// #define DEBUG_VRO_STATUS
// #define DEBUG_VRO_BLIND_POSITION


}  // namespace esphome::supergradhermetic
